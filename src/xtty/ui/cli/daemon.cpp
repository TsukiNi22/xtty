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
##  @file daemon.cpp

File Description:
##  Commands of the daemon: run, start, stop, status, and its user service
\**************************************************************/

#define _Arguments
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/Daemon.hpp"
#include "xtty/core/session/link.hpp"
#include "xtty/platform/process.hpp"
#include "xtty/ui/cli/commands.hpp"
#if !defined(_WIN32)
    #include <x/app/service/Service.hpp>
#endif
#include <x/app/paths/files.hpp>
#include <iostream>
#include <string>

namespace xtty::cli { // namespace start

static int status(const xtty::context::Context& context)
{
    const std::filesystem::path socket = xtty::session::daemon_socket(context.paths());

    if (xtty::session::reach_daemon(socket, false) == nullptr) {
        std::cout << "xtty daemon: not running" << std::endl;
        return 1;
    }
    std::cout << "xtty daemon: running on " << socket.string() << std::endl;
    return 0;
}

static int stop(const xtty::context::Context& context)
{
    const std::unique_ptr<xtty::session::DaemonLink> link = xtty::session::reach_daemon(xtty::session::daemon_socket(context.paths()), false);

    if (link == nullptr) return 0;

    const std::optional<x::app::Value> answer = link->request({{"t", "stop"}});

    return answer.has_value() ? 0 : 1;
}

// The service of the account, started with the session; `disable` takes it all back
static int service(const bool enable)
{
    #if defined(_WIN32)
        (void)enable;
        std::cerr << "xtty: the service is only on Linux; the daemon starts by itself when needed" << std::endl;
        return 1;
    #else
        const x::app::Service unit("xtty");

        if (!enable) {
            if (!unit.installed()) return 0;
            (void)unit.control("stop");
            (void)unit.control("disable");
            unit.remove();
            std::cout << "xtty daemon: service removed" << std::endl;
            return 0;
        }

        x::app::Unit description;

        description.description = "xtty: durable terminal sessions";
        description.command = {xtty::platform::own_executable().string(), "daemon", "run", "--keep"};
        description.wantedBy = "default.target";
        unit.install(description);
        if (!unit.control("enable") || !unit.control("start")) {
            std::cerr << "xtty: systemctl refused the service (" << unit.file().string() << ")" << std::endl;
            return 1;
        }
        std::cout << "xtty daemon: service enabled (xtty daemon disable takes it back)" << std::endl;
        return 0;
    #endif
}

int daemon_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string action = request.word(1);

    if (request.words.size() == 2 && action == "run") {
        const std::filesystem::path socket = xtty::session::daemon_socket(context.paths());

        x::app::make_private_folder(socket.parent_path());
        xtty::session::run_daemon(socket, request.has("keep"));
        return 0;
    }
    if (request.words.size() == 2 && action == "start") {
        if (xtty::session::reach_daemon(xtty::session::daemon_socket(context.paths()), true) != nullptr) return 0;
        std::cerr << "xtty: the daemon did not start" << std::endl;
        return 1;
    }
    if (request.words.size() == 2 && action == "status") return status(context);
    if (request.words.size() == 2 && action == "stop") return stop(context);
    if (request.words.size() == 2 && (action == "enable" || action == "disable")) return service(action == "enable");
    return xtty::cli::usage_error("xtty daemon run|start|stop|status|enable|disable");
}

} // namespace end
