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
##  @file commands.hpp

File Description:
##  Commands of the command line
\**************************************************************/

#ifndef XTTY_CLI_COMMANDS_H
    #define XTTY_CLI_COMMANDS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Arguments
    #define _Attribute
    #include <utils/utils.hpp>            // _nodiscard
    #include "../../core/ssh/command.hpp" // xtty::ssh::SshOptions
    #include "Request.hpp"                // xtty::cli::Request
    #include <string_view>                // std::string_view
    #include <optional>                   // std::optional
    #include <string>                     // std::string

namespace xtty::cli { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// The program: parses the command line and runs what it asks. Returns the exit code
_nodiscard int run(const int argc, char** argv);
// Each command returns its exit code: 0 done, 1 failed, 2 wrong use
_nodiscard int host_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int import_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int keys_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int doctor_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int connect_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int attach_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int sessions_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int kill_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int share_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int unshare_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int shares_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int record_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int recordings_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int replay_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int audit_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int status_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int wake_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int daemon_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int vault_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int sftp_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int tunnel_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int snippet_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int direct_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int pair_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int devices_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int login_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int logout_command(xtty::context::Context& context, const xtty::cli::Request& request);
_nodiscard int shell_integration_command(xtty::context::Context& context, const xtty::cli::Request& request);
// The host of the book, else a destination typed by hand (not saved); nullopt: neither
_nodiscard std::optional<xtty::host::Host> host_named(const xtty::context::Context& context, const std::string& target);
// A question answered y or n on the terminal; --yes answers it
_nodiscard bool confirmed(const xtty::cli::Request& request, std::string_view question);
// Asks the password of a locked vault; false: still locked
_nodiscard bool unlock_book(xtty::context::Context& context);
// The interface asked, or the one that fits
_nodiscard int open_interface(xtty::context::Context& context, const xtty::cli::Request& request, const std::optional<xtty::host::Host>& host, const xtty::ssh::SshOptions& options = {});
// Writes how to use a command and returns 2
_nodiscard int usage_error(std::string_view usage);

} // namespace end

#endif /* XTTY_CLI_COMMANDS_H */
