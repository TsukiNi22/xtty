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
##  @file Panes.cpp

File Description:
##  Panes: open, reconnect, close, title
\**************************************************************/

#include "xtty/core/session/Panes.hpp"
#include <utility>
#include <memory>
#include <string>

namespace xtty::session { // namespace start

Panes::Panes(xtty::session::Launcher launcher)
: _launcher{std::move(launcher)}
{ /* Nothing */ }

std::shared_ptr<x::term::Session> Panes::open(const xtty::layout::PaneId pane, const xtty::host::Host& host, const x::term::Size size, const xtty::ssh::SshOptions& options)
{
    std::shared_ptr<x::term::Session> session = this->_launcher(host, options, size);

    this->_panes.insert_or_assign(pane, xtty::session::Pane{host, options, session});
    return session;
}

std::shared_ptr<x::term::Session> Panes::reopen(const xtty::layout::PaneId pane, const x::term::Size size)
{
    const auto it = this->_panes.find(pane);

    if (it == this->_panes.end()) return nullptr;

    const xtty::session::Pane old = it->second;
    return this->open(pane, old.host, size, old.options);
}

bool Panes::close(const xtty::layout::PaneId pane)
{
    const auto it = this->_panes.find(pane);

    if (it == this->_panes.end()) return false;
    if (it->second.session) it->second.session->terminate();
    this->_panes.erase(it);
    return true;
}

const xtty::session::Pane* Panes::find(const xtty::layout::PaneId pane) const
{
    const auto it = this->_panes.find(pane);

    return it == this->_panes.end() ? nullptr : &it->second;
}

std::string Panes::title(const xtty::layout::PaneId pane) const
{
    const xtty::session::Pane* found = this->find(pane);
    std::string title;

    if (found == nullptr) return title;
    if (found->session) found->session->inspect([&title](const x::term::Vt& screen) {title = screen.title();});
    return title.empty() ? found->host.name : title;
}

} // namespace end
