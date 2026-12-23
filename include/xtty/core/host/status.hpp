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
##  @file status.hpp

File Description:
##  Whether the hosts answer, and waking one with Wake-on-LAN
\**************************************************************/
#ifndef XTTY_STATUS_H
    #define XTTY_STATUS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _cold, _nodiscard
    #include "Host.hpp"        // xtty::host::Host
    #include <string_view>     // std::string_view
    #include <optional>        // std::optional
    #include <cstdint>         // std::uint8_t, std::uint16_t
    #include <chrono>          // std::chrono::milliseconds
    #include <string>          // std::string
    #include <vector>          // std::vector
    #include <array>           // std::array

namespace xtty::host { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Reach {
    Up,      // something listens on its port
    Down,    // nothing answered in time
    Unknown, // behind a jump host, or a shell of this computer
};

//----------------------------------------------------------------//
/* TYPEDEF */
using Mac = std::array<std::uint8_t, 6>;

//----------------------------------------------------------------//
/* PROTOTYPE */
// The port a connection to the host goes to: SSH or the direct mode
_nodiscard std::uint16_t service_port(const xtty::host::Host& host);
_cold _nodiscard xtty::host::Reach reach_of(const xtty::host::Host& host, const std::chrono::milliseconds timeout);
// The hosts are asked together, answered in the same order
_cold _nodiscard std::vector<xtty::host::Reach> reach_all(const std::vector<xtty::host::Host>& hosts, const std::chrono::milliseconds timeout);
_nodiscard std::string_view reach_name(const xtty::host::Reach reach);
// "aa:bb:cc:dd:ee:ff" or with '-', nullopt: not a MAC address
_nodiscard std::optional<xtty::host::Mac> parse_mac(std::string_view text);
// Six 0xFF then the address sixteen times
_nodiscard std::string magic_packet(const xtty::host::Mac& mac);
// Broadcast on the local network. Throws Socket when it cannot be sent
_cold void wake(const xtty::host::Mac& mac, const std::string& broadcast = "255.255.255.255", const std::uint16_t port = 9);

} // namespace end

#endif /* XTTY_STATUS_H */
