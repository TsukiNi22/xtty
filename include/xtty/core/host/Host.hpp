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
##  @file Host.hpp

File Description:
##  A host of the address book: where to connect and how
\**************************************************************/

#ifndef XTTY_HOST_H
    #define XTTY_HOST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _cold, _nodiscard
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <optional>                  // std::optional
    #include <cstdint>                   // std::uint16_t
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace xtty::host { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Transport {
    Ssh,    // SSH to any server
    Direct, // TLS to the xtty daemon of a server without SSH
    Local,  // a shell of this computer
};

enum class Persist {
    None,  // the session ends with the connection
    Auto,  // the xtty daemon of the server, else tmux, else a plain shell
};

enum class Source {
    Own,       // added in xtty
    SshConfig, // imported: OpenSSH keeps reading its configuration
};

//----------------------------------------------------------------//
/* STRUCT */
struct Host {
    std::string name;    // unique, what the user picks
    std::string address; // DNS name or IP, "" for a local shell
    std::string user;    // "" = the default of ssh
    std::uint16_t port = 0; // 0 = the default
    std::string identity;   // private key file, "" = agent and defaults
    std::vector<std::string> jumps;    // hosts to go through, in order
    std::vector<std::string> forwards; // "L:8080:localhost:80", "R:...", "D:1080"
    std::vector<std::string> tags;
    std::string mac;     // Wake-on-LAN, "" = none
    std::string command; // run instead of the login shell
    xtty::host::Transport transport = xtty::host::Transport::Ssh;
    xtty::host::Persist persist = xtty::host::Persist::None;
    xtty::host::Source source = xtty::host::Source::Own;

    bool operator==(const xtty::host::Host& other) const = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Why the host can't be used, nullopt when it can. Refuses whatever ssh would read as an option
_nodiscard std::optional<std::string> check_host(const xtty::host::Host& host);
_nodiscard std::optional<std::string> check_word(std::string_view word, std::string_view what);
_nodiscard x::app::Value to_value(const xtty::host::Host& host);
// Throws Parser on a value which is not a host
_nodiscard xtty::host::Host host_of(const x::app::Value& value);
// "user@address:port", the shortest form of where the host is
_nodiscard std::string destination_text(const xtty::host::Host& host);
// The reverse: fills the user, address and port from "[user@]address[:port]" (IPv6 in [ ]); false when it is not one
_nodiscard bool parse_destination(std::string_view text, xtty::host::Host& host);

} // namespace end

#endif /* XTTY_HOST_H */
