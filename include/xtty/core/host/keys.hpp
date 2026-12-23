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
##  @file keys.hpp

File Description:
##  The SSH keys already there: files of ~/.ssh and ssh-agent, read in place, never copied
\**************************************************************/

#ifndef XTTY_KEYS_H
    #define XTTY_KEYS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _cold, _nodiscard
    #include <filesystem>      // std::filesystem::path
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xtty::host { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Key {
    std::filesystem::path file; // the private key, "" for a key of the agent only
    std::string type;           // "ssh-ed25519", "sk-ssh-ed25519@openssh.com"...
    std::string comment;
    bool hardware = false; // FIDO2: needs its security key
    bool agent = false;    // loaded in ssh-agent
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The key pairs of a folder, found by their .pub file
_nodiscard std::vector<xtty::host::Key> scan_keys(const std::filesystem::path& folder);
// The output of `ssh-add -L`
_nodiscard std::vector<xtty::host::Key> parse_agent(std::string_view output);
// Keys of the folder, the ones of the agent marked or added
_nodiscard std::vector<xtty::host::Key> list_keys(const std::filesystem::path& folder, std::string_view agentOutput);

} // namespace end

#endif /* XTTY_KEYS_H */
