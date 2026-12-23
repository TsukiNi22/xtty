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
##  @file FilePanel.cpp

File Description:
##  Widgets and actions of the window of files
\**************************************************************/

#include "xtty/core/transfer/sftp.hpp"
#include "xtty/ui/gui/FilePanel.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/basics.hpp>
#include <QInputDialog>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <filesystem>
#include <functional>
#include <algorithm>
#include <QLineEdit>
#include <optional>
#include <utility>
#include <QTimer>
#include <string>
#include <vector>

namespace xtty::gui { // namespace start

FilePanel::FilePanel(const xtty::context::Context& context, const x::design::Texts& texts, const xtty::host::Host& host, QWidget* parent)
: QDialog{parent}, _texts{texts}, _browser{context.browser(host)}
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    QHBoxLayout* buttons = new QHBoxLayout();

    this->_folder = new QLabel(this);
    this->_list = new QListWidget(this);
    this->_message = new QLabel(this);
    this->_message->setWordWrap(true);
    this->_list->setAccessibleName(QString::fromStdString(texts.get("files.title", {{"name", host.name}})));
    this->setWindowTitle(QString::fromStdString(texts.get("files.title", {{"name", host.name}})));
    this->resize(640, 480);

    const std::vector<std::pair<const char*, std::function<void(void)>>> actions = {
        {"hint.up", [this](void) {(void)this->_browser->up();}},
        {"hint.download", [this](void) {this->download_();}},
        {"hint.upload", [this](void) {this->upload_();}},
        {"hint.folder", [this](void) {this->makeFolder_();}},
        {"hint.rename", [this](void) {this->rename_();}},
        {"hint.remove", [this](void) {this->remove_();}},
        {"hint.refresh", [this](void) {(void)this->_browser->refresh();}},
    };

    for (const auto &[key, run]: actions) {
        QPushButton* button = new QPushButton(x::ui::translate(texts, key), this);
        button->setAutoDefault(false);
        QObject::connect(button, &QPushButton::clicked, this, run);
        buttons->addWidget(button);
    }
    layout->addWidget(this->_folder);
    layout->addWidget(this->_list, 1);
    layout->addWidget(this->_message);
    layout->addLayout(buttons);
    QObject::connect(this->_list, &QListWidget::itemActivated, this, [this](QListWidgetItem*) {this->enter_();});

    // The actions run on their own thread: the state is read again often
    QTimer* timer = new QTimer(this);
    QObject::connect(timer, &QTimer::timeout, this, [this](void) {this->refresh_();});
    timer->start(150);
    (void)this->_browser->open();
}

void FilePanel::refresh_(void)
{
    xtty::transfer::BrowserState state = this->_browser->state();

    if (state.version == this->_state.version) return;

    const std::string folder = this->_state.folder;
    const int row = this->_list->currentRow();

    this->_state = std::move(state);
    this->_folder->setText(QString::fromStdString(this->_state.busy ? this->_state.folder + "  " + this->_texts.get("files.busy") : this->_state.folder));
    this->_message->setText(QString::fromStdString(this->_state.message));
    this->_list->clear();
    for (const xtty::transfer::RemoteFile& file: this->_state.files) {
        const std::string line = file.folder() ? file.name + "/" : file.name + "    " + std::to_string(file.size) + "    " + file.date;
        this->_list->addItem(QString::fromStdString(line));
    }
    this->_list->setCurrentRow(folder == this->_state.folder ? std::min(row, this->_list->count() - 1) : 0);
}

std::optional<xtty::transfer::RemoteFile> FilePanel::selected_(void) const
{
    const int row = this->_list->currentRow();

    if (row < 0 || static_cast<std::size_t>(row) >= this->_state.files.size()) return std::nullopt;
    return this->_state.files[static_cast<std::size_t>(row)];
}

void FilePanel::enter_(void)
{
    const std::optional<xtty::transfer::RemoteFile> file = this->selected_();

    if (!file.has_value()) return;
    if (file->folder()) (void)this->_browser->open(file->name);
    else this->download_();
}

void FilePanel::download_(void)
{
    const std::optional<xtty::transfer::RemoteFile> file = this->selected_();

    if (!file.has_value()) return;

    const std::filesystem::path target = xtty::context::download_folder() / file->name;
    if (std::filesystem::exists(target) && !x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "files.title"),
            QString::fromStdString(this->_texts.get("files.replace", {{"name", target.string()}})), true))
        return;
    (void)this->_browser->download(*file, xtty::context::download_folder());
}

void FilePanel::upload_(void)
{
    const QString chosen = QFileDialog::getOpenFileName(this, x::ui::translate(this->_texts, "files.upload"));

    if (chosen.isEmpty()) return;

    const std::filesystem::path local = chosen.toStdString();
    const std::string name = local.filename().string();
    const bool there = std::ranges::any_of(this->_state.files, [&name](const xtty::transfer::RemoteFile& file) {return file.name == name;});

    if (there && !x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "hint.upload"),
            QString::fromStdString(this->_texts.get("files.replace", {{"name", name}})), true))
        return;
    (void)this->_browser->upload(local);
}

void FilePanel::makeFolder_(void)
{
    const QString name = QInputDialog::getText(this, "xtty", x::ui::translate(this->_texts, "files.folder"));

    if (!name.isEmpty()) (void)this->_browser->makeFolder(name.toStdString());
}

void FilePanel::rename_(void)
{
    const std::optional<xtty::transfer::RemoteFile> file = this->selected_();

    if (!file.has_value()) return;

    const QString name = QInputDialog::getText(this, "xtty", x::ui::translate(this->_texts, "files.rename"), QLineEdit::Normal,
        QString::fromStdString(file->name));
    if (!name.isEmpty() && name.toStdString() != file->name) (void)this->_browser->rename(*file, name.toStdString());
}

void FilePanel::remove_(void)
{
    const std::optional<xtty::transfer::RemoteFile> file = this->selected_();

    if (!file.has_value()) return;
    if (!x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "hint.remove"),
            QString::fromStdString(this->_texts.get("files.remove", {{"name", file->name}})), true))
        return;
    (void)this->_browser->remove(*file);
}

} // namespace end
