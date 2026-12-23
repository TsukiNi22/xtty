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
##  @file pane_view.cpp

File Description:
##  Copy of a screen and its history into the frame
\**************************************************************/

#include "xtty/ui/tty/pane_view.hpp"
#include <x/term/grid/Grid.hpp>
#include <x/term/vt/Vt.hpp>
#include <algorithm>
#include <optional>
#include <span>

namespace xtty::tty { // namespace start

// The cells outside the source keep what the frame holds
static void draw_row(x::term::Grid& grid, const x::term::Rect& area, const int y, const std::span<const x::term::Cell> cells)
{
    const int width = std::min(area.w, static_cast<int>(cells.size()));

    for (int x = 0; x < width; ++x) {
        const x::term::Cell& cell = cells[static_cast<std::size_t>(x)];
        if (cell.ch == 0) continue; // right half of the wide character before
        // A wide character cut by the border would spill in the next pane
        if (x + 1 == width && x + 1 < static_cast<int>(cells.size()) && cells[static_cast<std::size_t>(x + 1)].ch == 0) {
            grid.put(area.x + x, area.y + y, U' ', cell.style);
            continue;
        }
        grid.put(area.x + x, area.y + y, cell.ch, cell.style);
        for (const char32_t mark: cell.marks)
            if (mark != 0) grid.put(area.x + x + 1, area.y + y, mark, cell.style);
    }
}

std::optional<x::term::Point> draw_pane(x::term::Grid& grid, const x::term::Rect& area, const x::term::Vt& screen, const std::size_t scroll)
{
    const std::size_t history = screen.history();
    const std::size_t up = std::min(scroll, history);
    const int rows = screen.size().rows;

    for (int y = 0; y < area.h; ++y) {
        const long long line = static_cast<long long>(history - up) + y;
        if (line < static_cast<long long>(history)) {
            draw_row(grid, area, y, screen.historyRow(static_cast<std::size_t>(line)));
            continue;
        }
        const int row = static_cast<int>(line - static_cast<long long>(history));
        if (row < rows) draw_row(grid, area, y, screen.screen().row(row));
    }

    const x::term::Cursor& cursor = screen.cursor();
    if (up != 0 || !cursor.visible || cursor.at.x >= area.w || cursor.at.y >= area.h) return std::nullopt;
    return x::term::Point{area.x + cursor.at.x, area.y + cursor.at.y};
}

} // namespace end
