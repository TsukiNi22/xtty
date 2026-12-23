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
##  @file Hub.cpp

File Description:
##  Sessions of the daemon and the peers following them
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/protocol.hpp"
#include "xtty/core/session/Hub.hpp"
#include "xtty/core/ssh/command.hpp"
#include <algorithm>
#include <optional>
#include <chrono>
#include <string>
#include <vector>

namespace xtty::session { // namespace start

static constexpr int MAX_CELLS = 1000;
static constexpr std::size_t MAX_SESSIONS = 64;

static void refuse(xtty::session::IPeer& peer, const std::string& reason)
{
    peer.control({{"t", "error"}, {"message", reason}});
}

static x::term::Size size_member(const x::app::Value& message, const x::term::Size fallback)
{
    return {
        xtty::session::number_member(message, "cols", 2, MAX_CELLS, fallback.cols),
        xtty::session::number_member(message, "rows", 1, MAX_CELLS, fallback.rows),
    };
}

xtty::session::PeerId Hub::add(std::shared_ptr<xtty::session::IPeer> peer, const xtty::session::Rights rights, std::string shared)
{
    this->_clients.emplace(++this->_last, Client{std::move(peer), rights, std::move(shared), "", 0});
    return this->_last;
}

void Hub::handle(const xtty::session::PeerId id, const x::app::Value& message)
{
    const auto it = this->_clients.find(id);

    if (it == this->_clients.end()) return;

    Client& client = it->second;
    const std::string kind = xtty::session::text_member(message, "t");
    const bool member = client.rights == xtty::session::Rights::Owner || client.rights == xtty::session::Rights::Device;

    if (kind == "attach") this->attach_(client, message);
    else if (kind == "resize") this->resize_(client, message);
    else if (kind == "detach") {
        client.session.clear();
        client.peer->control({{"t", "detached"}});
    } else if (kind == "list" && member) {
        x::app::Value list = x::app::Value::array();

        for (const xtty::session::SessionInfo& info: this->sessions())
            list.push_back({{"name", info.name}, {"title", info.title}, {"cols", info.cols}, {"rows", info.rows},
                {"created", info.created}, {"clients", info.clients}});
        client.peer->control({{"t", "sessions"}, {"list", list}});
    } else if (kind == "kill" && member) this->kill_(client, message);
    else refuse(*client.peer, "request refused: " + kind);
}

void Hub::attach_(Client& client, const x::app::Value& message)
{
    const std::string name = client.shared.empty() ? xtty::session::text_member(message, "name") : client.shared;
    const bool create = message.contains("create") && message["create"] == true;

    if (!xtty::ssh::is_session_name(name)) return refuse(*client.peer, "a session name is made of letters, digits, '-' and '_'");
    if (!this->_sessions.contains(name)) {
        const bool member = client.rights == xtty::session::Rights::Owner || client.rights == xtty::session::Rights::Device;

        if (!create || !member) return refuse(*client.peer, "no session named " + name);
        if (this->_sessions.size() >= MAX_SESSIONS) return refuse(*client.peer, "too many sessions");
        try {
            this->create_(name, client, message);
        } catch (const std::exception& e) {
            return refuse(*client.peer, e.what());
        }
    }

    Entry& entry = this->_sessions.at(name);

    client.session = name;
    client.peer->control({{"t", "attached"}, {"name", name}});
    if (client.rights != xtty::session::Rights::Watch && message.contains("cols"))
        entry.session->resize(size_member(message, {80, 24}));
    this->redraw_(client, *entry.session);
}

void Hub::create_(const std::string& name, const Client& client, const x::app::Value& message)
{
    x::term::PtyOptions options;

    // Only the owner of the account says what is run, the others get the shell
    if (client.rights == xtty::session::Rights::Owner) {
        options.program = xtty::session::text_member(message, "program");
        options.folder = xtty::session::text_member(message, "folder");
        if (message.contains("arguments") && message["arguments"].is_array()) {
            for (const x::app::Value& argument: message["arguments"])
                if (argument.is_string()) options.arguments.push_back(argument.get<std::string>());
        }
    }
    options.login = options.program.empty();
    options.size = size_member(message, {80, 24});
    options.environment["TERM"] = "xterm-256color";
    options.environment["XTTY_SESSION"] = name;

    std::shared_ptr<x::term::Session> session = std::make_shared<x::term::Session>(this->_factory());

    session->listen(this->_wake);
    session->start(options);
    this->_sessions.emplace(name, Entry{std::move(session),
        std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count(), {}, 0});
}

void Hub::redraw_(Client& client, const x::term::Session& session)
{
    const x::term::SessionOutput screen = session.attach();

    client.peer->output(screen.data);
    client.next = screen.next;
}

void Hub::kill_(Client& client, const x::app::Value& message)
{
    const auto it = this->_sessions.find(xtty::session::text_member(message, "name"));

    if (it == this->_sessions.end()) return refuse(*client.peer, "no session of this name");
    it->second.session->terminate();
    client.peer->control({{"t", "ok"}});
}

void Hub::resize_(Client& client, const x::app::Value& message)
{
    const auto it = this->_sessions.find(client.session);

    if (it == this->_sessions.end() || client.rights == xtty::session::Rights::Watch) return;
    it->second.session->resize(size_member(message, {80, 24}));
}

void Hub::input(const xtty::session::PeerId id, std::string_view bytes)
{
    const auto it = this->_clients.find(id);

    if (it == this->_clients.end() || it->second.rights == xtty::session::Rights::Watch) return;

    const auto found = this->_sessions.find(it->second.session);

    if (found == this->_sessions.end()) return;
    // A program that no longer reads its input loses what is typed, not its client
    try {
        found->second.session->write(bytes);
    } catch (const utils::exception::IException& e) {
        refuse(*it->second.peer, e.what());
    }
}

void Hub::notify_(const std::string& name, Entry& entry)
{
    const x::term::SessionOutput output = entry.session->read(entry.scanned);

    if (output.from > entry.scanned) entry.notices.reset();
    entry.scanned = output.next;
    if (output.data.empty()) return;
    for (const xtty::notify::Notice& notice: entry.notices.read(output.data, std::chrono::steady_clock::now(), this->_notifyAfter)) {
        const x::app::Value message = {
            {"t", "notify"}, {"session", name}, {"kind", std::string(xtty::notify::kind_name(notice.kind))},
            {"title", notice.title}, {"body", notice.body}, {"code", notice.code}, {"seconds", notice.seconds},
        };

        for (auto &[_, client]: this->_clients) {
            const bool member = client.rights == xtty::session::Rights::Owner || client.rights == xtty::session::Rights::Device;

            if (member || client.shared == name) client.peer->control(message);
        }
    }
}

void Hub::pump(void)
{
    for (auto it = this->_sessions.begin(); it != this->_sessions.end();) {
        x::term::Session& session = *it->second.session;
        // Read before the output, so that nothing written before the end is lost
        const std::optional<int> code = session.exitCode();
        bool pending = false;

        this->notify_(it->first, it->second);
        for (auto &[_, client]: this->_clients) {
            if (client.session != it->first) continue;
            if (client.peer->congested()) {
                pending = true;
                continue;
            }

            const x::term::SessionOutput output = session.read(client.next);

            // The oldest bytes are gone: the screen is drawn again
            if (output.from > client.next) {
                this->redraw_(client, session);
                continue;
            }
            if (!output.data.empty()) client.peer->output(output.data);
            client.next = output.next;
            if (code.has_value() && !output.closed) pending = true;
        }
        if (!code.has_value() || pending) {
            ++it;
            continue;
        }
        for (auto &[_, client]: this->_clients) {
            if (client.session != it->first) continue;
            client.peer->control({{"t", "exit"}, {"code", *code}});
            client.session.clear();
        }
        it = this->_sessions.erase(it);
    }
}

std::vector<xtty::session::SessionInfo> Hub::sessions(void) const
{
    std::vector<xtty::session::SessionInfo> list;

    for (const auto &[name, entry]: this->_sessions) {
        xtty::session::SessionInfo info;

        info.name = name;
        info.created = entry.created;
        entry.session->inspect([&info](const x::term::Vt& screen) {
            info.title = screen.title();
            info.cols = screen.size().cols;
            info.rows = screen.size().rows;
        });
        info.clients = static_cast<std::size_t>(std::ranges::count_if(this->_clients,
            [&name](const std::pair<const xtty::session::PeerId, Client>& client) {return client.second.session == name;}));
        list.push_back(std::move(info));
    }
    return list;
}

} // namespace end
