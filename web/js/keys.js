/* xtty web client: the keys a touch keyboard lacks */
"use strict";

(function (app) {
    const ARROWS = {up: "A", down: "B", right: "C", left: "D", home: "H", end: "F"};
    const KEYS = [
        {label: "Esc", data: "\x1b"}, {label: "Tab", data: "\t"},
        {label: "Ctrl", modifier: "ctrl"}, {label: "Alt", modifier: "alt"},
        {label: "←", arrow: "left"}, {label: "↓", arrow: "down"}, {label: "↑", arrow: "up"}, {label: "→", arrow: "right"},
        {label: "Home", arrow: "home"}, {label: "End", arrow: "end"},
        {label: "PgUp", data: "\x1b[5~"}, {label: "PgDn", data: "\x1b[6~"},
        {label: "|", data: "|"}, {label: "/", data: "/"}, {label: "-", data: "-"}, {label: "~", data: "~"},
    ];
    const armed = {ctrl: false, alt: false};
    const buttons = {};

    function arm(name, value) {
        armed[name] = value;
        if (buttons[name]) buttons[name].setAttribute("aria-pressed", String(value));
    }

    /* A modifier holds for the next key only */
    function release() {
        arm("ctrl", false);
        arm("alt", false);
    }

    function control(character) {
        if (character === " ") return "\x00";
        const code = character.toUpperCase().charCodeAt(0);

        return code >= 0x40 && code <= 0x5f ? String.fromCharCode(code & 0x1f) : character;
    }

    app.modified = function (data) {
        if ((!armed.ctrl && !armed.alt) || data.length !== 1) return data;

        const typed = armed.ctrl ? control(data) : data;
        const value = armed.alt ? "\x1b" + typed : typed;

        release();
        return value;
    };

    function arrow(name) {
        const modifier = 1 + (armed.alt ? 2 : 0) + (armed.ctrl ? 4 : 0);
        const letter = ARROWS[name];
        const sequence = modifier > 1 ? `\x1b[1;${modifier}${letter}` : (app.applicationCursor() ? "\x1bO" : "\x1b[") + letter;

        release();
        return sequence;
    }

    function press(key) {
        if (key.modifier) {
            arm(key.modifier, !armed[key.modifier]);
            return;
        }
        app.type(key.arrow ? arrow(key.arrow) : key.data);
    }

    app.setupKeys = function () {
        const bar = x.$("#keybar");
        const toggle = x.$("#keysBtn");
        const coarse = window.matchMedia && window.matchMedia("(pointer: coarse)").matches;
        const show = value => {
            bar.hidden = !value;
            toggle.setAttribute("aria-pressed", String(value));
            app.fitTerminal();
        };

        for (const key of KEYS) {
            const button = x.h("button", {class: "key", type: "button", text: key.label});

            if (key.modifier) {
                buttons[key.modifier] = button;
                button.setAttribute("aria-pressed", "false");
            }
            /* The press must not take the focus, the soft keyboard would close */
            button.addEventListener("pointerdown", event => event.preventDefault());
            button.addEventListener("click", () => press(key));
            bar.append(button);
        }
        show(x.store.get("xtty.keys", coarse ? "1" : "0") === "1");
        toggle.addEventListener("click", () => {
            x.store.set("xtty.keys", bar.hidden ? "1" : "0");
            show(bar.hidden);
        });
    };
})(window.xtty);
