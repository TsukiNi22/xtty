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
##  Actions of the window on the focused pane: files, snippets, history search, tunnel
\**************************************************************/

#include "xtty/core/transfer/forward.hpp"
#include "xtty/core/session/history.hpp"
#include "xtty/ui/gui/MainWindow.hpp"
#include "xtty/ui/gui/FilePanel.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/basics.hpp>
#include <x/term/vt/encode.hpp>
#include <QInputDialog>
#include <QStringList>
#include <QScrollBar>
#include <algorithm>
#include <QLineEdit>
#include <optional>
#include <string>
#include <vector>

namespace xtty::gui { // namespace start

void MainWindow::files_(void)
{
    const xtty::session::Pane* pane = this->_panes.find(this->_focused);

    if (pane == nullptr) return;
    try {
        xtty::gui::FilePanel* panel = new xtty::gui::FilePanel(this->_context, this->_texts, pane->host, this);
        panel->setAttribute(Qt::WA_DeleteOnClose);
        panel->show();
    } catch (const std::exception& error) {
        x::ui::show_toast(this, error.what(), x::ui::Tone::Danger, 8000);
    }
}

// Typed into the pane without Enter: the user reads it before it runs
void MainWindow::insert_(void)
{
    const xtty::session::Pane* pane = this->_panes.find(this->_focused);

    if (pane == nullptr || !pane->session) return;
    if (this->_context.snippets().snippets().empty()) {
        x::ui::show_toast(this, x::ui::translate(this->_texts, "snippets.empty"));
        return;
    }

    QStringList names;
    for (const xtty::snippet::Snippet& snippet: this->_context.snippets().snippets())
        names.append(QString::fromStdString(snippet.name));

    bool accepted = false;
    const QString name = QInputDialog::getItem(this, "xtty", x::ui::translate(this->_texts, "snippets.title"), names, 0, false, &accepted);
    if (!accepted) return;

    const std::optional<xtty::snippet::Snippet> snippet = this->_context.snippets().find(name.toStdString());
    if (!snippet.has_value()) return;

    xtty::snippet::Values values;
    for (const xtty::snippet::Variable& variable: xtty::snippet::variables_of(snippet->command)) {
        const QString value = QInputDialog::getText(this, "xtty", QString::fromStdString(this->_texts.get("snippets.value", {{"name", variable.name}})),
            QLineEdit::Normal, QString::fromStdString(variable.fallback), &accepted);
        if (!accepted) return;
        values[variable.name] = value.toStdString();
    }

    const std::optional<std::string> command = xtty::snippet::expand(snippet->command, values);
    // The pane may have closed while the questions were open
    pane = this->_panes.find(this->_focused);
    if (!command.has_value() || pane == nullptr || !pane->session) return;

    std::string bytes;
    pane->session->inspect([&](const x::term::Vt& screen) {bytes = x::term::encode_paste(*command, screen.modes());});
    pane->session->write(bytes);
}

void MainWindow::search_(void)
{
    bool accepted = false;
    const QString typed = QInputDialog::getText(this, "xtty", x::ui::translate(this->_texts, "search.title"), QLineEdit::Normal,
        QString::fromStdString(this->_query), &accepted);
    const std::string query = typed.toStdString();
    const auto it = this->_widgets.find(this->_focused);

    if (!accepted || query.empty() || it == this->_widgets.end()) return;
    // The same words again: the match above the last one
    if (query != this->_query || this->_focused != this->_searched) this->_match.reset();
    this->_query = query;
    this->_searched = this->_focused;

    const x::term::Vt& screen = it->second->vt();
    this->_match = xtty::history::find_row(screen, query, this->_match.value_or(xtty::history::row_count(screen)));
    if (!this->_match.has_value()) {
        x::ui::show_toast(this, QString::fromStdString(this->_texts.get("search.none", {{"query", query}})));
        return;
    }
    it->second->verticalScrollBar()->setValue(static_cast<int>(screen.history() - xtty::history::scroll_to(screen, *this->_match)));
    x::ui::show_toast(this, QString::fromStdString(xtty::history::row_text(screen, *this->_match)));
}

void MainWindow::tunnel_(void)
{
    const xtty::session::Pane* pane = this->_panes.find(this->_focused);

    if (pane == nullptr) return;

    const xtty::host::Host host = pane->host;
    // An imported host has its forwardings in the configuration of ssh
    if (host.transport != xtty::host::Transport::Ssh || (host.forwards.empty() && host.source != xtty::host::Source::SshConfig)) {
        x::ui::show_toast(this, x::ui::translate(this->_texts, "tunnel.none"));
        return;
    }

    const bool exposed = std::ranges::any_of(host.forwards, [](const std::string& text) {
        const std::optional<xtty::transfer::Forward> forward = xtty::transfer::parse_forward(text);
        return forward.has_value() && xtty::transfer::is_exposed(*forward);
    });
    if (exposed && !x::ui::confirm(this, this->_texts, "xtty", x::ui::translate(this->_texts, "tunnel.exposed"), true)) return;

    xtty::ssh::SshOptions options;
    options.forwardsOnly = true;
    this->open(host, options);
}

} // namespace end
