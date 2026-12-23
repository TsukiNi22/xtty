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
##  @file HostPanel.hpp

File Description:
##  Side list of the hosts: filter, open, add, remove, import
\**************************************************************/

#ifndef XTTY_GUI_HOSTPANEL_H
    #define XTTY_GUI_HOSTPANEL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                // _nodiscard
    #include "../../core/context/Context.hpp" // xtty::context::Context
    #include <x/design/Texts.hpp>             // x::design::Texts
    #include <QListWidget>                    // QListWidget
    #include <functional>                     // std::function
    #include <QLineEdit>                      // QLineEdit
    #include <optional>                       // std::optional
    #include <QWidget>                        // QWidget
    #include <vector>                         // std::vector

namespace xtty::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class HostPanel: public QWidget {
    private:
        xtty::context::Context& _context;
        const x::design::Texts& _texts;
        std::function<void(const xtty::host::Host&)> _open;
        std::vector<xtty::host::Host> _shown; // the local shell first
        QLineEdit* _filter = nullptr;
        QListWidget* _list = nullptr;
        // ---------- Pre-Function -------- //
        void add_(void);
        void remove_(void);
        void import_(void);
    public:
        // ---------- Pre-Function -------- //
        void refresh(void);
        _nodiscard std::optional<xtty::host::Host> selected(void) const;
        void focusFilter(void);
        // ---------- Constructor --------- //
        HostPanel(xtty::context::Context& context, const x::design::Texts& texts, std::function<void(const xtty::host::Host&)> open, QWidget* parent = nullptr);
};

} // namespace end

#endif /* XTTY_GUI_HOSTPANEL_H */
