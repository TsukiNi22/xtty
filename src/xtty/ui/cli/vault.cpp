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
##  @file vault.cpp

File Description:
##  Commands of the vault, and its unlocking before the address book is used
\**************************************************************/

#define _Arguments
#define _Exception
#include <utils/utils.hpp>
#include "xtty/platform/console.hpp"
#include "xtty/ui/cli/commands.hpp"
#include <x/security/crypto/bytes.hpp>
#include <x/app/process/Command.hpp>
#include <x/app/paths/files.hpp>
#include <filesystem>
#include <algorithm>
#include <iostream>
#include <optional>
#include <string>

namespace xtty::cli { // namespace start

static constexpr int ATTEMPTS = 3;
static constexpr std::size_t MAX_KEY = 64 * 1024;
static constexpr int TTL = 3600; // seconds a loaded key stays in the agent

static int failed(const std::string& reason)
{
    std::cerr << "xtty: " << reason << std::endl;
    return 1;
}

static bool confirmed(const std::string& question)
{
    std::string answer;

    std::cerr << question << " [y/N] " << std::flush;
    return std::getline(std::cin, answer) && (answer == "y" || answer == "Y" || answer == "yes");
}

bool unlock_book(xtty::context::Context& context)
{
    if (!context.locked()) return true;
    for (int i = 0; i < ATTEMPTS; ++i) {
        std::optional<std::string> password = xtty::platform::read_secret("Vault password: ");

        if (!password.has_value()) break;

        const bool opened = context.unlock(*password);

        x::security::wipe(*password);
        if (opened) return true;
        std::cerr << "xtty: wrong password" << std::endl;
    }
    return false;
}

// Asked twice; "" when both do not match
static std::string new_password(void)
{
    std::optional<std::string> first = xtty::platform::read_secret("New password of the vault: ");
    std::optional<std::string> second = xtty::platform::read_secret("Again: ");

    if (!first.has_value() || !second.has_value() || *first != *second) return "";
    x::security::wipe(*second);
    return *first;
}

static int create(xtty::context::Context& context)
{
    if (context.vault().exists()) return failed("a vault already exists: " + context.vaultFile().string());

    std::string password = new_password();

    if (password.empty()) return failed("the two passwords differ");

    const std::optional<std::string> book = x::app::read_file(context.hostsFile());

    context.vault().create(password, {book.value_or(""), {}});
    x::security::wipe(password);
    // Removed only once the vault is written: the book now lives there
    std::filesystem::remove(context.hostsFile());
    std::cout << "vault created: the address book is now encrypted (xtty vault dissolve takes it out)" << std::endl;
    return 0;
}

static int dissolve(xtty::context::Context& context)
{
    if (!context.vault().content().keys.empty()) return failed("remove the keys of the vault first (xtty vault keys): they exist nowhere else");
    if (!confirmed("Write the address book unencrypted and remove the vault?")) return 1;
    if (!context.vault().content().hosts.empty()) x::app::write_file(context.hostsFile(), context.vault().content().hosts);
    context.vault().destroy();
    return 0;
}

static int add_key(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::filesystem::path file = request.word(2);
    const std::optional<std::string> data = x::app::read_file(file, MAX_KEY);

    if (!data.has_value() || data->find("PRIVATE KEY") == std::string::npos) return failed("not a private key: " + file.string());

    const std::string name = request.word(3).empty() ? file.filename().string() : request.word(3);

    context.vault().addKey(name, *data);
    std::cout << "key " << name << " added; the file " << file.string() << " is left as it is" << std::endl;
    return 0;
}

// Given to ssh-add on its input: never written to the disk
static int load(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string asked = request.value("ttl", std::to_string(TTL));

    if (asked.empty() || asked.size() > 7 || !std::ranges::all_of(asked, [](const char c) {return c >= '0' && c <= '9';}))
        return xtty::cli::usage_error("xtty vault load [--ttl seconds]");

    int loaded = 0;

    for (const xtty::vault::VaultKey& key: context.vault().content().keys) {
        x::app::CommandOptions options;

        options.input = key.data.ends_with('\n') ? key.data : key.data + "\n";

        const x::app::CommandResult result = x::app::run_command("ssh-add", {"-t", asked, "-"}, options);

        x::security::wipe(options.input);
        if (result.code == 0) ++loaded;
        else std::cerr << "xtty: ssh-add refused " << key.name << std::endl;
    }
    std::cout << loaded << " key(s) in the agent for " << asked << " s" << std::endl;
    return static_cast<std::size_t>(loaded) == context.vault().content().keys.size() ? 0 : 1;
}

static int change_password(xtty::context::Context& context)
{
    std::string password = new_password();

    if (password.empty()) return failed("the two passwords differ");
    context.vault().changePassword(password);
    x::security::wipe(password);
    return 0;
}

int vault_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string action = request.word(1);
    const std::string usage = "xtty vault status|create|dissolve|password|keys|add-key <file> [name]|remove-key <name>|load [--ttl seconds]";

    if (action == "status") {
        std::cout << (context.vault().exists() ? "vault: " + context.vaultFile().string() : std::string("no vault")) << std::endl;
        return 0;
    }
    if (action == "create") return create(context);
    if (action != "dissolve" && action != "password" && action != "keys" && action != "add-key" && action != "remove-key" && action != "load")
        return xtty::cli::usage_error(usage);
    if (!context.vault().exists()) return failed("no vault (xtty vault create)");
    if (!xtty::cli::unlock_book(context)) return failed("the vault stays locked");
    if (action == "dissolve") return dissolve(context);
    if (action == "password") return change_password(context);
    if (action == "load") return load(context, request);
    if (action == "keys") {
        for (const xtty::vault::VaultKey& key: context.vault().content().keys)
            std::cout << key.name << std::endl;
        return 0;
    }
    if (request.word(2).empty()) return xtty::cli::usage_error(usage);
    if (action == "add-key") return add_key(context, request);
    if (!confirmed("Remove the key " + request.word(2) + " from the vault?")) return 1;
    if (!context.vault().removeKey(request.word(2))) return failed("no key of this name");
    return 0;
}

} // namespace end
