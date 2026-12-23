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
##  @file Daemon.hpp

File Description:
##  The daemon: keeps the sessions alive and serves the local socket
\**************************************************************/

#ifndef XTTY_DAEMON_H
    #define XTTY_DAEMON_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                 // _cold, _hot, _nodiscard
    #include "../../platform/local_socket.hpp" // xtty::platform::LocalListener
    #include "../direct/DirectServer.hpp"      // xtty::direct::DirectServer, xtty::direct::ServerConfig
    #include "Hub.hpp"                         // xtty::session::Hub
    #include <x/app/log/AuditLog.hpp>          // x::app::AuditLog
    #include <x/net/loop/Loop.hpp>             // x::net::Loop
    #include <filesystem>                      // std::filesystem::path
    #include <functional>                      // std::function
    #include <optional>                        // std::optional
    #include <chrono>                          // std::chrono::seconds
    #include <atomic>                          // std::atomic
    #include <memory>                          // std::shared_ptr
    #include <map>                             // std::map
    #include <set>                             // std::set

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
class LocalPeer;

//----------------------------------------------------------------//
/* TYPEDEF */
// The direct mode as the settings ask it now, nullopt: off
using DirectSource = std::function<std::optional<xtty::direct::ServerConfig>(void)>;

//----------------------------------------------------------------//
/* STRUCT */
struct DaemonOptions {
    bool keep = false; // stays without session and client
    xtty::session::DirectSource direct;
    std::chrono::seconds notifyAfter{10}; // a command longer than this tells its end, 0: never
    std::filesystem::path data;           // audit log, recordings and transcripts, empty: none of them
    bool transcripts = false;             // every session is recorded
    int transcriptDays = 14;
};

//----------------------------------------------------------------//
/* CLASS */

// Hub and peers are only touched on the thread of the loop
class Daemon {
    private:
        x::net::Loop _loop;
        xtty::platform::LocalListener _listener;
        std::atomic<bool> _pumping = false;
        std::atomic<bool> _stopping = false;
        std::atomic<bool> _idle = true;
        std::unique_ptr<x::app::AuditLog> _log; // before the hub, which writes in it
        std::filesystem::path _recordings;
        xtty::session::Hub _hub;
        std::map<xtty::session::PeerId, std::shared_ptr<xtty::session::LocalPeer>> _peers;
        std::set<xtty::session::PeerId> _watching; // show the pairing, asked to approve
        std::atomic<bool> _listening = false;      // the direct mode is on
        std::string _directError;                  // why it could not start
        xtty::session::DirectSource _source;
        // Last: ended first, it uses the loop and the hub
        std::unique_ptr<xtty::direct::DirectServer> _direct;
        // ---------- Pre-Function -------- //
        void accept_(void);
        void ready_(const xtty::session::PeerId id, const bool readable, const bool failed);
        _hot void receive_(const xtty::session::PeerId id, xtty::session::LocalPeer& peer);
        // What only the user of this computer may ask; false: a message of the hub
        _cold _nodiscard bool local_(const xtty::session::PeerId id, xtty::session::LocalPeer& peer, const x::app::Value& message);
        _cold void pairing_(const xtty::session::PeerId id, xtty::session::LocalPeer& peer, const std::string& kind, const x::app::Value& message);
        _cold void share_(xtty::session::LocalPeer& peer, const std::string& kind, const x::app::Value& message);
        _cold void record_(xtty::session::LocalPeer& peer, const x::app::Value& message);
        _cold void listen_(void);
        _cold void files_(const xtty::session::DaemonOptions& options);
        _cold _nodiscard bool watchers_(const x::app::Value& message);
        void drop_(const xtty::session::PeerId id);
        void wake_(void);
    public:
        // ---------- Pre-Function -------- //
        _cold void start(void);
        // ------------ Function ---------- //
        // A client asked the daemon to stop
        _nodiscard inline bool stopping(void) const {return this->_stopping.load();};
        // No session and no client
        _nodiscard inline bool idle(void) const     {return this->_idle.load();};
        // The direct mode serves: the daemon stays
        _nodiscard inline bool listening(void) const {return this->_listening.load();};
        // ---------- Operator ------------ //
        xtty::session::Daemon& operator=(const xtty::session::Daemon& other) = delete;
        // ---------- Constructor --------- //
        // Throws when another daemon listens on `socket`
        Daemon(const std::filesystem::path& socket, xtty::session::PtyFactory factory, const xtty::session::DaemonOptions& options = {});
        Daemon(const xtty::session::Daemon& other) = delete;
        // ---------- Destructor ---------- //
        // Ends the sessions
        ~Daemon();
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Serves until asked to stop; without `keep` or the direct mode, also when nothing was left to serve for a while
_cold void run_daemon(const std::filesystem::path& socket, const xtty::session::DaemonOptions& options);

} // namespace end

#endif /* XTTY_DAEMON_H */
