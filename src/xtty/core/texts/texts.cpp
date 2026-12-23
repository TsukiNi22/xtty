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
##  @file texts.cpp

File Description:
##  Table of the texts
\**************************************************************/

#include "xtty/core/texts/texts.hpp"
#include <x/design/Texts.hpp>
#include <string_view>
#include <array>

namespace xtty::texts { // namespace start

static constexpr std::array<std::array<const char*, 3>, 55> TEXTS = {{
    // key, English, French
    {"hosts.title", "Hosts", "Hôtes"},
    {"hosts.filter", "Filter", "Filtre"},
    {"hosts.local", "local shell", "shell local"},
    {"hosts.empty", "No host yet: Ctrl+N adds one", "Aucun hôte : Ctrl+N pour en ajouter un"},
    {"hosts.add", "New host: name [user@]address[:port]", "Nouvel hôte : nom [utilisateur@]adresse[:port]"},
    {"hosts.remove", "Remove the host {name}?", "Supprimer l'hôte {name} ?"},
    {"hosts.imported", "{count} hosts imported from the SSH configuration", "{count} hôtes importés de la configuration SSH"},
    {"hosts.invalid", "Expected: name [user@]address[:port]", "Attendu : nom [utilisateur@]adresse[:port]"},
    {"hint.open", "open", "ouvrir"},
    {"hint.add", "add", "ajouter"},
    {"hint.remove", "remove", "supprimer"},
    {"hint.import", "import", "importer"},
    {"hint.cancel", "cancel", "annuler"},
    {"hint.commands", "commands", "commandes"},
    {"hint.help", "help", "aide"},
    {"pane.ended", "ended (code {code}) - r: reconnect, x: close", "terminé (code {code}) - r : reconnecter, x : fermer"},
    {"pane.history", "history: -{lines} lines", "historique : -{lines} lignes"},
    {"pane.viewers", "shared: {count} connected", "partagé : {count} connecté(s)"},
    {"pane.broadcast", "typing in every pane", "saisie dans tous les panneaux"},
    {"pane.recording", "recording", "enregistrement"},
    {"broadcast.title", "Type in all these panes?", "Saisir dans tous ces panneaux ?"},
    {"broadcast.alone", "Typing in several panes needs two running panes in this tab.", "La saisie multiple demande deux panneaux actifs dans cet onglet."},
    {"record.title", "Recording", "Enregistrement"},
    {"hint.status", "Status", "État"},
    {"hint.wake", "Wake (Wake-on-LAN)", "Réveiller (Wake-on-LAN)"},
    {"wake.sent", "Wake-up packet sent to {name}", "Paquet de réveil envoyé à {name}"},
    {"record.saved", "Saved in {file}", "Enregistré dans {file}"},
    {"close.title", "Close this pane?", "Fermer ce panneau ?"},
    {"close.running", "Its program is still running.", "Son programme tourne encore."},
    {"quit.title", "Quit xtty?", "Quitter xtty ?"},
    {"quit.running", "{count} sessions will end (durable ones stay on their server).", "{count} sessions vont se terminer (les durables restent sur leur serveur)."},
    {"error.title", "Error", "Erreur"},
    {"help.title", "Commands (after the prefix {prefix})", "Commandes (après le préfixe {prefix})"},
    {"help.tabs", "c: new tab   n / p: next, previous   1-9: tab", "c : onglet   n / p : suivant, précédent   1-9 : onglet"},
    {"help.splits", "v: split right   s: split down   x: close", "v : couper à droite   s : couper en bas   x : fermer"},
    {"help.focus", "arrows: focus   H J K L: resize   o: next pane", "flèches : focus   H J K L : taille   o : panneau suivant"},
    {"help.others", "r: reconnect   u / d: history up, down", "r : reconnecter   u / d : historique haut, bas"},
    {"help.quit", "q: quit   prefix again: sent to the program", "q : quitter   préfixe encore : envoyé au programme"},
    {"tty.required", "A terminal is needed", "Un terminal est nécessaire"},
    {"gui.missing", "This build has no graphical interface", "Cette version n'a pas d'interface graphique"},
    {"vault.password", "Vault password", "Mot de passe du coffre"},
    {"vault.wrong", "Wrong password", "Mot de passe incorrect"},
    {"hint.download", "download", "télécharger"},
    {"hint.upload", "upload", "envoyer"},
    {"hint.folder", "new folder", "nouveau dossier"},
    {"hint.rename", "rename", "renommer"},
    {"hint.refresh", "refresh", "rafraîchir"},
    {"hint.up", "parent folder", "dossier parent"},
    {"hint.close", "close", "fermer"},
    {"hint.insert", "type it", "le taper"},
    {"help.tools", "f: files   i: snippet   /: search history   t: tunnel", "f : fichiers   i : extrait   / : chercher dans l'historique   t : tunnel"},
    {"help.share", "b: type in every pane (again: stop)   R: record the pane", "b : saisir dans tous les panneaux (encore : arrêter)   R : enregistrer le panneau"},
    {"files.title", "Files of {name}", "Fichiers de {name}"},
    {"files.busy", "working...", "en cours..."},
    {"files.upload", "Local file or folder to send", "Fichier ou dossier local à envoyer"},
    {"files.folder", "Name of the new folder", "Nom du nouveau dossier"},
    {"files.rename", "New name", "Nouveau nom"},
    {"files.remove", "Remove {name} from the host?", "Supprimer {name} de l'hôte ?"},
    {"files.replace", "Replace {name}?", "Remplacer {name} ?"},
    {"snippets.title", "Snippets", "Extraits"},
    {"snippets.empty", "No snippet: xtty snippet add <name> <command>", "Aucun extrait : xtty snippet add <nom> <commande>"},
    {"snippets.value", "Value of {name}", "Valeur de {name}"},
    {"search.title", "Search the history", "Chercher dans l'historique"},
    {"search.none", "Not found: {query}", "Introuvable : {query}"},
    {"tunnel.none", "This host has no forwarding", "Cet hôte n'a aucune redirection"},
    {"tunnel.exposed", "Reachable by other computers. Open the tunnel?", "Accessible par d'autres ordinateurs. Ouvrir le tunnel ?"},
}};

x::design::Texts make_texts(std::string_view language)
{
    x::design::Texts texts(x::design::resolve_language(language));

    for (const std::array<const char*, 3>& entry: TEXTS)
        texts.add(entry[0], entry[1], entry[2]);
    return texts;
}

} // namespace end
