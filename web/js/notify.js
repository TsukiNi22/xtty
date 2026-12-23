/* xtty web client: the end of long commands and the messages of the programs */
"use strict";

(function (app) {
    /* The application gives its own bridge, the browser its Notification */
    const bridge = window.xttyAndroid || null;

    const allowed = () => bridge !== null || (window.Notification && Notification.permission === "granted");

    function title(message) {
        const what = message.title || (message.kind === "command" ? "xtty" : message.session);

        return message.session ? `${message.session}: ${what}` : what;
    }

    function body(message) {
        if (message.body) return message.body;
        if (message.kind !== "command") return "";
        const code = message.code >= 0 ? ` (${message.code})` : "";

        return `${Math.round(message.seconds)} s${code}`;
    }

    app.notify = function (message) {
        /* Looking at it: the screen tells already */
        if (!document.hidden && app.session === message.session) return;
        if (!allowed()) {
            x.toast(`${title(message)} ${body(message)}`.trim());
            return;
        }
        try {
            if (bridge) bridge.post(title(message), body(message));
            else new Notification(title(message), {body: body(message), tag: message.session});
        } catch (e) {
            x.toast(`${title(message)} ${body(message)}`.trim());
        }
    };

    app.setupNotify = function () {
        const button = x.$("#notifyBtn");

        if (bridge || !window.Notification || Notification.permission === "granted") return;
        button.hidden = false;
        button.addEventListener("click", async () => {
            const answer = await Notification.requestPermission();

            x.toast(x.i18n.t(answer === "granted" ? "notify.on" : "notify.refused"));
            button.hidden = true;
        });
    };
})(window.xtty);
