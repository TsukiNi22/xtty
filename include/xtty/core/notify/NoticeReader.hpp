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
##  @file NoticeReader.hpp

File Description:
##  What a program tells the user through its output: end of a command, message, bell
\**************************************************************/

#ifndef XTTY_NOTICEREADER_H
    #define XTTY_NOTICEREADER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _hot, _cold, _nodiscard
    #include <string_view>     // std::string_view
    #include <optional>        // std::optional
    #include <cstdint>         // std::int64_t
    #include <chrono>          // std::chrono::steady_clock, std::chrono::seconds
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xtty::notify { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Kind {
    Command, // a command ran long and ended
    Message, // the program sent a text
    Bell,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Notice {
    xtty::notify::Kind kind = xtty::notify::Kind::Bell;
    std::string title;
    std::string body;
    int code = -1;            // of the command, -1 unknown
    std::int64_t seconds = 0; // the command ran this long
};

//----------------------------------------------------------------//
/* CLASS */
// Follows one output, whatever the pieces it comes in: OSC 133 (shell integration), OSC 9, OSC 777 and BEL
class NoticeReader {
    private:
        enum class State {
            Text,
            Escape,
            Command,       // inside an OSC
            CommandEscape, // ESC inside it
        };
        static constexpr std::size_t MAX_SEQUENCE = 4096;
        xtty::notify::NoticeReader::State _state = xtty::notify::NoticeReader::State::Text;
        std::string _sequence;
        std::optional<std::chrono::steady_clock::time_point> _started; // the command running
        std::optional<std::chrono::steady_clock::time_point> _rang;
        // ---------- Pre-Function -------- //
        _cold void sequence_(std::vector<xtty::notify::Notice>& notices, const std::chrono::steady_clock::time_point now, const std::chrono::seconds longer);
        void bell_(std::vector<xtty::notify::Notice>& notices, const std::chrono::steady_clock::time_point now);
    public:
        // ---------- Pre-Function -------- //
        // The notices of these bytes; a command tells its end when it ran `longer` or more, 0: never
        _hot _nodiscard std::vector<xtty::notify::Notice> read(std::string_view bytes, const std::chrono::steady_clock::time_point now, const std::chrono::seconds longer);
        // ------------ Function ---------- //
        // Bytes were lost
        inline void reset(void) {this->_state = xtty::notify::NoticeReader::State::Text; this->_sequence.clear();};
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The name of a kind in a message
_nodiscard std::string_view kind_name(const xtty::notify::Kind kind);
// What a shell loads to mark its commands (bash, zsh, fish), nullopt: another shell
_nodiscard std::optional<std::string_view> shell_integration(std::string_view shell);

} // namespace end

#endif /* XTTY_NOTICEREADER_H */
