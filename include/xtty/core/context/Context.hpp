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
##  @file Context.hpp

File Description:
##  What every front-end starts from: folders, settings and hosts of the user
\**************************************************************/

#ifndef XTTY_CONTEXT_H
    #define XTTY_CONTEXT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../settings/Settings.hpp" // xtty::settings::Settings
    #include "../transfer/Browser.hpp"  // xtty::transfer::Browser
    #include "../snippet/Snippet.hpp"   // xtty::snippet::SnippetStore
    #include "../session/viewers.hpp"   // xtty::session::ViewerBoard
    #include "../host/HostStore.hpp"    // xtty::host::HostStore, FileStorage
    #include "../session/launch.hpp"    // xtty::session::Launcher
    #include "../vault/Vault.hpp"       // xtty::vault::Vault
    #include "../ssh/command.hpp"       // xtty::ssh::Lookup
    #include <x/app/paths/Paths.hpp>    // x::app::Paths
    #include <string_view>              // std::string_view
    #include <filesystem>               // std::filesystem::path
    #include <functional>               // std::function
    #include <memory>                   // std::unique_ptr

namespace xtty::context { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class Context {
    private:
        x::app::Paths _paths;
        xtty::vault::Vault _vault;
        xtty::vault::BookStorage _storage;
        xtty::host::HostStore _hosts;
        xtty::host::FileStorage _snippetFile;
        xtty::snippet::SnippetStore _snippets;
        xtty::settings::Settings _settings;
        std::shared_ptr<xtty::session::ViewerBoard> _viewers = std::make_shared<xtty::session::ViewerBoard>(); // shared with the reading threads
    public:
        // ---------- Pre-Function -------- //
        // Settings and hosts; a damaged file throws, nothing is overwritten
        void load(void);
        // false: wrong password; the address book is then loaded
        _cold _nodiscard bool unlock(std::string_view password);
        // Stays valid as long as this context
        _nodiscard xtty::ssh::Lookup lookup(void) const;
        // Starts the programs of the panes: ssh, the shell, or a session of the daemon
        _cold _nodiscard xtty::session::Launcher launcher(void) const;
        // ------------ Function ---------- //
        // The files of this host through sftp; changed is called from the thread of the actions
        _cold _nodiscard inline std::unique_ptr<xtty::transfer::Browser> browser(const xtty::host::Host& host, std::function<void(void)> changed = nullptr) const {return std::make_unique<xtty::transfer::Browser>(xtty::ssh::sftp_arguments(host, this->lookup()), xtty::transfer::process_sftp(), std::move(changed));};
        inline void saveSettings(void) const                                                                                                                      {xtty::settings::save_settings(this->settingsFile(), this->_settings);};
        _nodiscard inline std::filesystem::path settingsFile(void) const                                                                                          {return this->_paths.config() / "settings.toml";};
        _nodiscard inline std::filesystem::path hostsFile(void) const                                                                                             {return this->_paths.data() / "hosts.json";};
        _nodiscard inline const x::app::Paths& paths(void) const                                                                                                  {return this->_paths;};
        _nodiscard inline xtty::host::HostStore& hosts(void)                                                                                                      {return this->_hosts;};
        _nodiscard inline const xtty::host::HostStore& hosts(void) const                                                                                          {return this->_hosts;};
        _nodiscard inline xtty::settings::Settings& settings(void)                                                                                                {return this->_settings;};
        _nodiscard inline xtty::snippet::SnippetStore& snippets(void)                                                                                             {return this->_snippets;};
        _nodiscard inline xtty::vault::Vault& vault(void)                                                                                                         {return this->_vault;};
        _nodiscard inline const xtty::session::ViewerBoard& viewers(void) const                                                                                   {return *this->_viewers;};
        // The address book waits for the password of the vault
        _nodiscard inline bool locked(void) const                     {return this->_vault.exists() && !this->_vault.unlocked();};
        _nodiscard inline std::filesystem::path vaultFile(void) const {return this->_paths.data() / "vault.json";};
        // What this device keeps of the direct hosts it paired with
        _nodiscard inline std::filesystem::path knownHosts(void) const {return this->_paths.data() / "known.json";};
        // ---------- Constructor --------- //
        Context();
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The folder of the keys and of the configuration of OpenSSH, only ever read
_nodiscard inline std::filesystem::path ssh_folder(void) {return x::app::home_folder() / ".ssh";};
// Where the files taken from a host go
_nodiscard inline std::filesystem::path download_folder(void) {return x::app::home_folder() / "Downloads";};

} // namespace end

#endif /* XTTY_CONTEXT_H */
