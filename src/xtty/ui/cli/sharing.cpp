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
##  @file sharing.cpp

File Description:
##  share, unshare, shares, record, recordings, replay and audit
\**************************************************************/
#define _Arguments
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/record.hpp"
#include "xtty/core/session/audit.hpp"
#include "xtty/core/session/link.hpp"
#include "xtty/ui/cli/commands.hpp"
#include <x/term/tui/terminal/ITerminal.hpp>
#include <filesystem>
#include <algorithm>
#include <charconv>
#include <iostream>
#include <optional>
#include <thread>
#include <string>
#include <vector>
#include <memory>
#include <chrono>

namespace xtty::cli { // namespace start

static constexpr std::size_t AUDIT_COUNT = 100;
static constexpr double MAX_SPEED = 100;
static constexpr double IDLE_LIMIT = 2; // seconds, a longer pause of a replay is cut
// Modes a recording may have left on the terminal of the user: they are switched off, not styling
static constexpr std::string_view REPLAY_END = "\x1b[?1049l\x1b[?1000l\x1b[?1002l\x1b[?1003l\x1b[?1006l\x1b[?2004l\x1b[?25h\x1b[0m\r\n"; // xstyle: ignore LU-ANSI - restores the terminal: modes utils::iomanip does not name

// The answer of the daemon, nullopt when it refused (the reason is written)
static std::optional<x::app::Value> ask_daemon(const xtty::context::Context& context, const x::app::Value& message)
{
    const std::unique_ptr<xtty::session::DaemonLink> link = xtty::session::reach_daemon(xtty::session::daemon_socket(context.paths()), false);
    std::optional<x::app::Value> answer = link == nullptr ? std::nullopt : link->request(message);

    if (answer.has_value() && xtty::session::text_member(*answer, "t") != "error") return answer;
    std::cerr << "xtty: " << (link == nullptr ? std::string("no session: the daemon is not running")
        : answer.has_value() ? xtty::session::text_member(*answer, "message") : std::string("the daemon did not answer")) << std::endl;
    return std::nullopt;
}

// A positive number of a flag, the fallback when absent, nullopt: not a number
static std::optional<double> number_flag(const xtty::cli::Request& request, std::string_view flag, const double fallback)
{
    const std::string text = request.value(flag, "");
    double number = 0;

    if (text.empty()) return fallback;

    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);

    if (error != std::errc{} || end != text.data() + text.size() || !(number > 0)) return std::nullopt;
    return number;
}

int share_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string name = request.word(1);

    if (request.words.size() != 2) return xtty::cli::usage_error("xtty share <session> [--control]");

    const std::optional<x::app::Value> answer = ask_daemon(context, {{"t", "share"}, {"name", name}, {"control", request.has("control")}});

    if (!answer.has_value()) return 1;
    if (request.common.json) {
        std::cout << answer->dump(2) << std::endl;
        return 0;
    }
    std::cout << (answer->value("control", false) ? "Who opens this link types in your shell:" : "Who opens this link watches the session:") << std::endl;
    for (const x::app::Value& url: answer->value("urls", x::app::Value::array()))
        std::cout << "  " << url.get<std::string>() << std::endl;
    std::cout << "certificate " << xtty::session::text_member(*answer, "short") << ", xtty unshare " << name << " ends it" << std::endl;
    return 0;
}

int unshare_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    if (request.words.size() != 2) return xtty::cli::usage_error("xtty unshare <session>");
    return ask_daemon(context, {{"t", "unshare"}, {"name", request.word(1)}}).has_value() ? 0 : 1;
}

int shares_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::optional<x::app::Value> answer = ask_daemon(context, {{"t", "shares"}});

    if (!answer.has_value()) return 1;

    const x::app::Value list = answer->value("list", x::app::Value::array());

    if (request.common.json) {
        std::cout << list.dump(2) << std::endl;
        return 0;
    }
    if (list.empty()) std::cout << "nothing is shared" << std::endl;
    for (const x::app::Value& share: list)
        std::cout << xtty::session::text_member(share, "session") << '\t' << (share.value("control", false) ? "input" : "read only")
            << '\t' << share.value("viewers", 0) << " connected" << std::endl;
    return 0;
}

int record_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const bool stop = request.word(1) == "stop";
    const std::string name = request.word(stop ? 2 : 1);

    if (stop ? request.words.size() != 3 : request.words.size() < 2 || request.words.size() > 3)
        return xtty::cli::usage_error("xtty record <session> [file] | xtty record stop <session>");

    x::app::Value message = {{"t", "record"}, {"name", name}, {"stop", stop}};

    // The daemon has its own folder: what is typed here is read from here
    if (!stop && !request.word(2).empty()) message["file"] = std::filesystem::absolute(request.word(2)).string();

    const std::optional<x::app::Value> answer = ask_daemon(context, message);

    if (!answer.has_value()) return 1;
    std::cout << (stop ? "recorded in " : "recording to ") << xtty::session::text_member(*answer, "file") << std::endl;
    return 0;
}

int recordings_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    std::vector<std::filesystem::path> files;
    std::error_code error;

    if (request.words.size() != 1) return xtty::cli::usage_error("xtty recordings");
    for (const std::string_view folder: {"recordings", "transcripts"})
        for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(context.paths().data() / folder, error))
            if (entry.path().extension() == ".cast") files.push_back(entry.path());
    std::ranges::sort(files);
    if (request.common.json) {
        x::app::Value list = x::app::Value::array();

        for (const std::filesystem::path& file: files)
            list.push_back(file.string());
        std::cout << list.dump(2) << std::endl;
        return 0;
    }
    if (files.empty()) std::cout << "no recording" << std::endl;
    for (const std::filesystem::path& file: files)
        std::cout << file.string() << std::endl;
    return 0;
}

int replay_command(xtty::context::Context&, const xtty::cli::Request& request)
{
    const std::optional<double> speed = number_flag(request, "speed", 1);
    const std::optional<double> idle = number_flag(request, "idle", IDLE_LIMIT);

    if (request.words.size() != 2 || !speed.has_value() || *speed > MAX_SPEED || !idle.has_value())
        return xtty::cli::usage_error("xtty replay <file> [--speed times] [--idle seconds]");

    const xtty::session::Cast cast = xtty::session::load_cast(request.word(1));
    double last = 0;

    // Into a pipe or a file, the content is wanted at once
    const bool live = x::term::is_terminal();

    for (const xtty::session::CastEvent& event: cast.events) {
        if (event.kind != 'o') continue;
        if (live) std::this_thread::sleep_for(std::chrono::duration<double>(std::clamp(event.time - last, 0.0, *idle) / *speed));
        last = event.time;
        std::cout << event.data << std::flush;
    }
    if (live) std::cout << REPLAY_END << std::flush;
    return 0;
}

int audit_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::optional<double> count = number_flag(request, "count", AUDIT_COUNT);

    if (request.words.size() != 1 || !count.has_value()) return xtty::cli::usage_error("xtty audit [--count number]");

    const std::vector<x::app::Value> entries = xtty::session::read_audit(context.paths().data() / "audit", static_cast<std::size_t>(*count));

    if (request.common.json) {
        std::cout << x::app::Value(entries).dump(2) << std::endl;
        return 0;
    }
    if (entries.empty()) std::cout << "nothing was logged" << std::endl;
    for (const x::app::Value& entry: entries)
        std::cout << xtty::session::audit_line(entry) << std::endl;
    return 0;
}

} // namespace end
