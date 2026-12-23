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
##  @file status.cpp

File Description:
##  Whether the hosts answer, and waking one with Wake-on-LAN
\**************************************************************/
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/settings/Settings.hpp"
#include "xtty/core/host/status.hpp"
#include <x/net/socket/Socket.hpp>
#include <algorithm>
#include <charconv>
#include <thread>

namespace xtty::host { // namespace start

static constexpr std::uint16_t SSH_PORT = 22;
static constexpr std::size_t TOGETHER = 32; // hosts asked at once

std::uint16_t service_port(const xtty::host::Host& host)
{
    if (host.port != 0) return host.port;
    return host.transport == xtty::host::Transport::Direct ? xtty::settings::DIRECT_PORT : SSH_PORT;
}

xtty::host::Reach reach_of(const xtty::host::Host& host, const std::chrono::milliseconds timeout)
{
    // A jump host is the only one who could tell
    if (host.transport == xtty::host::Transport::Local || !host.jumps.empty()) return xtty::host::Reach::Unknown;
    try {
        const x::net::Socket socket = x::net::Socket::connect(host.address.empty() ? host.name : host.address,
            xtty::host::service_port(host), timeout);

        return xtty::host::Reach::Up;
    } catch (const std::exception&) {
        return xtty::host::Reach::Down;
    }
}

std::vector<xtty::host::Reach> reach_all(const std::vector<xtty::host::Host>& hosts, const std::chrono::milliseconds timeout)
{
    std::vector<xtty::host::Reach> found(hosts.size(), xtty::host::Reach::Unknown);

    for (std::size_t at = 0; at < hosts.size(); at += TOGETHER) {
        std::vector<std::jthread> askers; // xstyle: ignore LU-THREADS - one short connection per thread, no pool to keep

        for (std::size_t i = at; i < std::min(hosts.size(), at + TOGETHER); ++i)
            askers.emplace_back([&found, &hosts, i, timeout](void) {found[i] = xtty::host::reach_of(hosts[i], timeout);});
    }
    return found;
}

std::string_view reach_name(const xtty::host::Reach reach)
{
    if (reach == xtty::host::Reach::Up) return "up";
    return reach == xtty::host::Reach::Down ? "down" : "unknown";
}

std::optional<xtty::host::Mac> parse_mac(std::string_view text)
{
    xtty::host::Mac mac{};

    // Six pairs and five separators
    if (text.size() != 17) return std::nullopt;
    for (std::size_t i = 0; i < mac.size(); ++i) {
        const char* from = text.data() + i * 3;
        const auto [end, error] = std::from_chars(from, from + 2, mac[i], 16);

        if (error != std::errc{} || end != from + 2) return std::nullopt;
        if (i + 1 < mac.size() && *end != ':' && *end != '-') return std::nullopt;
    }
    return mac;
}

std::string magic_packet(const xtty::host::Mac& mac)
{
    std::string packet(mac.size(), '\xFF');

    for (int i = 0; i < 16; ++i)
        packet.append(mac.begin(), mac.end());
    return packet;
}

void wake(const xtty::host::Mac& mac, const std::string& broadcast, const std::uint16_t port)
{
    const std::optional<x::net::IpAddress> address = x::net::IpAddress::parse(broadcast);
    x::net::Socket socket = x::net::Socket::udp("0.0.0.0", 0);

    if (!address.has_value() || !socket.sendTo(*address, port, xtty::host::magic_packet(mac)))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Socket, "the wake up packet cannot be sent to " + broadcast);
}

} // namespace end
