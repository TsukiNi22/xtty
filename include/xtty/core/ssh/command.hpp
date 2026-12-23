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
##  @file command.hpp

File Description:
##  The command line of OpenSSH reaching a host: configuration, agent, FIDO2 and known hosts stay its job
\**************************************************************/

#ifndef XTTY_SSH_COMMAND_H
    #define XTTY_SSH_COMMAND_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>         // _cold, _nodiscard
    #include "../host/HostStore.hpp"   // xtty::host::Host
    #include <functional>              // std::function
    #include <optional>                // std::optional
    #include <string>                  // std::string
    #include <vector>                  // std::vector

namespace xtty::ssh { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// Gives a host of the book by its name, to resolve the jump hosts
using Lookup = std::function<std::optional<xtty::host::Host>(std::string_view)>;

struct SshOptions {
    std::string session = "main"; // name of the durable session, when the host asks for one
    std::string command;          // run instead of the shell of the host
    bool forwardsOnly = false;    // no terminal: only the forwardings
    bool piped = false;           // the output of the command is read: no terminal asked
    std::string identity;         // used instead of the one of the host
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The arguments of ssh. Throws InvalidArgument on a host or a forwarding ssh must not get
_nodiscard std::vector<std::string> ssh_arguments(const xtty::host::Host& host, const xtty::ssh::Lookup& lookup, const xtty::ssh::SshOptions& options = {});
// The arguments of sftp reading its batch on its input; ask: a password may be typed on the terminal
_nodiscard std::vector<std::string> sftp_arguments(const xtty::host::Host& host, const xtty::ssh::Lookup& lookup, const bool ask = false);
// The script run on the server of a durable session: xtty, else tmux, else the shell
_nodiscard std::string durable_command(std::string_view session);
// A session name usable in a shell command and as a file name
_nodiscard bool is_session_name(std::string_view name);
// One word of a POSIX shell
_nodiscard std::string shell_quote(std::string_view word);

} // namespace end

#endif /* XTTY_SSH_COMMAND_H */
