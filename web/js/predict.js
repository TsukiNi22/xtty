/* xtty web client: what is typed, shown before a slow link echoes it (same rules as core/session/predict) */
"use strict";

(function (app) {
    const SLOW = 30;      // ms, an echo below is not worth a guess
    const PATIENCE = 1000; // ms, an echo not seen by then will not come
    const DELAYS = 4;      // as many echoes late: the same
    const SMOOTH = 0.125;  // weight of the last echo in the delay
    const STEP = 50;       // ms, between two looks while a guess waits
    let term = null;
    let layer = null;
    let pending = [];      // {x, y, ch, at}, oldest first
    let delay = 0;         // of the echo, smoothed
    let echoes = false;    // since the last start
    let timer = 0;

    const alternate = () => term.buffer.active.type === "alternate";

    function reset() {
        pending = [];
        echoes = false;
    }

    function draw() {
        const screen = term.element && term.element.querySelector(".xterm-screen");
        const buffer = term.buffer.active;

        if (!screen) return;
        if (!layer) {
            layer = document.createElement("div");
            layer.className = "guesses";
            layer.setAttribute("aria-hidden", "true");
            screen.appendChild(layer);
        }

        const shown = echoes && delay >= SLOW && buffer.viewportY === buffer.baseY ? pending : [];
        const width = screen.clientWidth / term.cols;
        const height = screen.clientHeight / term.rows;

        layer.replaceChildren(...shown.map(guess => {
            const cell = document.createElement("span");

            cell.textContent = guess.ch;
            cell.style.left = guess.x * width + "px";
            cell.style.top = guess.y * height + "px";
            cell.style.width = width + "px";
            cell.style.height = height + "px";
            cell.style.lineHeight = height + "px";
            cell.style.fontSize = term.options.fontSize + "px";
            cell.style.fontFamily = term.options.fontFamily;
            return cell;
        }));
    }

    /* Drops the guesses the far side wrote, or all of them when it wrote something else */
    function settle() {
        const buffer = term.buffer.active;
        const now = performance.now();

        if (alternate()) reset();
        while (pending.length) {
            const first = pending[0];

            if (buffer.cursorY !== first.y) {
                reset();
                break;
            }
            if (buffer.cursorX <= first.x) break;

            const line = buffer.getLine(buffer.baseY + first.y);
            const cell = line && line.getCell(first.x);

            if (!cell || (cell.getChars() || " ") !== first.ch) {
                reset();
                break;
            }
            delay = delay > 0 ? delay * (1 - SMOOTH) + (now - first.at) * SMOOTH : now - first.at;
            echoes = true;
            pending.shift();
        }
        if (pending.length && now - pending[0].at > Math.max(PATIENCE, delay * DELAYS)) reset();
        draw();
        clearTimeout(timer);
        if (pending.length) timer = setTimeout(settle, STEP);
    }

    /* data: what a key or the keyboard of the phone sends */
    app.guess = function (data) {
        if (!term) return;
        settle();
        if (data === "\x7f" || data === "\b") {
            pending.pop();
        } else if (alternate() || !/^[\x20-\x7e\u00a0-\u02ff\u0370-\u10ff]+$/.test(data)) {
            reset(); // only characters one cell wide are guessed
        } else {
            const buffer = term.buffer.active;

            for (const ch of data) {
                const last = pending[pending.length - 1];
                const x = last ? last.x + 1 : buffer.cursorX;
                const y = last ? last.y : buffer.cursorY;

                if (x >= term.cols - 1) {
                    reset(); // the wrap is left to the far side
                    break;
                }
                pending.push({x: x, y: y, ch: ch, at: performance.now()});
            }
        }
        draw();
        clearTimeout(timer);
        if (pending.length) timer = setTimeout(settle, STEP);
    };

    app.unguess = function () {
        reset();
        if (term) draw();
    };

    app.predictOn = function (terminal) {
        term = terminal;
        term.onWriteParsed(settle);
    };
})(window.xtty);
