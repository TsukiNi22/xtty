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
##  @file HostStore.hpp

File Description:
##  The address book, kept in a plain file or in the vault
\**************************************************************/

#ifndef XTTY_HOSTSTORE_H
    #define XTTY_HOSTSTORE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>       // _cold, _nodiscard
    #include "Host.hpp"              // xtty::host::Host
    #include <x/app/paths/files.hpp> // x::app::read_file
    #include <filesystem>            // std::filesystem::path
    #include <optional>              // std::optional
    #include <string>                // std::string
    #include <vector>                // std::vector

namespace xtty::host { // namespace start

//----------------------------------------------------------------//
/* CLASS */
// Where the text of the address book is read and written
class IStorage {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::optional<std::string> read(void) = 0; // nullopt: nothing yet
        virtual void write(const std::string& content) = 0;
        // ------------ Operator ---------- //
        IStorage& operator=(const IStorage& other) = delete;
        IStorage& operator=(IStorage&& other) = delete;
        // ---------- Constructor --------- //
        IStorage() = default;
        IStorage(const IStorage& other) = delete;
        IStorage(IStorage&& other) = delete;
        // ----------- Destructor --------- //
        virtual ~IStorage() = default;
};

// A file of the user, mode 0600, written atomically
class FileStorage final: public xtty::host::IStorage {
    private:
        std::filesystem::path _file;
    public:
        // ---------- Pre-Function -------- //
        void write(const std::string& content) override;
        // ------------ Function ---------- //
        _nodiscard std::optional<std::string> read(void) override {return x::app::read_file(this->_file);};
        // ---------- Constructor --------- //
        explicit FileStorage(std::filesystem::path file): _file{std::move(file)} { /* Nothing */ };
};

/*
 * The hosts of xtty, saved after each change. Imported hosts of ~/.ssh/config are saved too, an own host of the same
 * name wins over them
*/
class HostStore {
    private:
        xtty::host::IStorage& _storage;
        std::vector<xtty::host::Host> _hosts; // sorted by name
        // ---------- Pre-Function -------- //
        void save_(void);
        _nodiscard std::vector<xtty::host::Host>::iterator lower_(std::string_view name);
    public:
        // ---------- Pre-Function -------- //
        void load(void); // throws Parser on a damaged book, nothing is overwritten
        void put(const xtty::host::Host& host); // added or replaced, throws InvalidArgument on a wrong host
        _nodiscard bool remove(std::string_view name);
        _nodiscard std::optional<xtty::host::Host> find(std::string_view name) const;
        // Returns how many hosts changed; the own hosts stay as they are
        _nodiscard std::size_t import(const std::vector<xtty::host::Host>& hosts);
        // Hosts matching every word in their name, address, user or tags
        _nodiscard std::vector<xtty::host::Host> search(std::string_view query) const;
        // ------------ Function ---------- //
        _nodiscard inline const std::vector<xtty::host::Host>& hosts(void) const {return this->_hosts;};
        // ---------- Constructor --------- //
        explicit HostStore(xtty::host::IStorage& storage): _storage{storage} { /* Nothing */ };
};

} // namespace end

#endif /* XTTY_HOSTSTORE_H */
