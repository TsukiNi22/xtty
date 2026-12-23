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
##  @file console.cpp

File Description:
##  The console of this program in raw mode: Windows
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/platform/console.hpp"
#include <windows.h>
#include <iostream>
#include <string>
#include <array>

namespace xtty::platform { // namespace start

struct RawConsole::State {
    HANDLE input = ::GetStdHandle(STD_INPUT_HANDLE);
    HANDLE output = ::GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD formerInput = 0;
    DWORD formerOutput = 0;
    UINT codePage = 0;
};

RawConsole::RawConsole()
: _state{std::make_unique<State>()}
{
    State& state = *this->_state;

    if (!::GetConsoleMode(state.input, &state.formerInput) || !::GetConsoleMode(state.output, &state.formerOutput))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "this command needs a console");
    state.codePage = ::GetConsoleOutputCP();
    (void)::SetConsoleOutputCP(CP_UTF8);
    (void)::SetConsoleMode(state.input, ENABLE_VIRTUAL_TERMINAL_INPUT);
    (void)::SetConsoleMode(state.output, state.formerOutput | ENABLE_VIRTUAL_TERMINAL_PROCESSING | DISABLE_NEWLINE_AUTO_RETURN);
}

RawConsole::~RawConsole()
{
    (void)::SetConsoleMode(this->_state->input, this->_state->formerInput);
    (void)::SetConsoleMode(this->_state->output, this->_state->formerOutput);
    (void)::SetConsoleOutputCP(this->_state->codePage);
}

x::term::Size RawConsole::size(void) const
{
    CONSOLE_SCREEN_BUFFER_INFO info = {};

    if (!::GetConsoleScreenBufferInfo(this->_state->output, &info)) return {80, 24};
    return {info.srWindow.Right - info.srWindow.Left + 1, info.srWindow.Bottom - info.srWindow.Top + 1};
}

bool RawConsole::read(std::string& out, const std::chrono::milliseconds timeout)
{
    if (::WaitForSingleObject(this->_state->input, static_cast<DWORD>(timeout.count())) != WAIT_OBJECT_0) return true;

    INPUT_RECORD record = {};
    DWORD count = 0;

    // ReadFile would block on a resize or focus event: those are taken out first
    while (::PeekConsoleInputW(this->_state->input, &record, 1, &count) && count == 1) {
        if (record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown) break;
        (void)::ReadConsoleInputW(this->_state->input, &record, 1, &count);
    }
    if (count == 0) return true;

    std::array<char, 4096> buffer;
    DWORD read = 0;

    if (!::ReadFile(this->_state->input, buffer.data(), static_cast<DWORD>(buffer.size()), &read, nullptr)) return false;
    out.append(buffer.data(), read);
    return true;
}

void RawConsole::write(std::string_view bytes)
{
    while (!bytes.empty()) {
        DWORD written = 0;

        if (!::WriteFile(this->_state->output, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr) || written == 0) break;
        bytes.remove_prefix(written);
    }
}

std::optional<std::string> read_secret(const std::string& prompt)
{
    const HANDLE input = ::GetStdHandle(STD_INPUT_HANDLE);
    DWORD former = 0;
    const bool console = ::GetConsoleMode(input, &former) != 0;
    std::string secret;

    if (console) {
        std::cerr << prompt << std::flush;
        (void)::SetConsoleMode(input, former & ~static_cast<DWORD>(ENABLE_ECHO_INPUT));
    }

    const bool read = static_cast<bool>(std::getline(std::cin, secret));

    if (console) {
        (void)::SetConsoleMode(input, former);
        std::cerr << std::endl;
    }
    if (!read) return std::nullopt;
    return secret;
}

} // namespace end
