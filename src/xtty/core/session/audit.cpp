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
##  @file audit.cpp

File Description:
##  Reads back the audit log written by the daemon and the front-ends
\**************************************************************/
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/protocol.hpp"
#include "xtty/core/session/audit.hpp"
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <optional>
#include <format>
#include <string>
#include <vector>
#include <chrono>

namespace xtty::session { // namespace start

// The files of the log, the oldest day first: their name is their date
static std::vector<std::filesystem::path> days_of(const std::filesystem::path& folder)
{
    std::vector<std::filesystem::path> files;
    std::error_code error;

    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(folder, error))
        if (entry.path().extension() == ".jsonl" && entry.path().filename().string().starts_with("audit-")) files.push_back(entry.path());
    std::ranges::sort(files);
    return files;
}

std::vector<x::app::Value> read_audit(const std::filesystem::path& folder, const std::size_t count)
{
    const std::vector<std::filesystem::path> files = days_of(folder);
    std::vector<x::app::Value> entries;

    // From the newest day, until there is enough
    for (auto file = files.rbegin(); file != files.rend() && entries.size() < count; ++file) {
        const std::optional<std::string> content = x::app::read_file(*file);

        if (!content.has_value()) continue;
        for (std::size_t end = content->size(); end > 0 && entries.size() < count;) {
            const std::size_t line = content->rfind('\n', end - 1) == std::string::npos ? 0 : content->rfind('\n', end - 1) + 1;
            x::app::Value entry = x::app::Value::parse(std::string_view(*content).substr(line, end - line), nullptr, false);

            if (entry.is_object()) entries.push_back(std::move(entry));
            end = line == 0 ? 0 : line - 1;
        }
    }
    std::ranges::reverse(entries);
    return entries;
}

std::string audit_line(const x::app::Value& entry)
{
    const bool timed = entry.contains("ts") && entry["ts"].is_number_integer();
    const std::chrono::sys_seconds time{std::chrono::duration_cast<std::chrono::seconds>(std::chrono::milliseconds(timed ? entry["ts"].get<std::int64_t>() : 0))};

    return std::format("{:%Y-%m-%d %H:%M:%S}  {:<10}  {:<12}  {}", time, xtty::session::text_member(entry, "cat"),
        xtty::session::text_member(entry, "session"), xtty::session::text_member(entry, "msg"));
}

} // namespace end
