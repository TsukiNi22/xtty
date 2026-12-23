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

#include "xtty/core/context/Context.hpp"
#include <filesystem>

namespace xtty::context { // namespace start

Context::Context()
: _paths{"xtty"}, _storage{this->_paths.data() / "hosts.json"}, _hosts{this->_storage}
{ /* Nothing */ }

void Context::load(void)
{
    this->_settings = xtty::settings::load_settings(this->settingsFile());
    this->_hosts.load();
}

xtty::ssh::Lookup Context::lookup(void) const
{
    return [this](std::string_view name) {return this->_hosts.find(name);};
}

} // namespace end
