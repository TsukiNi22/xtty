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
##  @file HostPicker.cpp

File Description:
##  Picker of the terminal interface: filter, list, add, remove, import
\**************************************************************/

#include "xtty/core/host/ssh_config.hpp"
#include "xtty/ui/tty/HostPicker.hpp"
#include "xtty/core/reason.hpp"
#include <x/term/tui/widget/frame.hpp>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace xtty::tty { // namespace start

static xtty::host::Host local_host(const std::string& name)
{
    xtty::host::Host host;

    host.name = name;
    host.transport = xtty::host::Transport::Local;
    return host;
}

void HostPicker::open(void)
{
    this->_picked.reset();
    this->_dialog.reset();
    this->_cancelled = false;
    this->_message.clear();
    this->_asking = xtty::tty::HostPicker::Asking::None;
    this->_filter.set("");
    this->_shown = this->_context.hosts().search("");
    this->_shown.insert(this->_shown.begin(), local_host(this->_texts.get("hosts.local")));
    this->_list.resize(this->_shown.size());
    this->_list.select(0);
}

void HostPicker::add_(const std::string& line)
{
    const std::size_t space = line.find(' ');
    xtty::host::Host host;

    if (space == std::string::npos || !xtty::host::parse_destination(std::string_view(line).substr(space + 1), host)) {
        this->_message = this->_texts.get("hosts.invalid");
        return;
    }
    host.name = line.substr(0, space);
    host.persist = this->_context.settings().persist ? xtty::host::Persist::Auto : xtty::host::Persist::None;
    this->_context.hosts().put(host);
}

void HostPicker::import_(void)
{
    const xtty::host::SshImport import = xtty::host::read_ssh_config(xtty::context::ssh_folder() / "config");
    const std::string count = std::to_string(this->_context.hosts().import(import.hosts));

    this->open();
    this->_message = this->_texts.get("hosts.imported", {{"count", count}});
}

void HostPicker::answer_(const x::term::Event& event)
{
    const x::term::Answer answer = this->_dialog->handle(event);

    if (answer == x::term::Answer::Open) return;

    const xtty::tty::HostPicker::Asking asked = this->_asking;
    const std::string value = this->_dialog->value();

    this->_dialog.reset();
    this->_asking = xtty::tty::HostPicker::Asking::None;
    if (answer != x::term::Answer::Accepted) return;
    if (asked == xtty::tty::HostPicker::Asking::Add) this->add_(value);
    else if (this->_list.selected() < this->_shown.size()) (void)this->_context.hosts().remove(this->_shown[this->_list.selected()].name);

    const std::string message = this->_message;
    this->open();
    this->_message = message;
}

void HostPicker::handle(const x::term::Event& event)
{
    try {
        if (this->_dialog.has_value()) {
            this->answer_(event);
        } else if (x::term::is_key(event, "escape")) {
            this->_cancelled = true;
        } else if (x::term::is_key(event, "enter")) {
            if (this->_list.selected() < this->_shown.size()) this->_picked = this->_shown[this->_list.selected()];
        } else if (x::term::is_key(event, "ctrl+n")) {
            this->_asking = xtty::tty::HostPicker::Asking::Add;
            this->_dialog = x::term::Dialog::input(this->_texts.get("hosts.add"));
        } else if (x::term::is_key(event, "delete") && this->_list.selected() > 0 && this->_list.selected() < this->_shown.size()) {
            this->_asking = xtty::tty::HostPicker::Asking::Remove;
            this->_dialog = x::term::Dialog::confirm(this->_texts.get("hosts.remove", {{"name", this->_shown[this->_list.selected()].name}}));
        } else if (x::term::is_key(event, "ctrl+o")) {
            this->import_();
        } else if (!this->_list.handle(event) && this->_filter.handle(event)) {
            // The first match is selected: typing a name then enter opens it
            const std::string query = this->_filter.text();
            this->_shown = this->_context.hosts().search(query);
            if (query.empty()) this->_shown.insert(this->_shown.begin(), local_host(this->_texts.get("hosts.local")));
            this->_list.resize(this->_shown.size());
            this->_list.select(0);
        }
    } catch (const std::exception& error) {
        this->_message = xtty::reason(error);
    }
}

std::optional<x::term::Point> HostPicker::draw(x::term::Grid& grid, const x::term::Theme& theme)
{
    const x::term::Size size = grid.size();
    const x::term::Rect frame = x::term::draw_frame(grid, {0, 0, size.cols, std::max(size.rows - 1, 0)}, this->_texts.get("hosts.title"), theme);
    const std::string label = this->_texts.get("hosts.filter") + ": ";
    const int column = grid.text(frame.x, frame.y, label, theme.style(x::term::Tone::Muted), frame.w);
    x::term::Point cursor = this->_filter.draw(grid, {column, frame.y, std::max(frame.x + frame.w - column, 0), 1}, theme);
    const x::term::Rect area = {frame.x, frame.y + 2, frame.w, std::max(frame.h - 3, 0)};

    this->_list.draw(grid, area, [this](const std::size_t i) {
        const xtty::host::Host& host = this->_shown[i];
        const std::string where = host.transport == xtty::host::Transport::Local ? std::string() : xtty::host::destination_text(host);
        return x::term::ListRow{host.name, where, x::term::Tone::Normal};
    }, theme);
    if (this->_context.hosts().hosts().empty())
        (void)grid.text(area.x, area.y + 2, this->_texts.get("hosts.empty"), theme.style(x::term::Tone::Muted), area.w);
    (void)grid.text(frame.x, frame.y + frame.h - 1, this->_message, theme.style(x::term::Tone::Info), frame.w);

    const std::vector<x::term::Hint> hints = {
        {"enter", this->_texts.get("hint.open"), {}},
        {"ctrl+n", this->_texts.get("hint.add"), {}},
        {"del", this->_texts.get("hint.remove"), {}},
        {"ctrl+o", this->_texts.get("hint.import"), {}},
        {"esc", this->_texts.get("hint.cancel"), {}},
    };
    x::term::draw_hints(grid, {0, size.rows - 1, size.cols, 1}, hints, theme);
    if (this->_dialog.has_value()) return this->_dialog->draw(grid, theme, this->_texts);
    return cursor;
}

} // namespace end
