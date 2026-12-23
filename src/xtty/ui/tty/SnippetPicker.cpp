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
##  @file SnippetPicker.cpp

File Description:
##  Keys, variables and drawing of the terminal snippet picker
\**************************************************************/

#include "xtty/ui/tty/SnippetPicker.hpp"
#include <x/term/tui/widget/frame.hpp>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace xtty::tty { // namespace start

SnippetPicker::SnippetPicker(const xtty::snippet::SnippetStore& snippets, const x::design::Texts& texts)
: _snippets{snippets}, _texts{texts}, _shown{snippets.snippets()}
{
    this->_list.resize(this->_shown.size());
}

void SnippetPicker::next_(void)
{
    if (this->_index >= this->_asked.size()) {
        this->_command = xtty::snippet::expand(this->_chosen, this->_values);
        return;
    }

    const xtty::snippet::Variable& variable = this->_asked[this->_index];

    this->_dialog = x::term::Dialog::input(this->_texts.get("snippets.value", {{"name", variable.name}}), variable.fallback);
}

void SnippetPicker::answer_(const x::term::Event& event)
{
    const x::term::Answer answer = this->_dialog->handle(event);

    if (answer == x::term::Answer::Open) return;

    const std::string value = this->_dialog->value();

    this->_dialog.reset();
    if (answer != x::term::Answer::Accepted) return;
    this->_values[this->_asked[this->_index].name] = value;
    ++this->_index;
    this->next_();
}

void SnippetPicker::handle(const x::term::Event& event)
{
    if (this->_dialog.has_value()) {
        this->answer_(event);
    } else if (x::term::is_key(event, "escape")) {
        this->_cancelled = true;
    } else if (x::term::is_key(event, "enter")) {
        if (this->_list.selected() >= this->_shown.size()) return;
        this->_chosen = this->_shown[this->_list.selected()].command;
        this->_asked = xtty::snippet::variables_of(this->_chosen);
        this->_values.clear();
        this->_index = 0;
        this->next_();
    } else if (!this->_list.handle(event) && this->_filter.handle(event)) {
        this->_shown = this->_snippets.search(this->_filter.text());
        this->_list.resize(this->_shown.size());
        this->_list.select(0);
    }
}

std::optional<x::term::Point> SnippetPicker::draw(x::term::Grid& grid, const x::term::Theme& theme)
{
    const x::term::Size size = grid.size();
    const x::term::Rect frame = x::term::draw_frame(grid, {0, 0, size.cols, std::max(size.rows - 1, 0)}, this->_texts.get("snippets.title"), theme);
    const std::string label = this->_texts.get("hosts.filter") + ": ";
    const int column = grid.text(frame.x, frame.y, label, theme.style(x::term::Tone::Muted), frame.w);
    const x::term::Point cursor = this->_filter.draw(grid, {column, frame.y, std::max(frame.x + frame.w - column, 0), 1}, theme);
    const x::term::Rect area = {frame.x, frame.y + 2, frame.w, std::max(frame.h - 2, 0)};

    this->_list.draw(grid, area, [this](const std::size_t i) {
        return x::term::ListRow{this->_shown[i].name, this->_shown[i].command, x::term::Tone::Normal};
    }, theme);
    if (this->_snippets.snippets().empty())
        (void)grid.text(area.x, area.y, this->_texts.get("snippets.empty"), theme.style(x::term::Tone::Muted), area.w);

    const std::vector<x::term::Hint> hints = {
        {"enter", this->_texts.get("hint.insert"), {}},
        {"esc", this->_texts.get("hint.cancel"), {}},
    };
    x::term::draw_hints(grid, {0, size.rows - 1, size.cols, 1}, hints, theme);
    if (this->_dialog.has_value()) return this->_dialog->draw(grid, theme, this->_texts);
    return cursor;
}

} // namespace end
