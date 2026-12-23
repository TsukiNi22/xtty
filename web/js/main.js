/* xtty web client: the start of the page */
"use strict";

(function (app) {
    const langButton = x.$("#langBtn");
    const label = () => { langButton.textContent = x.i18n.lang().toUpperCase(); };

    langButton.addEventListener("click", () => {
        x.i18n.set(x.i18n.lang() === "fr" ? "en" : "fr");
        label();
    });
    x.$("#themeBtn").addEventListener("click", () => x.theme.set(x.theme.resolved() === "dark" ? "light" : "dark"));
    label();
    x.i18n.apply();
    app.status("offline");
    app.setupNotify();
    app.setupKeys();
    app.setupSessions();
    app.setupConnect();
})(window.xtty);
