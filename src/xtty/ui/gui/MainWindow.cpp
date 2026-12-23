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
##  @file MainWindow.cpp

File Description:
##  Tabs and splitters of the window
\**************************************************************/

#include "xtty/ui/gui/MainWindow.hpp"
#include "xtty/core/texts/texts.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/keyboard.hpp>
#include <x/ui/widgets/basics.hpp>
#include <x/ui/theme/Theme.hpp>
#include <QInputDialog>
#include <QApplication>
#include <QMessageBox>
#include <QCloseEvent>
#include <QLineEdit>
#include <QShortcut>
#include <QSplitter>
#include <algorithm>
#include <optional>
#include <utility>
#include <QTimer>
#include <string>
#include <vector>

namespace xtty::gui { // namespace start

static bool running(const xtty::session::Pane* pane)
{
    return pane != nullptr && pane->session && !pane->session->exitCode().has_value();
}

// The tab holding a widget: the widget itself or the outer splitter
static int tab_of(const QTabWidget* tabs, const QWidget* widget)
{
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i) == widget || tabs->widget(i)->isAncestorOf(widget)) return i;
    return -1;
}

static void replace_tab(QTabWidget* tabs, const int index, QWidget* widget)
{
    const QString title = tabs->tabText(index);

    tabs->removeTab(index);
    tabs->insertTab(index, widget, title);
    tabs->setCurrentIndex(index);
}

MainWindow::MainWindow(xtty::context::Context& context, const x::design::Texts& texts, QWidget* parent)
: QMainWindow{parent}, _context{context}, _texts{texts}, _panes{context.launcher()}
{
    QSplitter* central = new QSplitter(Qt::Horizontal, this);

    this->_hosts = new xtty::gui::HostPanel(context, texts, [this](const xtty::host::Host& host) {this->open(host);}, central);
    this->_tabs = new QTabWidget(central);
    this->_tabs->setTabsClosable(true);
    this->_tabs->setMovable(true);
    this->_tabs->setDocumentMode(true);
    central->addWidget(this->_hosts);
    central->addWidget(this->_tabs);
    central->setStretchFactor(1, 1);
    central->setSizes({260, 900});
    this->setCentralWidget(central);
    this->setWindowTitle("xtty");
    this->resize(1200, 760);

    QObject::connect(this->_tabs, &QTabWidget::tabCloseRequested, this, [this](int index) {
        std::vector<xtty::layout::PaneId> inside;
        for (const auto &[pane, widget]: this->_widgets)
            if (tab_of(this->_tabs, widget) == index) inside.push_back(pane);
        const bool busy = std::ranges::any_of(inside, [this](const xtty::layout::PaneId pane) {return running(this->_panes.find(pane));});
        if (busy && !x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "close.title"), x::ui::translate(this->_texts, "close.running"), true))
            return;
        for (const xtty::layout::PaneId pane: inside)
            this->close_(pane);
    });
    QObject::connect(qApp, &QApplication::focusChanged, this, [this](QWidget*, QWidget* now) {
        for (const auto &[pane, widget]: this->_widgets)
            if (widget == now) this->_focused = pane;
    });

    QTimer* timer = new QTimer(this);
    QObject::connect(timer, &QTimer::timeout, this, [this](void) {this->tick_();});
    timer->start(300);
    this->shortcuts_();
}

void MainWindow::shortcuts_(void)
{
    const std::vector<std::pair<const char*, std::function<void(void)>>> shortcuts = {
        {"Ctrl+Shift+T", [this](void) {
            if (const std::optional<xtty::host::Host> host = this->_hosts->selected()) this->open(*host);
        }},
        {"Ctrl+Shift+D", [this](void) {this->split_(Qt::Horizontal);}},
        {"Ctrl+Shift+E", [this](void) {this->split_(Qt::Vertical);}},
        {"Ctrl+Shift+W", [this](void) {
            const xtty::layout::PaneId pane = this->_focused;
            if (running(this->_panes.find(pane)) && !x::ui::confirm(this, this->_texts,
                    x::ui::translate(this->_texts, "close.title"), x::ui::translate(this->_texts, "close.running"), true))
                return;
            this->close_(pane);
        }},
        {"Ctrl+Shift+R", [this](void) {this->reconnect_();}},
        {"Ctrl+Shift+H", [this](void) {this->_hosts->focusFilter();}},
        {"Ctrl+Shift+B", [this](void) {this->files_();}},
        {"Ctrl+Shift+P", [this](void) {this->insert_();}},
        {"Ctrl+Shift+F", [this](void) {this->search_();}},
        {"Ctrl+Shift+U", [this](void) {this->tunnel_();}},
        {"Ctrl+Shift+PgUp", [this](void) {
            if (this->_tabs->count() > 0) this->_tabs->setCurrentIndex((this->_tabs->currentIndex() + this->_tabs->count() - 1) % this->_tabs->count());
        }},
        {"Ctrl+Shift+PgDown", [this](void) {
            if (this->_tabs->count() > 0) this->_tabs->setCurrentIndex((this->_tabs->currentIndex() + 1) % this->_tabs->count());
        }},
    };

    for (const auto &[keys, run]: shortcuts) {
        QShortcut* shortcut = new QShortcut(QKeySequence(keys), this);
        QObject::connect(shortcut, &QShortcut::activated, this, run);
    }
}

x::ui::TerminalWidget* MainWindow::create_(const xtty::host::Host& host, const xtty::layout::PaneId pane, const xtty::ssh::SshOptions& options)
{
    try {
        const std::shared_ptr<x::term::Session> session = this->_panes.open(pane, host, x::term::Size{80, 24}, options);
        x::ui::TerminalWidget* widget = new x::ui::TerminalWidget();

        widget->setPointSize(this->_context.settings().fontSize);
        widget->setLanguage(this->_texts.language());
        widget->onTitle([this, pane](const QString&) {this->title_(pane);});
        widget->follow(session);
        this->_widgets[pane] = widget;
        return widget;
    } catch (const std::exception& error) {
        x::ui::show_toast(this, error.what(), x::ui::Tone::Danger, 8000);
        return nullptr;
    }
}

void MainWindow::title_(const xtty::layout::PaneId pane)
{
    const auto it = this->_widgets.find(pane);

    if (it == this->_widgets.end()) return;

    const int index = tab_of(this->_tabs, it->second);
    if (index >= 0) this->_tabs->setTabText(index, QString::fromStdString(this->_panes.title(pane)));
}

void MainWindow::focusPane_(const xtty::layout::PaneId pane)
{
    const auto it = this->_widgets.find(pane);

    if (it == this->_widgets.end()) return;
    this->_focused = pane;
    it->second->setFocus();
}

void MainWindow::open(const xtty::host::Host& host, const xtty::ssh::SshOptions& options)
{
    const xtty::layout::PaneId pane = ++this->_last;
    x::ui::TerminalWidget* widget = this->create_(host, pane, options);

    if (widget == nullptr) return;
    this->_tabs->setCurrentIndex(this->_tabs->addTab(widget, QString::fromStdString(host.name)));
    this->focusPane_(pane);
}

// The host of the focused pane, again, beside it
void MainWindow::split_(const Qt::Orientation orientation)
{
    const auto it = this->_widgets.find(this->_focused);
    const std::optional<xtty::host::Host> host = this->_hosts->selected();

    if (it == this->_widgets.end()) {
        if (host.has_value()) this->open(*host);
        return;
    }

    x::ui::TerminalWidget* old = it->second;
    const xtty::session::Pane* current = this->_panes.find(this->_focused);
    if (current == nullptr) return;

    const xtty::host::Host again = current->host;
    const xtty::layout::PaneId pane = ++this->_last;
    x::ui::TerminalWidget* widget = this->create_(again, pane);
    if (widget == nullptr) return;

    QSplitter* parent = qobject_cast<QSplitter*>(old->parentWidget());
    const int index = tab_of(this->_tabs, old);
    QSplitter* splitter = new QSplitter(orientation);
    splitter->setChildrenCollapsible(false);

    if (this->_tabs->widget(index) == old) {
        replace_tab(this->_tabs, index, splitter);
    } else {
        const int position = parent->indexOf(old);
        const QList<int> sizes = parent->sizes();
        parent->insertWidget(position, splitter);
        splitter->addWidget(old);
        parent->setSizes(sizes);
    }
    if (old->parentWidget() != splitter) splitter->addWidget(old);
    splitter->addWidget(widget);
    splitter->setSizes({1000, 1000});
    old->show();
    this->focusPane_(pane);
}

void MainWindow::close_(const xtty::layout::PaneId pane)
{
    const auto it = this->_widgets.find(pane);

    if (it == this->_widgets.end()) return;

    x::ui::TerminalWidget* widget = it->second;
    QSplitter* parent = this->_tabs->indexOf(widget) >= 0 ? nullptr : qobject_cast<QSplitter*>(widget->parentWidget());

    widget->unfollow();
    (void)this->_panes.close(pane);
    this->_widgets.erase(it);
    if (parent == nullptr) {
        this->_tabs->removeTab(this->_tabs->indexOf(widget));
        widget->deleteLater();
    } else {
        widget->setParent(nullptr);
        widget->deleteLater();
        // A splitter of one child gives its place to it
        if (parent->count() == 1) {
            QWidget* left = parent->widget(0);
            QSplitter* above = this->_tabs->indexOf(parent) >= 0 ? nullptr : qobject_cast<QSplitter*>(parent->parentWidget());
            if (above == nullptr) {
                replace_tab(this->_tabs, this->_tabs->indexOf(parent), left);
            } else {
                above->replaceWidget(above->indexOf(parent), left);
            }
            left->show();
            parent->deleteLater();
        }
    }

    this->_focused = 0;
    for (const auto &[other, terminal]: this->_widgets) {
        if (tab_of(this->_tabs, terminal) != this->_tabs->currentIndex()) continue;
        this->focusPane_(other);
        break;
    }
}

void MainWindow::reconnect_(void)
{
    const auto it = this->_widgets.find(this->_focused);

    if (it == this->_widgets.end() || running(this->_panes.find(this->_focused))) return;
    try {
        it->second->unfollow();
        it->second->clear();
        it->second->follow(this->_panes.reopen(this->_focused, it->second->vt().size()));
    } catch (const std::exception& error) {
        x::ui::show_toast(this, error.what(), x::ui::Tone::Danger, 8000);
    }
}

void MainWindow::tick_(void)
{
    std::vector<xtty::layout::PaneId> ended;

    for (const auto &[pane, state]: this->_panes.all()) {
        if (!state.session) continue;
        const std::optional<int> code = state.session->exitCode();
        if (!code.has_value()) continue;
        if (*code == 0) {
            ended.push_back(pane);
            continue;
        }
        const int index = tab_of(this->_tabs, this->_widgets[pane]);
        const std::string note = this->_texts.get("pane.ended", {{"code", std::to_string(*code)}});
        if (index >= 0) this->_tabs->setTabToolTip(index, QString::fromStdString(note));
    }
    for (const xtty::layout::PaneId pane: ended)
        this->close_(pane);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    const std::ptrdiff_t count = std::ranges::count_if(this->_panes.all(), [](const std::pair<const xtty::layout::PaneId, xtty::session::Pane>& entry) {return running(&entry.second);});

    if (count > 0 && !x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "quit.title"),
            QString::fromStdString(this->_texts.get("quit.running", {{"count", std::to_string(count)}})), true)) {
        event->ignore();
        return;
    }
    event->accept();
}

int run_gui(xtty::context::Context& context, const std::optional<xtty::host::Host>& host, const xtty::ssh::SshOptions& options, int& argc, char** argv)
{
    QApplication app(argc, argv);
    const x::design::Texts texts = xtty::texts::make_texts(context.settings().language);

    QApplication::setApplicationName("xtty");
    QApplication::setDesktopFileName("xtty");
    x::ui::Theme::apply(app, x::design::parse_mode(context.settings().theme));
    x::ui::install_keyboard(app);

    while (context.locked()) {
        bool accepted = false;
        const QString password = QInputDialog::getText(nullptr, "xtty", QString::fromStdString(texts.get("vault.password")),
            QLineEdit::Password, {}, &accepted);

        // Cancelled: the window opens with an empty book, which stays untouched
        if (!accepted) break;
        if (!context.unlock(password.toStdString()))
            QMessageBox::warning(nullptr, "xtty", QString::fromStdString(texts.get("vault.wrong")));
    }

    xtty::gui::MainWindow window(context, texts);
    window.show();
    if (host.has_value()) window.open(*host, options);
    return QApplication::exec();
}

} // namespace end
