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
##  @file link.hpp

File Description:
##  The client side of the daemon
\**************************************************************/

#ifndef XTTY_LINK_H
    #define XTTY_LINK_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                 // _cold, _hot, _nodiscard
    #include "../../platform/local_socket.hpp" // xtty::platform::LocalStream
    #include "protocol.hpp"                    // xtty::session::Frame
    #include <x/app/settings/access.hpp>       // x::app::Value
    #include <x/app/paths/Paths.hpp>           // x::app::Paths
    #include <string_view>                     // std::string_view
    #include <filesystem>                      // std::filesystem::path
    #include <optional>                        // std::optional
    #include <chrono>                          // std::chrono::milliseconds
    #include <memory>                          // std::unique_ptr
    #include <mutex>                           // std::mutex

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* CLASS */
// One thread may receive while another sends
class DaemonLink {
    private:
        xtty::platform::LocalStream _stream;
        xtty::session::FrameReader _reader;
        std::mutex _sending;
        bool _closed = false;
        // ---------- Pre-Function -------- //
        _hot void write_(const std::string& frame);
    public:
        // ---------- Pre-Function -------- //
        // Bytes typed
        _hot void sendData(std::string_view bytes);
        // nullopt: nothing within `timeout`, or closed
        _hot _nodiscard std::optional<xtty::session::Frame> receive(const std::chrono::milliseconds timeout);
        // Sends and waits for the next control answer; output in between is dropped. nullopt: no answer
        _nodiscard std::optional<x::app::Value> request(const x::app::Value& message, const std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
        // ------------ Function ---------- //
        inline void send(const x::app::Value& message) {this->write_(xtty::session::encode_control(message));};
        _nodiscard inline bool closed(void) const      {return this->_closed;};
        // ---------- Constructor --------- //
        explicit DaemonLink(xtty::platform::LocalStream stream): _stream{std::move(stream)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold _nodiscard inline std::filesystem::path daemon_socket(const x::app::Paths& paths) {return paths.runtime() / "daemon.sock";};
// Connects to the daemon; `start`: starts it first when none answers. nullptr: no daemon
_cold _nodiscard std::unique_ptr<xtty::session::DaemonLink> reach_daemon(const std::filesystem::path& socket, const bool start);

} // namespace end

#endif /* XTTY_LINK_H */
