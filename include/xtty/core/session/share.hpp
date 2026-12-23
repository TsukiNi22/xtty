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
##  @file share.hpp

File Description:
##  Links that open one session to a visitor, read only or with input
\**************************************************************/
#ifndef XTTY_SHARE_H
    #define XTTY_SHARE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _cold, _nodiscard
    #include <string_view>     // std::string_view
    #include <optional>        // std::optional
    #include <cstdint>         // std::int64_t
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Share {
    std::string token; // 32 hexadecimal digits, the whole right
    std::string session;
    bool control = false;     // false: the visitor only watches
    std::int64_t created = 0; // seconds since the epoch
};

//----------------------------------------------------------------//
/* CLASS */
// Kept in memory: a link dies with the daemon
class ShareBook {
    private:
        std::vector<xtty::session::Share> _shares;
    public:
        // ---------- Pre-Function -------- //
        // The link of this session with this right, made once
        _cold _nodiscard xtty::session::Share create(const std::string& session, const bool control);
        _cold _nodiscard std::optional<xtty::session::Share> find(std::string_view token) const;
        // Every link of the session; returns how many
        _cold std::size_t revoke(std::string_view session);
        // ------------ Function ---------- //
        _nodiscard inline const std::vector<xtty::session::Share>& all(void) const {return this->_shares;};
};

} // namespace end

#endif /* XTTY_SHARE_H */
