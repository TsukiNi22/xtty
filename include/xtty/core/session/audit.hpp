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
##  @file audit.hpp

File Description:
##  Reads back the audit log written by the daemon and the front-ends
\**************************************************************/
#ifndef XTTY_AUDIT_H
    #define XTTY_AUDIT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _cold, _nodiscard
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <filesystem>                // std::filesystem::path
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// The last `count` entries of every day of the folder, oldest first; lines cut by a crash are left out
_cold _nodiscard std::vector<x::app::Value> read_audit(const std::filesystem::path& folder, const std::size_t count);
// "2026-12-23 14:02:11  attach      main  from phone", in UTC
_cold _nodiscard std::string audit_line(const x::app::Value& entry);

} // namespace end

#endif /* XTTY_AUDIT_H */
