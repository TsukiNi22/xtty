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
##  @file run.cpp

File Description:
##  Entry: flags, completion, version, then the command
\**************************************************************/

#define _Arguments
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/texts/texts.hpp"
#include "xtty/ui/cli/commands.hpp"
#include "xtty/core/reason.hpp"
#include "xtty/ui/tty/App.hpp"
#if defined(XTTY_GUI)
    #include "xtty/ui/gui/MainWindow.hpp"
#endif
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/app/cli/completion.hpp>
#include <x/app/system.hpp>
#include <functional>
#include <iostream>
#include <optional>
#include <string>
#include <array>

#ifndef XTTY_VERSION
    #define XTTY_VERSION "0.0.0"
#endif

static constexpr const char* DESCRIPTION =
    "Terminal sessions on your servers that survive the client: SSH, tabs, splits.\n"
    "Commands:\n"
    "  xtty                                  the terminal (or, without one, the graphical) interface\n"
    "  xtty connect <host|[user@]address>    open a host at once\n"
    "  xtty host list [words]                the hosts of the address book\n"
    "  xtty host add <name> [destination]    add or change a host\n"
    "  xtty host remove <name>               forget a host\n"
    "  xtty import [file]                    add the hosts of ~/.ssh/config\n"
    "  xtty keys                             the SSH keys and the ones of the agent\n"
    "  xtty attach [--create] [name]         follow a durable session (ctrl+\\ detaches)\n"
    "  xtty sessions                         the sessions of the daemon\n"
    "  xtty kill <name>                      end a session\n"
    "  xtty share <session> [--control]      a link to watch the session, or to type in it\n"
    "  xtty unshare <session> | shares       end the links, list them\n"
    "  xtty record <session> [file]          asciinema recording, `record stop <session>` ends it\n"
    "  xtty recordings                       the recordings and transcripts kept\n"
    "  xtty replay <file> [--speed N]        play a recording (--idle: longest pause in seconds)\n"
    "  xtty audit [--count N]                who did what on the sessions\n"
    "  xtty status [hosts...]                which hosts answer\n"
    "  xtty wake <host>                      Wake-on-LAN\n"
    "  xtty daemon run|start|stop|status|enable|disable\n"
    "  xtty vault status|create|dissolve|password|keys|add-key|remove-key|load\n"
    "  xtty sftp <host> [ls|get|put|mkdir|rm|rmdir|mv] [paths]\n"
    "  xtty tunnel <host> [L:port:host:port...]  only the forwardings, no shell\n"
    "  xtty snippet list|add|remove|show|run  the commands kept, {{name:default}} asks a value\n"
    "  xtty direct on|off|status             let paired devices reach this computer without SSH\n"
    "  xtty pair                             the code and QR of a new device, approve it\n"
    "  xtty devices [trust|untrust|ban|unban|remove <id>]\n"
    "  xtty login|logout <host>              pair with a direct host, or forget it\n"
    "  xtty shell-integration bash|zsh|fish  what tells the end of a command";

namespace xtty::cli { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct CommandEntry {
    std::string_view name;
    int (*run)(xtty::context::Context&, const xtty::cli::Request&);
    bool book = false; // needs the address book, so the vault unlocked
};

static constexpr std::array COMMANDS = {
    xtty::cli::CommandEntry{"connect", &xtty::cli::connect_command, true},
    xtty::cli::CommandEntry{"host", &xtty::cli::host_command, true},
    xtty::cli::CommandEntry{"import", &xtty::cli::import_command, true},
    xtty::cli::CommandEntry{"keys", &xtty::cli::keys_command},
    xtty::cli::CommandEntry{"attach", &xtty::cli::attach_command},
    xtty::cli::CommandEntry{"sessions", &xtty::cli::sessions_command},
    xtty::cli::CommandEntry{"kill", &xtty::cli::kill_command},
    xtty::cli::CommandEntry{"share", &xtty::cli::share_command},
    xtty::cli::CommandEntry{"unshare", &xtty::cli::unshare_command},
    xtty::cli::CommandEntry{"shares", &xtty::cli::shares_command},
    xtty::cli::CommandEntry{"record", &xtty::cli::record_command},
    xtty::cli::CommandEntry{"recordings", &xtty::cli::recordings_command},
    xtty::cli::CommandEntry{"replay", &xtty::cli::replay_command},
    xtty::cli::CommandEntry{"audit", &xtty::cli::audit_command},
    xtty::cli::CommandEntry{"status", &xtty::cli::status_command, true},
    xtty::cli::CommandEntry{"wake", &xtty::cli::wake_command, true},
    xtty::cli::CommandEntry{"daemon", &xtty::cli::daemon_command},
    xtty::cli::CommandEntry{"vault", &xtty::cli::vault_command},
    xtty::cli::CommandEntry{"sftp", &xtty::cli::sftp_command, true},
    xtty::cli::CommandEntry{"tunnel", &xtty::cli::tunnel_command, true},
    xtty::cli::CommandEntry{"snippet", &xtty::cli::snippet_command},
    xtty::cli::CommandEntry{"direct", &xtty::cli::direct_command},
    xtty::cli::CommandEntry{"pair", &xtty::cli::pair_command},
    xtty::cli::CommandEntry{"devices", &xtty::cli::devices_command},
    xtty::cli::CommandEntry{"login", &xtty::cli::login_command, true},
    xtty::cli::CommandEntry{"logout", &xtty::cli::logout_command, true},
    xtty::cli::CommandEntry{"shell-integration", &xtty::cli::shell_integration_command},
};

int usage_error(std::string_view usage)
{
    std::cerr << "usage: " << usage << std::endl;
    return 2;
}

bool confirmed(const xtty::cli::Request& request, std::string_view question)
{
    std::string answer;

    if (request.has("yes")) return true;
    std::cerr << question << " [y/N] " << std::flush;
    return std::getline(std::cin, answer) && (answer == "y" || answer == "Y" || answer == "yes");
}

std::optional<xtty::host::Host> host_named(const xtty::context::Context& context, const std::string& target)
{
    std::optional<xtty::host::Host> host = context.hosts().find(target);

    if (host.has_value()) return host;
    host = xtty::host::Host{};
    if (!xtty::host::parse_destination(target, *host)) return std::nullopt;
    host->name = target;
    return host;
}

int open_interface(xtty::context::Context& context, const xtty::cli::Request& request, const std::optional<xtty::host::Host>& host, const xtty::ssh::SshOptions& options)
{
    x::app::Interface interface = request.common.interface;

    if (interface == x::app::Interface::Auto)
        interface = x::term::is_terminal() ? x::app::Interface::Tty : x::app::Interface::Gui;
    if (interface == x::app::Interface::Tty) {
        // Asked on the plain terminal, before it is taken over; a refusal leaves the book empty
        if (!xtty::cli::unlock_book(context)) std::cerr << "xtty: the vault stays locked" << std::endl;
        return xtty::tty::run_tty(context, host, options);
    }

    #if defined(XTTY_GUI)
        int argc = request.argc;
        x::app::release_console(); // Windows: started from the Start menu, the console made for it is closed
        return xtty::gui::run_gui(context, host, options, argc, request.argv);
    #else
        std::cerr << "xtty: " << xtty::texts::make_texts(context.settings().language).get("gui.missing") << std::endl;
        return 1;
    #endif
}

static int dispatch(const utils::arguments::ArgParser& parser, const xtty::cli::Request& request)
{
    if (request.common.version) {
        std::cout << "xtty " << XTTY_VERSION << std::endl;
        return 0;
    }
    if (!request.common.completion.empty()) {
        const std::optional<x::app::Shell> shell = x::app::shell_named(request.common.completion);
        if (!shell.has_value()) return xtty::cli::usage_error("xtty --completion bash|zsh|fish");

        x::app::Completion completion;
        completion.program = "xtty";
        for (const xtty::cli::CommandEntry& entry: COMMANDS)
            completion.commands.emplace_back(entry.name);
        std::cout << x::app::completion_script(*shell, parser, completion);
        return 0;
    }

    xtty::context::Context context;
    context.load();
    if (request.common.doctor) return xtty::cli::doctor_command(context, request);
    if (request.words.empty()) return xtty::cli::open_interface(context, request, std::nullopt);
    for (const xtty::cli::CommandEntry& entry: COMMANDS)
        if (entry.name == request.words.front()) {
            if (entry.book && !xtty::cli::unlock_book(context)) return 1;
            return entry.run(context, request);
        }
    std::cerr << "xtty: unknown command " << request.words.front() << " (see xtty --help)" << std::endl;
    return 2;
}

int run(const int argc, char** argv)
{
    try {
        utils::arguments::ArgParser parser("xtty", DESCRIPTION);
        xtty::cli::set_flags(parser);
        return dispatch(parser, xtty::cli::parse_request(parser, argc, argv));
    } catch (const utils::exception::IException& error) {
        if (error.isNone() && error.getCode() == utils::exception::InternalCode::Exit) return 0; // --help: printed, asked to end
        std::cerr << "xtty: " << xtty::reason(error) << std::endl;
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "xtty: " << xtty::reason(error) << std::endl;
        return 1;
    }
}

} // namespace end
