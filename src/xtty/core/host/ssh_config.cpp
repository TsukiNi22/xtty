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
##  @file ssh_config.cpp

File Description:
##  Reads the Host blocks of ~/.ssh/config
\**************************************************************/

#include "xtty/core/host/ssh_config.hpp"
#include <x/app/paths/Paths.hpp>
#include <x/app/paths/files.hpp>
#include <x/app/text.hpp>
#include <algorithm>
#include <charconv>
#include <optional>
#include <sstream>
#include <cstdint>
#include <string>
#include <vector>

namespace xtty::host { // namespace start

static constexpr int INCLUDE_DEPTH = 8;

struct Reader {
    xtty::host::SshImport result;
    std::vector<xtty::host::Host> block; // hosts named by the current Host line
    std::filesystem::path base;          // of the relative Include paths
};

// Words of a line: "keyword value", "keyword=value", quotes kept together
static std::vector<std::string> words_of(std::string_view line)
{
    std::vector<std::string> words;
    std::string word;
    bool quoted = false;

    for (const char c: line) {
        // '=' separates the keyword from its value only
        const bool equals = c == '=' && (words.empty() || (words.size() == 1 && word.empty()));

        if (c == '"') {
            quoted = !quoted;
        } else if (!quoted && (c == ' ' || c == '\t' || c == '\r' || equals)) {
            if (!word.empty()) words.push_back(std::move(word));
            word.clear();
        } else if (!quoted && c == '#' && word.empty()) {
            break;
        } else {
            word += c;
        }
    }
    if (!word.empty()) words.push_back(std::move(word));
    return words;
}

// '*' and '?' of a file name
static bool matches(std::string_view pattern, std::string_view text)
{
    if (pattern.empty()) return text.empty();
    if (pattern.front() == '*')
        return matches(pattern.substr(1), text) || (!text.empty() && matches(pattern, text.substr(1)));
    if (text.empty() || (pattern.front() != '?' && pattern.front() != text.front())) return false;
    return matches(pattern.substr(1), text.substr(1));
}

static std::vector<std::filesystem::path> included(const std::filesystem::path& pattern)
{
    const std::string name = pattern.filename().string();
    std::vector<std::filesystem::path> files;
    std::error_code error;

    if (name.find_first_of("*?") == std::string::npos) return {pattern};
    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(pattern.parent_path(), error)) {
        if (matches(name, entry.path().filename().string())) files.push_back(entry.path());
    }
    std::ranges::sort(files);
    return files;
}

static std::uint16_t port_of(std::string_view text)
{
    std::uint16_t port = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), port);

    return (error == std::errc() && end == text.data() + text.size()) ? port : std::uint16_t{0};
}

// The first value of a keyword wins, as in ssh
static void apply(xtty::host::Host& host, const std::string& key, const std::vector<std::string>& words)
{
    const std::string& value = words[1];

    if (key == "hostname" && host.address.empty()) host.address = value;
    else if (key == "user" && host.user.empty()) host.user = value;
    else if (key == "port" && host.port == 0) host.port = port_of(value);
    else if (key == "identityfile" && host.identity.empty()) host.identity = value;
    else if (key == "proxyjump" && host.jumps.empty() && x::app::lower(value) != "none") {
        std::istringstream list(value);
        for (std::string jump; std::getline(list, jump, ',');)
            host.jumps.push_back(jump);
    } else if (key == "localforward" && words.size() > 2) host.forwards.push_back("L:" + value + ":" + words[2]);
    else if (key == "remoteforward" && words.size() > 2) host.forwards.push_back("R:" + value + ":" + words[2]);
    else if (key == "dynamicforward") host.forwards.push_back("D:" + value);
}

static void flush(Reader& reader)
{
    for (xtty::host::Host& host: reader.block) {
        const bool known = std::ranges::any_of(reader.result.hosts, [&host](const xtty::host::Host& other) {return other.name == host.name;});
        if (known) continue;
        if (const std::optional<std::string> error = xtty::host::check_host(host))
            reader.result.notes.push_back("host '" + host.name + "' skipped: " + *error);
        else
            reader.result.hosts.push_back(std::move(host));
    }
    reader.block.clear();
}

static void read_(Reader& reader, const std::filesystem::path& file, const int depth)
{
    const std::optional<std::string> content = x::app::read_file(file);

    if (!content.has_value()) {
        reader.result.notes.push_back(file.filename().string() + " not found");
        return;
    }

    std::istringstream stream(*content);

    for (std::string line; std::getline(stream, line);) {
        const std::vector<std::string> words = words_of(line);
        if (words.size() < 2) continue;

        const std::string key = x::app::lower(words[0]);
        if (key == "host") {
            flush(reader);
            for (std::size_t i = 1; i < words.size(); ++i) {
                if (words[i].find_first_of("*?!") != std::string::npos) continue;
                reader.block.push_back({.name = words[i], .source = xtty::host::Source::SshConfig});
            }
        } else if (key == "match") {
            flush(reader);
        } else if (key == "include" && depth < INCLUDE_DEPTH) {
            for (std::size_t i = 1; i < words.size(); ++i) {
                std::filesystem::path path = x::app::expand_home(words[i]);
                if (path.is_relative()) path = reader.base / path;
                for (const std::filesystem::path& other: included(path))
                    read_(reader, other, depth + 1);
            }
        } else {
            for (xtty::host::Host& host: reader.block)
                apply(host, key, words);
        }
    }
}

xtty::host::SshImport read_ssh_config(const std::filesystem::path& file)
{
    Reader reader;

    reader.base = file.parent_path();
    read_(reader, file, 0);
    flush(reader);
    return std::move(reader.result);
}

} // namespace end
