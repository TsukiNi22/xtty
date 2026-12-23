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
##  @file launch.hpp

File Description:
##  Process and terminal behind a pane, from a host of the book
\**************************************************************/

#ifndef XTTY_LAUNCH_H
    #define XTTY_LAUNCH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "../ssh/command.hpp"     // xtty::ssh::SshOptions, Lookup
    #include <x/term/pty/Session.hpp> // x::term::Session, IPty, PtyOptions
    #include <functional>             // std::function
    #include <memory>                 // std::shared_ptr, std::unique_ptr

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
// A terminal not started yet
using PtyFactory = std::function<std::unique_ptr<x::term::IPty>(void)>;
// A terminal on the session of this name, in the daemon of this computer
using DurableFactory = std::function<std::unique_ptr<x::term::IPty>(const std::string&)>;
// A terminal on the session of this name, in the daemon of a direct host
using DirectFactory = std::function<std::unique_ptr<x::term::IPty>(const xtty::host::Host&, const std::string&)>;
// A started session for this host
using Launcher = std::function<std::shared_ptr<x::term::Session>(const xtty::host::Host&, const xtty::ssh::SshOptions&, const x::term::Size)>;

//----------------------------------------------------------------//
/* PROTOTYPE */
// The shell of this computer, or ssh to the host. Throws InvalidArgument on a direct host
_nodiscard x::term::PtyOptions launch_options(const xtty::host::Host& host, const xtty::ssh::Lookup& lookup, const xtty::ssh::SshOptions& options, const x::term::Size size);
// durable: for the persistent shells of this computer, empty: they end with their pane; direct: for the direct hosts, empty: refused
_nodiscard xtty::session::Launcher process_launcher(xtty::ssh::Lookup lookup, xtty::session::PtyFactory factory = {}, xtty::session::DurableFactory durable = {}, xtty::session::DirectFactory direct = {});

} // namespace end

#endif /* XTTY_LAUNCH_H */
