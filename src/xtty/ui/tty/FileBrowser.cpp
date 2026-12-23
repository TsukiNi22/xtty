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
##  @file FileBrowser.cpp

File Description:
##  Keys, questions and drawing of the terminal file browser
\**************************************************************/

#include "xtty/core/transfer/sftp.hpp"
#include "xtty/ui/tty/FileBrowser.hpp"
#include <x/term/tui/widget/frame.hpp>
#include <x/app/paths/Paths.hpp>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace xtty::tty { // namespace start

// A typed path may start with the home of the user
static std::filesystem::path local_path(const std::string& typed)
{
    if (typed == "~") return x::app::home_folder();
    if (typed.starts_with("~/")) return x::app::home_folder() / typed.substr(2);
    return typed;
}

FileBrowser::FileBrowser(const xtty::context::Context& context, const x::design::Texts& texts, const xtty::host::Host& host, std::function<void(void)> changed)
: _texts{texts}, _browser{context.browser(host, std::move(changed))}, _name{host.name}
{
    (void)this->_browser->open();
    this->refresh_();
}

void FileBrowser::refresh_(void)
{
    const std::uint64_t version = this->_state.version;
    const std::string folder = this->_state.folder;

    this->_state = this->_browser->state();
    if (this->_state.version == version) return;
    this->_list.resize(this->_state.files.size());
    if (this->_state.folder != folder) this->_list.select(0);
}

void FileBrowser::ask_(const xtty::tty::FileBrowser::Asking asking, x::term::Dialog dialog)
{
    this->_asking = asking;
    this->_dialog = std::move(dialog);
}

void FileBrowser::take_(const xtty::transfer::RemoteFile& file)
{
    const std::filesystem::path target = xtty::context::download_folder() / file.name;

    this->_target = file;
    if (std::filesystem::exists(target)) {
        this->ask_(xtty::tty::FileBrowser::Asking::ReplaceLocal, x::term::Dialog::confirm(this->_texts.get("files.replace", {{"name", target.string()}})));
        return;
    }
    (void)this->_browser->download(file, xtty::context::download_folder());
}

void FileBrowser::send_(const std::string& path)
{
    const std::filesystem::path local = local_path(path);
    const std::string name = local.filename().string();
    const bool there = std::ranges::any_of(this->_state.files, [&name](const xtty::transfer::RemoteFile& file) {return file.name == name;});

    this->_upload = local.string();
    if (there) {
        this->ask_(xtty::tty::FileBrowser::Asking::ReplaceRemote, x::term::Dialog::confirm(this->_texts.get("files.replace", {{"name", name}})));
        return;
    }
    (void)this->_browser->upload(local);
}

void FileBrowser::answer_(const x::term::Event& event)
{
    const x::term::Answer answer = this->_dialog->handle(event);

    if (answer == x::term::Answer::Open) return;

    const xtty::tty::FileBrowser::Asking asked = this->_asking;
    const std::string value = this->_dialog->value();

    this->_dialog.reset();
    this->_asking = xtty::tty::FileBrowser::Asking::None;
    if (answer != x::term::Answer::Accepted) return;
    switch (asked) {
        case xtty::tty::FileBrowser::Asking::Upload:        if (!value.empty()) this->send_(value); break;
        case xtty::tty::FileBrowser::Asking::Folder:        if (!value.empty()) (void)this->_browser->makeFolder(value); break;
        case xtty::tty::FileBrowser::Asking::Rename:        if (!value.empty()) (void)this->_browser->rename(*this->_target, value); break;
        case xtty::tty::FileBrowser::Asking::Remove:        (void)this->_browser->remove(*this->_target); break;
        case xtty::tty::FileBrowser::Asking::ReplaceLocal:  (void)this->_browser->download(*this->_target, xtty::context::download_folder()); break;
        case xtty::tty::FileBrowser::Asking::ReplaceRemote: (void)this->_browser->upload(this->_upload); break;
        case xtty::tty::FileBrowser::Asking::None:          break;
    }
}

void FileBrowser::handle(const x::term::Event& event)
{
    this->refresh_();
    if (this->_dialog.has_value()) {
        this->answer_(event);
        return;
    }

    const bool selected = this->_list.selected() < this->_state.files.size();

    if (x::term::is_key(event, "escape")) {
        this->_closed = true;
    } else if (x::term::is_key(event, "backspace")) {
        (void)this->_browser->up();
    } else if (x::term::is_key(event, "r")) {
        (void)this->_browser->refresh();
    } else if (x::term::is_key(event, "u")) {
        this->ask_(xtty::tty::FileBrowser::Asking::Upload, x::term::Dialog::input(this->_texts.get("files.upload")));
    } else if (x::term::is_key(event, "n")) {
        this->ask_(xtty::tty::FileBrowser::Asking::Folder, x::term::Dialog::input(this->_texts.get("files.folder")));
    } else if (!this->_list.handle(event) && selected) {
        const xtty::transfer::RemoteFile& file = this->_state.files[this->_list.selected()];

        if (x::term::is_key(event, "enter")) {
            if (file.folder()) (void)this->_browser->open(file.name);
            else this->take_(file);
        } else if (x::term::is_key(event, "d")) {
            this->take_(file);
        } else if (x::term::is_key(event, "f2")) {
            this->_target = file;
            this->ask_(xtty::tty::FileBrowser::Asking::Rename, x::term::Dialog::input(this->_texts.get("files.rename"), file.name));
        } else if (x::term::is_key(event, "delete")) {
            this->_target = file;
            this->ask_(xtty::tty::FileBrowser::Asking::Remove, x::term::Dialog::confirm(this->_texts.get("files.remove", {{"name", file.name}})));
        }
    }
}

std::optional<x::term::Point> FileBrowser::draw(x::term::Grid& grid, const x::term::Theme& theme)
{
    this->refresh_();

    const x::term::Size size = grid.size();
    const x::term::Rect frame = x::term::draw_frame(grid, {0, 0, size.cols, std::max(size.rows - 1, 0)}, this->_texts.get("files.title", {{"name", this->_name}}), theme);
    const std::string top = this->_state.busy ? this->_state.folder + "  " + this->_texts.get("files.busy") : this->_state.folder;

    (void)grid.text(frame.x, frame.y, top, theme.style(x::term::Tone::Muted), frame.w);
    this->_list.draw(grid, {frame.x, frame.y + 2, frame.w, std::max(frame.h - 3, 0)}, [this](const std::size_t i) {
        const xtty::transfer::RemoteFile& file = this->_state.files[i];
        const std::string name = file.folder() ? file.name + "/" : file.name;
        const std::string about = file.folder() ? file.date : std::to_string(file.size) + "  " + file.date;
        return x::term::ListRow{name, about, file.folder() ? x::term::Tone::Accent : x::term::Tone::Normal};
    }, theme);
    (void)grid.text(frame.x, frame.y + frame.h - 1, this->_state.message, theme.style(this->_state.failed ? x::term::Tone::Danger : x::term::Tone::Info), frame.w);

    const std::vector<x::term::Hint> hints = {
        {"enter", this->_texts.get("hint.open"), {}},
        {"bksp", this->_texts.get("hint.up"), {}},
        {"d", this->_texts.get("hint.download"), {}},
        {"u", this->_texts.get("hint.upload"), {}},
        {"n", this->_texts.get("hint.folder"), {}},
        {"F2", this->_texts.get("hint.rename"), {}},
        {"del", this->_texts.get("hint.remove"), {}},
        {"r", this->_texts.get("hint.refresh"), {}},
        {"esc", this->_texts.get("hint.close"), {}},
    };
    x::term::draw_hints(grid, {0, size.rows - 1, size.cols, 1}, hints, theme);
    if (this->_dialog.has_value()) return this->_dialog->draw(grid, theme, this->_texts);
    return std::nullopt;
}

} // namespace end
