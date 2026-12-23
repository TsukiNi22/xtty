/* xtty web client: what the views share */
"use strict";

window.xtty = window.xtty || {};

(function (app) {
    const UA = navigator.userAgent;

    app.inApp = /\bxtty-app\//.test(UA);
    app.kind = app.inApp ? "apk" : "web";
    app.os = /Android/i.test(UA) ? "android" : /iPhone|iPad/i.test(UA) ? "ios" : /Windows/i.test(UA) ? "windows" : /Mac/i.test(UA) ? "macos" : "linux";
    app.socket = null;
    app.ready = false; /* authenticated */
    app.session = ""; /* the session shown */
    app.wanted = ""; /* the session to come back to after a lost connection */
    app.share = ""; /* the token of the link this page was opened with, no account on the host */
    app.readOnly = false; /* a link which only shows: the size of the session is kept, nothing is typed */

    app.send = function (message) {
        if (app.socket && app.socket.readyState === WebSocket.OPEN) app.socket.send(JSON.stringify(message));
    };

    app.sendBytes = function (bytes) {
        if (app.ready && app.socket && app.socket.readyState === WebSocket.OPEN) app.socket.send(bytes);
    };

    app.show = function (view) {
        for (const id of ["connectView", "waitView", "listView", "terminalView"]) x.$("#" + id).hidden = id !== view;
    };

    app.status = function (state) {
        const badge = x.$("#status");

        badge.textContent = x.i18n.t("status." + state);
        badge.dataset.state = state;
        badge.classList.toggle("ok", state === "connected");
        badge.classList.toggle("warn", state === "connecting" || state === "pending");
    };
})(window.xtty);
