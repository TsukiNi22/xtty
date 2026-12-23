/* xtty web client: texts in English and French */
"use strict";

x.i18n.register({
    "top.theme": {en: "Theme", fr: "Thème"},
    "status.offline": {en: "offline", fr: "hors ligne"},
    "status.connecting": {en: "connecting", fr: "connexion"},
    "status.pending": {en: "waiting", fr: "en attente"},
    "status.connected": {en: "connected", fr: "connecté"},

    "connect.title": {en: "Connect to this computer", fr: "Se connecter à cet ordinateur"},
    "connect.lead": {en: "Enter the code shown by `xtty pair` on the host.", fr: "Saisissez le code affiché par `xtty pair` sur l'hôte."},
    "connect.code": {en: "Pairing code", fr: "Code d'appairage"},
    "connect.codeHelp": {en: "Not needed for a trusted device.", fr: "Inutile pour un appareil de confiance."},
    "connect.name": {en: "Name of this device", fr: "Nom de cet appareil"},
    "connect.remember": {en: "Remember this device (trusted after approval)", fr: "Retenir cet appareil (de confiance après approbation)"},
    "connect.fingerprint": {en: "Host fingerprint (compare with the host)", fr: "Empreinte de l'hôte (à comparer avec l'hôte)"},
    "connect.submit": {en: "Connect", fr: "Se connecter"},
    "connect.forget": {en: "Forget this device", fr: "Oublier cet appareil"},
    "connect.codeNeeded": {en: "Enter the pairing code of the host.", fr: "Saisissez le code d'appairage de l'hôte."},
    "connect.insecure": {en: "This page must be opened with https.", fr: "Cette page doit être ouverte en https."},

    "wait.connecting": {en: "Connecting", fr: "Connexion"},
    "wait.pending": {en: "Waiting for approval", fr: "En attente d'approbation"},
    "wait.pendingText": {en: "Accept this device on the host (`xtty pair`).", fr: "Acceptez cet appareil sur l'hôte (`xtty pair`)."},
    "wait.lost": {en: "Connection lost", fr: "Connexion perdue"},
    "wait.lostText": {en: "The sessions keep running on the host.", fr: "Les sessions continuent sur l'hôte."},
    "wait.reconnecting": {en: "Reconnecting in {seconds} s", fr: "Reconnexion dans {seconds} s"},
    "wait.denied": {en: "Refused by the host", fr: "Refusé par l'hôte"},
    "wait.proof": {en: "The host could not prove it is the paired one.", fr: "L'hôte n'a pas pu prouver qu'il est celui appairé."},
    "wait.retry": {en: "Reconnect", fr: "Reconnecter"},
    "wait.back": {en: "Back", fr: "Retour"},

    "list.title": {en: "Sessions", fr: "Sessions"},
    "list.refresh": {en: "Refresh", fr: "Actualiser"},
    "list.disconnect": {en: "Disconnect", fr: "Se déconnecter"},
    "list.name": {en: "Session name", fr: "Nom de la session"},
    "list.open": {en: "Open", fr: "Ouvrir"},
    "list.empty": {en: "No session yet.", fr: "Aucune session pour le moment."},
    "list.clients": {en: "{clients} connected", fr: "{clients} connecté(s)"},
    "list.kill": {en: "End", fr: "Terminer"},
    "list.killConfirm": {en: "End the session {name}? What runs in it is stopped.", fr: "Terminer la session {name} ? Ce qui y tourne sera arrêté."},

    "term.detach": {en: "Sessions", fr: "Sessions"},
    "term.paste": {en: "Paste", fr: "Coller"},
    "term.keys": {en: "Keys", fr: "Touches"},
    "term.pasteRefused": {en: "The clipboard cannot be read: paste with the keyboard.", fr: "Le presse-papiers est illisible : collez au clavier."},
    "term.exit": {en: "Session ended (code {code}).", fr: "Session terminée (code {code})."},

    "term.readOnly": {en: "read only", fr: "lecture seule"},
    "term.viewers": {en: "shared: {count}", fr: "partagé : {count}"},

    "notify.enable": {en: "Notify me", fr: "Me notifier"},
    "notify.on": {en: "Notifications are on.", fr: "Notifications activées."},
    "notify.refused": {en: "Notifications are blocked by the browser.", fr: "Notifications bloquées par le navigateur."},
});
