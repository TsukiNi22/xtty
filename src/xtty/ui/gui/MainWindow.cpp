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
#include "xtty/core/ssh/command.hpp"
#include "xtty/core/texts/texts.hpp"
#include <x/ui/widgets/controls.hpp>
#include <x/ui/widgets/keyboard.hpp>
#include <x/ui/widgets/basics.hpp>
#include <x/ui/theme/Theme.hpp>
#include <x/term/vt/encode.hpp>
#include <QInputMethodEvent>
#include <QInputDialog>
#include <QApplication>
#include <QMessageBox>
#include <QStringList>
#include <QCloseEvent>
#include <QClipboard>
#include <QLineEdit>
#include <QShortcut>
#include <QSplitter>
#include <algorithm>
#include <optional>
#include <utility>
#include <QTimer>
#include <string>
#include <vector>
#include <chrono>

namespace xtty::gui { // namespace start

static constexpr int ECHO = 20; // ms, between two looks for an echo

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

    this->_echo = new QTimer(this);
    this->_echo->setInterval(ECHO);
    // Removes each guess as its echo comes, stops when none is left
    QObject::connect(this->_echo, &QTimer::timeout, this, [this](void) {
        bool waiting = false;

        for (const auto &[pane, predictor]: this->_predictors) {
            this->overlay_(pane);
            waiting = waiting || predictor.pending();
        }
        if (!waiting) this->_echo->stop();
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
        {"Ctrl+Shift+A", [this](void) {this->broadcast_();}},
        {"Ctrl+Shift+S", [this](void) {this->record_();}},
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
        widget->onTitle([this](const QString&) {this->labels_();});
        widget->installEventFilter(this);
        widget->follow(session);
        this->_widgets[pane] = widget;
        return widget;
    } catch (const std::exception& error) {
        x::ui::show_toast(this, error.what(), x::ui::Tone::Danger, 8000);
        return nullptr;
    }
}

// The title of each tab: its pane, and what happens in any of its panes
void MainWindow::labels_(void)
{
    for (int index = 0; index < this->_tabs->count(); ++index) {
        xtty::layout::PaneId shown = 0;
        bool recording = false;
        bool mirrored = false;
        int viewers = 0;

        for (const auto &[pane, widget]: this->_widgets) {
            const xtty::session::Pane* state = this->_panes.find(pane);

            if (state == nullptr || tab_of(this->_tabs, widget) != index) continue;
            if (shown == 0 || pane == this->_focused) shown = pane;
            recording = recording || this->_tapes.contains(pane);
            mirrored = mirrored || (this->_broadcast.on() && std::ranges::find(this->_broadcast.targets(), pane) != this->_broadcast.targets().end());
            if (state->host.transport == xtty::host::Transport::Direct || state->host.persist == xtty::host::Persist::Auto)
                viewers = std::max(viewers, this->_context.viewers().count(xtty::session::viewer_key(state->host, state->options.session)));
        }
        if (shown == 0) continue;

        QString title = QString::fromStdString(this->_panes.title(shown));
        if (recording) title.prepend(QString::fromUtf8("\xe2\x97\x8f "));
        if (mirrored) title.prepend(QString::fromUtf8("\xe2\x87\x89 "));
        if (viewers > 0) title += " [" + QString::number(viewers) + "]";
        if (this->_tabs->tabText(index) != title) this->_tabs->setTabText(index, title);
    }
}

// The list of the panes is shown and confirmed before anything is sent to them
void MainWindow::broadcast_(void)
{
    if (this->_broadcast.on()) {
        this->_broadcast.stop();
        this->labels_();
        return;
    }

    std::vector<xtty::layout::PaneId> panes;
    QStringList names;

    for (const auto &[pane, widget]: this->_widgets) {
        if (tab_of(this->_tabs, widget) != this->_tabs->currentIndex() || !running(this->_panes.find(pane))) continue;
        panes.push_back(pane);
        names.append(QString::number(panes.size()) + ". " + QString::fromStdString(this->_panes.title(pane)));
    }
    if (!this->_broadcast.ask(std::move(panes))) {
        x::ui::show_toast(this, x::ui::translate(this->_texts, "broadcast.alone"));
        return;
    }
    if (x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "broadcast.title"), names.join('\n'), false))
        this->_broadcast.confirm();
    else
        this->_broadcast.stop();
    this->labels_();
}

void MainWindow::record_(void)
{
    const xtty::layout::PaneId pane = this->_focused;
    const xtty::session::Pane* found = this->_panes.find(pane);

    if (this->_tapes.contains(pane)) {
        const std::string file = this->_tapes.at(pane)->file().string();

        this->_tapes.erase(pane);
        x::ui::show_toast(this, QString::fromStdString(this->_texts.get("record.saved", {{"file", file}})));
    } else if (running(found)) {
        const std::string name = xtty::ssh::is_session_name(found->host.name) ? found->host.name : std::string("pane");

        try {
            this->_tapes.emplace(pane, std::make_unique<xtty::session::Tape>(found->session,
                xtty::session::cast_file(this->_context.paths().data() / "recordings", name), name));
        } catch (const std::exception& error) {
            x::ui::show_toast(this, error.what(), x::ui::Tone::Danger, 8000);
        }
    }
    this->labels_();
}

// Every target gets the key encoded for its own program; false: this key stays for the widget
bool MainWindow::mirror_(const xtty::layout::PaneId pane, const QKeyEvent& key)
{
    const bool shift = key.modifiers() & Qt::ShiftModifier;
    const bool ctrl = key.modifiers() & Qt::ControlModifier;

    // History, copy and the ways out concern this pane alone
    if (shift && (key.key() == Qt::Key_PageUp || key.key() == Qt::Key_PageDown)) return false;
    if (ctrl && (key.key() == Qt::Key_Tab || key.key() == Qt::Key_Backtab || (shift && key.key() == Qt::Key_C))) return false;

    const bool pasted = (ctrl && shift && key.key() == Qt::Key_V) || (shift && key.key() == Qt::Key_Insert);
    const std::optional<x::term::Key> typed = x::ui::to_term_key(key);
    if (!pasted && !typed.has_value()) return false;

    const std::string text = pasted ? QApplication::clipboard()->text().toStdString() : std::string();
    for (const xtty::layout::PaneId target: this->_broadcast.route(pane)) {
        const xtty::session::Pane* state = this->_panes.find(target);
        std::string bytes;

        if (!running(state)) continue;
        state->session->inspect([&](const x::term::Vt& screen) {
            bytes = pasted ? x::term::encode_paste(text, screen.modes()) : x::term::encode_key(*typed, screen.modes());
        });
        if (!bytes.empty()) state->session->write(bytes);
    }
    return true;
}

void MainWindow::mirrorText_(const xtty::layout::PaneId pane, const std::string& text)
{
    for (const xtty::layout::PaneId target: this->_broadcast.route(pane)) {
        const xtty::session::Pane* state = this->_panes.find(target);

        if (running(state)) state->session->write(text);
    }
}

void MainWindow::guess_(const xtty::layout::PaneId pane, const QEvent& event)
{
    const xtty::session::Pane* found = this->_panes.find(pane);

    if (!running(found) || !xtty::session::durable(*found)) return;

    xtty::session::Predictor& predictor = this->_predictors.try_emplace(pane, xtty::session::prediction_of(this->_context.settings().prediction)).first->second;

    found->session->inspect([&](const x::term::Vt& screen) {
        std::string bytes;

        if (event.type() == QEvent::InputMethod) {
            bytes = static_cast<const QInputMethodEvent&>(event).commitString().toStdString();
        } else if (const std::optional<x::term::Key> typed = x::ui::to_term_key(static_cast<const QKeyEvent&>(event))) {
            bytes = x::term::encode_key(*typed, screen.modes());
        }
        predictor.typed(bytes, screen, std::chrono::steady_clock::now());
    });
    this->overlay_(pane);
}

void MainWindow::overlay_(const xtty::layout::PaneId pane)
{
    const xtty::session::Pane* found = this->_panes.find(pane);
    const auto it = this->_widgets.find(pane);
    const auto predicted = this->_predictors.find(pane);
    std::vector<std::pair<x::term::Point, char32_t>> cells;
    std::optional<x::term::Point> cursor;

    if (!running(found) || it == this->_widgets.end() || predicted == this->_predictors.end()) return;
    found->session->inspect([&](const x::term::Vt& screen) {
        predicted->second.update(screen, std::chrono::steady_clock::now());
    });
    for (const xtty::session::Guess& guess: predicted->second.shown())
        cells.emplace_back(guess.at, guess.ch);
    if (!cells.empty()) cursor = predicted->second.cursor();
    // Drawn underlined over the screen, until the next call (libx-needs: TerminalWidget::setOverlay)
    it->second->setOverlay(std::move(cells), cursor);
    if (predicted->second.pending() && !this->_echo->isActive()) this->_echo->start();
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() != QEvent::KeyPress && event->type() != QEvent::InputMethod)
        return QMainWindow::eventFilter(watched, event);
    for (const auto &[pane, widget]: this->_widgets) {
        if (widget != watched) continue;
        for (const xtty::layout::PaneId target: this->_broadcast.route(pane))
            this->guess_(target, *event);
        if (!this->_broadcast.on() || std::ranges::find(this->_broadcast.targets(), pane) == this->_broadcast.targets().end()) break;
        if (event->type() == QEvent::KeyPress)
            return this->mirror_(pane, *static_cast<const QKeyEvent*>(event));
        // A composed character (dead keys, input methods); the preview stays in this pane
        const std::string text = static_cast<const QInputMethodEvent*>(event)->commitString().toStdString();
        if (text.empty()) break;
        this->mirrorText_(pane, text);
        return true;
    }
    return QMainWindow::eventFilter(watched, event);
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

    widget->removeEventFilter(this);
    widget->unfollow();
    this->_tapes.erase(pane);
    this->_predictors.erase(pane);
    this->_broadcast.remove(pane);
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
        // The recording was of the connection that ended
        this->_tapes.erase(this->_focused);
        this->_predictors.erase(this->_focused);
        it->second->setOverlay({}, std::nullopt);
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

    for (auto &[_, tape]: this->_tapes)
        tape->pull();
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
    this->labels_();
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
