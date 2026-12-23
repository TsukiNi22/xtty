/* xtty web client: pairing, authentication and the messages of the host */
"use strict";

(function (app) {
    const PROTOCOL = 1;
    const DELAYS = [1, 2, 4, 8, 15];
    const encoder = new TextEncoder();
    let info = {};
    let nonce = null;
    let serverNonce = null;
    let secret = null; /* the device secret used for this connection */
    let attempts = 0;
    let retry = 0;
    let closedByUs = false;

    const base64 = bytes => btoa(String.fromCharCode(...bytes));
    const unbase64 = text => Uint8Array.from(atob(text || ""), c => c.charCodeAt(0));
    const hex = bytes => Array.from(bytes, b => b.toString(16).padStart(2, "0")).join("");
    const unhex = text => Uint8Array.from(String(text || "").replace(/[^0-9a-f]/gi, "").match(/../g) || [], pair => parseInt(pair, 16));

    function device() {
        try {
            const value = JSON.parse(x.store.get("xtty.device", "null"));

            return value && value.id && value.secret ? value : null;
        } catch (e) {
            return null;
        }
    }

    function forget() {
        x.store.set("xtty.device", "null");
        x.$("#forgetBtn").hidden = true;
    }

    /*
     * transcript = "xtty-auth-v1|" + role, server nonce, client nonce, fingerprint. A browser cannot read the TLS
     * certificate: the fingerprint is the one announced by /api/info, TLS itself protects the channel
     */
    async function proof(role) {
        const parts = [encoder.encode("xtty-auth-v1|" + role), serverNonce, nonce, unhex(info.fingerprint)];
        const data = new Uint8Array(parts.reduce((size, part) => size + part.length, 0));
        let at = 0;

        for (const part of parts) {
            data.set(part, at);
            at += part.length;
        }
        const key = await crypto.subtle.importKey("raw", secret, {name: "HMAC", hash: "SHA-256"}, false, ["sign"]);

        return new Uint8Array(await crypto.subtle.sign("HMAC", key, data));
    }

    function wait(title, text, canRetry) {
        x.$("#waitTitle").textContent = title;
        x.$("#waitText").textContent = text;
        x.$("#retryBtn").hidden = !canRetry;
        app.show("waitView");
    }

    function error(text) {
        const node = x.$("#connectError");

        node.textContent = text;
        node.hidden = !text;
    }

    function showConnect(text) {
        clearTimeout(retry);
        app.disconnect();
        /* A guest has nothing to pair: the reason is all there is to show */
        if (app.share) {
            app.status("offline");
            wait(x.i18n.t("wait.denied"), text || "", true);
            return;
        }
        error(text || "");
        x.$("#forgetBtn").hidden = !device();
        app.status("offline");
        app.show("connectView");
    }

    async function challenge(message) {
        const known = device();
        const code = x.$("#codeInput").value.replace(/[^A-Za-z0-9]/g, "").toUpperCase();

        serverNonce = unbase64(message.nonce);
        if (message.host) x.$("#hostName").textContent = message.host;
        if (message.known && known) {
            secret = unhex(known.secret);
            app.send({t: "auth", method: "device", proof: hex(await proof("client")), remember: true});
            return;
        }
        if (!code) {
            showConnect(x.i18n.t("connect.codeNeeded"));
            x.$("#codeInput").focus();
            return;
        }
        secret = null;
        app.send({t: "auth", method: "code", code, remember: x.$("#rememberInput").checked});
    }

    async function welcome(message) {
        if (app.share && message.share) {
            app.ready = true;
            attempts = 0;
            app.status("connected");
            app.guest(message.share);
            return;
        }
        if (secret && hex(await proof("server")) !== String(message.proof || "").toLowerCase()) {
            app.disconnect();
            wait(x.i18n.t("wait.denied"), x.i18n.t("wait.proof"), false);
            return;
        }
        if (message.device && message.device.id && message.device.secret)
            x.store.set("xtty.device", JSON.stringify({id: message.device.id, secret: message.device.secret}));
        x.$("#codeInput").value = "";
        app.ready = true;
        attempts = 0;
        app.status("connected");
        if (app.wanted) app.attach(app.wanted);
        else app.openList();
    }

    function control(message) {
        switch (message.t) {
            case "challenge": challenge(message).catch(e => showConnect(String(e.message || e))); break;
            case "welcome": welcome(message).catch(e => showConnect(String(e.message || e))); break;
            case "pending":
                app.status("pending");
                wait(x.i18n.t("wait.pending"), x.i18n.t("wait.pendingText"), false);
                break;
            case "denied":
                app.disconnect();
                app.status("offline");
                wait(x.i18n.t("wait.denied"), message.reason || "", true);
                break;
            case "sessions": app.showSessions(message.list || []); break;
            case "attached": app.attached(message.name); break;
            case "detached": break;
            case "exit":
                if (app.share) {
                    app.disconnect();
                    app.status("offline");
                    wait(x.i18n.t("term.exit", {code: message.code}), "", false);
                    break;
                }
                x.toast(x.i18n.t("term.exit", {code: message.code}));
                app.openList();
                break;
            case "size": app.mirror(message.cols, message.rows); break;
            case "viewers": app.viewers(message.watching + message.controlling); break;
            case "notify": app.notify(message); break;
            case "error":
                if (!app.ready) {
                    showConnect(message.message);
                    break;
                }
                x.toast(message.message);
                if (!app.session && !app.share) app.openList();
                break;
            default: break;
        }
    }

    /* A code the host already has no use for (guest, connected device) changes nothing */
    function paired(code) {
        if (app.share || app.ready) return;
        x.$("#codeInput").value = String(code || "");
        app.connect();
    }

    function lost() {
        const delay = DELAYS[Math.min(attempts, DELAYS.length - 1)];

        app.status("offline");
        /* Without a remembered device a new code is needed: no retry by itself */
        if (!device() && !app.share) {
            wait(x.i18n.t("wait.lost"), x.i18n.t("wait.lostText"), true);
            return;
        }
        attempts += 1;
        wait(x.i18n.t("wait.lost"), x.i18n.t("wait.reconnecting", {seconds: delay}), true);
        retry = setTimeout(app.connect, delay * 1000);
    }

    app.disconnect = function () {
        app.ready = false;
        app.session = "";
        if (!app.socket) return;
        closedByUs = true;
        app.socket.close(1000);
        app.socket = null;
    };

    app.connect = function () {
        clearTimeout(retry);
        app.disconnect();
        closedByUs = false;
        if (!window.crypto || !crypto.subtle) {
            showConnect(x.i18n.t("connect.insecure"));
            return;
        }
        nonce = crypto.getRandomValues(new Uint8Array(32));
        const name = x.$("#nameInput").value.trim() || app.os;

        if (!app.share) x.store.set("xtty.name", name);
        app.status("connecting");
        wait(x.i18n.t("wait.connecting"), "", false);

        const socket = new WebSocket("wss://" + location.host + "/ws");

        socket.binaryType = "arraybuffer";
        app.socket = socket;
        socket.onopen = () => {
            if (app.share) {
                app.send({t: "share", token: app.share});
                return;
            }

            const known = device();

            app.send({t: "hello", v: PROTOCOL, device: known ? known.id : "", nonce: base64(nonce), name, kind: app.kind, os: app.os});
        };
        socket.onmessage = event => {
            if (app.socket !== socket) return;
            if (typeof event.data !== "string") {
                app.write(new Uint8Array(event.data));
                return;
            }
            try {
                control(JSON.parse(event.data));
            } catch (e) {
                /* a message that is not one of ours */
            }
        };
        socket.onclose = () => {
            if (app.socket !== socket) return;
            app.socket = null;
            app.ready = false;
            app.session = "";
            if (!closedByUs) lost();
        };
    };

    app.setupConnect = async function () {
        x.$("#nameInput").value = x.store.get("xtty.name", app.os);
        x.$("#connectForm").addEventListener("submit", event => {
            event.preventDefault();
            attempts = 0;
            app.connect();
        });
        x.$("#forgetBtn").addEventListener("click", forget);
        x.$("#retryBtn").addEventListener("click", app.connect);
        x.$("#backBtn").addEventListener("click", () => {
            app.wanted = "";
            showConnect("");
        });
        x.$("#leaveBtn").addEventListener("click", () => {
            app.wanted = "";
            showConnect("");
        });
        try {
            const answer = await fetch("/api/info", {cache: "no-store"});

            if (answer.ok) info = await answer.json();
        } catch (e) {
            /* the websocket tells why the host cannot be reached */
        }
        x.$("#hostName").textContent = info.name || "";
        x.$("#fpText").textContent = info.fingerprint || "";
        x.$("#fpBox").hidden = !info.fingerprint;

        x.$("#forgetBtn").hidden = !device();
        /* A link to one session: the token stays in the address, after the '#' which is never sent to a server */
        app.share = new URLSearchParams(location.hash.slice(1)).get("share") || "";
        x.$("#backBtn").hidden = Boolean(app.share);
        /* The application gives the code of the scanned link to the page, never through the address */
        window.addEventListener("x-pairing-code", event => paired(event.detail));
        if (window.xPairingCode) paired(window.xPairingCode);
        else if (app.share || device()) app.connect();
    };
})(window.xtty);
