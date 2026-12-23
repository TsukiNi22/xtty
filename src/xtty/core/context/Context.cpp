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
##  @file Context.cpp

File Description:
##  Folders, settings and hosts of the user
\**************************************************************/

#include "xtty/core/session/DaemonPty.hpp"
#include "xtty/core/context/Context.hpp"
#include <x/term/pty/Pty.hpp>
#include <filesystem>

namespace xtty::context { // namespace start

Context::Context()
: _paths{"xtty"}, _vault{this->_paths.data() / "vault.json"}, _storage{this->_paths.data() / "hosts.json", this->_vault}, _hosts{this->_storage},
    _snippetFile{this->_paths.data() / "snippets.json"}, _snippets{this->_snippetFile}
{ /* Nothing */ }

void Context::load(void)
{
    this->_settings = xtty::settings::load_settings(this->settingsFile());
    this->_snippets.load();
    if (!this->locked()) this->_hosts.load();
}

bool Context::unlock(std::string_view password)
{
    if (!this->_vault.open(password)) return false;
    this->_hosts.load();
    return true;
}

xtty::session::Launcher Context::launcher(void) const
{
    const std::filesystem::path socket = xtty::session::daemon_socket(this->_paths);

    return xtty::session::process_launcher(this->lookup(), {}, [socket](const std::string& name) -> std::unique_ptr<x::term::IPty> {
        return std::make_unique<xtty::session::DaemonPty>(socket, name);
    });
}

xtty::ssh::Lookup Context::lookup(void) const
{
    return [this](std::string_view name) {return this->_hosts.find(name);};
}

} // namespace end
