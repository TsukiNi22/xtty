/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file DirectLink.cpp

File Description:
##  The client of a direct host: the daemon of another computer over its own TLS channel
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/direct/DirectLink.hpp"
#include "xtty/core/reason.hpp"
#include <x/security/pairing/KnownHosts.hpp>
#include <x/security/crypto/bytes.hpp>
#include <x/app/system.hpp>
#include <functional>
#include <algorithm>
#include <utility>
#include <chrono>
#include <memory>
#include <string>

namespace xtty::direct { // namespace start

static constexpr std::size_t CHUNK = 64 * 1024;
static constexpr std::chrono::seconds ANSWER_TIMEOUT{15};
static constexpr std::chrono::seconds APPROVAL_TIMEOUT{70};
#if defined(_WIN32)
    static constexpr const char* OS_NAME = "windows";
#else
    static constexpr const char* OS_NAME = "linux";
#endif

DirectLink::DirectLink()
: _tls{x::security::Context::client()}
{ /* Nothing */ }

DirectLink::~DirectLink()
{
    if (this->_socket != nullptr) this->_socket->close();
    // Before the members the callbacks use
    this->_loop.stop();
}

void DirectLink::open(const xtty::direct::Target& target, const std::string& code)
{
    const x::security::KnownHosts known(target.known);
    const std::optional<x::security::KnownHost> stored = known.find(x::security::KnownHosts::key(target.address, target.port));
    x::net::ConnectOptions options;

    if (code.empty() && (!stored.has_value() || stored->secret.empty()))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "this device is not paired: run `xtty login <host>`");
    options.host = target.address;
    options.port = target.port;
    options.userAgent = "xtty";
    if (stored.has_value())
        options.pin = x::security::from_hex(stored->fingerprint).value_or(x::security::Bytes{});
    // Before the loop runs: nothing else touches it yet
    x::net::connect_websocket(this->_loop, options, this->_tls,
        [this, target, code](std::shared_ptr<x::net::WebSocket> socket) {this->opened_(socket, target, code);},
        [this](const std::string& reason) {this->fail_(reason);});
    this->_loop.start();

    std::unique_lock<std::mutex> lock(this->_lock);
    const std::function<bool(void)> done = [this](void) {return this->_ready || !this->_error.empty() || this->_closed;};

    if (!this->_arrived.wait_for(lock, ANSWER_TIMEOUT, [this, &done](void) {return done() || this->_pending;}))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Socket, "the host did not answer");
    if (this->_pending) (void)this->_arrived.wait_for(lock, APPROVAL_TIMEOUT, done);
    if (!this->_ready)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Socket,
            this->_error.empty() ? std::string("the host closed the connection") : this->_error);
}

// On the loop, from here to push_
void DirectLink::opened_(const std::shared_ptr<x::net::WebSocket>& socket, const xtty::direct::Target& target, const std::string& code)
{
    const x::security::Bytes fingerprint = socket->stream().tls().has_value() ? socket->stream().tls()->peerFingerprint() : x::security::Bytes{};
    const x::security::KnownHosts known(target.known);
    const std::string key = x::security::KnownHosts::key(target.address, target.port);

    this->_socket = socket;
    if (fingerprint.empty()) return this->fail_("the host showed no certificate");
    if (known.pin(key, fingerprint) == x::security::Pin::Mismatch)
        return this->fail_("the certificate of the host changed: `xtty logout` then `xtty login` only when you know why");

    this->_auth.emplace("xtty", fingerprint);
    socket->onText([this, target, code](std::string_view text) {
        const std::optional<x::app::Value> message = xtty::session::parse_control(text);

        if (!message.has_value()) return;
        {
            const std::lock_guard<std::mutex> lock(this->_lock);

            if (this->_ready) {
                this->_inbox.push_back({xtty::session::FrameType::Control, std::string(text)});
                this->_arrived.notify_all();
                return;
            }
        }
        this->handshake_(*message, target, code);
    });
    socket->onBinary([this](std::string_view bytes) {this->push_(xtty::session::FrameType::Data, bytes);});
    socket->onClose([this](void) {
        const std::lock_guard<std::mutex> lock(this->_lock);

        this->_closed = true;
        this->_arrived.notify_all();
    });

    const std::optional<x::security::KnownHost> stored = known.find(key);

    this->send({
        {"t", "hello"}, {"v", 1}, {"device", stored.has_value() ? stored->device : std::string()},
        {"nonce", x::security::to_base64(this->_auth->nonce())},
        {"name", x::app::host_name()}, {"kind", "tty"}, {"os", OS_NAME},
    });
}

void DirectLink::handshake_(const x::app::Value& message, const xtty::direct::Target& target, const std::string& code)
{
    const std::string kind = xtty::session::text_member(message, "t");
    x::security::KnownHosts known(target.known);
    const std::string key = x::security::KnownHosts::key(target.address, target.port);

    if (kind == "challenge") {
        const std::optional<x::security::KnownHost> stored = known.find(key);
        std::optional<x::app::Value> answer = this->_auth->answer(message, code, stored.has_value() ? stored->secret : std::string(), true);

        if (!answer.has_value()) return this->fail_("a pairing code is needed: run `xtty login <host>`");
        (*answer)["t"] = "auth";
        this->send(*answer);
        return;
    }
    if (kind == "pending") {
        const std::lock_guard<std::mutex> lock(this->_lock);

        this->_pending = true;
        this->_arrived.notify_all();
        return;
    }
    if (kind == "denied" || kind == "error") {
        const std::string reason = xtty::session::text_member(message, kind == "denied" ? "reason" : "message");

        return this->fail_(reason.empty() ? std::string("the host refused this device") : reason);
    }
    if (kind != "welcome") return;
    if (!this->_auth->verify(message)) return this->fail_("the host could not prove it is the paired one");

    x::security::KnownHost host;

    host.name = xtty::session::text_member(message, "host");
    host.fingerprint = x::security::to_hex(this->_socket->stream().tls()->peerFingerprint());
    if (message.contains("device") && message.at("device").is_object()) {
        host.device = xtty::session::text_member(message.at("device"), "id");
        host.secret = xtty::session::text_member(message.at("device"), "secret");
    }
    try {
        known.remember(key, host);
    } catch (const std::exception& e) {
        return this->fail_(xtty::reason(e));
    }

    const std::lock_guard<std::mutex> lock(this->_lock);

    this->_ready = true;
    this->_arrived.notify_all();
}

void DirectLink::fail_(const std::string& reason)
{
    {
        const std::lock_guard<std::mutex> lock(this->_lock);

        if (this->_error.empty()) this->_error = reason;
        this->_closed = true;
        this->_arrived.notify_all();
    }
    if (this->_socket != nullptr) this->_socket->close();
}

void DirectLink::push_(const xtty::session::FrameType type, std::string_view payload)
{
    const std::lock_guard<std::mutex> lock(this->_lock);

    if (!this->_ready) return;
    this->_inbox.push_back({type, std::string(payload)});
    this->_arrived.notify_all();
}

void DirectLink::send(const x::app::Value& message)
{
    if (this->_socket == nullptr || !this->_socket->isOpen())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Socket, "the host is not connected anymore");
    this->_socket->sendText(xtty::session::control_text(message));
}

void DirectLink::sendData(std::string_view bytes)
{
    if (this->_socket == nullptr || !this->_socket->isOpen())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Socket, "the host is not connected anymore");
    for (std::size_t at = 0; at < bytes.size(); at += CHUNK)
        this->_socket->sendBinary(bytes.substr(at, CHUNK));
}

std::optional<xtty::session::Frame> DirectLink::receive(const std::chrono::milliseconds timeout)
{
    std::unique_lock<std::mutex> lock(this->_lock);

    (void)this->_arrived.wait_for(lock, timeout, [this](void) {return !this->_inbox.empty() || this->_closed;});
    if (this->_inbox.empty()) return std::nullopt;

    xtty::session::Frame frame = std::move(this->_inbox.front());

    this->_inbox.pop_front();
    return frame;
}

bool DirectLink::closed(void) const
{
    const std::lock_guard<std::mutex> lock(this->_lock);

    return this->_closed && this->_inbox.empty();
}

xtty::session::LinkOpener direct_opener(xtty::direct::Target target)
{
    return [target = std::move(target)](void) -> std::unique_ptr<xtty::session::ILink> {
        std::unique_ptr<xtty::direct::DirectLink> link = std::make_unique<xtty::direct::DirectLink>();

        link->open(target);
        return link;
    };
}

} // namespace end
