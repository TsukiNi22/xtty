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
##  @file App.cpp

File Description:
##  State of the terminal interface: input, commands, frame
\**************************************************************/

#include "xtty/ui/tty/pane_view.hpp"
#include "xtty/core/ssh/command.hpp"
#include "xtty/core/texts/texts.hpp"
#include "xtty/core/reason.hpp"
#include "xtty/ui/tty/App.hpp"
#include <x/term/tui/terminal/capabilities.hpp>
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/term/tui/widget/frame.hpp>
#include <x/term/vt/encode.hpp>
#include <algorithm>
#include <iostream>
#include <optional>
#include <chrono>
#include <memory>
#include <string>
#include <vector>
#include <span>

namespace xtty::tty { // namespace start

static bool running(const xtty::session::Pane* pane)
{
    return pane != nullptr && pane->session && !pane->session->exitCode().has_value();
}

static bool touches(const x::term::Rect& border, const x::term::Rect& pane)
{
    const bool columns = border.x >= pane.x - 1 && border.x <= pane.x + pane.w && border.y < pane.y + pane.h && border.y + border.h > pane.y;
    const bool rows = border.y >= pane.y - 1 && border.y <= pane.y + pane.h && border.x < pane.x + pane.w && border.x + border.w > pane.x;

    return columns && rows;
}

App::App(xtty::context::Context& context, const x::design::Texts& texts, x::term::Loop& loop, const x::term::Theme& theme, const x::term::Size size)
: _context{context}, _texts{texts}, _loop{loop}, _theme{theme}, _size{size},
    _panes{context.launcher()}, _picker{context, texts}
{ /* Nothing */ }

x::term::Rect App::area_(void) const
{
    return {0, 1, this->_size.cols, std::max(this->_size.rows - 2, 1)};
}

x::term::Size App::paneSize_(const xtty::layout::PaneId pane) const
{
    for (const xtty::layout::Layout& tab: this->_workspace.tabs())
        for (const xtty::layout::Place& place: tab.arrange(this->area_()).panes)
            if (place.pane == pane) return {std::max(place.area.w, 2), std::max(place.area.h, 1)};
    return this->_size;
}

void App::pick_(const std::optional<xtty::layout::Split> split)
{
    this->_split = split;
    this->_picking = true;
    this->_picker.open();
}

void App::open(const xtty::host::Host& host, const xtty::ssh::SshOptions& options)
{
    const xtty::layout::PaneId pane = this->_split.has_value() ? this->_workspace.split(*this->_split) : this->_workspace.openTab();

    this->_picking = false;
    try {
        const std::shared_ptr<x::term::Session> session = this->_panes.open(pane, host, this->paneSize_(pane), options);
        session->listen([this](void) {this->_loop.redraw();});
    } catch (const std::exception& error) {
        (void)this->_workspace.close(pane);
        this->report_(xtty::reason(error));
    }
}

void App::report_(const std::string& message)
{
    this->_confirm = xtty::tty::App::Confirm::None;
    this->_dialog = x::term::Dialog::text(this->_texts.get("error.title"), {message});
}

void App::close_(const xtty::layout::PaneId pane)
{
    (void)this->_panes.close(pane);
    (void)this->_workspace.close(pane);
    this->_scroll.erase(pane);
    this->_tapes.erase(pane);
    this->_predictors.erase(pane);
    this->_broadcast.remove(pane);
    if (this->_workspace.count() == 0) this->pick_(std::nullopt);
}

void App::reconnect_(void)
{
    const xtty::layout::PaneId pane = this->_workspace.focused();

    if (running(this->_panes.find(pane))) return;
    try {
        const std::shared_ptr<x::term::Session> session = this->_panes.reopen(pane, this->paneSize_(pane));
        if (session) session->listen([this](void) {this->_loop.redraw();});
        this->_scroll.erase(pane);
        // The recording was of the connection that ended
        this->_tapes.erase(pane);
        this->_predictors.erase(pane);
    } catch (const std::exception& error) {
        this->report_(xtty::reason(error));
    }
}

void App::scroll_(const long long delta)
{
    const xtty::layout::PaneId pane = this->_workspace.focused();
    const xtty::session::Pane* found = this->_panes.find(pane);
    std::size_t history = 0;

    if (found == nullptr || !found->session) return;
    found->session->inspect([&history](const x::term::Vt& screen) {history = screen.history();});

    const long long wanted = static_cast<long long>(this->_scroll[pane]) + delta;
    this->_scroll[pane] = static_cast<std::size_t>(std::clamp(wanted, 0LL, static_cast<long long>(history)));
}

void App::quit_(void)
{
    const std::ptrdiff_t count = std::ranges::count_if(this->_panes.all(), [](const std::pair<const xtty::layout::PaneId, xtty::session::Pane>& entry) {return running(&entry.second);});

    if (count == 0) {
        this->_loop.quit();
        return;
    }
    this->_confirm = xtty::tty::App::Confirm::Quit;
    this->_dialog = x::term::Dialog::confirm(this->_texts.get("quit.title"), {this->_texts.get("quit.running", {{"count", std::to_string(count)}})});
}

void App::answer_(const x::term::Event& event)
{
    const x::term::Answer answer = this->_dialog->handle(event);

    if (answer == x::term::Answer::Open) return;

    const xtty::tty::App::Confirm confirm = this->_confirm;
    const std::string value = this->_dialog->value();
    this->_dialog.reset();
    this->_confirm = xtty::tty::App::Confirm::None;
    if (answer != x::term::Answer::Accepted) return;
    if (confirm == xtty::tty::App::Confirm::Close) this->close_(this->_workspace.focused());
    else if (confirm == xtty::tty::App::Confirm::Quit) this->_loop.quit();
    else if (confirm == xtty::tty::App::Confirm::Search) this->find_(value);
    else if (confirm == xtty::tty::App::Confirm::Tunnel) this->openTunnel_();
    else if (confirm == xtty::tty::App::Confirm::Broadcast) this->_broadcast.confirm();
}

void App::command_(const x::term::Key& key)
{
    const std::string name = x::term::key_name(key);
    xtty::layout::Layout* tab = this->_workspace.active();
    const xtty::layout::PaneId pane = this->_workspace.focused();

    if (name == this->_context.settings().prefix) {
        this->send_(key);
        return;
    }
    if (name == "q") {this->quit_(); return;}
    if (name == "c") {this->pick_(std::nullopt); return;}
    if (name == "v") {this->pick_(xtty::layout::Split::Columns); return;}
    if (name == "s") {this->pick_(xtty::layout::Split::Rows); return;}
    if (name == "?") {
        this->_confirm = xtty::tty::App::Confirm::None;
        this->_dialog = x::term::Dialog::text(this->_texts.get("help.title", {{"prefix", this->_context.settings().prefix}}),
            {this->_texts.get("help.tabs"), this->_texts.get("help.splits"), this->_texts.get("help.focus"),
            this->_texts.get("help.others"), this->_texts.get("help.tools"), this->_texts.get("help.share"), this->_texts.get("help.quit")});
        return;
    }
    if (tab == nullptr) return;
    if (name == "n") this->_workspace.selectNext(1);
    else if (name == "p") this->_workspace.selectNext(-1);
    else if (name.size() == 1 && name[0] >= '1' && name[0] <= '9') this->_workspace.select(static_cast<std::size_t>(name[0] - '1'));
    else if (name == "o") tab->focusNext();
    else if (name == "left") tab->focusToward(xtty::layout::Direction::Left, this->area_());
    else if (name == "right") tab->focusToward(xtty::layout::Direction::Right, this->area_());
    else if (name == "up") tab->focusToward(xtty::layout::Direction::Up, this->area_());
    else if (name == "down") tab->focusToward(xtty::layout::Direction::Down, this->area_());
    else if (name == "H") tab->resize(xtty::layout::Direction::Left);
    else if (name == "L") tab->resize(xtty::layout::Direction::Right);
    else if (name == "K") tab->resize(xtty::layout::Direction::Up);
    else if (name == "J") tab->resize(xtty::layout::Direction::Down);
    else if (name == "r") this->reconnect_();
    else if (name == "f") this->files_();
    else if (name == "i") this->insert_();
    else if (name == "/") this->search_();
    else if (name == "t") this->tunnel_();
    else if (name == "b") this->broadcast_();
    else if (name == "R") this->record_();
    else if (name == "u") this->scroll_(this->paneSize_(pane).rows / 2);
    else if (name == "d") this->scroll_(-this->paneSize_(pane).rows / 2);
    else if (name == "x") {
        if (!running(this->_panes.find(pane))) {
            this->close_(pane);
            return;
        }
        this->_confirm = xtty::tty::App::Confirm::Close;
        this->_dialog = x::term::Dialog::confirm(this->_texts.get("close.title"), {this->_texts.get("close.running")});
    }
}

void App::send_(const x::term::Event& event)
{
    const xtty::layout::PaneId focused = this->_workspace.focused();
    const xtty::session::Pane* found = this->_panes.find(focused);

    if (found == nullptr || !found->session) return;
    // A key of an ended pane is a command of this pane
    if (!running(found)) {
        if (x::term::is_key(event, "r")) this->reconnect_();
        else if (x::term::is_key(event, "x")) this->close_(focused);
        return;
    }
    for (const xtty::layout::PaneId pane: this->_broadcast.route(focused)) {
        const xtty::session::Pane* target = this->_panes.find(pane);
        std::string bytes;

        if (!running(target)) continue;
        xtty::session::Predictor* predictor = nullptr;

        if (xtty::session::durable(*target))
            predictor = &this->_predictors.try_emplace(pane, xtty::session::prediction_of(this->_context.settings().prediction)).first->second;
        // Each program asked for its own encoding of the keys
        target->session->inspect([&](const x::term::Vt& screen) {
            if (const x::term::Key* key = std::get_if<x::term::Key>(&event)) {
                bytes = x::term::encode_key(*key, screen.modes());
                if (predictor != nullptr) predictor->typed(bytes, screen, std::chrono::steady_clock::now());
            } else if (const x::term::Paste* paste = std::get_if<x::term::Paste>(&event)) {
                bytes = x::term::encode_paste(paste->text, screen.modes());
                if (predictor != nullptr) predictor->reset();
            }
        });
        if (bytes.empty()) continue;
        this->_scroll.erase(pane);
        this->_match.reset();
        target->session->write(bytes);
    }
}

// The list of the panes is shown and confirmed before anything is sent to them
void App::broadcast_(void)
{
    if (this->_broadcast.on()) {
        this->_broadcast.stop();
        return;
    }

    std::vector<xtty::layout::PaneId> panes;
    std::vector<std::string> names;

    for (const xtty::layout::Place& place: this->_workspace.active()->arrange(this->area_()).panes) {
        if (!running(this->_panes.find(place.pane))) continue;
        panes.push_back(place.pane);
        names.push_back("  " + std::to_string(panes.size()) + ". " + this->_panes.title(place.pane));
    }
    if (!this->_broadcast.ask(std::move(panes))) {
        this->report_(this->_texts.get("broadcast.alone"));
        return;
    }
    this->_confirm = xtty::tty::App::Confirm::Broadcast;
    this->_dialog = x::term::Dialog::confirm(this->_texts.get("broadcast.title"), names);
}

void App::record_(void)
{
    const xtty::layout::PaneId pane = this->_workspace.focused();
    const xtty::session::Pane* found = this->_panes.find(pane);

    if (this->_tapes.contains(pane)) {
        const std::string file = this->_tapes.at(pane)->file().string();

        this->_tapes.erase(pane);
        this->_confirm = xtty::tty::App::Confirm::None;
        this->_dialog = x::term::Dialog::text(this->_texts.get("record.title"), {this->_texts.get("record.saved", {{"file", file}})});
        return;
    }
    if (!running(found)) return;

    const std::string name = xtty::ssh::is_session_name(found->host.name) ? found->host.name : std::string("pane");

    try {
        this->_tapes.emplace(pane, std::make_unique<xtty::session::Tape>(found->session,
            xtty::session::cast_file(this->_context.paths().data() / "recordings", name), name));
    } catch (const std::exception& error) {
        this->report_(xtty::reason(error));
    }
}

void App::mouse_(const x::term::Mouse& mouse)
{
    xtty::layout::Layout* tab = this->_workspace.active();

    if (tab == nullptr) return;
    for (const xtty::layout::Place& place: tab->arrange(this->area_()).panes) {
        const x::term::Rect area = place.area;
        if (mouse.at.x < area.x || mouse.at.x >= area.x + area.w || mouse.at.y < area.y || mouse.at.y >= area.y + area.h) continue;
        if (mouse.action == x::term::MouseAction::Press) (void)tab->focus(place.pane);

        const xtty::session::Pane* found = this->_panes.find(place.pane);
        if (place.pane != tab->focused() || !running(found)) return;

        x::term::Mouse inside = mouse;
        std::string bytes;
        bool wanted = false;
        inside.at = {mouse.at.x - area.x, mouse.at.y - area.y};
        found->session->inspect([&](const x::term::Vt& screen) {
            wanted = screen.modes().mouse();
            bytes = x::term::encode_mouse(inside, screen.modes());
        });
        if (!bytes.empty()) found->session->write(bytes);
        else if (!wanted && mouse.button == x::term::MouseButton::WheelUp) this->scroll_(3);
        else if (!wanted && mouse.button == x::term::MouseButton::WheelDown) this->scroll_(-3);
        return;
    }
}

void App::handle(const x::term::Event& event)
{
    if (this->_dialog.has_value()) {
        this->answer_(event);
        return;
    }
    if (this->_files) {
        this->_files->handle(event);
        if (this->_files->closed()) this->_files.reset();
        return;
    }
    if (this->_snippets) {
        this->_snippets->handle(event);
        const std::optional<std::string> command = this->_snippets->command();
        if (command.has_value() || this->_snippets->cancelled()) this->_snippets.reset();
        // Typed as a paste, without Enter: the user reads it before it runs
        if (command.has_value()) this->send_(x::term::Paste{*command});
        return;
    }
    if (this->_picking) {
        this->_picker.handle(event);
        if (this->_picker.picked().has_value()) {
            this->open(*this->_picker.picked());
        } else if (this->_picker.cancelled()) {
            this->_picking = false;
            if (this->_workspace.count() == 0) this->_loop.quit();
        }
        return;
    }
    if (const x::term::Mouse* mouse = std::get_if<x::term::Mouse>(&event)) {
        this->mouse_(*mouse);
    } else if (const x::term::Key* key = std::get_if<x::term::Key>(&event)) {
        if (this->_prefixed) {
            this->_prefixed = false;
            this->command_(*key);
        } else if (x::term::key_name(*key) == this->_context.settings().prefix) {
            this->_prefixed = true;
        } else {
            this->send_(event);
        }
    } else if (std::holds_alternative<x::term::Paste>(event)) {
        this->send_(event);
    }
}

void App::drawTabs_(x::term::Grid& grid)
{
    std::vector<std::string> names;

    for (const xtty::layout::Layout& tab: this->_workspace.tabs())
        names.push_back(std::to_string(names.size() + 1) + " " + this->_panes.title(tab.focused()).substr(0, 24));
    x::term::draw_tabs(grid, {0, 0, this->_size.cols, 1}, names, this->_workspace.current(), this->_theme);
}

void App::drawPanes_(x::term::Grid& grid, std::optional<x::term::Point>& cursor)
{
    xtty::layout::Layout* tab = this->_workspace.active();

    if (tab == nullptr) return;

    const xtty::layout::Arrangement arrangement = tab->arrange(this->area_());
    x::term::Rect focused;

    for (const xtty::layout::Place& place: arrangement.panes) {
        const xtty::session::Pane* found = this->_panes.find(place.pane);
        if (found == nullptr || !found->session) continue;

        const std::size_t scroll = this->_scroll.contains(place.pane) ? this->_scroll.at(place.pane) : 0;
        const x::term::Size wanted = {std::max(place.area.w, 2), std::max(place.area.h, 1)};
        x::term::Size size;
        std::optional<x::term::Point> at;

        found->session->inspect([&size](const x::term::Vt& screen) {size = screen.size();});
        if (size != wanted) found->session->resize(wanted);
        found->session->inspect([&](const x::term::Vt& screen) {
            at = xtty::tty::draw_pane(grid, place.area, screen, scroll);
            if (this->_match.has_value() && place.pane == this->_searched) this->drawMatch_(grid, place.area, screen, scroll);

            const auto it = this->_predictors.find(place.pane);

            if (it != this->_predictors.end() && scroll == 0) this->predict_(grid, place.area, screen, it->second, at);
        });
        if (place.pane == tab->focused()) {
            focused = place.area;
            cursor = at;
        }

        const std::string note = this->note_(place.pane, *found, scroll);

        if (!note.empty())
            (void)grid.text(place.area.x, place.area.y + place.area.h - 1, note, this->_theme.selected(), place.area.w);
    }
    for (const xtty::layout::Border& border: arrangement.borders) {
        const x::term::Style style = this->_theme.style(touches(border.area, focused) ? x::term::Tone::Accent : x::term::Tone::Muted);
        grid.fill(border.area, style, border.split == xtty::layout::Split::Columns ? U'│' : U'─');
    }
}

void App::predict_(x::term::Grid& grid, const x::term::Rect& area, const x::term::Vt& screen, xtty::session::Predictor& predictor, std::optional<x::term::Point>& cursor)
{
    predictor.update(screen, std::chrono::steady_clock::now());

    const std::span<const xtty::session::Guess> guesses = predictor.shown();

    for (const xtty::session::Guess& guess: guesses)
        if (guess.at.x < area.w && guess.at.y < area.h)
            grid.put(area.x + guess.at.x, area.y + guess.at.y, guess.ch, screen.screen().at(guess.at.x, guess.at.y).style.with(x::term::Attribute::Underline));
    if (guesses.empty()) return;

    const x::term::Point next = predictor.cursor().value_or(screen.cursor().at);

    if (next.x < area.w && next.y < area.h) cursor = x::term::Point{area.x + next.x, area.y + next.y};
}

// What the user has to know about a pane, "" when nothing
std::string App::note_(const xtty::layout::PaneId pane, const xtty::session::Pane& found, const std::size_t scroll) const
{
    const std::optional<int> code = found.session->exitCode();

    if (code.has_value()) return this->_texts.get("pane.ended", {{"code", std::to_string(*code)}});

    const int viewers = xtty::session::durable(found) ? this->_context.viewers().count(xtty::session::viewer_key(found.host, found.options.session)) : 0;
    std::vector<std::string> notes;
    std::string note;

    if (viewers > 0) notes.push_back(this->_texts.get("pane.viewers", {{"count", std::to_string(viewers)}}));
    if (this->_broadcast.on() && std::ranges::find(this->_broadcast.targets(), pane) != this->_broadcast.targets().end())
        notes.push_back(this->_texts.get("pane.broadcast"));
    if (this->_tapes.contains(pane)) notes.push_back(this->_texts.get("pane.recording"));
    if (scroll != 0) notes.push_back(this->_texts.get("pane.history", {{"lines", std::to_string(scroll)}}));
    for (const std::string& part: notes)
        note += (note.empty() ? "" : " | ") + part;
    return note;
}

std::optional<x::term::Point> App::draw(x::term::Grid& grid)
{
    std::optional<x::term::Point> cursor;

    this->_size = grid.size();
    if (this->_files) {
        cursor = this->_files->draw(grid, this->_theme);
    } else if (this->_snippets) {
        cursor = this->_snippets->draw(grid, this->_theme);
    } else if (this->_picking) {
        cursor = this->_picker.draw(grid, this->_theme);
    } else {
        this->drawTabs_(grid);
        this->drawPanes_(grid, cursor);

        const std::string& prefix = this->_context.settings().prefix;
        const std::vector<x::term::Hint> hints = {
            {this->_prefixed ? std::string("...") : prefix, this->_texts.get("hint.commands"), {}},
            {prefix + " ?", this->_texts.get("hint.help"), {}},
        };
        x::term::draw_hints(grid, {0, this->_size.rows - 1, this->_size.cols, 1}, hints, this->_theme);
    }
    if (this->_dialog.has_value()) return this->_dialog->draw(grid, this->_theme, this->_texts);
    return cursor;
}

void App::tick(void)
{
    std::vector<xtty::layout::PaneId> ended;

    for (auto &[_, tape]: this->_tapes)
        tape->pull();
    // A guess nothing answers has to leave the screen
    if (std::ranges::any_of(this->_predictors, [](const std::pair<const xtty::layout::PaneId, xtty::session::Predictor>& pane) {return pane.second.pending();}))
        this->_loop.redraw();
    for (const auto &[id, pane]: this->_panes.all())
        if (pane.session && pane.session->exitCode() == 0) ended.push_back(id);
    for (const xtty::layout::PaneId id: ended)
        this->close_(id);
}

int run_tty(xtty::context::Context& context, const std::optional<xtty::host::Host>& host, const xtty::ssh::SshOptions& options)
{
    const x::design::Texts texts = xtty::texts::make_texts(context.settings().language);

    if (!x::term::is_terminal()) {
        std::cerr << "xtty: " << texts.get("tty.required") << std::endl;
        return 1;
    }

    const std::unique_ptr<x::term::ITerminal> terminal = x::term::make_terminal();
    const x::term::Capabilities capabilities = x::term::detect_capabilities("XTTY_TTY");
    const x::term::Theme theme = x::term::fit_theme(context.settings().theme == "light" ? x::term::light_theme() : x::term::dark_theme(), capabilities);
    x::term::Loop loop(*terminal, capabilities);
    xtty::tty::App app(context, texts, loop, theme, terminal->size());

    if (host.has_value()) app.open(*host, options);
    else app.start();
    loop.every(std::chrono::milliseconds(200), [&app](void) {app.tick();});
    try {
        loop.run([&app](const x::term::Event& event) {app.handle(event);}, [&app](x::term::Grid& grid) {return app.draw(grid);});
    } catch (...) {
        terminal->leave();
        throw;
    }
    return 0;
}

} // namespace end
