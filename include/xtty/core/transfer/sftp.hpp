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
##  @file sftp.hpp

File Description:
##  Files of a host through the sftp program, one batch per action
\**************************************************************/

#ifndef XTTY_SFTP_H
    #define XTTY_SFTP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include <x/app/process/Command.hpp> // x::app::CommandResult
    #include <string_view>               // std::string_view
    #include <filesystem>                // std::filesystem::path
    #include <functional>                // std::function
    #include <stop_token>                // std::stop_token
    #include <optional>                  // std::optional
    #include <cstdint>                   // std::uint64_t
    #include <chrono>                    // std::chrono::milliseconds
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace xtty::transfer { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
// Runs sftp with these arguments and this batch on its input, killed when the stop is asked
using SftpRunner = std::function<x::app::CommandResult(const std::vector<std::string>&, const std::string&, const std::stop_token&)>;

//----------------------------------------------------------------//
/* STRUCT */
// One line of a listing
struct RemoteFile {
    std::string name;
    std::string mode; // like "drwxr-xr-x"
    std::uint64_t size = 0;
    std::string date; // as the server writes it

    _nodiscard inline bool folder(void) const {return this->mode.starts_with('d');};
    _nodiscard inline bool link(void) const   {return this->mode.starts_with('l');};
};

//----------------------------------------------------------------//
/* CLASS */
/*
 * The remote paths are given as they are: they are quoted for sftp, so that a space or a '*' stays a character.
 * Every action opens a connection, sftp and its configuration decide how: keys, agent, jump hosts
*/
class Sftp {
    private:
        std::vector<std::string> _arguments;
        xtty::transfer::SftpRunner _runner;
        std::stop_token _stop;
        // ---------- Pre-Function -------- //
        // Throws Process with what sftp said
        _nodiscard std::string run_(const std::string& batch) const;

    public:
        // ---------- Pre-Function -------- //
        // "" or ".": the folder the connection starts in; folders first, then by name, "." and ".." left out
        _nodiscard std::vector<xtty::transfer::RemoteFile> list(std::string_view path) const;
        // The folder the connection starts in
        _nodiscard std::string where(void) const;
        void get(std::string_view remote, const std::filesystem::path& local, const bool folder = false) const;
        void put(const std::filesystem::path& local, std::string_view remote) const; // a folder goes with what it holds
        void makeFolder(std::string_view path) const;
        void remove(std::string_view path, const bool folder) const; // a folder has to be empty
        void rename(std::string_view from, std::string_view to) const;

        // ---------- Constructor --------- //
        // arguments: of xtty::ssh::sftp_arguments; stop: ends the action under way
        Sftp(std::vector<std::string> arguments, xtty::transfer::SftpRunner runner, std::stop_token stop = {}): _arguments{std::move(arguments)}, _runner{std::move(runner)}, _stop{std::move(stop)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The sftp of this computer
_nodiscard xtty::transfer::SftpRunner process_sftp(const std::chrono::milliseconds timeout = std::chrono::hours(24));
// A path as one word of a batch; nullopt on a line break, which no word can hold
_nodiscard std::optional<std::string> sftp_quote(std::string_view path);
// The entries of the output of "ls -lan"
_nodiscard std::vector<xtty::transfer::RemoteFile> parse_listing(std::string_view output);
_nodiscard std::string join_remote(std::string_view folder, std::string_view name);
// "/" stays "/"
_nodiscard std::string parent_remote(std::string_view folder);
// The last part of a remote path
_nodiscard std::string remote_name(std::string_view path);

} // namespace end

#endif /* XTTY_SFTP_H */
