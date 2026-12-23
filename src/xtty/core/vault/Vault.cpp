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
##  @file Vault.cpp

File Description:
##  Encrypted file of the address book and of imported keys (argon2id, AES-256-GCM)
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/vault/Vault.hpp"
#include <x/security/crypto/random.hpp>
#include <x/security/crypto/bytes.hpp>
#include <x/security/crypto/aead.hpp>
#include <x/app/settings/access.hpp>
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <cstdint>
#include <string>

namespace xtty::vault { // namespace start

static constexpr std::string_view AAD = "xtty-vault-1";
static constexpr std::size_t SALT = 16;
static constexpr std::size_t NONCE = 12;
static constexpr std::size_t MAX_FILE = 16 * 1024 * 1024;

[[noreturn]] static void refuse(const utils::exception::InternalCode code, const std::string& info)
{
    throw utils::exception::ErrorException(code, info);
}

// The cost read from a file stays in bounds: no file makes the machine run out of memory
static std::uint32_t bounded(const x::app::Value& kdf, const char* key, const std::uint32_t high)
{
    const std::uint32_t value = kdf.value(key, 0U);

    if (value == 0 || value > high) refuse(utils::exception::InternalCode::InvalidArgument, "damaged vault: bad key derivation cost");
    return value;
}

static std::string decoded(const x::app::Value& file, const char* key)
{
    const std::optional<x::security::Bytes> bytes = x::security::from_base64(file.value(key, std::string()));

    if (!bytes.has_value()) refuse(utils::exception::InternalCode::InvalidArgument, std::string("damaged vault: bad ") + key);
    return *bytes;
}

void Vault::create(std::string_view password, const xtty::vault::Content& content, const x::security::Argon2Cost& cost)
{
    if (this->exists()) refuse(utils::exception::InternalCode::InvalidAction, "a vault already exists");
    this->_cost = cost;
    this->_content = content;
    this->changePassword(password);
}

void Vault::changePassword(std::string_view password)
{
    if (password.size() < Vault::MIN_PASSWORD)
        refuse(utils::exception::InternalCode::InvalidArgument, "the password of the vault needs " + std::to_string(Vault::MIN_PASSWORD) + " characters or more");
    this->_salt = x::security::random_bytes(SALT);
    x::security::wipe(this->_key);
    this->derive_(password);
    this->save();
}

bool Vault::open(std::string_view password)
{
    const std::optional<std::string> text = x::app::read_file(this->_file, MAX_FILE);

    if (!text.has_value()) refuse(utils::exception::InternalCode::InvalidAction, "no vault to open");

    const x::app::Value file = x::app::Value::parse(*text, nullptr, false);

    if (!file.is_object() || file.value("version", 0) != 1 || !file.contains("kdf") || !file["kdf"].is_object())
        refuse(utils::exception::InternalCode::InvalidArgument, "damaged or unknown vault: " + this->_file.string());
    this->_cost.memory = bounded(file["kdf"], "memory", 1024 * 1024);
    this->_cost.iterations = bounded(file["kdf"], "iterations", 32);
    this->_cost.lanes = bounded(file["kdf"], "lanes", 16);
    this->_salt = decoded(file, "salt");
    this->derive_(password);

    std::optional<x::security::Bytes> plain = x::security::aead_open(this->_key, decoded(file, "nonce"), AAD, decoded(file, "data"));

    if (!plain.has_value()) {
        this->lock();
        return false;
    }

    const x::app::Value content = x::app::Value::parse(*plain, nullptr, false);

    x::security::wipe(*plain);
    if (!content.is_object()) refuse(utils::exception::InternalCode::InvalidArgument, "damaged vault content");
    this->_content = {content.value("hosts", std::string()), {}};
    if (content.contains("keys")) {
        for (const x::app::Value& key: content["keys"])
            this->_content.keys.push_back({key.value("name", std::string()), key.value("data", std::string())});
    }
    return true;
}

void Vault::save(void)
{
    if (!this->unlocked()) refuse(utils::exception::InternalCode::InvalidAction, "the vault is locked");

    x::app::Value content = {{"hosts", this->_content.hosts}, {"keys", x::app::Value::array()}};

    for (const xtty::vault::VaultKey& key: this->_content.keys)
        content["keys"].push_back({{"name", key.name}, {"data", key.data}});

    std::string plain = content.dump();
    const std::string nonce = x::security::random_bytes(NONCE);
    const x::app::Value file = {
        {"version", 1},
        {"kdf", {{"name", "argon2id"}, {"memory", this->_cost.memory}, {"iterations", this->_cost.iterations}, {"lanes", this->_cost.lanes}}},
        {"salt", x::security::to_base64(this->_salt)},
        {"nonce", x::security::to_base64(nonce)},
        {"data", x::security::to_base64(x::security::aead_seal(this->_key, nonce, AAD, plain))},
    };

    x::security::wipe(plain);
    x::app::make_private_folder(this->_file.parent_path());
    x::app::write_file(this->_file, file.dump(2) + "\n", x::app::Access::Private);
}

void Vault::destroy(void)
{
    if (!this->unlocked()) refuse(utils::exception::InternalCode::InvalidAction, "the vault is locked");
    std::filesystem::remove(this->_file);
}

void Vault::lock(void) noexcept
{
    x::security::wipe(this->_key);
    x::security::wipe(this->_content.hosts);
    for (xtty::vault::VaultKey& key: this->_content.keys)
        x::security::wipe(key.data);
    this->_content.keys.clear();
}

void Vault::addKey(const std::string& name, std::string data)
{
    if (name.empty() || std::ranges::any_of(this->_content.keys, [&name](const xtty::vault::VaultKey& key) {return key.name == name;}))
        refuse(utils::exception::InternalCode::InvalidArgument, "a key needs a name not used yet: " + name);
    this->_content.keys.push_back({name, std::move(data)});
    this->save();
}

bool Vault::removeKey(std::string_view name)
{
    const std::size_t removed = std::erase_if(this->_content.keys, [name](const xtty::vault::VaultKey& key) {return key.name == name;});

    if (removed > 0) this->save();
    return removed > 0;
}

std::optional<std::string> BookStorage::read(void)
{
    if (!this->_vault.exists()) return this->_plain.read();
    if (!this->_vault.unlocked()) refuse(utils::exception::InternalCode::InvalidAction, "the vault is locked");
    if (this->_vault.content().hosts.empty()) return std::nullopt;
    return this->_vault.content().hosts;
}

void BookStorage::write(const std::string& content)
{
    if (!this->_vault.exists()) return this->_plain.write(content);
    if (!this->_vault.unlocked()) refuse(utils::exception::InternalCode::InvalidAction, "the vault is locked");
    this->_vault.setHosts(content);
    this->_vault.save();
}

} // namespace end
