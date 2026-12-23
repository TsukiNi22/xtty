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
##  @file forward.hpp

File Description:
##  Port forwardings, written "L:[bind:]port:host:port", "R:..." and "D:[bind:]port"
\**************************************************************/

#ifndef XTTY_FORWARD_H
    #define XTTY_FORWARD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _cold, _nodiscard
    #include <optional>        // std::optional
    #include <cstdint>         // std::uint16_t
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xtty::transfer { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class ForwardKind {
    Local,   // a port here reaches a host seen from the server
    Remote,  // a port of the server reaches a host seen from here
    Dynamic, // a SOCKS proxy here going out from the server
};

//----------------------------------------------------------------//
/* STRUCT */
struct Forward {
    xtty::transfer::ForwardKind kind = xtty::transfer::ForwardKind::Local;
    std::string bind;       // "" = loopback
    std::uint16_t port = 0; // listened
    std::string target;     // "" for Dynamic
    std::uint16_t targetPort = 0;

    bool operator==(const xtty::transfer::Forward& other) const = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// IPv6 addresses are written between brackets
_nodiscard std::optional<xtty::transfer::Forward> parse_forward(std::string_view text);
_nodiscard std::string forward_text(const xtty::transfer::Forward& forward);
// The option of ssh and its value: {"-L", "[::1]:8080:host:80"}
_nodiscard std::vector<std::string> forward_arguments(const xtty::transfer::Forward& forward);
// True when other computers could reach the listening port
_nodiscard bool is_exposed(const xtty::transfer::Forward& forward);

} // namespace end

#endif /* XTTY_FORWARD_H */
