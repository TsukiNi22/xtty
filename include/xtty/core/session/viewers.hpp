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
##  @file viewers.hpp

File Description:
##  How many follow the sessions of this interface through a link, as the daemons tell it
\**************************************************************/
#ifndef XTTY_VIEWERS_H
    #define XTTY_VIEWERS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _nodiscard
    #include "../host/Host.hpp" // xtty::host::Host
    #include <string>           // std::string
    #include <mutex>            // std::mutex
    #include <map>              // std::map

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* CLASS */
// Written by the reading threads of the sessions, read by the interface
class ViewerBoard {
    private:
        mutable std::mutex _lock;
        std::map<std::string, int> _counts;
    public:
        // ---------- Pre-Function -------- //
        _cold void set(const std::string& key, const int count);
        _nodiscard int count(const std::string& key) const;
};

//----------------------------------------------------------------//
/* FUNCTION */
// Two hosts may have a session of the same name
_nodiscard inline std::string viewer_key(const xtty::host::Host& host, const std::string& session) {return host.transport == xtty::host::Transport::Direct ? host.name + "/" + session : session;};

} // namespace end

#endif /* XTTY_VIEWERS_H */
