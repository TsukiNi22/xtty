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
##  @file Hub.hpp

File Description:
##  Sessions of the daemon and the peers following them
\**************************************************************/

#ifndef XTTY_HUB_H
    #define XTTY_HUB_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>            // _cold, _hot, _nodiscard
    #include "../notify/NoticeReader.hpp" // xtty::notify::NoticeReader
    #include "launch.hpp"                 // xtty::session::PtyFactory
    #include <x/app/settings/access.hpp>  // x::app::Value
    #include <x/term/pty/Session.hpp>     // x::term::Session
    #include <string_view>                // std::string_view
    #include <functional>                 // std::function
    #include <cstdint>                    // std::uint64_t
    #include <chrono>                     // std::chrono::seconds
    #include <memory>                     // std::shared_ptr
    #include <string>                     // std::string
    #include <vector>                     // std::vector
    #include <map>                        // std::map

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using PeerId = std::uint64_t;

//----------------------------------------------------------------//
/* ENUM */
// What a peer may do
enum class Rights {
    Owner,  // the local socket: everything, chooses the program of a new session
    Device, // a trusted device of the direct mode: sessions with the shell of the user
    Watch,  // a shared session, read only
    Share,  // a shared session, with input
};

//----------------------------------------------------------------//
/* CLASS */
// Where the hub sends to one client. Never blocks
class IPeer {
    public:
        // ---------- Pre-Function -------- //
        virtual void control(const x::app::Value& message) = 0;
        virtual void output(std::string_view bytes) = 0;
        // Too much waiting to be sent: the hub keeps the output for later
        _nodiscard virtual bool congested(void) const = 0;
        // ---------- Operator ------------ //
        IPeer& operator=(const IPeer& other) = delete;
        IPeer& operator=(IPeer&& other) = delete;
        // ---------- Constructor --------- //
        IPeer() = default;
        IPeer(const IPeer& other) = delete;
        IPeer(IPeer&& other) = delete;
        // ---------- Destructor ---------- //
        virtual ~IPeer() = default;
};

//----------------------------------------------------------------//
/* STRUCT */
struct SessionInfo {
    std::string name;
    std::string title; // set by the program, "" none
    int cols = 0;
    int rows = 0;
    std::int64_t created = 0; // seconds since the epoch
    std::size_t clients = 0;
};

//----------------------------------------------------------------//
/* CLASS */
// Not thread safe: every call from one thread; `wake` alone is called from the threads of the sessions
class Hub {
    private:
        struct Entry {
            std::shared_ptr<x::term::Session> session;
            std::int64_t created = 0;
            xtty::notify::NoticeReader notices;
            std::uint64_t scanned = 0; // offset of the output read for the notices
        };
        struct Client {
            std::shared_ptr<xtty::session::IPeer> peer;
            xtty::session::Rights rights = xtty::session::Rights::Owner;
            std::string shared;     // the only session of a Watch / Share peer
            std::string session;    // attached one, "" none
            std::uint64_t next = 0; // offset of the output to send
        };
        std::map<std::string, Entry> _sessions;
        std::map<xtty::session::PeerId, Client> _clients;
        xtty::session::PtyFactory _factory;
        std::function<void(void)> _wake;
        xtty::session::PeerId _last = 0;
        std::chrono::seconds _notifyAfter{10};
        // ---------- Pre-Function -------- //
        _cold void attach_(Client& client, const x::app::Value& message);
        _cold void create_(const std::string& name, const Client& client, const x::app::Value& message);
        void redraw_(Client& client, const x::term::Session& session);
        void kill_(Client& client, const x::app::Value& message);
        void resize_(Client& client, const x::app::Value& message);
        // Tells the members what the session says
        _hot void notify_(const std::string& name, Entry& entry);
    public:
        // ---------- Pre-Function -------- //
        _cold _nodiscard xtty::session::PeerId add(std::shared_ptr<xtty::session::IPeer> peer, const xtty::session::Rights rights, std::string shared = "");
        // A message of the peer; a refused one is answered {"t":"error"}
        void handle(const xtty::session::PeerId id, const x::app::Value& message);
        // Bytes typed by the peer
        _hot void input(const xtty::session::PeerId id, std::string_view bytes);
        // Sends what is new to every peer, drops the ended sessions
        _hot void pump(void);
        _nodiscard std::vector<xtty::session::SessionInfo> sessions(void) const;
        // ------------ Function ---------- //
        // A command tells its end when it ran this long, 0: never
        inline void notifyAfter(const std::chrono::seconds duration) {this->_notifyAfter = duration;};
        inline void remove(const xtty::session::PeerId id)           {this->_clients.erase(id);};
        _nodiscard inline bool idle(void) const                      {return this->_sessions.empty() && this->_clients.empty();};
        // ---------- Constructor --------- //
        Hub(xtty::session::PtyFactory factory, std::function<void(void)> wake)
        : _factory{std::move(factory)}, _wake{std::move(wake)}
        { /* Nothing */ };
};

} // namespace end

#endif /* XTTY_HUB_H */
