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
##  @file Request.hpp

File Description:
##  What the command line asks: command words and flags
\**************************************************************/

#ifndef XTTY_CLI_REQUEST_H
    #define XTTY_CLI_REQUEST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Arguments
    #define _Attribute
    #include <utils/utils.hpp>                // utils::arguments::ArgParser
    #include "../../core/context/Context.hpp" // xtty::context::Context
    #include <x/app/cli/common.hpp>           // x::app::Common
    #include <string_view>                    // std::string_view
    #include <string>                         // std::string
    #include <vector>                         // std::vector
    #include <map>                            // std::map

namespace xtty::cli { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Request {
    std::vector<std::string> words; // command and its arguments
    std::map<std::string, std::vector<std::string>, std::less<>> flags; // by id, one value per use
    x::app::Common common;
    int argc = 0; // of the process, for the graphical interface
    char** argv = nullptr;

    _nodiscard inline bool has(std::string_view flag) const {return this->flags.contains(flag);};
    // The last value given, else the fallback
    _nodiscard std::string value(std::string_view flag, std::string_view fallback = {}) const;
    _nodiscard std::vector<std::string> values(std::string_view flag) const;
    // The word at this place, "" when missing
    _nodiscard inline std::string word(const std::size_t index) const {return index < this->words.size() ? this->words[index] : std::string();};
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Declares every flag of xtty
void set_flags(utils::arguments::ArgParser& parser);
// The words and the flags apart, then the flags read by the parser. Throws on an unknown flag or a missing value
_nodiscard xtty::cli::Request parse_request(const utils::arguments::ArgParser& parser, const int argc, char** argv);

} // namespace end

#endif /* XTTY_CLI_REQUEST_H */
