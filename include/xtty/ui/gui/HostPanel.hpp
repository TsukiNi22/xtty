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
    #include "../../core/host/status.hpp"     // xtty::host::Reach
    #include <x/design/Texts.hpp>             // x::design::Texts
    #include <QListWidget>                    // QListWidget
    #include <functional>                     // std::function
    #include <QLineEdit>                      // QLineEdit
    #include <optional>                       // std::optional
    #include <QWidget>                        // QWidget
    #include <thread>                         // std::jthread
    #include <string>                         // std::string
    #include <vector>                         // std::vector
    #include <map>                            // std::map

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
        std::map<std::string, xtty::host::Reach> _reach; // by host, of the last check
        std::jthread _check; // last: joined before what it answers to goes away
        // ---------- Pre-Function -------- //
        void add_(void);
        void remove_(void);
        void import_(void);
        void check_(void);
        void menu_(const QPoint& at);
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
