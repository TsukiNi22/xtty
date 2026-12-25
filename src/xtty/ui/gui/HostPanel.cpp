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
##  @file HostPanel.cpp

File Description:
##  Host list of the window and its actions
\**************************************************************/

#include "xtty/core/host/ssh_config.hpp"
#include "xtty/ui/gui/HostPanel.hpp"
#include "xtty/core/reason.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/basics.hpp>
#include <QInputDialog>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <optional>
#include <utility>
#include <chrono>
#include <string>
#include <vector>
#include <QMenu>

namespace xtty::gui { // namespace start

HostPanel::HostPanel(xtty::context::Context& context, const x::design::Texts& texts, std::function<void(const xtty::host::Host&)> open, QWidget* parent)
: QWidget{parent}, _context{context}, _texts{texts}, _open{std::move(open)}
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    QHBoxLayout* actions = new QHBoxLayout();
    QPushButton* add = x::ui::make_button(x::ui::translate(texts, "hint.add"), x::ui::ButtonKind::Normal, std::nullopt, this);
    QPushButton* remove = x::ui::make_button(x::ui::translate(texts, "hint.remove"), x::ui::ButtonKind::Normal, std::nullopt, this);
    QPushButton* import = x::ui::make_button(x::ui::translate(texts, "hint.import"), x::ui::ButtonKind::Normal, std::nullopt, this);
    QPushButton* status = x::ui::make_button(x::ui::translate(texts, "hint.status"), x::ui::ButtonKind::Normal, std::nullopt, this);

    this->_filter = new QLineEdit(this);
    this->_filter->setPlaceholderText(x::ui::translate(texts, "hosts.filter"));
    this->_filter->setAccessibleName(x::ui::translate(texts, "hosts.filter"));
    this->_list = new QListWidget(this);
    this->_list->setAccessibleName(x::ui::translate(texts, "hosts.title"));
    actions->addWidget(add);
    actions->addWidget(remove);
    actions->addWidget(import);
    actions->addWidget(status);
    layout->addWidget(this->_filter);
    layout->addWidget(this->_list, 1);
    layout->addLayout(actions);

    QObject::connect(this->_filter, &QLineEdit::textChanged, this, [this](const QString&) {this->refresh();});
    QObject::connect(this->_filter, &QLineEdit::returnPressed, this, [this](void) {
        if (const std::optional<xtty::host::Host> host = this->selected()) this->_open(*host);
    });
    QObject::connect(this->_list, &QListWidget::itemActivated, this, [this](QListWidgetItem*) {
        if (const std::optional<xtty::host::Host> host = this->selected()) this->_open(*host);
    });
    QObject::connect(add, &QPushButton::clicked, this, [this](void) {this->add_();});
    QObject::connect(remove, &QPushButton::clicked, this, [this](void) {this->remove_();});
    QObject::connect(import, &QPushButton::clicked, this, [this](void) {this->import_();});
    QObject::connect(status, &QPushButton::clicked, this, [this](void) {this->check_();});
    this->_list->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(this->_list, &QListWidget::customContextMenuRequested, this, [this](const QPoint& at) {this->menu_(at);});
    this->refresh();
}

void HostPanel::refresh(void)
{
    const std::string query = this->_filter->text().toStdString();

    this->_shown = this->_context.hosts().search(query);
    if (query.empty()) {
        xtty::host::Host local;
        local.name = this->_texts.get("hosts.local");
        local.transport = xtty::host::Transport::Local;
        this->_shown.insert(this->_shown.begin(), local);
    }

    this->_list->clear();
    for (const xtty::host::Host& host: this->_shown) {
        QString label = QString::fromStdString(host.name);
        if (host.transport != xtty::host::Transport::Local)
            label += "  -  " + QString::fromStdString(xtty::host::destination_text(host));
        const auto reach = this->_reach.find(host.name);
        if (reach != this->_reach.end() && reach->second != xtty::host::Reach::Unknown)
            label += "  -  " + QString::fromStdString(std::string(xtty::host::reach_name(reach->second)));
        this->_list->addItem(label);
    }
    if (!this->_shown.empty()) this->_list->setCurrentRow(0);
}

std::optional<xtty::host::Host> HostPanel::selected(void) const
{
    const int row = this->_list->currentRow();

    if (row < 0 || static_cast<std::size_t>(row) >= this->_shown.size()) return std::nullopt;
    return this->_shown[static_cast<std::size_t>(row)];
}

void HostPanel::focusFilter(void)
{
    this->_filter->setFocus();
    this->_filter->selectAll();
}

void HostPanel::add_(void)
{
    bool accepted = false;
    const QString line = QInputDialog::getText(this, x::ui::translate(this->_texts, "hosts.title"),
        x::ui::translate(this->_texts, "hosts.add"), QLineEdit::Normal, "", &accepted);

    if (!accepted) return;

    const std::string text = line.trimmed().toStdString();
    const std::size_t space = text.find(' ');
    xtty::host::Host host;
    try {
        if (space == std::string::npos || !xtty::host::parse_destination(std::string_view(text).substr(space + 1), host)) {
            x::ui::show_toast(this->window(), x::ui::translate(this->_texts, "hosts.invalid"), x::ui::Tone::Danger);
            return;
        }
        host.name = text.substr(0, space);
        host.persist = this->_context.settings().persist ? xtty::host::Persist::Auto : xtty::host::Persist::None;
        this->_context.hosts().put(host);
    } catch (const std::exception& error) {
        x::ui::show_toast(this->window(), QString::fromStdString(xtty::reason(error)), x::ui::Tone::Danger);
    }
    this->refresh();
}

void HostPanel::remove_(void)
{
    const std::optional<xtty::host::Host> host = this->selected();

    if (!host.has_value() || host->transport == xtty::host::Transport::Local) return;
    if (!x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "hint.remove"),
            QString::fromStdString(this->_texts.get("hosts.remove", {{"name", host->name}})), true))
        return;
    try {
        (void)this->_context.hosts().remove(host->name);
    } catch (const std::exception& error) {
        x::ui::show_toast(this->window(), QString::fromStdString(xtty::reason(error)), x::ui::Tone::Danger);
    }
    this->refresh();
}

void HostPanel::import_(void)
{
    try {
        const xtty::host::SshImport import = xtty::host::read_ssh_config(xtty::context::ssh_folder() / "config");
        const std::string count = std::to_string(this->_context.hosts().import(import.hosts));
        x::ui::show_toast(this->window(), QString::fromStdString(this->_texts.get("hosts.imported", {{"count", count}})));
    } catch (const std::exception& error) {
        x::ui::show_toast(this->window(), QString::fromStdString(xtty::reason(error)), x::ui::Tone::Danger);
    }
    this->refresh();
}

// Off the interface: a host which does not answer takes the whole timeout
void HostPanel::check_(void)
{
    const std::vector<xtty::host::Host> hosts = this->_shown;

    this->_check = std::jthread([this, hosts](void) {
        const std::vector<xtty::host::Reach> answers = xtty::host::reach_all(hosts, std::chrono::seconds(2));

        QMetaObject::invokeMethod(this, [this, hosts, answers](void) {
            for (std::size_t i = 0; i < hosts.size() && i < answers.size(); ++i)
                this->_reach[hosts[i].name] = answers[i];
            this->refresh();
        }, Qt::QueuedConnection);
    });
}

void HostPanel::menu_(const QPoint& at)
{
    QListWidgetItem* item = this->_list->itemAt(at);

    if (item == nullptr) return;
    this->_list->setCurrentItem(item);

    const std::optional<xtty::host::Host> host = this->selected();
    if (!host.has_value() || host->mac.empty()) return;

    QMenu menu(this);
    const QAction* wake = menu.addAction(x::ui::translate(this->_texts, "hint.wake"));
    if (menu.exec(this->_list->mapToGlobal(at)) != wake) return;
    try {
        const std::optional<xtty::host::Mac> mac = xtty::host::parse_mac(host->mac);

        if (!mac.has_value()) return;
        xtty::host::wake(*mac);
        x::ui::show_toast(this->window(), QString::fromStdString(this->_texts.get("wake.sent", {{"name", host->name}})));
    } catch (const std::exception& error) {
        x::ui::show_toast(this->window(), QString::fromStdString(xtty::reason(error)), x::ui::Tone::Danger);
    }
}

} // namespace end
