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
##  @file reports.hpp

File Description:
##  Removes the queries of a program before its output reaches a real terminal
\**************************************************************/

#ifndef XTTY_REPORTS_H
    #define XTTY_REPORTS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _hot, _nodiscard
    #include <string_view>     // std::string_view
    #include <string>          // std::string

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* CLASS */
// The daemon answers the queries (cursor position, device attributes): a second answer would be typed
class ReportFilter {
    private:
        std::string _held; // a sequence cut at the end of the last bytes
    public:
        // ---------- Pre-Function -------- //
        _hot _nodiscard std::string filter(std::string_view bytes);
};

} // namespace end

#endif /* XTTY_REPORTS_H */
