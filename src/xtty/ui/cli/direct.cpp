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
##  @file direct.cpp

File Description:
##  Commands of the direct mode: turning it on, pairing, devices, login to a host, shell integration
\**************************************************************/

#define _Arguments
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/notify/NoticeReader.hpp"
#include "xtty/core/direct/DirectLink.hpp"
#include "xtty/core/session/protocol.hpp"
#include "xtty/core/session/link.hpp"
#include "xtty/platform/console.hpp"
#include "xtty/ui/cli/commands.hpp"
#include <x/security/pairing/KnownHosts.hpp>
#include <x/security/pairing/Qr.hpp>
#include <iostream>
#include <string>

namespace xtty::cli { // namespace start

static constexpr std::chrono::milliseconds PAIR_POLL{200};

static int failed(const std::string& reason)
{
    std::cerr << "xtty: " << reason << std::endl;
    return 1;
}

// Sends one request to the daemon and gives its answer, nullopt (and said why) without one
static std::optional<x::app::Value> ask_daemon(xtty::session::DaemonLink& link, const x::app::Value& message)
{
    const std::optional<x::app::Value> answer = link.request(message);

    if (!answer.has_value()) {
        std::cerr << "xtty: the daemon did not answer" << std::endl;
        return std::nullopt;
    }
    if (xtty::session::text_member(*answer, "t") == "error") {
        std::cerr << "xtty: " << xtty::session::text_member(*answer, "message") << std::endl;
        return std::nullopt;
    }
    return answer;
}

// The daemon reads the settings again and listens, or stops to
static int apply_direct(const xtty::context::Context& context, const bool enable)
{
    const std::unique_ptr<xtty::session::DaemonLink> link = xtty::session::reach_daemon(xtty::session::daemon_socket(context.paths()), enable);

    if (link == nullptr) return enable ? failed("the daemon did not start") : 0;

    const std::optional<x::app::Value> answer = ask_daemon(*link, {{"t", "direct"}});

    if (!answer.has_value()) return 1;
    if (enable && !answer->value("enabled", false)) return failed("the direct mode did not start: " + xtty::session::text_member(*answer, "error"));
    return 0;
}

static int enable_direct(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string where = context.settings().directAddress + ":" + std::to_string(context.settings().directPort);

    if (!context.settings().direct
        && !xtty::cli::confirmed(request, "Let paired devices open a shell on this computer? It listens on " + where + " until `xtty direct off`."))
        return 1;
    context.settings().direct = true;
    context.saveSettings();
    return apply_direct(context, true);
}

int direct_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string action = request.word(1);

    if (action == "on") {
        const int code = enable_direct(context, request);

        if (code == 0) std::cout << "direct mode on: `xtty pair` shows the code of a new device" << std::endl;
        return code;
    }
    if (action == "off") {
        context.settings().direct = false;
        context.saveSettings();

        const int code = apply_direct(context, false);

        if (code == 0) std::cout << "direct mode off" << std::endl;
        return code;
    }
    if (action == "status" || action.empty()) {
        const bool running = xtty::session::reach_daemon(xtty::session::daemon_socket(context.paths()), false) != nullptr;

        std::cout << "direct mode: " << (context.settings().direct ? "on" : "off") << std::endl;
        std::cout << "listens on: " << context.settings().directAddress << ":" << context.settings().directPort << std::endl;
        std::cout << "approval: " << context.settings().directApproval << std::endl;
        std::cout << "daemon: " << (running ? "running" : "not running") << std::endl;
        return 0;
    }
    return xtty::cli::usage_error("xtty direct on|off|status");
}

// The code to type, the addresses and the QR code of the link
static void show_pairing(const x::app::Value& pairing)
{
    const std::optional<x::security::Qr> qr = x::security::Qr::encode(xtty::session::text_member(pairing, "link"));

    if (qr.has_value()) std::cout << qr->terminal();
    std::cout << "code: " << xtty::session::text_member(pairing, "code") << std::endl;
    std::cout << "fingerprint: " << xtty::session::text_member(pairing, "short") << std::endl;
    if (pairing.contains("urls"))
        for (const x::app::Value& url: pairing.at("urls"))
            if (url.is_string()) std::cout << "open: " << url.get<std::string>() << std::endl;
    std::cout << "waiting for devices (ctrl+c stops)" << std::endl;
}

// A device waits at the door: y lets it in once, t also trusts it
static void ask_approval(xtty::session::DaemonLink& link, const x::app::Value& message)
{
    std::string answer;

    std::cout << "approve " << xtty::session::text_member(message, "name") << " (" << xtty::session::text_member(message, "kind")
        << ", " << xtty::session::text_member(message, "os") << ", " << xtty::session::text_member(message, "address")
        << ")? [y/t(rust)/N] " << std::flush;
    if (!std::getline(std::cin, answer)) answer.clear();
    link.send({{"t", "approve"}, {"id", message.value("id", 0)}, {"yes", answer == "y" || answer == "t"}, {"trust", answer == "t"}});
}

int pair_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    if (!context.settings().direct) {
        if (const int code = enable_direct(context, request); code != 0) return code;
    }

    const std::unique_ptr<xtty::session::DaemonLink> link = xtty::session::reach_daemon(xtty::session::daemon_socket(context.paths()), true);

    if (link == nullptr) return failed("the daemon did not start");

    const std::optional<x::app::Value> pairing = ask_daemon(*link, {{"t", "pair"}});

    if (!pairing.has_value()) return 1;
    show_pairing(*pairing);
    while (!link->closed()) {
        const std::optional<xtty::session::Frame> frame = link->receive(PAIR_POLL);

        if (!frame.has_value() || frame->type != xtty::session::FrameType::Control) continue;

        const std::optional<x::app::Value> message = xtty::session::parse_control(frame->payload);

        if (!message.has_value()) continue;
        // A used or expired code is replaced
        if (xtty::session::text_member(*message, "t") == "pair") show_pairing(*message);
        else if (xtty::session::text_member(*message, "t") == "approval") ask_approval(*link, *message);
    }
    return 0;
}

static void list_devices(const x::app::Value& answer)
{
    for (const x::app::Value& device: answer.at("devices")) {
        std::string state = device.value("banned", false) ? "banned" : device.value("trusted", false) ? "trusted" : "known";

        std::cout << xtty::session::text_member(device, "id") << "  " << state << "  " << xtty::session::text_member(device, "name")
            << " (" << xtty::session::text_member(device, "kind") << ", " << xtty::session::text_member(device, "address") << ")" << std::endl;
    }
    for (const x::app::Value& ban: answer.at("addresses"))
        std::cout << xtty::session::text_member(ban, "address") << "  banned address  " << xtty::session::text_member(ban, "reason") << std::endl;
}

int devices_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string action = request.word(1);
    const std::string id = request.word(2);
    const bool change = action == "trust" || action == "untrust" || action == "ban" || action == "unban" || action == "remove";

    if (!action.empty() && (!change || id.empty())) return xtty::cli::usage_error("xtty devices [trust|untrust|ban|unban|remove <id>]");
    if ((action == "ban" || action == "remove") && !xtty::cli::confirmed(request, "End the access of the device " + id + "?")) return 1;

    const std::unique_ptr<xtty::session::DaemonLink> link = xtty::session::reach_daemon(xtty::session::daemon_socket(context.paths()), false);

    if (link == nullptr) return failed("the daemon is not running (xtty direct on)");
    if (change) {
        const std::optional<x::app::Value> done = ask_daemon(*link, {{"t", "device"}, {"action", action}, {"id", id}});

        return done.has_value() ? 0 : 1;
    }

    const std::optional<x::app::Value> answer = ask_daemon(*link, {{"t", "devices"}});

    if (!answer.has_value() || !answer->contains("devices") || !answer->contains("addresses")) return 1;
    list_devices(*answer);
    return 0;
}

// A direct host of the book, or an address typed by hand
static std::optional<xtty::host::Host> direct_host(const xtty::context::Context& context, const std::string& target)
{
    const std::optional<xtty::host::Host> known = context.hosts().find(target);

    if (known.has_value() && known->transport != xtty::host::Transport::Direct) return std::nullopt;
    return xtty::cli::host_named(context, target);
}

int login_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string name = request.word(1);

    if (name.empty()) return xtty::cli::usage_error("xtty login <host|address[:port]>");

    const std::optional<xtty::host::Host> host = direct_host(context, name);

    if (!host.has_value()) return failed(name + " is not a direct host (xtty host add <name> <address> --direct)");

    const std::optional<std::string> code = xtty::platform::read_secret("Pairing code: ");

    if (!code.has_value() || code->empty()) return 1;

    const xtty::direct::Target target = xtty::direct::target_of(*host, context.knownHosts());
    xtty::direct::DirectLink link;

    link.open(target, *code);
    std::cout << "paired with " << target.address << ":" << target.port << std::endl;
    return 0;
}

int logout_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string name = request.word(1);

    if (name.empty()) return xtty::cli::usage_error("xtty logout <host|address[:port]>");

    const std::optional<xtty::host::Host> host = direct_host(context, name);

    if (!host.has_value()) return failed(name + " is not a direct host");
    if (!xtty::cli::confirmed(request, "Forget the certificate and the secret of " + name + "?")) return 1;

    const xtty::direct::Target target = xtty::direct::target_of(*host, context.knownHosts());
    x::security::KnownHosts(target.known).forget(x::security::KnownHosts::key(target.address, target.port));
    return 0;
}

int shell_integration_command(xtty::context::Context&, const xtty::cli::Request& request)
{
    const std::optional<std::string_view> script = xtty::notify::shell_integration(request.word(1));

    if (!script.has_value()) return xtty::cli::usage_error("xtty shell-integration bash|zsh|fish");
    std::cout << *script;
    return 0;
}

} // namespace end
