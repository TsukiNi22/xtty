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
##  @file DirectLink.hpp

File Description:
##  The client of a direct host: the daemon of another computer over its own TLS channel
\**************************************************************/

#ifndef XTTY_DIRECTLINK_H
    #define XTTY_DIRECTLINK_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _cold, _hot, _nodiscard
    #include "../settings/Settings.hpp"          // xtty::settings::DIRECT_PORT
    #include "../session/link.hpp"               // xtty::session::ILink
    #include "../host/Host.hpp"                  // xtty::host::Host
    #include <x/security/pairing/ClientAuth.hpp> // x::security::ClientAuth
    #include <x/security/tls/Context.hpp>        // x::security::Context
    #include <x/net/http/WebSocket.hpp>          // x::net::WebSocket
    #include <x/net/loop/Loop.hpp>               // x::net::Loop
    #include <condition_variable>                // std::condition_variable
    #include <string_view>                       // std::string_view
    #include <filesystem>                        // std::filesystem::path
    #include <optional>                          // std::optional
    #include <cstdint>                           // std::uint16_t
    #include <memory>                            // std::shared_ptr
    #include <string>                            // std::string
    #include <mutex>                             // std::mutex
    #include <deque>                             // std::deque

namespace xtty::direct { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// Where a direct host listens and where this device keeps what it knows of it
struct Target {
    std::string address;
    std::uint16_t port = xtty::settings::DIRECT_PORT;
    std::filesystem::path known; // x::security::KnownHosts
};

//----------------------------------------------------------------//
/* CLASS */
// One thread may receive while another sends
class DirectLink final: public xtty::session::ILink {
    private:
        x::security::Context _tls;
        x::net::Loop _loop;
        std::shared_ptr<x::net::WebSocket> _socket;
        std::optional<x::security::ClientAuth> _auth;
        mutable std::mutex _lock;
        std::condition_variable _arrived;
        std::deque<xtty::session::Frame> _inbox;
        std::string _error;    // why the host was refused or refused us
        bool _ready = false;   // authenticated
        bool _pending = false; // waiting for the approval of the host
        bool _closed = false;
        // ---------- Pre-Function -------- //
        _cold void opened_(const std::shared_ptr<x::net::WebSocket>& socket, const xtty::direct::Target& target, const std::string& code);
        _cold void handshake_(const x::app::Value& message, const xtty::direct::Target& target, const std::string& code);
        _cold void fail_(const std::string& reason);
        _hot void push_(const xtty::session::FrameType type, std::string_view payload);
    public:
        // ---------- Pre-Function -------- //
        // Connects and authenticates, with the pairing code when given, else with the remembered secret.
        // Throws with the reason when the host cannot be reached or refuses
        _cold void open(const xtty::direct::Target& target, const std::string& code = "");
        void send(const x::app::Value& message) override;
        _hot void sendData(std::string_view bytes) override;
        _hot _nodiscard std::optional<xtty::session::Frame> receive(const std::chrono::milliseconds timeout) override;
        _nodiscard bool closed(void) const override;
        // ---------- Constructor --------- //
        DirectLink();
        // ---------- Destructor ---------- //
        ~DirectLink() override;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard inline xtty::direct::Target target_of(const xtty::host::Host& host, std::filesystem::path known) {return {host.address, host.port != 0 ? host.port : xtty::settings::DIRECT_PORT, std::move(known)};}
// The opener of the daemon of a direct host
_cold _nodiscard xtty::session::LinkOpener direct_opener(xtty::direct::Target target);

} // namespace end

#endif /* XTTY_DIRECTLINK_H */
