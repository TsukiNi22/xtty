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
#include "xtty/ui/tty/App.hpp"
#if defined(XTTY_GUI)
    #include "xtty/ui/gui/MainWindow.hpp"
#endif
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/app/cli/completion.hpp>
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
    "  xtty keys                             the SSH keys and the ones of the agent";

namespace xtty::cli { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct CommandEntry {
    std::string_view name;
    int (*run)(xtty::context::Context&, const xtty::cli::Request&);
};

static constexpr std::array COMMANDS = {
    xtty::cli::CommandEntry{"connect", &xtty::cli::connect_command},
    xtty::cli::CommandEntry{"host", &xtty::cli::host_command},
    xtty::cli::CommandEntry{"import", &xtty::cli::import_command},
    xtty::cli::CommandEntry{"keys", &xtty::cli::keys_command},
};

int usage_error(std::string_view usage)
{
    std::cerr << "usage: " << usage << std::endl;
    return 2;
}

int open_interface(xtty::context::Context& context, const xtty::cli::Request& request, const std::optional<xtty::host::Host>& host)
{
    x::app::Interface interface = request.common.interface;

    if (interface == x::app::Interface::Auto)
        interface = x::term::is_terminal() ? x::app::Interface::Tty : x::app::Interface::Gui;
    if (interface == x::app::Interface::Tty) return xtty::tty::run_tty(context, host);

    #if defined(XTTY_GUI)
        int argc = request.argc;
        return xtty::gui::run_gui(context, host, argc, request.argv);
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
        if (entry.name == request.words.front()) return entry.run(context, request);
    std::cerr << "xtty: unknown command " << request.words.front() << " (see xtty --help)" << std::endl;
    return 2;
}

int run(const int argc, char** argv)
{
    try {
        utils::arguments::ArgParser parser("xtty", DESCRIPTION);
        xtty::cli::set_flags(parser);
        return dispatch(parser, xtty::cli::parse_request(parser, argc, argv));
    } catch (const std::exception& error) {
        std::cerr << "xtty: " << error.what() << std::endl;
        return 1;
    }
}

} // namespace end
