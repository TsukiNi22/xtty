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
##  @file Request.cpp

File Description:
##  Flags of xtty and split of the command line
\**************************************************************/

#define _Arguments
#define _Exception
#include <utils/utils.hpp>
#include "xtty/ui/cli/Request.hpp"
#include <x/app/cli/common.hpp>
#include <functional>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>
#include <array>

namespace xtty::cli { // namespace start

// Collected here: the parser keeps the first value of a flag given twice
static constexpr std::array<std::array<std::string_view, 3>, 3> REPEATABLE = {{
    {"tag", "--tag", ""}, {"jump", "--jump", "-J"}, {"forward", "--forward", "-f"},
}};

// The flags followed by a value: the word after them is not a command
static constexpr std::array VALUE_FLAGS = {
    "--completion", "--identity", "--jump", "--forward", "--tag", "--mac", "--command", "--session", "--ttl", "--note",
    "--speed", "--idle", "--count",
};

// A repeatable flag with its value stored in the request, i left on the last word read
static bool repeated_(xtty::cli::Request& request, std::string_view argument, int& i, const int argc, char** argv)
{
    for (const auto &[id, longName, shortName]: REPEATABLE) {
        const bool glued = argument.starts_with(longName) && argument.substr(longName.size()).starts_with('=');

        if (glued) {
            request.flags[std::string(id)].emplace_back(argument.substr(longName.size() + 1));
            return true;
        }
        if (argument != longName && (shortName.empty() || argument != shortName)) continue;
        if (i + 1 >= argc) return false; // no value: the parser says it
        request.flags[std::string(id)].emplace_back(argv[++i]);
        return true;
    }
    return false;
}

std::string Request::value(std::string_view flag, std::string_view fallback) const
{
    const auto it = this->flags.find(flag);

    if (it == this->flags.end() || it->second.empty()) return std::string(fallback);
    return it->second.back();
}

std::vector<std::string> Request::values(std::string_view flag) const
{
    const auto it = this->flags.find(flag);

    return it == this->flags.end() ? std::vector<std::string>() : it->second;
}

void set_flags(utils::arguments::ArgParser& parser)
{
    const std::function<std::optional<std::string>(const std::string&)> any = utils::arguments::defaultTrueParsingHook;

    parser.setDefaultUsage();
    x::app::add_common_flags(parser, x::app::CommonFlag::Tty | x::app::CommonFlag::Gui | x::app::CommonFlag::Json
        | x::app::CommonFlag::Doctor | x::app::CommonFlag::Completion | x::app::CommonFlag::Version);
    parser.setFlag("identity", {"i", "", "identity", ""}, {{"file", true, any}}, "Private key of the host");
    parser.setFlag("jump", {"J", "", "jump", ""}, {{"host", true, any}}, "Host to go through (repeatable)");
    parser.setFlag("forward", {"f", "", "forward", ""}, {{"forward", true, any}}, "L:port:host:port, R:port:host:port or D:port (repeatable)");
    parser.setFlag("tag", {"", "", "tag", ""}, {{"tag", true, any}}, "Label of the host (repeatable)");
    parser.setFlag("mac", {"", "", "mac", ""}, {{"address", true, any}}, "MAC address, for Wake-on-LAN");
    parser.setFlag("command", {"", "", "command", ""}, {{"command", true, any}}, "Run instead of the shell");
    parser.setFlag("persist", {"", "", "persist", ""}, {}, "Sessions of the host survive a lost connection");
    parser.setFlag("local", {"", "", "local", ""}, {}, "A shell of this computer");
    parser.setFlag("direct", {"", "", "direct", ""}, {}, "host add: reached over the daemon of the server, without SSH");
    parser.setFlag("session", {"s", "", "session", ""}, {{"name", true, any}}, "Name of the durable session (default: main)");
    parser.setFlag("create", {"", "", "create", ""}, {}, "attach: create the session when it does not exist");
    parser.setFlag("keep", {"", "", "keep", ""}, {}, "daemon run: stay when nothing is left to serve");
    parser.setFlag("ttl", {"", "", "ttl", ""}, {{"seconds", true, any}}, "vault load: time the keys stay in the agent");
    parser.setFlag("note", {"", "", "note", ""}, {{"text", true, any}}, "snippet add: what it is for");
    parser.setFlag("control", {"", "", "control", ""}, {}, "share: the visitor types too");
    parser.setFlag("speed", {"", "", "speed", ""}, {{"times", true, any}}, "replay: how much faster");
    parser.setFlag("idle", {"", "", "idle", ""}, {{"seconds", true, any}}, "replay: longest pause");
    parser.setFlag("count", {"", "", "count", ""}, {{"number", true, any}}, "audit: entries shown (default: 100)");
    parser.setFlag("yes", {"y", "", "yes", ""}, {}, "Do not ask before overwriting or removing");
}

xtty::cli::Request parse_request(const utils::arguments::ArgParser& parser, const int argc, char** argv)
{
    xtty::cli::Request request;
    std::vector<std::string> flags = {argc > 0 ? argv[0] : "xtty"};
    bool value = false;
    bool raw = false;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (raw || (!value && (argument.empty() || argument.front() != '-'))) {
            request.words.push_back(argument);
            continue;
        }
        if (!value && argument == "--") {
            raw = true;
            continue;
        }
        if (!value && repeated_(request, argument, i, argc, argv)) continue;
        value = !value && std::ranges::find(VALUE_FLAGS, argument) != VALUE_FLAGS.end();
        // The short forms of the value flags
        if (argument == "-i" || argument == "-J" || argument == "-f" || argument == "-s") value = true;
        flags.push_back(argument);
    }

    const utils::arguments::ParsedUsages parsed = parser.parse(flags);
    if (!parsed.empty())
        for (const auto &[id, option, values]: parsed.front().arguments) {
            std::vector<std::string>& stored = request.flags[id];
            stored.insert(stored.end(), values.begin(), values.end());
        }
    request.common = x::app::read_common(parsed);
    request.argc = argc;
    request.argv = argv;
    return request;
}

} // namespace end
