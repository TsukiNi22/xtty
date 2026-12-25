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
##  @file tools.cpp

File Description:
##  Commands of the terminal interface on the focused pane: files, snippets, history search, tunnel
\**************************************************************/

#include "xtty/core/transfer/forward.hpp"
#include "xtty/core/session/history.hpp"
#include "xtty/core/reason.hpp"
#include "xtty/ui/tty/App.hpp"
#include <algorithm>
#include <optional>
#include <memory>
#include <string>

namespace xtty::tty { // namespace start

void App::files_(void)
{
    const xtty::session::Pane* found = this->_panes.find(this->_workspace.focused());

    if (found == nullptr) return;
    try {
        this->_files = std::make_unique<xtty::tty::FileBrowser>(this->_context, this->_texts, found->host, [this](void) {this->_loop.redraw();});
    } catch (const std::exception& error) {
        this->report_(xtty::reason(error));
    }
}

void App::search_(void)
{
    this->_confirm = xtty::tty::App::Confirm::Search;
    this->_dialog = x::term::Dialog::input(this->_texts.get("search.title"), this->_query);
}

void App::find_(const std::string& query)
{
    const xtty::layout::PaneId pane = this->_workspace.focused();
    const xtty::session::Pane* found = this->_panes.find(pane);

    if (query.empty() || found == nullptr || !found->session) return;
    // The same words again: the match above the last one
    if (query != this->_query || pane != this->_searched) this->_match.reset();
    this->_query = query;
    this->_searched = pane;
    found->session->inspect([this, pane](const x::term::Vt& screen) {
        const std::size_t from = this->_match.value_or(xtty::history::row_count(screen));

        this->_match = xtty::history::find_row(screen, this->_query, from);
        if (this->_match.has_value()) this->_scroll[pane] = xtty::history::scroll_to(screen, *this->_match);
    });
    if (!this->_match.has_value()) this->report_(this->_texts.get("search.none", {{"query", query}}));
}

void App::drawMatch_(x::term::Grid& grid, const x::term::Rect& area, const x::term::Vt& screen, const std::size_t scroll)
{
    const std::size_t history = screen.history();
    const std::size_t first = history - std::min(scroll, history);

    if (*this->_match < first || *this->_match >= xtty::history::row_count(screen)) return;
    if (*this->_match - first >= static_cast<std::size_t>(std::max(area.h, 0))) return;
    (void)grid.text(area.x, area.y + static_cast<int>(*this->_match - first), xtty::history::row_text(screen, *this->_match), this->_theme.selected(), area.w);
}

void App::tunnel_(void)
{
    const xtty::session::Pane* found = this->_panes.find(this->_workspace.focused());

    if (found == nullptr) return;

    const xtty::host::Host& host = found->host;
    // An imported host has its forwardings in the configuration of ssh
    if (host.transport != xtty::host::Transport::Ssh || (host.forwards.empty() && host.source != xtty::host::Source::SshConfig)) {
        this->report_(this->_texts.get("tunnel.none"));
        return;
    }

    const bool exposed = std::ranges::any_of(host.forwards, [](const std::string& text) {
        const std::optional<xtty::transfer::Forward> forward = xtty::transfer::parse_forward(text);
        return forward.has_value() && xtty::transfer::is_exposed(*forward);
    });

    this->_tunnel = host;
    if (!exposed) {
        this->openTunnel_();
        return;
    }
    this->_confirm = xtty::tty::App::Confirm::Tunnel;
    this->_dialog = x::term::Dialog::confirm(this->_texts.get("tunnel.exposed"), host.forwards);
}

void App::openTunnel_(void)
{
    xtty::ssh::SshOptions options;

    if (!this->_tunnel.has_value()) return;
    options.forwardsOnly = true;
    this->_split.reset();
    this->open(*this->_tunnel, options);
    this->_tunnel.reset();
}

} // namespace end
