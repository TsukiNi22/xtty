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
##  @file hosts.cpp

File Description:
##  Commands of the hosts: list, add, remove, import, keys, connect
\**************************************************************/

#define _Arguments
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/host/ssh_config.hpp"
#include "xtty/core/host/status.hpp"
#include "xtty/ui/cli/commands.hpp"
#include "xtty/core/host/keys.hpp"
#include <x/app/process/Command.hpp>
#include <x/app/settings/access.hpp>
#include <filesystem>
#include <algorithm>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace xtty::cli { // namespace start

static int list_hosts(const xtty::context::Context& context, const xtty::cli::Request& request)
{
    std::string query;
    for (std::size_t i = 2; i < request.words.size(); ++i)
        query += (query.empty() ? "" : " ") + request.words[i];

    const std::vector<xtty::host::Host> hosts = context.hosts().search(query);
    if (request.common.json) {
        x::app::Value array = x::app::Value::array();
        for (const xtty::host::Host& host: hosts)
            array.push_back(xtty::host::to_value(host));
        std::cout << array.dump(2) << std::endl;
        return 0;
    }

    std::size_t width = 0;
    for (const xtty::host::Host& host: hosts)
        width = std::max(width, host.name.size());
    for (const xtty::host::Host& host: hosts)
        std::cout << host.name << std::string(width - host.name.size() + 2, ' ') << xtty::host::destination_text(host) << std::endl;
    return 0;
}

// The flags change only what they name, an existing host keeps the rest
static int add_host(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string name = request.word(2);
    if (name.empty()) return xtty::cli::usage_error("xtty host add <name> [[user@]address[:port]] [flags]");

    xtty::host::Host host = context.hosts().find(name).value_or(xtty::host::Host{});
    const std::string destination = request.word(3);

    host.name = name;
    host.source = xtty::host::Source::Own;
    if (request.has("local")) host.transport = xtty::host::Transport::Local;
    else if (!destination.empty() && !xtty::host::parse_destination(destination, host))
        return xtty::cli::usage_error("xtty host add <name> [user@]address[:port]");
    if (request.has("direct")) host.transport = xtty::host::Transport::Direct;
    if (request.has("identity")) host.identity = request.value("identity");
    if (request.has("jump")) host.jumps = request.values("jump");
    if (request.has("forward")) host.forwards = request.values("forward");
    if (request.has("tag")) host.tags = request.values("tag");
    if (request.has("mac")) {
        if (!xtty::host::parse_mac(request.value("mac")).has_value()) return xtty::cli::usage_error("xtty host add <name> --mac aa:bb:cc:dd:ee:ff");
        host.mac = request.value("mac");
    }
    if (request.has("command")) host.command = request.value("command");
    if (request.has("persist") || context.settings().persist) host.persist = xtty::host::Persist::Auto;
    context.hosts().put(host);
    return 0;
}

int host_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string action = request.word(1);

    if (action == "list" || action.empty()) return list_hosts(context, request);
    if (action == "add") return add_host(context, request);
    if (action == "remove" && !request.word(2).empty()) {
        if (context.hosts().remove(request.word(2))) return 0;
        std::cerr << "xtty: no host " << request.word(2) << std::endl;
        return 1;
    }
    return xtty::cli::usage_error("xtty host list|add|remove");
}

int import_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::filesystem::path file = request.word(1).empty() ? xtty::context::ssh_folder() / "config" : std::filesystem::path(request.word(1));
    const xtty::host::SshImport import = xtty::host::read_ssh_config(file);
    const std::size_t count = context.hosts().import(import.hosts);

    for (const std::string& note: import.notes)
        std::cerr << "xtty: " << note << std::endl;
    std::cout << count << " host(s) imported from " << file.string() << std::endl;
    return 0;
}

int keys_command(xtty::context::Context&, const xtty::cli::Request& request)
{
    const x::app::CommandResult agent = x::app::run_command("ssh-add", {"-L"});
    const std::vector<xtty::host::Key> keys = xtty::host::list_keys(xtty::context::ssh_folder(), agent.code == 0 ? agent.output : "");
    x::app::Value array = x::app::Value::array();

    for (const xtty::host::Key& key: keys) {
        if (request.common.json) {
            array.push_back({{"file", key.file.string()}, {"type", key.type}, {"comment", key.comment}, {"hardware", key.hardware}, {"agent", key.agent}});
            continue;
        }
        std::cout << key.type << "  " << (key.file.empty() ? std::string("(agent only)") : key.file.string()) << "  " << key.comment
            << (key.agent ? "  [agent]" : "") << (key.hardware ? "  [security key]" : "") << std::endl;
    }
    if (request.common.json) std::cout << array.dump(2) << std::endl;
    return 0;
}

int connect_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string target = request.word(1);
    if (target.empty()) return xtty::cli::usage_error("xtty connect <host|[user@]address[:port]>");

    const std::optional<xtty::host::Host> host = xtty::cli::host_named(context, target);
    if (!host.has_value()) return xtty::cli::usage_error("xtty connect <host|[user@]address[:port]>");
    if (const std::optional<std::string> wrong = xtty::host::check_host(*host)) {
        std::cerr << "xtty: " << *wrong << std::endl;
        return 2;
    }
    return xtty::cli::open_interface(context, request, host);
}

} // namespace end
