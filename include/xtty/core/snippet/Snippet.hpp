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
##  @file Snippet.hpp

File Description:
##  Library of commands with variables, typed into a session or run on a host
\**************************************************************/

#ifndef XTTY_SNIPPET_H
    #define XTTY_SNIPPET_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "../host/HostStore.hpp"  // xtty::host::IStorage
    #include <string_view>            // std::string_view
    #include <optional>               // std::optional
    #include <string>                 // std::string
    #include <vector>                 // std::vector
    #include <map>                    // std::map

namespace xtty::snippet { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
// The values of the variables, by name
using Values = std::map<std::string, std::string, std::less<>>;

//----------------------------------------------------------------//
/* STRUCT */
struct Snippet {
    std::string name;
    std::string command; // one line: {{name}} and {{name:default}} are its variables
    std::string note;    // what it is for

    bool operator==(const Snippet& other) const = default;
};

struct Variable {
    std::string name;
    std::string fallback;
    bool optional = false; // a default is given, even empty

    bool operator==(const Variable& other) const = default;
};

//----------------------------------------------------------------//
/* CLASS */
// The snippets of the user, saved after each change
class SnippetStore {
    private:
        xtty::host::IStorage& _storage;
        std::vector<xtty::snippet::Snippet> _snippets; // sorted by name
        // ---------- Pre-Function -------- //
        void save_(void);
        _nodiscard std::vector<xtty::snippet::Snippet>::iterator lower_(std::string_view name);

    public:
        // ---------- Pre-Function -------- //
        void load(void); // throws Parser on a damaged file, nothing is overwritten
        void put(const xtty::snippet::Snippet& snippet); // added or replaced, throws InvalidArgument on a wrong one
        _nodiscard bool remove(std::string_view name);
        _nodiscard std::optional<xtty::snippet::Snippet> find(std::string_view name) const;
        // Snippets holding every word in their name, command or note
        _nodiscard std::vector<xtty::snippet::Snippet> search(std::string_view query) const;

        // ------------ Function ---------- //
        _nodiscard inline const std::vector<xtty::snippet::Snippet>& snippets(void) const {return this->_snippets;};

        // ---------- Constructor --------- //
        explicit SnippetStore(xtty::host::IStorage& storage): _storage{storage} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Each variable once, in the order of the command; the first default given wins
_nodiscard std::vector<xtty::snippet::Variable> variables_of(std::string_view command);
// What is not a variable stays as written; nullopt: a variable has neither a value nor a default
_nodiscard std::optional<std::string> expand(std::string_view command, const xtty::snippet::Values& values);
// Why a snippet is refused, nullopt: it is fine
_nodiscard std::optional<std::string> check_snippet(const xtty::snippet::Snippet& snippet);

} // namespace end

#endif /* XTTY_SNIPPET_H */
