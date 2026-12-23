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
##  @file history.cpp

File Description:
##  Search in what a terminal showed: its history then its screen
\**************************************************************/

#include "xtty/core/session/history.hpp"
#include <algorithm>
#include <cctype>

namespace xtty::history { // namespace start

// ASCII only: the other characters compare as they are
static std::string lowered(std::string text)
{
    for (char& c: text)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

std::string row_text(const x::term::Vt& vt, const std::size_t row)
{
    const std::size_t history = vt.history();

    if (row >= history) return vt.screen().line(static_cast<int>(row - history));

    std::string text;

    for (const x::term::Cell& cell: vt.historyRow(row))
        x::term::append_cell(cell, text);
    while (!text.empty() && text.back() == ' ')
        text.pop_back();
    return text;
}

std::optional<std::size_t> find_row(const x::term::Vt& vt, std::string_view query, const std::size_t from, const bool backwards)
{
    if (query.empty()) return std::nullopt;

    const bool exact = std::ranges::any_of(query, [](const char c) {return std::isupper(static_cast<unsigned char>(c)) != 0;});
    const std::string wanted = exact ? std::string(query) : lowered(std::string(query));
    const std::size_t count = xtty::history::row_count(vt);
    std::size_t row = std::min(from, count);

    while (backwards ? row > 0 : row + 1 < count) {
        row = backwards ? row - 1 : row + 1;

        std::string text = xtty::history::row_text(vt, row);
        if (!exact) text = lowered(std::move(text));
        if (text.find(wanted) != std::string::npos) return row;
    }
    return std::nullopt;
}

std::size_t scroll_to(const x::term::Vt& vt, const std::size_t row)
{
    const std::size_t history = vt.history();
    const std::size_t half = static_cast<std::size_t>(vt.size().rows) / 2;

    // The first row in sight is history - scroll
    if (row >= history + half) return 0;
    return std::min(history + half - row, history);
}

} // namespace end
