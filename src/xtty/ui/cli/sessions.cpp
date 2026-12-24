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
##  @file sessions.cpp

File Description:
##  Commands of the durable sessions: attach, sessions, kill
\**************************************************************/

#define _Arguments
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/reports.hpp"
#include "xtty/core/session/link.hpp"
#include "xtty/core/ssh/command.hpp"
#include "xtty/ui/cli/commands.hpp"
#include <x/term/console.hpp>
#include <algorithm>
#include <iostream>
#include <thread>
#include <atomic>
#include <string>
#include <mutex>

namespace xtty::cli { // namespace start

static constexpr char DETACH = '\x1c'; // ctrl+backslash
static constexpr std::chrono::milliseconds WAIT{100};
// Modes a program may have left on the terminal of the user: they are switched off, not styling
static constexpr std::string_view RESTORE = "\x1b[?1049l\x1b[?1000l\x1b[?1002l\x1b[?1003l\x1b[?1006l\x1b[?2004l\x1b[?25h\x1b[0m\r\n"; // xstyle: ignore LU-ANSI - restores the terminal: modes utils::iomanip does not name

//----------------------------------------------------------------//
/* STRUCT */
struct Ending {
    std::atomic<bool> done = false;
    std::string message; // written by the receiving thread before done
};

// The title of the terminal says who else follows the session: nothing is drawn over the program
static std::string viewers_title(const std::string& name, const x::app::Value& message)
{
    const int watching = message.value("watching", 0);
    const int controlling = message.value("controlling", 0);
    std::string title = name;

    if (watching > 0) title += " - " + std::to_string(watching) + " watching";
    if (controlling > 0) title += " - " + std::to_string(controlling) + " typing";
    return "\x1b]2;" + title + "\a";
}

// Writes what the daemon sends until the session ends
static void show(const std::stop_token stop, xtty::session::DaemonLink& link, x::term::RawConsole& console, xtty::cli::Ending& ending)
{
    xtty::session::ReportFilter reports;

    while (!stop.stop_requested()) {
        const std::optional<xtty::session::Frame> frame = link.receive(WAIT);

        if (!frame.has_value()) {
            if (!link.closed()) continue;
            ending.message = "the daemon is gone";
            break;
        }
        if (frame->type == xtty::session::FrameType::Data) {
            console.write(reports.filter(frame->payload));
            continue;
        }

        const std::optional<x::app::Value> message = xtty::session::parse_control(frame->payload);

        if (!message.has_value()) continue;
        if (xtty::session::text_member(*message, "t") == "viewers") {
            console.write(viewers_title(xtty::session::text_member(*message, "name"), *message));
            continue;
        }
        if (xtty::session::text_member(*message, "t") == "error") ending.message = xtty::session::text_member(*message, "message");
        else if (xtty::session::text_member(*message, "t") == "exit") ending.message = "session ended";
        else continue;
        break;
    }
    ending.done.store(true);
}

static int follow(xtty::session::DaemonLink& link, const std::string& name, const bool create)
{
    std::string message;
    {
        x::term::RawConsole console;
        x::term::Size size = console.size();
        xtty::cli::Ending ending;

        link.send({{"t", "attach"}, {"name", name}, {"create", create}, {"folder", std::filesystem::current_path().string()},
            {"cols", size.cols}, {"rows", size.rows}});

        std::jthread receiver([&](const std::stop_token stop) {show(stop, link, console, ending);});

        while (!ending.done.load()) {
            std::string typed;
            const bool open = console.read(typed, WAIT);
            const std::size_t detach = typed.find(DETACH);
            const x::term::Size now = console.size();

            if (!(now == size)) {
                size = now;
                link.send({{"t", "resize"}, {"cols", size.cols}, {"rows", size.rows}});
            }
            link.sendData(std::string_view(typed).substr(0, detach));
            if (!open || detach != std::string::npos) {
                link.send({{"t", "detach"}});
                break;
            }
        }
        receiver.request_stop();
        receiver.join();
        message = ending.done.load() && !ending.message.empty() ? ending.message : "detached";
        console.write(RESTORE);
    }
    std::cerr << "xtty: " << message << std::endl;
    return message == "detached" || message == "session ended" ? 0 : 1;
}

int attach_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string name = request.word(1).empty() ? "main" : request.word(1);
    const bool create = request.has("create");

    if (request.words.size() > 2 || !xtty::ssh::is_session_name(name)) return xtty::cli::usage_error("xtty attach [--create] [name]");

    const std::unique_ptr<xtty::session::DaemonLink> link = xtty::session::reach_daemon(xtty::session::daemon_socket(context.paths()), create);

    if (link == nullptr) {
        std::cerr << "xtty: no session: the daemon is not running (--create starts one)" << std::endl;
        return 1;
    }
    return follow(*link, name, create);
}

int sessions_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::unique_ptr<xtty::session::DaemonLink> link = xtty::session::reach_daemon(xtty::session::daemon_socket(context.paths()), false);
    x::app::Value list = x::app::Value::array();

    if (link != nullptr) {
        const std::optional<x::app::Value> answer = link->request({{"t", "list"}});

        if (!answer.has_value() || !answer->contains("list")) {
            std::cerr << "xtty: the daemon did not answer" << std::endl;
            return 1;
        }
        list = (*answer)["list"];
    }
    if (request.common.json) {
        std::cout << list.dump(2) << std::endl;
        return 0;
    }
    if (list.empty()) std::cout << "no session" << std::endl;
    for (const x::app::Value& session: list)
        std::cout << xtty::session::text_member(session, "name") << '\t' << session.value("cols", 0) << 'x' << session.value("rows", 0)
            << '\t' << session.value("clients", 0) << " attached\t" << xtty::session::text_member(session, "title") << std::endl;
    return 0;
}

int kill_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string name = request.word(1);

    if (request.words.size() != 2) return xtty::cli::usage_error("xtty kill <name>");

    const std::unique_ptr<xtty::session::DaemonLink> link = xtty::session::reach_daemon(xtty::session::daemon_socket(context.paths()), false);
    const std::optional<x::app::Value> answer = link == nullptr ? std::nullopt : link->request({{"t", "kill"}, {"name", name}});

    if (answer.has_value() && xtty::session::text_member(*answer, "t") == "ok") return 0;
    std::cerr << "xtty: " << (answer.has_value() ? xtty::session::text_member(*answer, "message") : std::string("no session")) << std::endl;
    return 1;
}

} // namespace end
