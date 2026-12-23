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

static constexpr std::array<std::array<const char*, 3>, 32> TEXTS = {{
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
}};

x::design::Texts make_texts(std::string_view language)
{
    x::design::Texts texts(x::design::resolve_language(language));

    for (const std::array<const char*, 3>& entry: TEXTS)
        texts.add(entry[0], entry[1], entry[2]);
    return texts;
}

} // namespace end
