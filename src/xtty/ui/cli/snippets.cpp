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
##  @file snippets.cpp

File Description:
##  Commands of the snippets: list, add, remove, show, run on a host
\**************************************************************/

#include "xtty/core/snippet/Snippet.hpp"
#include "xtty/core/session/launch.hpp"
#include "xtty/ui/cli/commands.hpp"
#include <x/app/process/Command.hpp>
#include <algorithm>
#include <iostream>
#include <optional>
#include <chrono>
#include <string>
#include <vector>

namespace xtty::cli { // namespace start

static constexpr const char* SNIPPET_USAGE = "xtty snippet list [words]|add <name> <command> [--note text]|remove <name>|show <name> [var=value...]|run <name> <host> [var=value...]";

static int list_snippets(const xtty::context::Context& context, xtty::snippet::SnippetStore& snippets, const xtty::cli::Request& request)
{
    std::string query;
    std::size_t width = 0;

    for (std::size_t i = 2; i < request.words.size(); ++i)
        query += (query.empty() ? "" : " ") + request.words[i];

    const std::vector<xtty::snippet::Snippet> found = snippets.search(query);

    if (request.common.json) {
        x::app::Value array = x::app::Value::array();
        for (const xtty::snippet::Snippet& snippet: found)
            array.push_back({{"name", snippet.name}, {"command", snippet.command}, {"note", snippet.note}});
        std::cout << array.dump(2) << std::endl;
        return 0;
    }
    for (const xtty::snippet::Snippet& snippet: found)
        width = std::max(width, snippet.name.size());
    for (const xtty::snippet::Snippet& snippet: found)
        std::cout << snippet.name << std::string(width - snippet.name.size() + 2, ' ') << snippet.command << std::endl;
    return 0;
}

// The command of a snippet with the var=value words from "first"; nullopt: said why
static std::optional<std::string> expanded(const xtty::snippet::Snippet& snippet, const xtty::cli::Request& request, const std::size_t first)
{
    xtty::snippet::Values values;

    for (std::size_t i = first; i < request.words.size(); ++i) {
        const std::size_t equal = request.words[i].find('=');
        if (equal == std::string::npos) {
            std::cerr << "xtty: expected name=value, got " << request.words[i] << std::endl;
            return std::nullopt;
        }
        values[request.words[i].substr(0, equal)] = request.words[i].substr(equal + 1);
    }

    const std::optional<std::string> command = xtty::snippet::expand(snippet.command, values);

    if (!command.has_value())
        for (const xtty::snippet::Variable& variable: xtty::snippet::variables_of(snippet.command))
            if (!variable.optional && !values.contains(variable.name))
                std::cerr << "xtty: a value is missing: " << variable.name << "=..." << std::endl;
    return command;
}

// Its output shown as it comes, its exit code given back
static int run_snippet(xtty::context::Context& context, const xtty::host::Host& host, const std::string& command)
{
    xtty::ssh::SshOptions options;

    options.command = command;
    options.piped = true;

    x::term::PtyOptions launch = xtty::session::launch_options(host, context.lookup(), options, x::term::Size{80, 24});

    if (launch.program.empty()) {
        #if defined(_WIN32)
            launch.program = "cmd";
        #else
            launch.program = "/bin/sh";
        #endif
    }

    x::app::Command process(launch.program, launch.arguments);
    std::string output;

    while (process.read(output, std::chrono::milliseconds(200))) {
        std::cout << output << std::flush;
        output.clear();
    }
    std::cout << output << std::flush;
    return process.wait() == 0 ? 0 : 1;
}

int snippet_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    xtty::snippet::SnippetStore& snippets = context.snippets();
    const std::string action = request.word(1).empty() ? std::string("list") : request.word(1);
    const std::string name = request.word(2);

    if (action == "list") return list_snippets(context, snippets, request);
    if (name.empty()) return xtty::cli::usage_error(SNIPPET_USAGE);
    if (action == "add" && !request.word(3).empty()) {
        if (snippets.find(name).has_value() && !xtty::cli::confirmed(request, "Replace the snippet " + name + "?")) return 1;
        snippets.put({name, request.word(3), request.value("note")});
        return 0;
    }

    const std::optional<xtty::snippet::Snippet> snippet = snippets.find(name);

    if (!snippet.has_value()) {
        std::cerr << "xtty: no snippet " << name << std::endl;
        return 1;
    }
    if (action == "remove") {
        if (!xtty::cli::confirmed(request, "Remove the snippet " + name + "?")) return 1;
        return snippets.remove(name) ? 0 : 1;
    }
    if (action == "show") {
        const std::optional<std::string> command = expanded(*snippet, request, 3);
        if (!command.has_value()) return 1;
        std::cout << *command << std::endl;
        return 0;
    }
    if (action != "run" || request.word(3).empty()) return xtty::cli::usage_error(SNIPPET_USAGE);
    if (!xtty::cli::unlock_book(context)) return 1;

    const std::optional<xtty::host::Host> host = xtty::cli::host_named(context, request.word(3));
    const std::optional<std::string> command = expanded(*snippet, request, 4);

    if (!host.has_value()) return xtty::cli::usage_error(SNIPPET_USAGE);
    if (!command.has_value()) return 1;
    return run_snippet(context, *host, *command);
}

} // namespace end
