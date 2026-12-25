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
##  @file DirectServer.hpp

File Description:
##  The direct mode of the daemon: TLS, pairing and the web client, without SSH
\**************************************************************/

#ifndef XTTY_DIRECTSERVER_H
    #define XTTY_DIRECTSERVER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                       // _cold, _hot, _nodiscard
    #include "../settings/Settings.hpp"              // xtty::settings::DIRECT_PORT
    #include "../session/Hub.hpp"                    // xtty::session::Hub, xtty::session::PeerId
    #include <x/security/pairing/DeviceRegistry.hpp> // x::security::DeviceRegistry
    #include <x/security/pairing/PairingCode.hpp>    // x::security::PairingCode
    #include <x/security/pairing/HostAuth.hpp>       // x::security::HostAuth, x::security::Approval
    #include <x/security/tls/Certificate.hpp>        // x::security::Certificate
    #include <x/net/http/WebSocket.hpp>              // x::net::WebSocket
    #include <x/net/http/Server.hpp>                 // x::net::Server, x::net::Handler
    #include <x/net/loop/Loop.hpp>                   // x::net::Loop
    #include <string_view>                           // std::string_view
    #include <filesystem>                            // std::filesystem::path
    #include <functional>                            // std::function
    #include <optional>                              // std::optional
    #include <cstdint>                               // std::uint16_t, std::uint64_t
    #include <memory>                                // std::shared_ptr
    #include <string>                                // std::string
    #include <vector>                                // std::vector
    #include <map>                                   // std::map

namespace xtty::direct { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct ServerConfig {
    std::filesystem::path data; // certificate and devices
    std::string address = "0.0.0.0";
    std::uint16_t port = xtty::settings::DIRECT_PORT;
    x::security::Approval approval = x::security::Approval::Untrusted;
    std::string version;
    x::net::Handler files; // the pages of the web client, empty: none
};

//----------------------------------------------------------------//
/* TYPEDEF */
// Shows a message to who watches on this computer; false: nobody does
using Watchers = std::function<bool(const x::app::Value&)>;

//----------------------------------------------------------------//
/* PROTOTYPE */
// What a device tells about itself, as a list can show it: printable, at most 64 bytes of whole characters
_cold _nodiscard std::string device_label(std::string_view text);
// Room for one more device: `total` are connected, `waiting` of them are not let in yet and come from `address`
_cold _nodiscard bool has_place(std::string_view address, const std::size_t total, const std::size_t waiting);

//----------------------------------------------------------------//
/* CLASS */
// Lives on the thread of the loop. Every device it lets in gets the shell of the user, nothing else
class DirectServer {
    private:
        enum class State {
            Hello,   // nothing known yet
            Auth,    // challenged
            Pending, // waits for the approval on the host
            Open,
            Denied,  // nothing more is read
        };
        struct Visitor {
            std::shared_ptr<x::net::WebSocket> socket;
            xtty::direct::DirectServer::State state = xtty::direct::DirectServer::State::Hello;
            x::security::AuthAttempt attempt;
            x::security::AuthDecision decision;
            std::string name;
            std::string kind;
            std::string os;
            std::string device; // id once welcomed
            std::optional<xtty::session::PeerId> peer;
            std::size_t timer = 0;
        };
        x::net::Loop& _loop;
        xtty::session::Hub& _hub;
        xtty::direct::ServerConfig _config;
        xtty::direct::Watchers _watchers;
        x::security::Certificate _certificate;
        x::security::DeviceRegistry _registry;
        x::security::PairingCode _code;
        x::security::HostAuth _auth;
        x::net::Server _server;
        std::map<std::uint64_t, Visitor> _visitors;
        std::uint64_t _last = 0;
        std::size_t _tick = 0;
        std::shared_ptr<bool> _alive = std::make_shared<bool>(true); // the callbacks of the sockets outlive the server
        // ---------- Pre-Function -------- //
        _cold void upgrade_(const std::shared_ptr<x::net::WebSocket>& socket, const x::net::Request& request);
        _hot void text_(const std::uint64_t id, std::string_view text);
        _cold void hello_(const std::uint64_t id, Visitor& visitor, const x::app::Value& message);
        // A visitor with a link instead of a device: no pairing, one session
        _cold void share_(Visitor& visitor, const x::app::Value& message);
        _cold void authenticate_(const std::uint64_t id, Visitor& visitor, const x::app::Value& message);
        _cold void welcome_(Visitor& visitor, const bool trust);
        _cold void deny_(Visitor& visitor, const std::string& reason);
        _cold void closed_(const std::uint64_t id);
        _cold void timeout_(const std::uint64_t id);
        _hot void tick_(void);
        _cold _nodiscard std::vector<std::string> addresses_(void) const;
        // "host:port" of every address served
        _cold _nodiscard std::vector<std::string> hosts_(void) const;
    public:
        // ---------- Pre-Function -------- //
        // Listens. Throws when the port is taken or the files of the mode cannot be written
        _cold void start(void);
        // The code to type on a device, where to connect and the fingerprint to compare
        _cold _nodiscard x::app::Value pairing(void) const;
        // The addresses opening a shared link and the fingerprint to compare
        _cold _nodiscard x::app::Value link(const std::string& token) const;
        _cold _nodiscard x::app::Value devices(void) const;
        // trust, untrust, ban, unban or remove; false: unknown action or device
        _cold _nodiscard bool act(std::string_view action, const std::string& device);
        // The answer of the host for a device waiting
        _cold void approve(const std::uint64_t id, const bool yes, const bool trust);
        // ---------- Operator ------------ //
        xtty::direct::DirectServer& operator=(const xtty::direct::DirectServer& other) = delete;
        // ---------- Constructor --------- //
        // Throws when the certificate or the list of the devices cannot be read
        DirectServer(x::net::Loop& loop, xtty::session::Hub& hub, xtty::direct::ServerConfig config, xtty::direct::Watchers watchers);
        DirectServer(const xtty::direct::DirectServer& other) = delete;
        // ---------- Destructor ---------- //
        ~DirectServer();
};

} // namespace end

#endif /* XTTY_DIRECTSERVER_H */
