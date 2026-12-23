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
##  @file MainWindow.hpp

File Description:
##  Window: hosts on the side, terminals in tabs and splits
\**************************************************************/

#ifndef XTTY_GUI_MAINWINDOW_H
    #define XTTY_GUI_MAINWINDOW_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "../../core/snippet/broadcast.hpp" // xtty::snippet::Broadcast
    #include "../../core/session/predict.hpp"   // xtty::session::Predictor
    #include "../../core/session/record.hpp"    // xtty::session::Tape
    #include "../../core/session/Panes.hpp"     // xtty::session::Panes
    #include "HostPanel.hpp"                    // xtty::gui::HostPanel
    #include <x/ui/terminal/TerminalWidget.hpp> // x::ui::TerminalWidget
    #include <QMainWindow>                      // QMainWindow
    #include <QTabWidget>                       // QTabWidget
    #include <QKeyEvent>                        // QKeyEvent
    #include <optional>                         // std::optional
    #include <cstddef>                          // std::size_t
    #include <QTimer>                           // QTimer
    #include <memory>                           // std::unique_ptr
    #include <string>                           // std::string
    #include <map>                              // std::map

namespace xtty::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class MainWindow: public QMainWindow {
    private:
        xtty::context::Context& _context;
        const x::design::Texts& _texts;
        xtty::session::Panes _panes;
        std::map<xtty::layout::PaneId, x::ui::TerminalWidget*> _widgets; // owned by their splitter
        xtty::gui::HostPanel* _hosts = nullptr;
        QTabWidget* _tabs = nullptr;
        xtty::layout::PaneId _focused = 0;
        xtty::layout::PaneId _last = 0;
        std::string _query; // last searched
        std::optional<std::size_t> _match; // row of the history found
        xtty::layout::PaneId _searched = 0; // where it was found
        std::map<xtty::layout::PaneId, std::unique_ptr<xtty::session::Tape>> _tapes; // the panes recorded
        xtty::snippet::Broadcast _broadcast; // typed in several panes
        std::map<xtty::layout::PaneId, xtty::session::Predictor> _predictors; // local echo of the durable panes
        QTimer* _echo = nullptr; // runs while a guess waits for its echo
        // ---------- Pre-Function -------- //
        _nodiscard x::ui::TerminalWidget* create_(const xtty::host::Host& host, const xtty::layout::PaneId pane, const xtty::ssh::SshOptions& options = {});
        void split_(const Qt::Orientation orientation);
        void close_(const xtty::layout::PaneId pane);
        void reconnect_(void);
        void tick_(void);
        void shortcuts_(void);
        void labels_(void);
        void broadcast_(void);
        void record_(void);
        void guess_(const xtty::layout::PaneId pane, const QEvent& event);
        void overlay_(const xtty::layout::PaneId pane);
        _nodiscard bool mirror_(const xtty::layout::PaneId pane, const QKeyEvent& key);
        void mirrorText_(const xtty::layout::PaneId pane, const std::string& text);
        void focusPane_(const xtty::layout::PaneId pane);
        void files_(void);
        void insert_(void);
        void search_(void);
        void tunnel_(void);
    protected:
        // ---------- Pre-Function -------- //
        void closeEvent(QCloseEvent* event) override;
        bool eventFilter(QObject* watched, QEvent* event) override; // the keys typed: local echo, several panes
    public:
        // ---------- Pre-Function -------- //
        // In a new tab
        void open(const xtty::host::Host& host, const xtty::ssh::SshOptions& options = {});
        // ---------- Constructor --------- //
        MainWindow(xtty::context::Context& context, const x::design::Texts& texts, QWidget* parent = nullptr);
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The graphical interface; host: opened at once. Returns the exit code
_nodiscard int run_gui(xtty::context::Context& context, const std::optional<xtty::host::Host>& host, const xtty::ssh::SshOptions& options, int& argc, char** argv);

} // namespace end

#endif /* XTTY_GUI_MAINWINDOW_H */
