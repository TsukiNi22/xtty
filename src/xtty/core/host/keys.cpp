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
##  @file keys.cpp

File Description:
##  Keys found by their public half
\**************************************************************/

#include "xtty/core/host/keys.hpp"
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace xtty::host { // namespace start

static constexpr std::size_t PUBLIC_LIMIT = 16 * 1024;

// "<type> <base64> [comment]", nullopt on any other line
static std::optional<std::pair<xtty::host::Key, std::string>> parse_public(const std::string& line)
{
    std::istringstream stream(line);
    xtty::host::Key key;
    std::string blob;

    if (!(stream >> key.type >> blob)) return std::nullopt;
    if (!key.type.starts_with("ssh-") && !key.type.starts_with("sk-") && !key.type.starts_with("ecdsa-")) return std::nullopt;
    std::getline(stream >> std::ws, key.comment);
    if (key.comment.ends_with('\r')) key.comment.pop_back(); // a file written on Windows
    key.hardware = key.type.starts_with("sk-");
    return std::pair{key, blob};
}

static std::vector<std::pair<xtty::host::Key, std::string>> folder_keys(const std::filesystem::path& folder)
{
    std::vector<std::pair<xtty::host::Key, std::string>> keys;
    std::error_code error;

    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(folder, error)) {
        if (entry.path().extension() != ".pub") continue;

        std::filesystem::path file = entry.path();
        file.replace_extension();
        if (!std::filesystem::is_regular_file(file, error)) continue;

        const std::optional<std::string> content = x::app::read_file(entry.path(), PUBLIC_LIMIT);
        if (!content.has_value()) continue;

        std::optional<std::pair<xtty::host::Key, std::string>> key = parse_public(content->substr(0, content->find('\n')));
        if (!key.has_value()) continue;
        key->first.file = std::move(file);
        keys.push_back(std::move(*key));
    }
    std::ranges::sort(keys, {}, [](const std::pair<xtty::host::Key, std::string>& key) {return key.first.file;});
    return keys;
}

std::vector<xtty::host::Key> scan_keys(const std::filesystem::path& folder)
{
    std::vector<xtty::host::Key> keys;

    for (auto &[key, _]: folder_keys(folder))
        keys.push_back(std::move(key));
    return keys;
}

std::vector<xtty::host::Key> parse_agent(std::string_view output)
{
    std::istringstream stream{std::string(output)};
    std::vector<xtty::host::Key> keys;

    for (std::string line; std::getline(stream, line);) {
        std::optional<std::pair<xtty::host::Key, std::string>> key = parse_public(line);
        if (!key.has_value()) continue;
        key->first.agent = true;
        keys.push_back(std::move(key->first));
    }
    return keys;
}

std::vector<xtty::host::Key> list_keys(const std::filesystem::path& folder, std::string_view agentOutput)
{
    std::vector<std::pair<xtty::host::Key, std::string>> files = folder_keys(folder);
    std::istringstream stream{std::string(agentOutput)};
    std::vector<xtty::host::Key> alone;

    // Matched by the public key itself, the comment may differ
    for (std::string line; std::getline(stream, line);) {
        std::optional<std::pair<xtty::host::Key, std::string>> key = parse_public(line);
        if (!key.has_value()) continue;

        auto it = std::ranges::find_if(files, [&key](const std::pair<xtty::host::Key, std::string>& other) {return other.second == key->second;});
        if (it != files.end()) {
            it->first.agent = true;
        } else {
            key->first.agent = true;
            alone.push_back(std::move(key->first));
        }
    }

    std::vector<xtty::host::Key> keys;

    for (auto &[key, _]: files)
        keys.push_back(std::move(key));
    keys.insert(keys.end(), alone.begin(), alone.end());
    return keys;
}

} // namespace end
