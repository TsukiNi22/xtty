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
##  @file Host.cpp

File Description:
##  Checks and JSON form of a host
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/host/Host.hpp"
#include <x/app/settings/access.hpp>
#include <optional>
#include <charconv>
#include <string>
#include <vector>

namespace xtty::host { // namespace start

std::optional<std::string> check_word(std::string_view word, std::string_view what)
{
    const std::string name(what);

    if (word.empty()) return std::nullopt;
    if (word.starts_with('-')) return name + " can't start with '-'";
    for (const char c: word) {
        if (static_cast<unsigned char>(c) <= 32 || c == '\x7f')
            return name + " can't contain spaces or control characters";
    }
    return std::nullopt;
}

std::optional<std::string> check_host(const xtty::host::Host& host)
{
    const std::vector<std::pair<std::string_view, std::string_view>> words = {
        {host.address, "the address"}, {host.user, "the user"}, {host.identity, "the identity file"},
    };

    if (host.name.empty()) return "a host needs a name";
    if (std::optional<std::string> error = xtty::host::check_word(host.name, "the name")) return error;
    for (const auto &[word, what]: words) {
        // A path may hold spaces
        if (what == "the identity file" && !word.starts_with('-')) continue;
        if (std::optional<std::string> error = xtty::host::check_word(word, what)) return error;
    }
    for (const std::string& jump: host.jumps) {
        if (jump.empty()) return "a jump host can't be empty";
        if (std::optional<std::string> error = xtty::host::check_word(jump, "a jump host")) return error;
    }
    if (host.transport != xtty::host::Transport::Local && host.source == xtty::host::Source::Own && host.address.empty())
        return "a remote host needs an address";
    return std::nullopt;
}

x::app::Value to_value(const xtty::host::Host& host)
{
    x::app::Value value = {{"name", host.name}};

    if (!host.address.empty()) value["address"] = host.address;
    if (!host.user.empty()) value["user"] = host.user;
    if (host.port != 0) value["port"] = host.port;
    if (!host.identity.empty()) value["identity"] = host.identity;
    if (!host.jumps.empty()) value["jumps"] = host.jumps;
    if (!host.forwards.empty()) value["forwards"] = host.forwards;
    if (!host.tags.empty()) value["tags"] = host.tags;
    if (!host.mac.empty()) value["mac"] = host.mac;
    if (!host.command.empty()) value["command"] = host.command;
    if (host.transport == xtty::host::Transport::Direct) value["transport"] = "direct";
    if (host.transport == xtty::host::Transport::Local) value["transport"] = "local";
    if (host.persist == xtty::host::Persist::Auto) value["persist"] = true;
    if (host.source == xtty::host::Source::SshConfig) value["source"] = "ssh_config";
    return value;
}

xtty::host::Host host_of(const x::app::Value& value)
{
    xtty::host::Host host;

    try {
        host.name = value.at("name").get<std::string>();
        host.address = value.value("address", "");
        host.user = value.value("user", "");
        host.port = value.value("port", std::uint16_t{0});
        host.identity = value.value("identity", "");
        host.jumps = value.value("jumps", std::vector<std::string>{});
        host.forwards = value.value("forwards", std::vector<std::string>{});
        host.tags = value.value("tags", std::vector<std::string>{});
        host.mac = value.value("mac", "");
        host.command = value.value("command", "");
        const std::string transport = value.value("transport", "ssh");
        if (transport == "direct") host.transport = xtty::host::Transport::Direct;
        if (transport == "local") host.transport = xtty::host::Transport::Local;
        if (value.value("persist", false)) host.persist = xtty::host::Persist::Auto;
        if (value.value("source", "") == "ssh_config") host.source = xtty::host::Source::SshConfig;
    } catch (const std::exception& e) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, std::string("Not a host: ") + e.what());
    }
    if (const std::optional<std::string> error = xtty::host::check_host(host))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "Host '" + host.name + "': " + *error);
    return host;
}

std::string destination_text(const xtty::host::Host& host)
{
    if (host.transport == xtty::host::Transport::Local) return "local shell";

    std::string text = host.address.empty() ? host.name : host.address;

    if (!host.user.empty()) text = host.user + "@" + text;
    if (host.port != 0) text += ":" + std::to_string(host.port);
    return text;
}

bool parse_destination(std::string_view text, xtty::host::Host& host)
{
    std::string user;
    std::string_view address = text;
    std::string_view port;

    if (const std::size_t at = address.rfind('@'); at != std::string_view::npos) {
        user = std::string(address.substr(0, at));
        address.remove_prefix(at + 1);
        if (user.empty()) return false;
    }
    if (address.starts_with('[')) {
        const std::size_t end = address.find(']');
        if (end == std::string_view::npos) return false;
        const std::string_view rest = address.substr(end + 1);
        if (!rest.empty() && !rest.starts_with(':')) return false;
        if (!rest.empty()) port = rest.substr(1);
        address = address.substr(1, end - 1);
    // a bare IPv6 address holds several ':', none of them is a port
    } else if (const std::size_t colon = address.find(':'); colon != std::string_view::npos && address.find(':', colon + 1) == std::string_view::npos) {
        port = address.substr(colon + 1);
        address = address.substr(0, colon);
        if (port.empty()) return false;
    }
    if (address.empty()) return false;

    std::uint16_t number = 0;
    if (!port.empty()) {
        const auto [end, error] = std::from_chars(port.data(), port.data() + port.size(), number);
        if (error != std::errc() || end != port.data() + port.size() || number == 0) return false;
    }
    host.user = user;
    host.address = std::string(address);
    host.port = number;
    return true;
}

} // namespace end
