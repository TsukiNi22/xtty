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
##  @file Vault.hpp

File Description:
##  Encrypted file of the address book and of imported keys (argon2id, AES-256-GCM)
\**************************************************************/

#ifndef XTTY_VAULT_H
    #define XTTY_VAULT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>            // _cold, _nodiscard
    #include "../host/HostStore.hpp"      // xtty::host::IStorage
    #include <x/security/crypto/hash.hpp> // x::security::Argon2Cost
    #include <string_view>                // std::string_view
    #include <filesystem>                 // std::filesystem::path
    #include <optional>                   // std::optional
    #include <string>                     // std::string
    #include <vector>                     // std::vector

namespace xtty::vault { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// A private key kept only inside the vault
struct VaultKey {
    std::string name;
    std::string data;
};

struct Content {
    std::string hosts; // the text of the address book
    std::vector<xtty::vault::VaultKey> keys;
};

//----------------------------------------------------------------//
/* CLASS */
class Vault {
    private:
        std::filesystem::path _file;
        x::security::Argon2Cost _cost;
        std::string _salt;
        std::string _key; // empty: locked
        xtty::vault::Content _content;
        // ------------ Function ---------- //
        inline void derive_(std::string_view password) {this->_key = x::security::argon2id(password, this->_salt, this->_cost, 32);};
    public:
        static constexpr std::size_t MIN_PASSWORD = 8;
        // ---------- Pre-Function -------- //
        // Writes a new vault; throws when one exists or the password is too short
        _cold void create(std::string_view password, const xtty::vault::Content& content, const x::security::Argon2Cost& cost = {});
        // false: wrong password. Throws on a damaged file
        _cold _nodiscard bool open(std::string_view password);
        // Under a fresh nonce; throws InvalidAction when locked
        void save(void);
        // New salt and key, then saved
        _cold void changePassword(std::string_view password);
        // Removes the file; the content stays readable until lock()
        _cold void destroy(void);
        void lock(void) noexcept;
        // Throws InvalidArgument when a key has this name
        void addKey(const std::string& name, std::string data);
        _nodiscard bool removeKey(std::string_view name);
        // ------------ Function ---------- //
        _nodiscard inline bool exists(void) const                         {return std::filesystem::exists(this->_file);};
        _nodiscard inline bool unlocked(void) const                       {return !this->_key.empty();};
        _nodiscard inline const xtty::vault::Content& content(void) const {return this->_content;};
        inline void setHosts(std::string hosts)                           {this->_content.hosts = std::move(hosts);};
        // ---------- Operator ------------ //
        xtty::vault::Vault& operator=(const xtty::vault::Vault& other) = delete;
        // ---------- Constructor --------- //
        explicit Vault(std::filesystem::path file): _file{std::move(file)} { /* Nothing */ };
        Vault(const xtty::vault::Vault& other) = delete;
        // ---------- Destructor ---------- //
        ~Vault() {this->lock();};
};

// The address book: in the vault when there is one, else in its own file
class BookStorage final: public xtty::host::IStorage {
    private:
        xtty::host::FileStorage _plain;
        xtty::vault::Vault& _vault;
    public:
        // ---------- Pre-Function -------- //
        // Both throw InvalidAction when the vault is locked
        _nodiscard std::optional<std::string> read(void) override;
        void write(const std::string& content) override;
        // ---------- Constructor --------- //
        BookStorage(std::filesystem::path file, xtty::vault::Vault& vault): _plain{std::move(file)}, _vault{vault} { /* Nothing */ };
};

} // namespace end

#endif /* XTTY_VAULT_H */
