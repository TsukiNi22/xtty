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
##  @file record.hpp

File Description:
##  Recordings of terminal sessions in the asciinema v2 format
\**************************************************************/
#ifndef XTTY_RECORD_H
    #define XTTY_RECORD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _cold, _hot, _nodiscard
    #include <x/term/pty/Session.hpp> // x::term::Session, x::term::Size
    #include <string_view>            // std::string_view
    #include <filesystem>             // std::filesystem::path
    #include <fstream>                // std::ofstream
    #include <cstdint>                // std::uint64_t
    #include <chrono>                 // std::chrono::steady_clock
    #include <memory>                 // std::shared_ptr
    #include <string>                 // std::string
    #include <vector>                 // std::vector

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct CastEvent {
    double time = 0;  // seconds since the start
    char kind = 'o';  // 'o' output, 'r' resize ("80x24")
    std::string data;
};

struct Cast {
    int cols = 80;
    int rows = 24;
    std::int64_t created = 0; // seconds since the epoch
    std::string title;
    std::vector<xtty::session::CastEvent> events;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Follows a session and writes what it shows, the screen of the start first. Nothing typed is written.
 * The file is private (0600). Pulled by its owner, on one thread
*/
class Tape {
    private:
        std::shared_ptr<x::term::Session> _session;
        std::filesystem::path _file;
        std::ofstream _stream;
        std::chrono::steady_clock::time_point _start;
        std::uint64_t _next = 0;
        x::term::Size _size;
        std::string _pending; // a character cut at the end of a read
        // ---------- Pre-Function -------- //
        _hot void event_(const char kind, std::string_view data);
        _hot void output_(std::string_view bytes);
    public:
        // ---------- Pre-Function -------- //
        // Writes what is new, and the size when it changed
        _hot void pull(void);
        // ------------ Function ---------- //
        _nodiscard inline const std::filesystem::path& file(void) const {return this->_file;};
        // A write that failed (full disk): the recording stops there
        _nodiscard inline bool failed(void) const                      {return !this->_stream.good();};
        // ---------- Constructor --------- //
        // Throws Write when the file cannot be created or exists
        Tape(std::shared_ptr<x::term::Session> session, std::filesystem::path file, std::string_view title);
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The bytes of `text` that end on a whole UTF-8 character
_hot _nodiscard std::size_t whole_utf8(std::string_view text);
// <folder>/<name>-YYYYmmdd-HHMMSS.cast (UTC), with -2, -3... when taken
_cold _nodiscard std::filesystem::path cast_file(const std::filesystem::path& folder, std::string_view name);
// Throws Parser when the file is not an asciinema v2 recording; lines cut by a crash are left out
_cold _nodiscard xtty::session::Cast load_cast(const std::filesystem::path& file);
// Removes the recordings of the folder older than `days`; returns how many
_cold std::size_t prune_casts(const std::filesystem::path& folder, const int days, const std::filesystem::file_time_type now);

} // namespace end

#endif /* XTTY_RECORD_H */
