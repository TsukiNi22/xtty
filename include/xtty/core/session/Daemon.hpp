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
    #include "Hub.hpp"                         // xtty::session::Hub
    #include <x/net/loop/Loop.hpp>             // x::net::Loop
    #include <filesystem>                      // std::filesystem::path
    #include <atomic>                          // std::atomic
    #include <memory>                          // std::shared_ptr
    #include <map>                             // std::map

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class LocalPeer;

// Hub and peers are only touched on the thread of the loop
class Daemon {
    private:
        x::net::Loop _loop;
        xtty::platform::LocalListener _listener;
        std::atomic<bool> _pumping = false;
        std::atomic<bool> _stopping = false;
        std::atomic<bool> _idle = true;
        xtty::session::Hub _hub;
        std::map<xtty::session::PeerId, std::shared_ptr<xtty::session::LocalPeer>> _peers;
        // ---------- Pre-Function -------- //
        void accept_(void);
        void ready_(const xtty::session::PeerId id, const bool readable, const bool failed);
        _hot void receive_(const xtty::session::PeerId id, xtty::session::LocalPeer& peer);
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
        // ---------- Operator ------------ //
        xtty::session::Daemon& operator=(const xtty::session::Daemon& other) = delete;
        // ---------- Constructor --------- //
        // Throws when another daemon listens on `socket`
        Daemon(const std::filesystem::path& socket, xtty::session::PtyFactory factory);
        Daemon(const xtty::session::Daemon& other) = delete;
        // ---------- Destructor ---------- //
        // Ends the sessions
        ~Daemon();
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Serves until asked to stop; without `keep`, also when nothing was left to serve for a while
_cold void run_daemon(const std::filesystem::path& socket, const bool keep);

} // namespace end

#endif /* XTTY_DAEMON_H */
