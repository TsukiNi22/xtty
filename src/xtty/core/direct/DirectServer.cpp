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
##  @file DirectServer.cpp

File Description:
##  The direct mode of the daemon: TLS, pairing and the web client, without SSH
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/direct/DirectServer.hpp"
#include "xtty/core/session/protocol.hpp"
#include <x/security/crypto/bytes.hpp>
#include <x/net/socket/interfaces.hpp>
#include <x/security/tls/Context.hpp>
#include <x/net/socket/IpAddress.hpp>
#include <x/app/system.hpp>
#include <algorithm>
#include <utility>
#include <chrono>
#include <memory>
#include <string>
#include <vector>

namespace xtty::direct { // namespace start

static constexpr std::size_t CONGESTED = 1024 * 1024;
static constexpr std::size_t CHUNK = 64 * 1024;
static constexpr std::size_t MAX_VISITORS = 32;
// Devices not let in yet, from one address. A client waits on one connection at a time (its panes are opened
// one after the other, a web page has one): room for several clients sharing an address
static constexpr std::size_t MAX_WAITING_PER_ADDRESS = 8;
static constexpr std::size_t MAX_TEXT = 64;
static constexpr std::chrono::milliseconds TICK{50};
static constexpr std::chrono::seconds AUTH_TIMEOUT{30};
static constexpr std::chrono::seconds APPROVAL_TIMEOUT{60};

static void turn_away(x::net::WebSocket& socket, const std::string& reason)
{
    socket.sendText(xtty::session::control_text({{"t", "denied"}, {"reason", reason}}));
    socket.close(1008, "denied");
}

// A device of the direct mode, followed by the hub
class DirectPeer final: public xtty::session::IPeer {
    private:
        std::shared_ptr<x::net::WebSocket> _socket;
    public:
        // ---------- Pre-Function -------- //
        _hot void output(std::string_view bytes) override;
        // ------------ Function ---------- //
        void control(const x::app::Value& message) override {this->_socket->sendText(xtty::session::control_text(message));};
        _cold void end(const std::string& reason) override  {turn_away(*this->_socket, reason);};
        _nodiscard bool congested(void) const override      {return !this->_socket->isOpen() || this->_socket->pendingBytes() > CONGESTED;};
        // ---------- Constructor --------- //
        explicit DirectPeer(std::shared_ptr<x::net::WebSocket> socket): _socket{std::move(socket)} { /* Nothing */ };
};

void DirectPeer::output(std::string_view bytes)
{
    for (std::size_t at = 0; at < bytes.size(); at += CHUNK)
        this->_socket->sendBinary(bytes.substr(at, CHUNK));
}

// Bytes of the UTF-8 character which starts with `lead` (1 for a byte which starts none)
static std::size_t character_length(const unsigned char lead)
{
    if ((lead & 0xE0) == 0xC0) return 2;
    if ((lead & 0xF0) == 0xE0) return 3;
    if ((lead & 0xF8) == 0xF0) return 4;
    return 1;
}

std::string device_label(std::string_view text)
{
    std::string result;

    for (std::size_t at = 0; at < text.size();) {
        const unsigned char lead = static_cast<unsigned char>(text[at]);
        const std::string_view character = text.substr(at, character_length(lead));
        // C0, DEL and C1 (U+0080 to U+009F) are not printed
        const bool control = lead < 0x20 || lead == 0x7F
            || (lead == 0xC2 && character.size() > 1 && static_cast<unsigned char>(character[1]) < 0xA0);

        at += character.size();
        if (control) continue;
        if (result.size() + character.size() > MAX_TEXT) break; // never cut inside a character
        result += character;
    }
    return result;
}

bool has_place(std::string_view address, const std::size_t total, const std::size_t waiting)
{
    if (total >= MAX_VISITORS) return false;

    const std::optional<x::net::IpAddress> parsed = x::net::IpAddress::parse(address);

    // This computer: behind a tunnel or a reverse proxy every device comes with this one address
    if (parsed.has_value() && parsed->isLoopback()) return true;
    return waiting < MAX_WAITING_PER_ADDRESS;
}

static x::security::Certificate load_certificate(const std::filesystem::path& folder, const std::vector<std::string>& addresses)
{
    x::security::Certificate certificate(folder);
    x::security::CertificateOptions options;

    options.app = "xtty";
    options.addresses = addresses;
    certificate.load(options);
    return certificate;
}

DirectServer::DirectServer(x::net::Loop& loop, xtty::session::Hub& hub, xtty::direct::ServerConfig config, xtty::direct::Watchers watchers)
: _loop{loop}, _hub{hub}, _config{std::move(config)}, _watchers{std::move(watchers)}, _certificate{load_certificate(this->_config.data, this->addresses_())},
    _registry{this->_config.data}, _auth{"xtty", this->_code, this->_registry, this->_certificate.fingerprint(), x::security::HostPolicy{.approval = this->_config.approval}},
    _server{loop}
{
    this->_registry.load();
    // Called under the lock of the code: what is shown is built later
    this->_code.setListener([this, alive = std::weak_ptr<bool>(this->_alive)](const std::string&) {
        this->_loop.post([this, alive](void) {
            if (!alive.expired()) (void)this->_watchers(this->pairing());
        });
    });
}

DirectServer::~DirectServer()
{
    this->_alive.reset();
    this->_code.setListener(nullptr);
    this->_server.stop();
    if (this->_tick != 0) this->_loop.cancel(this->_tick);
    for (auto &[_, visitor]: this->_visitors) {
        if (visitor.timer != 0) this->_loop.cancel(visitor.timer);
        if (visitor.peer.has_value()) this->_hub.remove(*visitor.peer);
        visitor.socket->close(1001, "the direct mode stops");
    }
}

std::vector<std::string> DirectServer::addresses_(void) const
{
    if (this->_config.address != "0.0.0.0" && this->_config.address != "::") return {this->_config.address};

    const std::vector<x::net::Interface> all = x::net::interfaces();
    std::vector<std::string> addresses;

    for (const x::net::Interface& interface: x::net::lan_interfaces(all))
        addresses.push_back(interface.address.text());
    if (const std::optional<x::net::IpAddress> tailscale = x::net::tailscale_address(all)) addresses.push_back(tailscale->text());
    return addresses;
}

void DirectServer::start(void)
{
    x::net::ServerOptions options;

    options.address = this->_config.address;
    options.port = this->_config.port;
    this->_server.filter([this](const x::net::IpAddress& address) {
        const std::string text = address.text();

        return !this->_registry.addressBan(x::security::plain_address(text)).has_value();
    });
    this->_server.route("GET", "/api/info", [this](const x::net::Request&) {
        return x::net::Response::json({
            {"app", "xtty"}, {"version", this->_config.version}, {"name", x::app::host_name()},
            {"fingerprint", x::security::fingerprint_text(this->_certificate.fingerprint())},
        });
    });
    if (this->_config.files) this->_server.fallback(this->_config.files);
    this->_server.websocket("/ws",
        [this](std::shared_ptr<x::net::WebSocket> socket, const x::net::Request& request) {this->upgrade_(socket, request);},
        // A page of another site cannot open the socket with the browser of the user
        [](const x::net::Request& request) {
            const std::string_view origin = request.header("origin");

            return origin.empty() || origin == "https://" + std::string(request.header("host"));
        });
    this->_server.listen(options, std::make_shared<x::security::Context>(x::security::Context::server(this->_certificate.identity())));
    this->_tick = this->_loop.every(TICK, [this](void) {this->tick_();});
}

void DirectServer::tick_(void)
{
    (void)this->_code.refresh();
    // A device that was too slow to read gets the rest of the output
    if (std::ranges::any_of(this->_visitors, [](const std::pair<const std::uint64_t, Visitor>& entry) {return entry.second.peer.has_value();}))
        this->_hub.pump();
}

void DirectServer::upgrade_(const std::shared_ptr<x::net::WebSocket>& socket, const x::net::Request& request)
{
    const std::string peer = request.peer.text();
    const std::string address{x::security::plain_address(peer)};
    const std::ptrdiff_t waiting = std::ranges::count_if(this->_visitors, [&address](const std::pair<const std::uint64_t, Visitor>& entry) {
        return entry.second.state != State::Open && entry.second.attempt.address == address;
    });

    if (!has_place(address, this->_visitors.size(), static_cast<std::size_t>(waiting))) {
        socket->close(1013, "too many devices");
        return;
    }

    const std::uint64_t id = ++this->_last;
    const std::weak_ptr<bool> alive = this->_alive;
    Visitor& visitor = this->_visitors[id];

    visitor.socket = socket;
    visitor.attempt.address = address;
    visitor.timer = this->_loop.after(AUTH_TIMEOUT, [this, id](void) {this->timeout_(id);});
    socket->onText([this, id, alive](std::string_view text) {
        if (!alive.expired()) this->text_(id, text);
    });
    socket->onBinary([this, id, alive](std::string_view bytes) {
        if (alive.expired()) return;

        const auto it = this->_visitors.find(id);

        if (it != this->_visitors.end() && it->second.peer.has_value()) this->_hub.input(*it->second.peer, bytes);
    });
    // Posted: the socket is not let go from inside its own callback
    socket->onClose([this, id, alive](void) {
        if (alive.expired()) return;
        this->_loop.post([this, id, alive](void) {
            if (!alive.expired()) this->closed_(id);
        });
    });
}

void DirectServer::text_(const std::uint64_t id, std::string_view text)
{
    const auto it = this->_visitors.find(id);
    const std::optional<x::app::Value> message = xtty::session::parse_control(text);

    if (it == this->_visitors.end() || !message.has_value()) return;

    Visitor& visitor = it->second;
    const std::string kind = xtty::session::text_member(*message, "t");

    try {
        if (visitor.state == State::Open) {
            if (visitor.peer.has_value()) this->_hub.handle(*visitor.peer, *message);
        } else if (visitor.state == State::Hello && kind == "hello") {
            this->hello_(id, visitor, *message);
        } else if (visitor.state == State::Hello && kind == "share") {
            this->share_(visitor, *message);
        } else if (visitor.state == State::Auth && kind == "auth") {
            this->authenticate_(id, visitor, *message);
        }
    } catch (const std::exception& e) {
        this->deny_(visitor, e.what());
    }
}

void DirectServer::hello_(const std::uint64_t id, Visitor& visitor, const x::app::Value& message)
{
    visitor.attempt.device = xtty::direct::device_label(xtty::session::text_member(message, "device"));

    if (const std::optional<std::string> reason = this->_auth.refusal(visitor.attempt.address, visitor.attempt.device))
        return this->deny_(visitor, *reason);

    visitor.attempt.clientNonce = x::security::from_base64(xtty::session::text_member(message, "nonce")).value_or(x::security::Bytes{});
    if (visitor.attempt.clientNonce.size() < 16) return this->deny_(visitor, "not a client of this version");
    visitor.attempt.serverNonce = x::security::HostAuth::nonce();
    visitor.name = xtty::direct::device_label(xtty::session::text_member(message, "name"));
    visitor.kind = xtty::direct::device_label(xtty::session::text_member(message, "kind"));
    visitor.os = xtty::direct::device_label(xtty::session::text_member(message, "os"));

    x::app::Value challenge = this->_auth.challenge(visitor.attempt, 1);

    challenge["t"] = "challenge";
    challenge["host"] = x::app::host_name();
    challenge["version"] = this->_config.version;
    challenge["visitor"] = id;
    visitor.state = State::Auth;
    visitor.socket->sendText(xtty::session::control_text(challenge));
}

void DirectServer::share_(Visitor& visitor, const x::app::Value& message)
{
    if (const std::optional<std::string> reason = this->_auth.refusal(visitor.attempt.address, ""))
        return this->deny_(visitor, *reason);

    const std::optional<xtty::session::Visit> visit = this->_hub.join(std::make_shared<xtty::direct::DirectPeer>(visitor.socket),
        xtty::session::text_member(message, "token"), visitor.attempt.address);

    if (!visit.has_value()) return this->deny_(visitor, "this link is not valid anymore");
    visitor.peer = visit->peer;
    visitor.state = State::Open;
    this->_loop.cancel(visitor.timer);
    visitor.timer = 0;
    visitor.socket->sendText(xtty::session::control_text({
        {"t", "welcome"}, {"share", {{"session", visit->session}, {"control", visit->control}}},
        {"host", x::app::host_name()}, {"version", this->_config.version},
    }));
}

void DirectServer::authenticate_(const std::uint64_t id, Visitor& visitor, const x::app::Value& message)
{
    visitor.decision = this->_auth.verify(visitor.attempt, message);
    if (!visitor.decision.accepted) return this->deny_(visitor, visitor.decision.reason);
    if (!this->_auth.needsApproval(visitor.decision)) return this->welcome_(visitor, false);

    const x::app::Value request = {
        {"t", "approval"}, {"id", id}, {"name", visitor.name}, {"kind", visitor.kind},
        {"os", visitor.os}, {"address", visitor.attempt.address},
    };

    if (!this->_watchers(request))
        return this->deny_(visitor, "run `xtty pair` on the host to approve this device, then connect again");
    visitor.state = State::Pending;
    visitor.socket->sendText(xtty::session::control_text({{"t", "pending"}}));
    this->_loop.cancel(visitor.timer);
    visitor.timer = this->_loop.after(APPROVAL_TIMEOUT, [this, id](void) {this->timeout_(id);});
}

void DirectServer::welcome_(Visitor& visitor, const bool trust)
{
    x::security::Device device = this->_registry.find(visitor.attempt.device).value_or(x::security::Device{});

    device.name = visitor.name;
    device.kind = visitor.kind;
    device.os = visitor.os;
    device.address = visitor.attempt.address;

    const x::app::Value record = this->_auth.admit(visitor.decision, device);

    if (trust) this->_registry.setTrusted(device.id, true);
    visitor.device = device.id;
    visitor.state = State::Open;
    this->_loop.cancel(visitor.timer);
    visitor.timer = 0;
    visitor.socket->sendText(xtty::session::control_text({
        {"t", "welcome"}, {"proof", visitor.decision.proof}, {"device", record},
        {"host", x::app::host_name()}, {"version", this->_config.version},
    }));
    visitor.peer = this->_hub.add(std::make_shared<xtty::direct::DirectPeer>(visitor.socket), xtty::session::Rights::Device, "",
        visitor.name + " (" + visitor.attempt.address + ")");
    this->_hub.note("device", "", visitor.name + " (" + visitor.attempt.address + ") connected");
}

void DirectServer::deny_(Visitor& visitor, const std::string& reason)
{
    if (visitor.peer.has_value()) this->_hub.remove(*visitor.peer);
    visitor.peer.reset();
    visitor.state = State::Denied;
    this->_hub.note("device", "", visitor.attempt.address + " refused: " + reason);
    turn_away(*visitor.socket, reason);
}

void DirectServer::timeout_(const std::uint64_t id)
{
    const auto it = this->_visitors.find(id);

    if (it == this->_visitors.end() || it->second.state == State::Open) return;
    it->second.timer = 0;
    this->deny_(it->second, it->second.state == State::Pending ? "not approved in time" : "too slow to authenticate");
}

void DirectServer::closed_(const std::uint64_t id)
{
    const auto it = this->_visitors.find(id);

    if (it == this->_visitors.end()) return;
    if (it->second.timer != 0) this->_loop.cancel(it->second.timer);
    if (it->second.peer.has_value()) this->_hub.remove(*it->second.peer);
    this->_visitors.erase(it);
}

void DirectServer::approve(const std::uint64_t id, const bool yes, const bool trust)
{
    const auto it = this->_visitors.find(id);

    if (it == this->_visitors.end() || it->second.state != State::Pending) return;
    if (!yes) return this->deny_(it->second, "refused on the host");
    try {
        this->welcome_(it->second, trust);
    } catch (const std::exception& e) {
        this->deny_(it->second, e.what());
    }
}

std::vector<std::string> DirectServer::hosts_(void) const
{
    const std::uint16_t port = this->_server.port();
    std::vector<std::string> hosts;

    for (const std::string& address: this->addresses_())
        hosts.push_back((address.find(':') != std::string::npos ? "[" + address + "]" : address) + ":" + std::to_string(port));
    return hosts;
}

x::app::Value DirectServer::pairing(void) const
{
    const std::string code = this->_code.display();
    std::string plain = code;
    x::app::Value urls = x::app::Value::array();
    std::string link;

    std::erase(plain, '-');
    for (const std::string& host: this->hosts_()) {
        urls.push_back("https://" + host);
        if (link.empty()) link = "xtty://" + host + "?fp=" + x::security::fingerprint_text(this->_certificate.fingerprint()) + "&code=" + plain;
    }
    return {
        {"t", "pair"}, {"enabled", true}, {"code", code}, {"left", this->_code.secondsLeft()}, {"port", this->_server.port()}, {"urls", urls}, {"link", link},
        {"fingerprint", x::security::fingerprint_text(this->_certificate.fingerprint())},
        {"short", x::security::fingerprint_short(this->_certificate.fingerprint())},
    };
}

x::app::Value DirectServer::link(const std::string& token) const
{
    x::app::Value urls = x::app::Value::array();

    // After the #: the token is not part of any request, it stays out of the logs
    for (const std::string& host: this->hosts_())
        urls.push_back("https://" + host + "/#share=" + token);
    return {{"t", "share"}, {"urls", urls}, {"short", x::security::fingerprint_short(this->_certificate.fingerprint())}};
}

x::app::Value DirectServer::devices(void) const
{
    x::app::Value devices = x::app::Value::array();
    x::app::Value addresses = x::app::Value::array();

    for (const x::security::Device& device: this->_registry.devices())
        devices.push_back({
            {"id", device.id}, {"name", device.name}, {"kind", device.kind}, {"os", device.os}, {"address", device.address},
            {"trusted", device.trusted}, {"banned", device.banned}, {"seen", device.seen},
        });
    for (const x::security::AddressBan& ban: this->_registry.addresses())
        addresses.push_back({{"address", ban.address}, {"reason", ban.reason}, {"until", ban.until}});
    return {{"t", "devices"}, {"devices", devices}, {"addresses", addresses}};
}

bool DirectServer::act(std::string_view action, const std::string& device)
{
    // An address is unbanned by itself, it is not a device
    if (action == "unban" && this->_registry.addressBan(device).has_value()) {
        this->_registry.unbanAddress(device);
        return true;
    }
    if (!this->_registry.find(device).has_value()) return false;
    if (action == "trust") this->_registry.setTrusted(device, true);
    else if (action == "untrust") this->_registry.setTrusted(device, false);
    else if (action == "ban") this->_registry.ban(device, "banned on the host");
    else if (action == "unban") this->_registry.unban(device);
    else if (action == "remove") this->_registry.remove(device);
    else return false;
    this->_hub.note("device", "", std::string(action) + " " + device);
    // What was taken back ends now, not at the next connection
    if (action == "ban" || action == "remove") {
        for (auto &[_, visitor]: this->_visitors) {
            if (visitor.device == device) this->deny_(visitor, "this device was removed on the host");
        }
    }
    return true;
}

} // namespace end
