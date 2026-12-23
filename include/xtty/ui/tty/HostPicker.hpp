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
##  @file HostPicker.hpp

File Description:
##  List of the hosts, to open one, add or remove
\**************************************************************/

#ifndef XTTY_HOSTPICKER_H
    #define XTTY_HOSTPICKER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "../../core/context/Context.hpp"  // xtty::context::Context
    #include <x/term/tui/widget/TextField.hpp> // x::term::TextField
    #include <x/term/tui/widget/Dialog.hpp>    // x::term::Dialog
    #include <x/term/tui/widget/List.hpp>      // x::term::List
    #include <x/term/tui/theme/Theme.hpp>      // x::term::Theme
    #include <x/design/Texts.hpp>              // x::design::Texts
    #include <optional>                        // std::optional
    #include <string>                          // std::string
    #include <vector>                          // std::vector

namespace xtty::tty { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class HostPicker {
    private:
        enum class Asking {None, Add, Remove};
        xtty::context::Context& _context;
        const x::design::Texts& _texts;
        std::vector<xtty::host::Host> _shown; // the local shell first
        std::optional<xtty::host::Host> _picked;
        std::optional<x::term::Dialog> _dialog;
        xtty::tty::HostPicker::Asking _asking = xtty::tty::HostPicker::Asking::None;
        x::term::TextField _filter;
        x::term::List _list;
        std::string _message; // last action or error
        bool _cancelled = false;
        // ---------- Pre-Function -------- //
        void answer_(const x::term::Event& event);
        void add_(const std::string& line);
        void import_(void);
    public:
        // ---------- Pre-Function -------- //
        // Forgets the last choice, reads the book again
        void open(void);
        void handle(const x::term::Event& event);
        _nodiscard std::optional<x::term::Point> draw(x::term::Grid& grid, const x::term::Theme& theme);
        // ------------ Function ---------- //
        _nodiscard inline const std::optional<xtty::host::Host>& picked(void) const {return this->_picked;};
        _nodiscard inline bool cancelled(void) const                                {return this->_cancelled;};
        // ---------- Constructor --------- //
        HostPicker(xtty::context::Context& context, const x::design::Texts& texts): _context{context}, _texts{texts} { /* Nothing */ };
};

} // namespace end

#endif /* XTTY_HOSTPICKER_H */
