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
##  @file ssh_config.hpp

File Description:
##  Import of the hosts of an OpenSSH client configuration
\**************************************************************/

#ifndef XTTY_SSH_CONFIG_H
    #define XTTY_SSH_CONFIG_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _cold, _nodiscard
    #include "Host.hpp"        // xtty::host::Host
    #include <filesystem>      // std::filesystem::path
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xtty::host { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct SshImport {
    std::vector<xtty::host::Host> hosts;
    std::vector<std::string> notes; // what was skipped and why
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/*
 * The hosts named by the `Host` lines, patterns excluded, `Include` followed. Read only: ssh reads its own
 * configuration again when an imported host is connected, only the name is given to it
*/
_nodiscard xtty::host::SshImport read_ssh_config(const std::filesystem::path& file);

} // namespace end

#endif /* XTTY_SSH_CONFIG_H */
