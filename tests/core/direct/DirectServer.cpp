/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file DirectServer.cpp

File Description:
##  The direct mode on the loopback, its own data and a port picked by the system
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/direct/DirectServer.hpp"
#include "xtty/core/session/protocol.hpp"
#include <x/security/crypto/bytes.hpp>
#include <x/security/tls/Context.hpp>
#include <x/testkit/term/FakePty.hpp>
#include <x/net/http/WebSocket.hpp>
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <functional>
#include <cstdint>
#include <chrono>
#include <future>
#include <memory>
#include <string>
#include <vector>

namespace {

constexpr std::chrono::seconds WAIT{10};

// One connection of a device, with what the host did with it
struct Device {
    std::shared_ptr<x::net::WebSocket> socket;
    std::promise<std::string> opened; // empty when connected, else the reason
    std::promise<std::string> answered; // the first message of the host
    std::promise<void> closed;
};

std::shared_ptr<Device> connect(x::net::Loop& loop, const x::security::Context& tls, const std::string& host, const std::uint16_t port)
{
    const std::shared_ptr<Device> device = std::make_shared<Device>();
    std::future<std::string> opened = device->opened.get_future();
    x::net::ConnectOptions options;

    options.host = host;
    options.port = port;
    loop.invoke([&](void) {
        x::net::connect_websocket(loop, options, tls,
            [device](std::shared_ptr<x::net::WebSocket> socket) {
                // Weak: the device holds its socket
                const std::weak_ptr<Device> weak = device;

                device->socket = socket;
                socket->onText([weak, first = std::make_shared<bool>(true)](std::string_view text) {
                    if (const std::shared_ptr<Device> self = weak.lock(); self && *first) self->answered.set_value(std::string(text));
                    *first = false;
                });
                socket->onClose([weak](void) {
                    if (const std::shared_ptr<Device> self = weak.lock()) self->closed.set_value();
                });
                device->opened.set_value("");
            },
            [device](const std::string& reason) {device->opened.set_value(reason);});
    });
    if (opened.wait_for(WAIT) != std::future_status::ready) return nullptr;
    return opened.get().empty() ? device : nullptr;
}

// Stops the loops before what runs on them goes
struct Halt {
    x::net::Loop& host;
    x::net::Loop& devices;
    ~Halt()
    {
        this->devices.stop();
        this->host.stop();
    }
};

}

TEST(DirectServer, CountsTheWaitingDevicesOfEachAddress)
{
    x::testkit::Sandbox sandbox;
    x::net::Loop loop;
    xtty::session::Hub hub([](void) {return std::make_unique<x::testkit::FakePty>();}, [](void) {});
    xtty::direct::ServerConfig config;

    config.data = sandbox.path();
    config.address = "::"; // both loopbacks: two addresses on one computer
    config.port = 0;

    xtty::direct::DirectServer server(loop, hub, config, [](const x::app::Value&) {return false;});

    server.start();

    const std::uint16_t port = server.pairing()["port"].get<std::uint16_t>();
    const x::security::Context tls = x::security::Context::client();
    x::net::Loop devices;
    std::vector<std::shared_ptr<Device>> silent;
    std::shared_ptr<Device> extra;
    std::shared_ptr<Device> other;
    const Halt halt{loop, devices};

    loop.start();
    devices.start();
    for (std::size_t i = 0; i < 8; ++i) {
        silent.push_back(connect(devices, tls, "127.0.0.1", port));
        ASSERT_NE(silent.back(), nullptr);
    }

    // The next one of the same address is turned away
    extra = connect(devices, tls, "127.0.0.1", port);

    ASSERT_NE(extra, nullptr);
    EXPECT_EQ(extra->closed.get_future().wait_for(WAIT), std::future_status::ready);
    for (const std::shared_ptr<Device>& device: silent)
        EXPECT_TRUE(device->socket->isOpen());

    // Another address keeps its own places
    other = connect(devices, tls, "::1", port);

    if (other == nullptr) GTEST_SKIP() << "no IPv6 loopback here";

    std::future<std::string> answered = other->answered.get_future();
    const x::security::Bytes nonce = x::security::HostAuth::nonce();

    other->socket->sendText(xtty::session::control_text({
        {"t", "hello"}, {"device", "test-device"}, {"name", "test"}, {"kind", "cli"}, {"os", "linux"},
        {"nonce", x::security::to_base64(std::string(nonce.begin(), nonce.end()))},
    }));
    ASSERT_EQ(answered.wait_for(WAIT), std::future_status::ready);
    EXPECT_NE(answered.get().find("challenge"), std::string::npos);
}
