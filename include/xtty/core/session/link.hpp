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
##  The client side of a daemon, of this computer or of another one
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
    #include <functional>                      // std::function
    #include <optional>                        // std::optional
    #include <chrono>                          // std::chrono::milliseconds
    #include <memory>                          // std::unique_ptr
    #include <mutex>                           // std::mutex

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
class ILink;

//----------------------------------------------------------------//
/* TYPEDEF */
// Opens the link of one client. nullptr or a throw: the daemon cannot be reached
using LinkOpener = std::function<std::unique_ptr<xtty::session::ILink>(void)>;

//----------------------------------------------------------------//
/* CLASS */
// Carries the frames of one client. One thread may receive while another sends
class ILink {
    public:
        // ---------- Pre-Function -------- //
        virtual void send(const x::app::Value& message) = 0;
        // Bytes typed
        virtual void sendData(std::string_view bytes) = 0;
        // nullopt: nothing within `timeout`, or closed
        _nodiscard virtual std::optional<xtty::session::Frame> receive(const std::chrono::milliseconds timeout) = 0;
        _nodiscard virtual bool closed(void) const = 0;
        // Sends and waits for the next control answer; output in between is dropped. nullopt: no answer
        _nodiscard std::optional<x::app::Value> request(const x::app::Value& message, const std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
        // ---------- Operator ------------ //
        ILink& operator=(const ILink& other) = delete;
        ILink& operator=(ILink&& other) = delete;
        // ---------- Constructor --------- //
        ILink() = default;
        ILink(const ILink& other) = delete;
        ILink(ILink&& other) = delete;
        // ---------- Destructor ---------- //
        virtual ~ILink() = default;
};

// The local socket of the daemon of this computer
class DaemonLink final: public xtty::session::ILink {
    private:
        xtty::platform::LocalStream _stream;
        xtty::session::FrameReader _reader;
        std::mutex _sending;
        bool _closed = false;
        // ---------- Pre-Function -------- //
        _hot void write_(const std::string& frame);
    public:
        // ---------- Pre-Function -------- //
        _hot void sendData(std::string_view bytes) override;
        _hot _nodiscard std::optional<xtty::session::Frame> receive(const std::chrono::milliseconds timeout) override;
        // ------------ Function ---------- //
        void send(const x::app::Value& message) override {this->write_(xtty::session::encode_control(message));};
        _nodiscard bool closed(void) const override      {return this->_closed;};
        // ---------- Constructor --------- //
        explicit DaemonLink(xtty::platform::LocalStream stream): _stream{std::move(stream)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold _nodiscard inline std::filesystem::path daemon_socket(const x::app::Paths& paths) {return paths.runtime() / "daemon.sock";};
// Connects to the daemon; `start`: starts it first when none answers. nullptr: no daemon
_cold _nodiscard std::unique_ptr<xtty::session::DaemonLink> reach_daemon(const std::filesystem::path& socket, const bool start);
// The opener of the daemon of this computer
_cold _nodiscard inline xtty::session::LinkOpener daemon_opener(std::filesystem::path socket, const bool start) {return [socket = std::move(socket), start](void) -> std::unique_ptr<xtty::session::ILink> {return xtty::session::reach_daemon(socket, start);};}

} // namespace end

#endif /* XTTY_LINK_H */
