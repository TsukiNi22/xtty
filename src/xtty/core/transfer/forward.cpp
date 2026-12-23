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
##  @file forward.cpp

File Description:
##  Parsing and ssh form of the port forwardings
\**************************************************************/

#include "xtty/core/transfer/forward.hpp"
#include <charconv>
#include <optional>
#include <string>
#include <vector>

namespace xtty::transfer { // namespace start

// Parts separated by ':', an IPv6 address between brackets is one part
static std::vector<std::string> parts_of(std::string_view text)
{
    std::vector<std::string> parts(1);
    bool bracket = false;

    for (const char c: text) {
        if (c == '[') bracket = true;
        else if (c == ']') bracket = false;
        else if (c == ':' && !bracket) parts.emplace_back();
        else parts.back() += c;
    }
    return parts;
}

static std::uint16_t port_of(std::string_view text)
{
    std::uint16_t port = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), port);

    return (error == std::errc() && end == text.data() + text.size()) ? port : std::uint16_t{0};
}

static bool wrong_host(std::string_view host)
{
    return host.starts_with('-') || host.find_first_of(" \t\r\n") != std::string_view::npos;
}

std::optional<xtty::transfer::Forward> parse_forward(std::string_view text)
{
    if (text.size() < 3 || text[1] != ':') return std::nullopt;

    xtty::transfer::Forward forward;
    std::vector<std::string> parts = parts_of(text.substr(2));

    if (text[0] == 'L') forward.kind = xtty::transfer::ForwardKind::Local;
    else if (text[0] == 'R') forward.kind = xtty::transfer::ForwardKind::Remote;
    else if (text[0] == 'D') forward.kind = xtty::transfer::ForwardKind::Dynamic;
    else return std::nullopt;

    const std::size_t expected = forward.kind == xtty::transfer::ForwardKind::Dynamic ? 1 : 3;

    if (parts.size() == expected + 1) {
        forward.bind = parts.front();
        parts.erase(parts.begin());
    }
    if (parts.size() != expected) return std::nullopt;
    forward.port = port_of(parts[0]);
    if (expected == 3) {
        forward.target = parts[1];
        forward.targetPort = port_of(parts[2]);
        if (forward.target.empty() || forward.targetPort == 0) return std::nullopt;
    }
    if (forward.port == 0 || wrong_host(forward.bind) || wrong_host(forward.target)) return std::nullopt;
    return forward;
}

static std::string bracketed(const std::string& host)
{
    return host.find(':') != std::string::npos ? "[" + host + "]" : host;
}

std::vector<std::string> forward_arguments(const xtty::transfer::Forward& forward)
{
    std::string value = std::to_string(forward.port);
    std::string option = "-L";

    if (!forward.bind.empty()) value = bracketed(forward.bind) + ":" + value;
    if (forward.kind == xtty::transfer::ForwardKind::Remote) option = "-R";
    if (forward.kind == xtty::transfer::ForwardKind::Dynamic) option = "-D";
    else value += ":" + bracketed(forward.target) + ":" + std::to_string(forward.targetPort);
    return {option, value};
}

std::string forward_text(const xtty::transfer::Forward& forward)
{
    const std::vector<std::string> arguments = xtty::transfer::forward_arguments(forward);

    return arguments[0].substr(1) + ":" + arguments[1];
}

bool is_exposed(const xtty::transfer::Forward& forward)
{
    const std::string& bind = forward.bind;

    return !bind.empty() && bind != "localhost" && bind != "::1" && !bind.starts_with("127.");
}

} // namespace end
