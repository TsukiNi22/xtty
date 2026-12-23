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
##  @file predict.cpp

File Description:
##  What is typed, shown before a slow link echoes it
\**************************************************************/
#include "xtty/core/session/predict.hpp"
#include <x/term/text/unicode.hpp>
#include <algorithm>
#include <string>

namespace xtty::session { // namespace start

static constexpr std::chrono::milliseconds SLOW{30};       // an echo below is not worth a guess
static constexpr std::chrono::milliseconds PATIENCE{1000}; // an echo not seen by then will not come
static constexpr int DELAYS = 4;                           // as many echoes late: the same
static constexpr double SMOOTH = 0.125;                    // weight of the last echo in the delay

// One cell wide, what a key of the keyboard writes
static bool plain(const char32_t ch)
{
    return ch >= U' ' && ch != U'\x7f' && x::term::char_width(ch) == 1;
}

void Predictor::typed(std::string_view bytes, const x::term::Vt& screen, const std::chrono::steady_clock::time_point now)
{
    if (this->_mode == xtty::session::Prediction::Never || bytes.empty()) return;
    this->update(screen, now);
    // Backspace takes a guess back; on what is already echoed there is nothing to guess
    if (bytes == "\x7f" || bytes == "\b") {
        if (!this->_pending.empty()) this->_pending.pop_back();
        return;
    }

    const std::u32string text = x::term::to_utf32(bytes);

    if (screen.modes().alternate || !std::ranges::all_of(text, plain)) {
        this->reset();
        return;
    }
    for (const char32_t ch: text) {
        x::term::Point at = this->cursor().value_or(screen.cursor().at);

        // The wrap to the next line is left to the far side
        if (at.x >= screen.size().cols - 1) {
            this->reset();
            return;
        }
        this->_pending.push_back({at, ch, now});
    }
}

void Predictor::update(const x::term::Vt& screen, const std::chrono::steady_clock::time_point now)
{
    const x::term::Point cursor = screen.cursor().at;

    if (screen.modes().alternate) {
        this->reset();
        return;
    }
    while (!this->_pending.empty()) {
        const xtty::session::Guess& first = this->_pending.front();

        // The cursor went past it on its line: the far side wrote there
        if (cursor.y != first.at.y) {
            this->reset();
            return;
        }
        if (cursor.x <= first.at.x) break;
        if (screen.screen().at(first.at.x, first.at.y).ch != first.ch) {
            this->reset();
            return;
        }

        const std::chrono::duration<double, std::milli> delay = now - first.typed;

        this->_delay = this->_delay.count() > 0 ? this->_delay * (1 - SMOOTH) + delay * SMOOTH : delay;
        this->_echoes = true;
        this->_pending.erase(this->_pending.begin());
    }
    if (this->_pending.empty()) return;
    if (now - this->_pending.front().typed > std::max<std::chrono::duration<double, std::milli>>(PATIENCE, this->_delay * DELAYS))
        this->reset();
}

std::span<const xtty::session::Guess> Predictor::shown(void) const
{
    const bool wanted = this->_mode == xtty::session::Prediction::Always
        || (this->_mode == xtty::session::Prediction::Auto && this->_delay >= SLOW);

    return wanted && this->_echoes ? std::span<const xtty::session::Guess>(this->_pending) : std::span<const xtty::session::Guess>{};
}

std::optional<x::term::Point> Predictor::cursor(void) const
{
    if (this->_pending.empty()) return std::nullopt;
    return x::term::Point{this->_pending.back().at.x + 1, this->_pending.back().at.y};
}

void Predictor::reset(void)
{
    this->_pending.clear();
    this->_echoes = false;
}

} // namespace end
