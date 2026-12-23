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
##  @file FilePanel.hpp

File Description:
##  Window of the files of a host: browse, take, send, rename and remove through sftp
\**************************************************************/

#ifndef XTTY_GUI_FILEPANEL_H
    #define XTTY_GUI_FILEPANEL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                // _nodiscard
    #include "../../core/context/Context.hpp" // xtty::context::Context
    #include <x/design/Texts.hpp>             // x::design::Texts
    #include <QListWidget>                    // QListWidget
    #include <optional>                       // std::optional
    #include <cstdint>                        // std::uint64_t
    #include <QDialog>                        // QDialog
    #include <QLabel>                         // QLabel
    #include <memory>                         // std::unique_ptr
    #include <string>                         // std::string

namespace xtty::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class FilePanel: public QDialog {
    private:
        const x::design::Texts& _texts;
        std::unique_ptr<xtty::transfer::Browser> _browser;
        xtty::transfer::BrowserState _state; // shown
        QLabel* _folder = nullptr;
        QLabel* _message = nullptr;
        QListWidget* _list = nullptr;

        // ---------- Pre-Function -------- //
        void refresh_(void); // shows what changed in the browser
        void enter_(void);
        void download_(void);
        void upload_(void);
        void makeFolder_(void);
        void rename_(void);
        void remove_(void);
        _nodiscard std::optional<xtty::transfer::RemoteFile> selected_(void) const;

    public:
        // ---------- Constructor --------- //
        // Throws InvalidArgument on a host without files
        FilePanel(const xtty::context::Context& context, const x::design::Texts& texts, const xtty::host::Host& host, QWidget* parent = nullptr);
};

} // namespace end

#endif /* XTTY_GUI_FILEPANEL_H */
