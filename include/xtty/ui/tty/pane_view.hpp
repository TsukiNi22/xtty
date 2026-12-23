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
##  @file pane_view.hpp

File Description:
##  Draws the screen of a session in a part of the terminal
\**************************************************************/

#ifndef XTTY_PANE_VIEW_H
    #define XTTY_PANE_VIEW_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include <x/term/grid/Grid.hpp> // x::term::Grid, Rect, Point
    #include <x/term/vt/Vt.hpp>     // x::term::Vt
    #include <optional>             // std::optional
    #include <cstddef>              // std::size_t

namespace xtty::tty { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// scroll: rows of the history shown above the screen. Returns where the cursor goes, nullopt when hidden
_nodiscard std::optional<x::term::Point> draw_pane(x::term::Grid& grid, const x::term::Rect& area, const x::term::Vt& screen, const std::size_t scroll);

} // namespace end

#endif /* XTTY_PANE_VIEW_H */
