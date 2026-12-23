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
##  @file history.hpp

File Description:
##  Search in what a terminal showed: its history then its screen
\**************************************************************/

#ifndef XTTY_HISTORY_H
    #define XTTY_HISTORY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <x/term/vt/Vt.hpp> // x::term::Vt
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <cstddef>          // std::size_t
    #include <string>           // std::string

namespace xtty::history { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// The rows of a terminal as one list: its history, oldest first, then its screen
_nodiscard inline std::size_t row_count(const x::term::Vt& vt) {return vt.history() + static_cast<std::size_t>(vt.size().rows);};
_nodiscard std::string row_text(const x::term::Vt& vt, const std::size_t row);
/*
 * The nearest row holding the query, from the row "from" excluded, towards the oldest when backwards. The case counts
 * only when the query has a capital; from: row_count() to start after the newest row
*/
_nodiscard std::optional<std::size_t> find_row(const x::term::Vt& vt, std::string_view query, const std::size_t from, const bool backwards = true);
// How many rows of history to show so that the row is in sight, in the middle when it can
_nodiscard std::size_t scroll_to(const x::term::Vt& vt, const std::size_t row);

} // namespace end

#endif /* XTTY_HISTORY_H */
