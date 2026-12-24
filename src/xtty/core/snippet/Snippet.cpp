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
##  @file Snippet.cpp

File Description:
##  Library of commands with variables, typed into a session or run on a host
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/snippet/Snippet.hpp"
#include <x/app/settings/access.hpp>
#include <x/app/text.hpp>
#include <algorithm>
#include <sstream>
#include <utility>
#include <cctype>

namespace xtty::snippet { // namespace start

static constexpr std::size_t NAME_LIMIT = 64;
static constexpr std::size_t COMMAND_LIMIT = 4096;

// One piece of a command: a text to copy, or a variable
struct Piece {
    std::string_view text; // as written
    std::optional<xtty::snippet::Variable> variable;
};

// The variable written at the start of the text and its length, nullopt: not one
static std::optional<std::pair<xtty::snippet::Variable, std::size_t>> variable_at(std::string_view text)
{
    if (!text.starts_with("{{")) return std::nullopt;

    const std::size_t end = text.find("}}", 2);
    if (end == std::string_view::npos) return std::nullopt;

    const std::string_view inside = text.substr(2, end - 2);
    const std::size_t colon = inside.find(':');
    xtty::snippet::Variable variable;

    variable.name = inside.substr(0, colon);
    // "{{.Names}}" of docker is not a variable
    if (variable.name.empty() || !std::ranges::all_of(variable.name, [](const char c) {return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || c == '-';}))
        return std::nullopt;
    if (colon != std::string_view::npos) {
        variable.fallback = inside.substr(colon + 1);
        variable.optional = true;
    }
    return std::make_pair(std::move(variable), end + 2);
}

static std::vector<Piece> pieces_of(std::string_view command)
{
    std::vector<Piece> pieces;
    std::size_t start = 0;

    for (std::size_t i = 0; i < command.size();) {
        std::optional<std::pair<xtty::snippet::Variable, std::size_t>> found = variable_at(command.substr(i));
        if (!found.has_value()) {
            ++i;
            continue;
        }
        if (i > start) pieces.push_back({command.substr(start, i - start), std::nullopt});
        pieces.push_back({command.substr(i, found->second), std::move(found->first)});
        i += found->second;
        start = i;
    }
    if (start < command.size()) pieces.push_back({command.substr(start), std::nullopt});
    return pieces;
}

std::vector<xtty::snippet::Variable> variables_of(std::string_view command)
{
    std::vector<xtty::snippet::Variable> variables;

    for (const Piece& piece: pieces_of(command)) {
        if (!piece.variable.has_value()) continue;

        auto it = std::ranges::find(variables, piece.variable->name, &xtty::snippet::Variable::name);
        if (it == variables.end()) variables.push_back(*piece.variable);
        else if (!it->optional) *it = *piece.variable;
    }
    return variables;
}

std::optional<std::string> expand(std::string_view command, const xtty::snippet::Values& values)
{
    const std::vector<xtty::snippet::Variable> variables = xtty::snippet::variables_of(command);
    std::string result;

    for (const Piece& piece: pieces_of(command)) {
        if (!piece.variable.has_value()) {
            result += piece.text;
            continue;
        }

        const auto value = values.find(piece.variable->name);
        const auto known = std::ranges::find(variables, piece.variable->name, &xtty::snippet::Variable::name);
        if (value != values.end()) result += value->second;
        else if (known->optional) result += known->fallback;
        else return std::nullopt;
    }
    return result;
}

std::optional<std::string> check_snippet(const xtty::snippet::Snippet& snippet)
{
    if (snippet.name.empty() || snippet.name.size() > NAME_LIMIT || snippet.name.front() == '-' || snippet.name.find_first_of(" \t\r\n") != std::string::npos)
        return "A snippet name is one word of at most 64 characters";
    if (snippet.command.empty() || snippet.command.size() > COMMAND_LIMIT)
        return "A snippet needs a command of at most 4096 characters";
    // A line break would run the command while it is being typed
    if (std::ranges::any_of(snippet.command, [](const char c) {return c != '\t' && std::iscntrl(static_cast<unsigned char>(c)) != 0;}))
        return "A snippet is one line, without control characters";
    return std::nullopt;
}

std::vector<xtty::snippet::Snippet>::iterator SnippetStore::lower_(std::string_view name)
{
    return std::lower_bound(this->_snippets.begin(), this->_snippets.end(), name, [](const xtty::snippet::Snippet& snippet, std::string_view wanted) {return snippet.name < wanted;});
}

void SnippetStore::save_(void)
{
    x::app::Value list = x::app::Value::array();

    for (const xtty::snippet::Snippet& snippet: this->_snippets)
        list.push_back({{"name", snippet.name}, {"command", snippet.command}, {"note", snippet.note}});
    this->_storage.write(x::app::Value({{"snippets", list}}).dump(2) + "\n");
}

static std::string text_of(const x::app::Value& entry, const char* key)
{
    return entry.is_object() && entry.contains(key) && entry[key].is_string() ? entry[key].get<std::string>() : std::string();
}

void SnippetStore::load(void)
{
    const std::optional<std::string> content = this->_storage.read();
    std::vector<xtty::snippet::Snippet> snippets;

    if (content.has_value()) {
        const x::app::Value value = x::app::Value::parse(*content, nullptr, false);
        if (value.is_discarded() || !value.is_object() || !value.contains("snippets") || !value["snippets"].is_array())
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "The snippet library is damaged, it was left as it is");
        for (const x::app::Value& entry: value["snippets"]) {
            xtty::snippet::Snippet snippet{text_of(entry, "name"), text_of(entry, "command"), text_of(entry, "note")};
            if (const std::optional<std::string> error = xtty::snippet::check_snippet(snippet))
                throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, *error + ": the snippet library was left as it is");
            snippets.push_back(std::move(snippet));
        }
    }
    std::ranges::sort(snippets, {}, &xtty::snippet::Snippet::name);
    this->_snippets = std::move(snippets);
}

void SnippetStore::put(const xtty::snippet::Snippet& snippet)
{
    if (const std::optional<std::string> error = xtty::snippet::check_snippet(snippet))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, *error);

    auto it = this->lower_(snippet.name);

    if (it != this->_snippets.end() && it->name == snippet.name) *it = snippet;
    else this->_snippets.insert(it, snippet);
    this->save_();
}

bool SnippetStore::remove(std::string_view name)
{
    auto it = this->lower_(name);

    if (it == this->_snippets.end() || it->name != name) return false;
    this->_snippets.erase(it);
    this->save_();
    return true;
}

std::optional<xtty::snippet::Snippet> SnippetStore::find(std::string_view name) const
{
    const auto it = std::ranges::find(this->_snippets, name, &xtty::snippet::Snippet::name);

    if (it == this->_snippets.end()) return std::nullopt;
    return *it;
}

std::vector<xtty::snippet::Snippet> SnippetStore::search(std::string_view query) const
{
    std::istringstream stream(x::app::lower(query));
    std::vector<std::string> words;
    std::vector<xtty::snippet::Snippet> found;

    for (std::string word; stream >> word;)
        words.push_back(word);
    for (const xtty::snippet::Snippet& snippet: this->_snippets) {
        const std::string text = x::app::lower(snippet.name + " " + snippet.command + " " + snippet.note);
        if (std::ranges::all_of(words, [&text](const std::string& word) {return text.find(word) != std::string::npos;}))
            found.push_back(snippet);
    }
    return found;
}

} // namespace end
