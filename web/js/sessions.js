/* xtty web client: the list of the sessions, attaching and leaving one */
"use strict";

(function (app) {
    app.openList = function () {
        app.session = "";
        app.wanted = "";
        app.show("listView");
        app.send({t: "list"});
    };

    app.attach = function (name) {
        app.wanted = name;
        app.show("terminalView");
        app.viewers(0);
        app.resetTerminal();
        const size = app.terminalSize();

        app.send({t: "attach", name, create: true, cols: size.cols, rows: size.rows});
    };

    app.attached = function (name) {
        app.session = name;
        app.wanted = name;
        x.$("#sessionName").textContent = name;
        app.show("terminalView");
        app.fitTerminal();
        app.focusTerminal();
    };

    /* Opened with a link: that session and nothing else */
    app.guest = function (share) {
        app.readOnly = !share.control;
        for (const id of ["detachBtn", "notifyBtn"]) x.$("#" + id).hidden = true;
        x.$("#readOnlyBadge").hidden = !app.readOnly;
        for (const id of ["pasteBtn", "keysBtn"]) x.$("#" + id).hidden = app.readOnly;
        if (app.readOnly) x.$("#keybar").hidden = true;
        x.$("#screen").classList.toggle("mirrored", app.readOnly);
        app.attach(share.session);
    };

    app.viewers = function (count) {
        const badge = x.$("#viewers");

        badge.hidden = !count;
        badge.textContent = x.i18n.t("term.viewers", {count});
    };

    async function end(name) {
        if (!await x.confirm({title: x.i18n.t("list.kill"), text: x.i18n.t("list.killConfirm", {name}), danger: true})) return;
        app.send({t: "kill", name});
        app.send({t: "list"});
    }

    app.showSessions = function (list) {
        const root = x.$("#sessionList");

        root.replaceChildren();
        x.$("#listEmpty").hidden = list.length > 0;
        for (const session of list) {
            const info = x.h("div", {class: "info"},
                x.h("strong", {text: session.name}),
                x.h("span", {class: "title muted", text: [session.title, x.i18n.t("list.clients", {clients: session.clients})].filter(Boolean).join(" - ")}));

            root.append(x.h("li", {class: "session-row"}, info,
                x.h("button", {class: "btn primary", type: "button", text: x.i18n.t("list.open"), onclick: () => app.attach(session.name)}),
                x.h("button", {class: "btn ghost danger", type: "button", text: x.i18n.t("list.kill"), onclick: () => end(session.name)})));
        }
    };

    app.setupSessions = function () {
        x.$("#newForm").addEventListener("submit", event => {
            event.preventDefault();
            const name = x.$("#newName").value.trim();

            if (/^[A-Za-z0-9_-]+$/.test(name)) app.attach(name);
        });
        x.$("#refreshBtn").addEventListener("click", () => app.send({t: "list"}));
        x.$("#detachBtn").addEventListener("click", () => {
            app.send({t: "detach"});
            app.openList();
        });
        x.$("#pasteBtn").addEventListener("click", async () => {
            try {
                app.paste(await navigator.clipboard.readText());
            } catch (e) {
                x.toast(x.i18n.t("term.pasteRefused"));
            }
            app.focusTerminal();
        });
    };
})(window.xtty);
