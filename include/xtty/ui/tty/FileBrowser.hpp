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
##  @file FileBrowser.hpp

File Description:
##  Terminal file browser of a host: browse, take, send, rename and remove through sftp
\**************************************************************/

#ifndef XTTY_TTY_FILEBROWSER_H
    #define XTTY_TTY_FILEBROWSER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "../../core/context/Context.hpp"  // xtty::context::Context
    #include <x/term/tui/widget/Dialog.hpp>    // x::term::Dialog
    #include <x/term/tui/widget/List.hpp>      // x::term::List
    #include <x/term/tui/theme/Theme.hpp>      // x::term::Theme
    #include <x/design/Texts.hpp>              // x::design::Texts
    #include <functional>                      // std::function
    #include <optional>                        // std::optional
    #include <cstdint>                         // std::uint64_t
    #include <memory>                          // std::unique_ptr
    #include <string>                          // std::string

namespace xtty::tty { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class FileBrowser {
    private:
        enum class Asking {None, Upload, Folder, Rename, Remove, ReplaceLocal, ReplaceRemote};
        const x::design::Texts& _texts;
        std::unique_ptr<xtty::transfer::Browser> _browser;
        xtty::transfer::BrowserState _state; // of the last frame
        std::string _name; // of the host
        std::string _upload; // local path waiting for the answer to replace
        std::optional<xtty::transfer::RemoteFile> _target; // of the question asked
        std::optional<x::term::Dialog> _dialog;
        xtty::tty::FileBrowser::Asking _asking = xtty::tty::FileBrowser::Asking::None;
        x::term::List _list;
        bool _closed = false;

        // ---------- Pre-Function -------- //
        void refresh_(void); // takes the state of the browser
        void answer_(const x::term::Event& event);
        void ask_(const xtty::tty::FileBrowser::Asking asking, x::term::Dialog dialog);
        void take_(const xtty::transfer::RemoteFile& file);
        void send_(const std::string& path);

    public:
        // ---------- Pre-Function -------- //
        void handle(const x::term::Event& event);
        _nodiscard std::optional<x::term::Point> draw(x::term::Grid& grid, const x::term::Theme& theme);

        // ------------ Function ---------- //
        _nodiscard inline bool closed(void) const {return this->_closed;};

        // ---------- Constructor --------- //
        // changed: told from another thread when there is something new to show. Throws InvalidArgument on a host without files
        FileBrowser(const xtty::context::Context& context, const x::design::Texts& texts, const xtty::host::Host& host, std::function<void(void)> changed);
};

} // namespace end

#endif /* XTTY_TTY_FILEBROWSER_H */
