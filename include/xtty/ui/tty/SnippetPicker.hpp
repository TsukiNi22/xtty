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
##  @file SnippetPicker.hpp

File Description:
##  Terminal snippet picker: filter, choose, fill the variables
\**************************************************************/

#ifndef XTTY_TTY_SNIPPETPICKER_H
    #define XTTY_TTY_SNIPPETPICKER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "../../core/snippet/Snippet.hpp"  // xtty::snippet::SnippetStore
    #include <x/term/tui/widget/TextField.hpp> // x::term::TextField
    #include <x/term/tui/widget/Dialog.hpp>    // x::term::Dialog
    #include <x/term/tui/widget/List.hpp>      // x::term::List
    #include <x/term/tui/theme/Theme.hpp>      // x::term::Theme
    #include <x/design/Texts.hpp>              // x::design::Texts
    #include <optional>                        // std::optional
    #include <cstddef>                         // std::size_t
    #include <string>                          // std::string
    #include <vector>                          // std::vector

namespace xtty::tty { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class SnippetPicker {
    private:
        const xtty::snippet::SnippetStore& _snippets;
        const x::design::Texts& _texts;
        std::vector<xtty::snippet::Snippet> _shown;
        std::vector<xtty::snippet::Variable> _asked; // of the chosen snippet
        xtty::snippet::Values _values;
        std::string _chosen; // its command
        std::optional<std::string> _command; // ready to be typed
        std::optional<x::term::Dialog> _dialog;
        x::term::TextField _filter;
        x::term::List _list;
        std::size_t _index = 0; // of the variable asked
        bool _cancelled = false;

        // ---------- Pre-Function -------- //
        void next_(void); // asks the next variable, or ends with the command
        void answer_(const x::term::Event& event);

    public:
        // ---------- Pre-Function -------- //
        void handle(const x::term::Event& event);
        _nodiscard std::optional<x::term::Point> draw(x::term::Grid& grid, const x::term::Theme& theme);

        // ------------ Function ---------- //
        _nodiscard inline const std::optional<std::string>& command(void) const {return this->_command;};
        _nodiscard inline bool cancelled(void) const                            {return this->_cancelled;};

        // ---------- Constructor --------- //
        SnippetPicker(const xtty::snippet::SnippetStore& snippets, const x::design::Texts& texts);
};

} // namespace end

#endif /* XTTY_TTY_SNIPPETPICKER_H */
