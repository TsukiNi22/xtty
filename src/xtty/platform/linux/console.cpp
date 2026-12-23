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
##  The terminal of this program in raw mode: Linux
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/platform/console.hpp"
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <iostream>
#include <cerrno>
#include <poll.h>
#include <string>
#include <array>

namespace xtty::platform { // namespace start

struct RawConsole::State {
    struct termios former = {};
};

RawConsole::RawConsole()
: _state{std::make_unique<State>()}
{
    if (::isatty(STDIN_FILENO) == 0 || ::tcgetattr(STDIN_FILENO, &this->_state->former) != 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "this command needs a terminal");

    struct termios raw = this->_state->former;

    ::cfmakeraw(&raw);
    (void)::tcsetattr(STDIN_FILENO, TCSANOW, &raw);
}

RawConsole::~RawConsole()
{
    (void)::tcsetattr(STDIN_FILENO, TCSADRAIN, &this->_state->former);
}

x::term::Size RawConsole::size(void) const
{
    struct winsize size = {};

    if (::ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) != 0 || size.ws_col == 0 || size.ws_row == 0) return {80, 24};
    return {size.ws_col, size.ws_row};
}

bool RawConsole::read(std::string& out, const std::chrono::milliseconds timeout)
{
    struct pollfd entry = {STDIN_FILENO, POLLIN, 0};

    if (::poll(&entry, 1, static_cast<int>(timeout.count())) <= 0) return true;

    std::array<char, 4096> buffer;
    const ssize_t count = ::read(STDIN_FILENO, buffer.data(), buffer.size());

    if (count > 0) {
        out.append(buffer.data(), static_cast<std::size_t>(count));
        return true;
    }
    return count < 0 && (errno == EINTR || errno == EAGAIN);
}

void RawConsole::write(std::string_view bytes)
{
    while (!bytes.empty()) {
        const ssize_t count = ::write(STDOUT_FILENO, bytes.data(), bytes.size());

        if (count > 0) bytes.remove_prefix(static_cast<std::size_t>(count));
        else if (errno != EINTR && errno != EAGAIN) break;
    }
}

std::optional<std::string> read_secret(const std::string& prompt)
{
    std::string secret;
    struct termios former = {};
    const bool terminal = ::isatty(STDIN_FILENO) != 0 && ::tcgetattr(STDIN_FILENO, &former) == 0;

    if (terminal) {
        struct termios hidden = former;

        hidden.c_lflag &= ~static_cast<tcflag_t>(ECHO);
        std::cerr << prompt << std::flush;
        (void)::tcsetattr(STDIN_FILENO, TCSAFLUSH, &hidden);
    }

    const bool read = static_cast<bool>(std::getline(std::cin, secret));

    if (terminal) {
        (void)::tcsetattr(STDIN_FILENO, TCSAFLUSH, &former);
        std::cerr << std::endl;
    }
    if (!read) return std::nullopt;
    return secret;
}

} // namespace end
