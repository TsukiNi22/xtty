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
##  @file Daemon.cpp

File Description:
##  The daemon: keeps the sessions alive and serves the local socket
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/protocol.hpp"
#include "xtty/core/session/Daemon.hpp"
#include "xtty/core/ssh/command.hpp"
#include "xtty/platform/process.hpp"
#include <x/term/pty/Pty.hpp>
#include <algorithm>
#include <iostream>
#include <chrono>
#include <string>
#include <memory>

namespace xtty::session { // namespace start

static constexpr std::size_t CONGESTED = 1024 * 1024;
static constexpr std::size_t CHUNK = 64 * 1024;
static constexpr std::chrono::milliseconds STEP{500};
static constexpr std::chrono::seconds IDLE_END{30};

// A client of the local socket
class LocalPeer final: public xtty::session::IPeer {
    private:
        xtty::platform::LocalStream _stream;
        x::net::Loop& _loop;
        bool _broken = false;
        void send_(const std::string& frame);
    public:
        xtty::session::FrameReader reader;
        // ---------- Pre-Function -------- //
        _hot void output(std::string_view bytes) override;
        void writable(void);
        // ------------ Function ---------- //
        void control(const x::app::Value& message) override         {this->send_(xtty::session::encode_control(message));};
        _nodiscard bool congested(void) const override              {return this->_broken || this->_stream.pending() > CONGESTED;};
        _nodiscard inline bool broken(void) const                   {return this->_broken;};
        _nodiscard inline xtty::platform::LocalStream& stream(void) {return this->_stream;};
        // ---------- Constructor --------- //
        LocalPeer(xtty::platform::LocalStream stream, x::net::Loop& loop)
        : _stream{std::move(stream)}, _loop{loop}
        { /* Nothing */ };
};

static void fail(xtty::session::LocalPeer& peer, const std::string& message)
{
    peer.control({{"t", "error"}, {"message", message}});
}

void LocalPeer::send_(const std::string& frame)
{
    if (this->_broken) return;
    this->_broken = !this->_stream.send(frame);
    if (!this->_broken && this->_stream.pending() > 0) this->_loop.wantWrite(this->_stream.fd(), true);
}

void LocalPeer::output(std::string_view bytes)
{
    for (std::size_t at = 0; at < bytes.size(); at += CHUNK)
        this->send_(xtty::session::encode_frame(xtty::session::FrameType::Data, bytes.substr(at, CHUNK)));
}

void LocalPeer::writable(void)
{
    if (this->_broken) return;
    this->_broken = !this->_stream.flush();
    if (this->_stream.pending() == 0) this->_loop.wantWrite(this->_stream.fd(), false);
}

Daemon::Daemon(const std::filesystem::path& socket, xtty::session::PtyFactory factory, const xtty::session::DaemonOptions& options)
: _listener{socket}, _hub{std::move(factory), [this](void) {this->wake_();}}, _source{options.direct}
{
    this->_hub.notifyAfter(options.notifyAfter);
    if (!options.data.empty()) this->files_(options);
}

// The audit log, the folders of the recordings and what is too old in them
void Daemon::files_(const xtty::session::DaemonOptions& options)
{
    const std::filesystem::path transcripts = options.data / "transcripts";

    this->_recordings = options.data / "recordings";
    this->_log = std::make_unique<x::app::AuditLog>(options.data / "audit");
    this->_hub.audit([log = this->_log.get()](const std::string& category, const std::string& session, const std::string& message) {
        // A full disk must not end the sessions
        try {
            (void)log->write(x::app::Level::Info, category, session, message);
        } catch (const std::exception& e) {
            std::cerr << "xtty: audit log: " << e.what() << std::endl;
        }
    });
    (void)xtty::session::prune_casts(transcripts, options.transcriptDays, std::filesystem::file_time_type::clock::now());
    if (options.transcripts) this->_hub.transcripts(transcripts);
}

Daemon::~Daemon()
{
    this->_loop.stop();
}

void Daemon::start(void)
{
    this->_loop.watch(this->_listener.fd(), [this](const x::net::Ready&) {this->accept_();});
    this->listen_();
    this->_loop.start();
}

// Ends the direct mode and starts it again as the settings ask it: the sessions stay
void Daemon::listen_(void)
{
    this->_direct.reset();
    this->_listening.store(false);
    this->_directError.clear();
    try {
        std::optional<xtty::direct::ServerConfig> config = this->_source ? this->_source() : std::nullopt;

        if (!config.has_value()) return;
        this->_direct = std::make_unique<xtty::direct::DirectServer>(this->_loop, this->_hub, std::move(*config),
            [this](const x::app::Value& message) {return this->watchers_(message);});
        this->_direct->start();
        this->_listening.store(true);
    } catch (const std::exception& e) {
        this->_direct.reset();
        this->_directError = e.what();
    }
}

bool Daemon::watchers_(const x::app::Value& message)
{
    bool shown = false;

    for (const xtty::session::PeerId id: this->_watching) {
        const auto it = this->_peers.find(id);

        if (it == this->_peers.end()) continue;
        it->second->control(message);
        shown = true;
    }
    return shown;
}

bool Daemon::local_(const xtty::session::PeerId id, xtty::session::LocalPeer& peer, const x::app::Value& message)
{
    const std::string kind = xtty::session::text_member(message, "t");

    if (kind == "stop") {
        peer.control({{"t", "ok"}});
        this->_stopping.store(true);
    } else if (kind == "direct") {
        this->listen_();
        peer.control({{"t", "direct"}, {"enabled", this->_direct != nullptr}, {"error", this->_directError}});
    } else if (kind == "share" || kind == "unshare" || kind == "shares") this->share_(peer, kind, message);
    else if (kind == "record") this->record_(peer, message);
    else if (kind == "pair" || kind == "devices" || kind == "device" || kind == "approve") this->pairing_(id, peer, kind, message);
    else return false;
    return true;
}

// The direct mode serves the devices and the links
void Daemon::pairing_(const xtty::session::PeerId id, xtty::session::LocalPeer& peer, const std::string& kind, const x::app::Value& message)
{
    if (this->_direct == nullptr) return fail(peer, this->_directError.empty() ? std::string("the direct mode is off") : this->_directError);
    if (kind == "pair") {
        this->_watching.insert(id);
        peer.control(this->_direct->pairing());
    } else if (kind == "devices") {
        peer.control(this->_direct->devices());
    } else if (kind == "device") {
        if (!this->_direct->act(xtty::session::text_member(message, "action"), xtty::session::text_member(message, "id")))
            return fail(peer, "no such device");
        peer.control({{"t", "ok"}});
    } else {
        const bool yes = message.value("yes", false);
        const bool trust = message.value("trust", false);

        this->_direct->approve(static_cast<std::uint64_t>(xtty::session::number_member(message, "id", 1, 1'000'000'000, 0)), yes, trust);
    }
}

void Daemon::share_(xtty::session::LocalPeer& peer, const std::string& kind, const x::app::Value& message)
{
    const std::string name = xtty::session::text_member(message, "name");

    if (kind == "shares") return peer.control({{"t", "shares"}, {"list", this->_hub.shares()}});
    if (kind == "unshare") {
        if (!this->_hub.unshare(name)) return fail(peer, "this session is not shared");
        return peer.control({{"t", "ok"}});
    }
    // A link without a server to open it would be a promise not kept
    if (this->_direct == nullptr)
        return fail(peer, this->_directError.empty() ? std::string("a link needs the direct mode: xtty direct on") : this->_directError);

    const std::optional<xtty::session::Share> share = this->_hub.share(name, message.value("control", false));

    if (!share.has_value()) return fail(peer, "no session named " + name);

    x::app::Value answer = this->_direct->link(share->token);

    answer["control"] = share->control;
    peer.control(answer);
}

void Daemon::record_(xtty::session::LocalPeer& peer, const x::app::Value& message)
{
    const std::string name = xtty::session::text_member(message, "name");

    if (message.value("stop", false)) {
        const std::optional<std::filesystem::path> file = this->_hub.stopRecording(name);

        if (!file.has_value()) return fail(peer, "this session is not recorded");
        return peer.control({{"t", "record"}, {"file", file->string()}, {"stopped", true}});
    }

    std::filesystem::path file = xtty::session::text_member(message, "file");

    if (!xtty::ssh::is_session_name(name)) return fail(peer, "no session of this name");
    if (file.empty() && this->_recordings.empty()) return fail(peer, "no folder for the recordings");
    if (file.empty()) file = xtty::session::cast_file(this->_recordings, name);
    try {
        if (!this->_hub.record(name, file)) return fail(peer, "no session named " + name + ", or recorded already");
    } catch (const std::exception& e) {
        return fail(peer, e.what());
    }
    peer.control({{"t", "record"}, {"file", file.string()}});
}

// Called from the threads of the sessions: many outputs make one pump
void Daemon::wake_(void)
{
    if (this->_pumping.exchange(true)) return;
    this->_loop.post([this](void) {
        this->_pumping.store(false);
        this->_hub.pump();
        this->_idle.store(this->_hub.idle());
    });
}

void Daemon::accept_(void)
{
    std::optional<xtty::platform::LocalStream> stream = this->_listener.accept();

    if (!stream.has_value()) return;

    const int fd = stream->fd();
    std::shared_ptr<xtty::session::LocalPeer> peer = std::make_shared<xtty::session::LocalPeer>(std::move(*stream), this->_loop);
    const xtty::session::PeerId id = this->_hub.add(peer, xtty::session::Rights::Owner);

    this->_peers.emplace(id, std::move(peer));
    this->_idle.store(false);
    this->_loop.watch(fd, [this, id](const x::net::Ready& ready) {this->ready_(id, ready.readable, ready.failed);});
}

void Daemon::ready_(const xtty::session::PeerId id, const bool readable, const bool failed)
{
    const auto it = this->_peers.find(id);

    if (it == this->_peers.end()) return;

    const std::shared_ptr<xtty::session::LocalPeer> peer = it->second;

    peer->writable();
    // What was sent before the hang up is still read
    if (readable || failed) this->receive_(id, *peer);
    if (peer->broken() || failed) this->drop_(id);
    else if (!peer->congested()) this->_hub.pump();
}

void Daemon::receive_(const xtty::session::PeerId id, xtty::session::LocalPeer& peer)
{
    std::string bytes;
    const bool open = peer.stream().receive(bytes, std::chrono::milliseconds(0));

    peer.reader.feed(bytes);
    try {
        while (const std::optional<xtty::session::Frame> frame = peer.reader.next()) {
            if (frame->type == xtty::session::FrameType::Data) {
                this->_hub.input(id, frame->payload);
                continue;
            }

            const std::optional<x::app::Value> message = xtty::session::parse_control(frame->payload);

            if (!message.has_value()) continue;
            if (!this->local_(id, peer, *message)) this->_hub.handle(id, *message);
        }
    } catch (const std::exception&) {
        this->drop_(id);
        return;
    }
    if (!open) this->drop_(id);
}

void Daemon::drop_(const xtty::session::PeerId id)
{
    const auto it = this->_peers.find(id);

    if (it == this->_peers.end()) return;

    const std::shared_ptr<xtty::session::LocalPeer> peer = it->second;
    const int fd = peer->stream().fd();

    this->_hub.remove(id);
    this->_watching.erase(id);
    this->_peers.erase(it);
    // Posted: the callback that is running is the one being removed; the peer keeps the fd open until then
    this->_loop.post([this, peer, fd](void) {this->_loop.unwatch(fd);});
    this->_idle.store(this->_hub.idle());
}

void run_daemon(const std::filesystem::path& socket, const xtty::session::DaemonOptions& options)
{
    xtty::platform::catch_stop();

    xtty::session::Daemon daemon(socket, [](void) -> std::unique_ptr<x::term::IPty> {return std::make_unique<x::term::Pty>();}, options);
    std::chrono::milliseconds idle{0};

    daemon.start();
    while (!xtty::platform::wait_stop(STEP) && !daemon.stopping()) {
        idle = daemon.idle() && !daemon.listening() ? idle + STEP : std::chrono::milliseconds(0);
        if (!options.keep && idle >= IDLE_END) break;
    }
}

} // namespace end
