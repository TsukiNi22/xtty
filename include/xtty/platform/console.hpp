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
##  @file console.hpp

File Description:
##  The terminal this program runs in, taken as is: raw bytes and secrets
\**************************************************************/

#ifndef XTTY_CONSOLE_H
    #define XTTY_CONSOLE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _cold, _hot, _nodiscard
    #include <x/term/grid/Cell.hpp> // x::term::Size
    #include <string_view>          // std::string_view
    #include <optional>             // std::optional
    #include <chrono>               // std::chrono::milliseconds
    #include <memory>               // std::unique_ptr
    #include <string>               // std::string

namespace xtty::platform { // namespace start

//----------------------------------------------------------------//
/* CLASS */
// Raw mode while it lives, the former one put back after
class RawConsole {
    private:
        struct State;
        std::unique_ptr<State> _state;
    public:
        // ---------- Pre-Function -------- //
        _nodiscard x::term::Size size(void) const;
        // Appends what was typed, waits at most `timeout`; false: the input ended
        _hot _nodiscard bool read(std::string& out, const std::chrono::milliseconds timeout);
        _hot void write(std::string_view bytes);
        // ---------- Operator ------------ //
        xtty::platform::RawConsole& operator=(const xtty::platform::RawConsole& other) = delete;
        // ---------- Constructor --------- //
        // Throws InvalidAction without a terminal
        RawConsole();
        RawConsole(const xtty::platform::RawConsole& other) = delete;
        // ---------- Destructor ---------- //
        ~RawConsole();
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// One line from the terminal without echo, or from the input when it is not one; nullopt: nothing to read
_cold _nodiscard std::optional<std::string> read_secret(const std::string& prompt);

} // namespace end

#endif /* XTTY_CONSOLE_H */
