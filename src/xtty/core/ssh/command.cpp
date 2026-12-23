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
##  @file command.cpp

File Description:
##  Builds the arguments of ssh
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/transfer/forward.hpp"
#include "xtty/core/ssh/command.hpp"
#include <algorithm>
#include <optional>
#include <cctype>
#include <string>
#include <vector>

namespace xtty::ssh { // namespace start

[[noreturn]] static void refuse(const std::string& reason)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, reason);
}

bool is_session_name(std::string_view name)
{
    if (name.empty() || name.size() > 64 || name.front() == '-') return false;
    return std::ranges::all_of(name, [](const char c) {return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '-' || c == '_';});
}

std::string shell_quote(std::string_view word)
{
    std::string quoted = "'";

    for (const char c: word) {
        if (c == '\'') quoted += "'\\''";
        else quoted += c;
    }
    return quoted + "'";
}

std::string durable_command(std::string_view session)
{
    if (!xtty::ssh::is_session_name(session))
        refuse("A session name is made of letters, digits, '-' and '_'");

    const std::string name(session);

    return "if command -v xtty >/dev/null 2>&1; then exec xtty attach --create " + name
        + "; elif command -v tmux >/dev/null 2>&1; then exec tmux new-session -A -s " + name
        + "; else exec \"${SHELL:-/bin/sh}\" -l; fi";
}

// What ssh takes after -J: "user@address:port", or the name for an imported host
static std::string jump_word(const std::string& name, const xtty::ssh::Lookup& lookup)
{
    const std::optional<xtty::host::Host> host = lookup ? lookup(name) : std::nullopt;

    if (!host.has_value() || host->source == xtty::host::Source::SshConfig) {
        if (const std::optional<std::string> error = xtty::host::check_word(name, "a jump host")) refuse(*error);
        return name;
    }
    if (const std::optional<std::string> error = xtty::host::check_host(*host)) refuse(*error);

    std::string word = host->address.find(':') != std::string::npos ? "[" + host->address + "]" : host->address;

    if (!host->user.empty()) word = host->user + "@" + word;
    if (host->port != 0) word += ":" + std::to_string(host->port);
    return word;
}

// -J and its chain, empty without jump hosts
static std::vector<std::string> jump_arguments(const xtty::host::Host& host, const xtty::ssh::Lookup& lookup)
{
    std::string chain;

    for (const std::string& jump: host.jumps)
        chain += (chain.empty() ? "" : ",") + jump_word(jump, lookup);
    if (chain.empty()) return {};
    return {"-J", chain};
}

std::vector<std::string> sftp_arguments(const xtty::host::Host& host, const xtty::ssh::Lookup& lookup, const bool ask)
{
    if (const std::optional<std::string> error = xtty::host::check_host(host)) refuse(*error);
    if (host.transport != xtty::host::Transport::Ssh) refuse("'" + host.name + "' is not reached by SSH");

    std::vector<std::string> arguments;
    const bool imported = host.source == xtty::host::Source::SshConfig;

    if (!imported) {
        if (host.port != 0) arguments.insert(arguments.end(), {"-P", std::to_string(host.port)});
        if (!host.user.empty()) arguments.insert(arguments.end(), {"-o", "User=" + host.user});
        const std::vector<std::string> jumps = jump_arguments(host, lookup);
        arguments.insert(arguments.end(), jumps.begin(), jumps.end());
        if (!host.identity.empty()) arguments.insert(arguments.end(), {"-i", host.identity});
    }
    arguments.insert(arguments.end(), {"-o", "ServerAliveInterval=15", "-o", "ServerAliveCountMax=3"});
    // Before -b, which would forbid it: ssh keeps the first value of an option
    if (ask) arguments.insert(arguments.end(), {"-o", "BatchMode=no"});
    arguments.insert(arguments.end(), {"-b", "-", "--"});
    if (imported) arguments.push_back(host.name);
    // sftp reads "host:path": an IPv6 address needs its brackets
    else arguments.push_back(host.address.find(':') != std::string::npos ? "[" + host.address + "]" : host.address);
    return arguments;
}

std::vector<std::string> ssh_arguments(const xtty::host::Host& host, const xtty::ssh::Lookup& lookup, const xtty::ssh::SshOptions& options)
{
    if (const std::optional<std::string> error = xtty::host::check_host(host)) refuse(*error);
    if (host.transport != xtty::host::Transport::Ssh) refuse("'" + host.name + "' is not reached by SSH");

    std::vector<std::string> arguments;
    const bool imported = host.source == xtty::host::Source::SshConfig;
    const std::string command = options.command.empty() ? host.command : options.command;
    const bool durable = command.empty() && host.persist == xtty::host::Persist::Auto;
    const std::string identity = options.identity.empty() ? host.identity : options.identity;

    // An imported host is named only: ssh reads the rest, forwardings included, in its own configuration
    if (!imported) {
        if (host.port != 0) arguments.insert(arguments.end(), {"-p", std::to_string(host.port)});
        if (!host.user.empty()) arguments.insert(arguments.end(), {"-l", host.user});
        const std::vector<std::string> jumps = jump_arguments(host, lookup);
        arguments.insert(arguments.end(), jumps.begin(), jumps.end());
        for (const std::string& text: host.forwards) {
            const std::optional<xtty::transfer::Forward> forward = xtty::transfer::parse_forward(text);
            if (!forward.has_value()) refuse("Not a forwarding: " + text);
            const std::vector<std::string> words = xtty::transfer::forward_arguments(*forward);
            arguments.insert(arguments.end(), words.begin(), words.end());
        }
    }
    if (!identity.empty() && (!imported || !options.identity.empty()))
        arguments.insert(arguments.end(), {"-i", identity});
    // A dead link is noticed, the pane then offers to connect again
    arguments.insert(arguments.end(), {"-o", "ServerAliveInterval=15", "-o", "ServerAliveCountMax=3"});
    if (options.forwardsOnly) arguments.insert(arguments.end(), {"-N", "-o", "ExitOnForwardFailure=yes"});
    else if (!options.piped && (!command.empty() || durable)) arguments.emplace_back("-t");
    arguments.emplace_back("--");
    arguments.push_back(imported ? host.name : host.address);
    if (options.forwardsOnly) return arguments;
    if (durable) arguments.push_back(xtty::ssh::durable_command(options.session));
    else if (!command.empty()) arguments.push_back(command);
    return arguments;
}

} // namespace end
