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
##  @file launch.cpp

File Description:
##  Options of the pseudo terminal of a host and its start
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/launch.hpp"
#include <x/term/pty/Pty.hpp>
#include <utility>
#include <memory>

namespace xtty::session { // namespace start

x::term::PtyOptions launch_options(const xtty::host::Host& host, const xtty::ssh::Lookup& lookup, const xtty::ssh::SshOptions& options, const x::term::Size size)
{
    x::term::PtyOptions pty;

    pty.size = size;
    pty.environment["TERM"] = "xterm-256color";
    switch (host.transport) {
        case xtty::host::Transport::Local: {
            const std::string& command = options.command.empty() ? host.command : options.command;
            if (command.empty()) break;
            #if defined(_WIN32)
                pty.arguments = {"/c", command};
            #else
                pty.arguments = {"-c", command};
            #endif
            break;
        }
        case xtty::host::Transport::Ssh:
            pty.program = "ssh";
            pty.arguments = xtty::ssh::ssh_arguments(host, lookup, options);
            break;
        case xtty::host::Transport::Direct:
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no process for the direct host " + host.name);
    }
    return pty;
}

xtty::session::Launcher process_launcher(xtty::ssh::Lookup lookup, xtty::session::PtyFactory factory, xtty::session::DurableFactory durable)
{
    if (!factory) factory = [](void) -> std::unique_ptr<x::term::IPty> {return std::make_unique<x::term::Pty>();};

    return [lookup = std::move(lookup), factory = std::move(factory), durable = std::move(durable)]
        (const xtty::host::Host& host, const xtty::ssh::SshOptions& options, const x::term::Size size) {
            const x::term::PtyOptions pty = xtty::session::launch_options(host, lookup, options, size);
            const bool kept = durable && host.transport == xtty::host::Transport::Local && host.persist == xtty::host::Persist::Auto;
            std::shared_ptr<x::term::Session> session = std::make_shared<x::term::Session>(kept ? durable(options.session) : factory());

            session->start(pty);
            return session;
        };
}

} // namespace end
