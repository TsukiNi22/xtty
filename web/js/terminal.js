/* xtty web client: the terminal (xterm.js), its size and its colours */
"use strict";

(function (app) {
    let term = null;
    let fit = null;
    let timer = 0;
    const encoder = new TextEncoder();

    function theme() {
        const style = getComputedStyle(document.documentElement);
        const color = name => style.getPropertyValue(name).trim();
        const names = ["black", "red", "green", "yellow", "blue", "magenta", "cyan", "white",
            "brightBlack", "brightRed", "brightGreen", "brightYellow", "brightBlue", "brightMagenta", "brightCyan", "brightWhite"];
        const value = {
            background: color("--terminal-bg"),
            foreground: color("--terminal-fg"),
            cursor: color("--accent"),
            selectionBackground: color("--accent-soft"),
        };

        names.forEach((name, index) => { value[name] = color("--ansi-" + index); });
        return value;
    }

    function create() {
        const style = getComputedStyle(document.documentElement);

        term = new Terminal({
            cursorBlink: true,
            fontFamily: style.getPropertyValue("--mono").trim(),
            fontSize: Number(x.store.get("xtty.fontSize", "14")) || 14,
            scrollback: 5000,
            theme: theme(),
        });
        fit = new FitAddon.FitAddon();
        term.loadAddon(fit);
        term.open(x.$("#screen"));
        app.predictOn(term);
        term.onData(data => app.type(data));
        term.onBinary(data => app.sendBytes(Uint8Array.from(data, c => c.charCodeAt(0))));
        term.onResize(size => app.send({t: "resize", cols: size.cols, rows: size.rows}));
        x.theme.onChange(() => { term.options.theme = theme(); });
        new ResizeObserver(() => {
            clearTimeout(timer);
            timer = setTimeout(() => app.fitTerminal(), 80);
        }).observe(x.$("#screen"));
    }

    app.fitTerminal = function () {
        if (!term || app.readOnly || x.$("#terminalView").hidden) return;
        fit.fit();
    };

    /* The size the session is opened with */
    app.terminalSize = function () {
        if (!term) create();
        app.fitTerminal();
        return {cols: term.cols, rows: term.rows};
    };

    app.resetTerminal = function () {
        if (!term) create();
        term.reset();
        app.unguess();
        term.options.disableStdin = app.readOnly;
    };

    /* A read only link: the screen has the size of the session, scrolled when it is larger */
    app.mirror = function (cols, rows) {
        if (term && app.readOnly) term.resize(cols, rows);
    };

    app.write = function (bytes) {
        if (term) term.write(bytes);
    };

    app.focusTerminal = function () {
        if (term) term.focus();
    };

    app.applicationCursor = () => Boolean(term && term.modes.applicationCursorKeysMode);

    /* What the keyboard or the keys bar types, after the armed modifiers */
    app.type = function (data) {
        if (app.readOnly) return;
        const typed = app.modified ? app.modified(data) : data;

        app.guess(typed);
        app.sendBytes(encoder.encode(typed));
    };

    app.paste = function (text) {
        if (!term || !text || app.readOnly) return;
        app.unguess();
        term.paste(text);
    };
})(window.xtty);
