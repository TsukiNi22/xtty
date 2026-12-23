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
##  @file predict.hpp

File Description:
##  What is typed, shown before a slow link echoes it
\**************************************************************/
#ifndef XTTY_PREDICT_H
    #define XTTY_PREDICT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _hot, _nodiscard
    #include <x/term/vt/Vt.hpp> // x::term::Vt, Point
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <chrono>           // std::chrono::steady_clock
    #include <vector>           // std::vector
    #include <span>             // std::span

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Prediction {
    Auto, // only when the echo is slow
    Always,
    Never,
};

//----------------------------------------------------------------//
/* STRUCT */
// A character typed and not yet on the screen
struct Guess {
    x::term::Point at; // on the screen
    char32_t ch = U' ';
    std::chrono::steady_clock::time_point typed;
};

//----------------------------------------------------------------//
/* CLASS */
/*
 * Local echo of a terminal (the idea of mosh, written anew). Nothing is shown before one character of the line came
 * back from the far side: a password, which is not echoed, never appears. Any key that is not a character (Enter,
 * an arrow, a control) starts over, as does a full screen program.
*/
class Predictor {
    private:
        std::vector<xtty::session::Guess> _pending; // oldest first
        std::chrono::duration<double, std::milli> _delay{0}; // of the echo, smoothed
        xtty::session::Prediction _mode;
        bool _echoes = false; // since the last start
    public:
        // ---------- Pre-Function -------- //
        // bytes: what the key sends; screen: as it is when the key is pressed
        _hot void typed(std::string_view bytes, const x::term::Vt& screen, const std::chrono::steady_clock::time_point now);
        // To call after the far side wrote, and from time to time
        _hot void update(const x::term::Vt& screen, const std::chrono::steady_clock::time_point now);
        // The characters to draw over the screen, empty when they are not to be shown
        _hot _nodiscard std::span<const xtty::session::Guess> shown(void) const;
        // Where the cursor will be, nullopt: where the screen has it
        _hot _nodiscard std::optional<x::term::Point> cursor(void) const;
        void reset(void);
        // ------------ Function ---------- //
        _nodiscard inline bool pending(void) const {return !this->_pending.empty();};
        // ---------- Constructor --------- //
        explicit Predictor(const xtty::session::Prediction mode = xtty::session::Prediction::Auto): _mode{mode} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* FUNCTION */
// The setting echo.prediction
_cold _nodiscard inline xtty::session::Prediction prediction_of(std::string_view name) {return name == "always" ? xtty::session::Prediction::Always : name == "never" ? xtty::session::Prediction::Never : xtty::session::Prediction::Auto;};

} // namespace end

#endif /* XTTY_PREDICT_H */
