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
    #include "record.hpp"                 // xtty::session::Tape
    #include "launch.hpp"                 // xtty::session::PtyFactory
    #include "share.hpp"                  // xtty::session::ShareBook, xtty::session::Share
    #include <x/app/settings/access.hpp>  // x::app::Value
    #include <x/term/pty/Session.hpp>     // x::term::Session
    #include <string_view>                // std::string_view
    #include <filesystem>                 // std::filesystem::path
    #include <functional>                 // std::function
    #include <optional>                   // std::optional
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
// What happened, for the audit log: category, session ("" none) and who or what
using AuditSink = std::function<void(const std::string& category, const std::string& session, const std::string& message)>;

//----------------------------------------------------------------//
/* STRUCT */
// A visitor let in by a link
struct Visit {
    xtty::session::PeerId peer = 0;
    std::string session;
    bool control = false; // false: it only watches
};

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
        // ------------ Function ---------- //
        // The hub lets the peer go: a shared link revoked or its session ended
        virtual void end(_unused const std::string& reason) { /* Nothing */ };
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
            std::unique_ptr<xtty::session::Tape> transcript;
            std::unique_ptr<xtty::session::Tape> record; // asked by the user
        };
        struct Client {
            std::shared_ptr<xtty::session::IPeer> peer;
            xtty::session::Rights rights = xtty::session::Rights::Owner;
            std::string shared;     // the only session of a Watch / Share peer
            std::string session;    // attached one, "" none
            std::uint64_t next = 0; // offset of the output to send
            std::string who;        // for the audit log
        };
        std::map<std::string, Entry> _sessions;
        std::map<xtty::session::PeerId, Client> _clients;
        xtty::session::PtyFactory _factory;
        std::function<void(void)> _wake;
        xtty::session::PeerId _last = 0;
        std::chrono::seconds _notifyAfter{10};
        xtty::session::ShareBook _shares;
        xtty::session::AuditSink _audit;
        std::filesystem::path _transcripts; // folder, "" = none kept
        // ---------- Pre-Function -------- //
        _cold void attach_(Client& client, const x::app::Value& message);
        _cold void create_(const std::string& name, const Client& client, const x::app::Value& message);
        void redraw_(Client& client, const x::term::Session& session);
        void kill_(Client& client, const x::app::Value& message);
        void resize_(Client& client, const x::app::Value& message);
        // Records and tells the members what the session says
        _hot void follow_(const std::string& name, Entry& entry);
        // The members attached learn how many visitors follow the session
        void tellViewers_(const std::string& session);
        // Those who only watch take the size of the session
        void tellSize_(const std::string& session);
        _nodiscard std::size_t visitors_(const std::string& session, const xtty::session::Rights rights) const;
    public:
        // ---------- Pre-Function -------- //
        _cold _nodiscard xtty::session::PeerId add(std::shared_ptr<xtty::session::IPeer> peer, const xtty::session::Rights rights, std::string shared = "", std::string who = "local");
        void remove(const xtty::session::PeerId id);
        // The link of a session, nullopt: no such session
        _cold _nodiscard std::optional<xtty::session::Share> share(const std::string& session, const bool control);
        // Ends every link of the session and who came through them; false: nothing was shared
        _cold _nodiscard bool unshare(const std::string& session);
        // The visitor of a link, nullopt: the link does not open anything
        _cold _nodiscard std::optional<xtty::session::Visit> join(std::shared_ptr<xtty::session::IPeer> peer, std::string_view token, const std::string& who);
        // Every link with its visitors
        _cold _nodiscard x::app::Value shares(void) const;
        // false: no such session, or recorded already. Throws Write when the file cannot be made
        _cold _nodiscard bool record(const std::string& session, const std::filesystem::path& file);
        // The file of the recording ended, nullopt: none
        _cold _nodiscard std::optional<std::filesystem::path> stopRecording(const std::string& session);
        // A message of the peer; a refused one is answered {"t":"error"}
        void handle(const xtty::session::PeerId id, const x::app::Value& message);
        // Bytes typed by the peer
        _hot void input(const xtty::session::PeerId id, std::string_view bytes);
        // Sends what is new to every peer, drops the ended sessions
        _hot void pump(void);
        _nodiscard std::vector<xtty::session::SessionInfo> sessions(void) const;
        // ------------ Function ---------- //
        // A command tells its end when it ran this long, 0: never
        inline void notifyAfter(const std::chrono::seconds duration)                                                {this->_notifyAfter = duration;};
        inline void audit(xtty::session::AuditSink sink)                                                            {this->_audit = std::move(sink);};
        inline void note(const std::string& category, const std::string& session, const std::string& message) const {if (this->_audit) this->_audit(category, session, message);};
        inline void transcripts(std::filesystem::path folder)                                                       {this->_transcripts = std::move(folder);};
        _nodiscard inline bool idle(void) const                                                                     {return this->_sessions.empty() && this->_clients.empty();};
        // ---------- Constructor --------- //
        Hub(xtty::session::PtyFactory factory, std::function<void(void)> wake)
        : _factory{std::move(factory)}, _wake{std::move(wake)}
        { /* Nothing */ };
};

} // namespace end

#endif /* XTTY_HUB_H */
