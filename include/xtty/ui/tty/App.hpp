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
##  @file App.hpp

File Description:
##  Terminal interface: tabs, splits and the commands behind the prefix key
\**************************************************************/

#ifndef XTTY_TTY_APP_H
    #define XTTY_TTY_APP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "../../core/layout/Workspace.hpp" // xtty::layout::Workspace
    #include "../../core/session/Panes.hpp"    // xtty::session::Panes
    #include "HostPicker.hpp"                  // xtty::tty::HostPicker
    #include <x/term/tui/Loop.hpp>             // x::term::Loop
    #include <optional>                        // std::optional
    #include <cstddef>                         // std::size_t
    #include <string>                          // std::string
    #include <map>                             // std::map

namespace xtty::tty { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class App {
    private:
        enum class Confirm {None, Close, Quit};
        xtty::context::Context& _context;
        const x::design::Texts& _texts;
        x::term::Loop& _loop;
        x::term::Theme _theme;
        x::term::Size _size; // of the last frame
        xtty::layout::Workspace _workspace;
        xtty::session::Panes _panes;
        xtty::tty::HostPicker _picker;
        std::map<xtty::layout::PaneId, std::size_t> _scroll; // rows of history shown
        std::optional<x::term::Dialog> _dialog;
        std::optional<xtty::layout::Split> _split; // how the picked host is opened, nullopt: a new tab
        xtty::tty::App::Confirm _confirm = xtty::tty::App::Confirm::None;
        bool _picking = false;
        bool _prefixed = false;
        // ---------- Pre-Function -------- //
        _nodiscard x::term::Rect area_(void) const; // of the panes
        _nodiscard x::term::Size paneSize_(const xtty::layout::PaneId pane) const;
        void pick_(const std::optional<xtty::layout::Split> split);
        void command_(const x::term::Key& key);
        void mouse_(const x::term::Mouse& mouse);
        void send_(const x::term::Event& event);
        void close_(const xtty::layout::PaneId pane);
        void reconnect_(void);
        void scroll_(const long long delta);
        void quit_(void);
        void answer_(const x::term::Event& event);
        void report_(const std::string& message);
        void drawPanes_(x::term::Grid& grid, std::optional<x::term::Point>& cursor);
        void drawTabs_(x::term::Grid& grid);
    public:
        // ---------- Pre-Function -------- //
        void open(const xtty::host::Host& host);
        void handle(const x::term::Event& event);
        _nodiscard std::optional<x::term::Point> draw(x::term::Grid& grid);
        // Closes the panes whose program ended well
        void tick(void);
        // ------------ Function ---------- //
        // Opens the picker
        inline void start(void) {this->pick_(std::nullopt);};
        // ---------- Constructor --------- //
        App(xtty::context::Context& context, const x::design::Texts& texts, x::term::Loop& loop, const x::term::Theme& theme, const x::term::Size size);
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Runs on the terminal of this process; host: opened at once instead of the picker. Returns the exit code
_nodiscard int run_tty(xtty::context::Context& context, const std::optional<xtty::host::Host>& host);

} // namespace end

#endif /* XTTY_TTY_APP_H */
