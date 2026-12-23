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
##  @file NoticeReader.cpp

File Description:
##  What a program tells the user through its output: end of a command, message, bell
\**************************************************************/

#include "xtty/core/notify/NoticeReader.hpp"
#include <algorithm>
#include <charconv>
#include <utility>
#include <string>
#include <vector>

namespace xtty::notify { // namespace start

static constexpr std::chrono::seconds BELL_EVERY{2};
static constexpr std::size_t MAX_TEXT = 256;

static constexpr std::string_view BASH = R"sh(# xtty: tells the end of the long commands
case $- in *i*) ;; *) return 0 2>/dev/null ;; esac
__xtty_prompt() { local code=$?; printf '\033]133;D;%s\007' "$code"; return "$code"; }
PS0=$'\e]133;C\a'"${PS0-}"
PROMPT_COMMAND="__xtty_prompt${PROMPT_COMMAND:+;$PROMPT_COMMAND}"
)sh";

static constexpr std::string_view ZSH = R"sh(# xtty: tells the end of the long commands
__xtty_preexec() { printf '\033]133;C\007' }
__xtty_precmd() { printf '\033]133;D;%s\007' $? }
autoload -Uz add-zsh-hook
add-zsh-hook preexec __xtty_preexec
add-zsh-hook precmd __xtty_precmd
)sh";

static constexpr std::string_view FISH = R"sh(# xtty: tells the end of the long commands
function __xtty_preexec --on-event fish_preexec
    printf '\033]133;C\007'
end
function __xtty_postexec --on-event fish_postexec
    printf '\033]133;D;%s\007' $status
end
)sh";

// A text of a program as a notification shows it
static std::string clean(std::string_view text)
{
    std::string result(text.substr(0, MAX_TEXT));

    std::erase_if(result, [](const char c) {return static_cast<unsigned char>(c) < 0x20 || c == 0x7F;});
    return result;
}

std::vector<xtty::notify::Notice> NoticeReader::read(std::string_view bytes, const std::chrono::steady_clock::time_point now, const std::chrono::seconds longer)
{
    std::vector<xtty::notify::Notice> notices;

    for (const char c: bytes) {
        switch (this->_state) {
            case State::Text:
                if (c == '\x1B') this->_state = State::Escape;
                else if (c == '\x07') this->bell_(notices, now);
                break;
            case State::Escape:
                if (c == ']') {
                    this->_state = State::Command;
                    this->_sequence.clear();
                } else {
                    this->_state = State::Text;
                }
                break;
            case State::Command:
                if (c == '\x07') {
                    this->sequence_(notices, now, longer);
                    this->_state = State::Text;
                } else if (c == '\x1B') {
                    this->_state = State::CommandEscape;
                } else if (this->_sequence.size() < MAX_SEQUENCE) {
                    this->_sequence += c;
                }
                break;
            case State::CommandEscape:
                if (c == '\\') this->sequence_(notices, now, longer);
                this->_state = State::Text;
                break;
        }
    }
    return notices;
}

void NoticeReader::bell_(std::vector<xtty::notify::Notice>& notices, const std::chrono::steady_clock::time_point now)
{
    // A program ringing in a loop does not flood
    if (this->_rang.has_value() && now - *this->_rang < BELL_EVERY) return;
    this->_rang = now;
    notices.push_back({xtty::notify::Kind::Bell, "", "", -1, 0});
}

void NoticeReader::sequence_(std::vector<xtty::notify::Notice>& notices, const std::chrono::steady_clock::time_point now, const std::chrono::seconds longer)
{
    const std::string_view text = this->_sequence;

    if (text == "133;C") {
        this->_started = now;
    } else if (text.starts_with("133;D")) {
        const std::optional<std::chrono::steady_clock::time_point> started = std::exchange(this->_started, std::nullopt);

        if (!started.has_value() || longer.count() <= 0 || now - *started < longer) return;

        xtty::notify::Notice notice{xtty::notify::Kind::Command, "", "", -1, std::chrono::duration_cast<std::chrono::seconds>(now - *started).count()};

        if (text.size() > 6) (void)std::from_chars(text.data() + 6, text.data() + text.size(), notice.code);
        notices.push_back(std::move(notice));
    } else if (text.starts_with("9;")) {
        // "9;4;..." is the progress bar of ConEmu, not a message
        if (!text.starts_with("9;4;") && text.size() > 2)
            notices.push_back({xtty::notify::Kind::Message, "", clean(text.substr(2)), -1, 0});
    } else if (text.starts_with("777;notify;")) {
        const std::string_view rest = text.substr(11);
        const std::size_t cut = rest.find(';');

        if (cut == std::string_view::npos) notices.push_back({xtty::notify::Kind::Message, "", clean(rest), -1, 0});
        else notices.push_back({xtty::notify::Kind::Message, clean(rest.substr(0, cut)), clean(rest.substr(cut + 1)), -1, 0});
    }
}

std::string_view kind_name(const xtty::notify::Kind kind)
{
    switch (kind) {
        case xtty::notify::Kind::Command: return "command";
        case xtty::notify::Kind::Message: return "message";
        case xtty::notify::Kind::Bell:    break;
    }
    return "bell";
}

std::optional<std::string_view> shell_integration(std::string_view shell)
{
    if (shell == "bash") return BASH;
    if (shell == "zsh") return ZSH;
    if (shell == "fish") return FISH;
    return std::nullopt;
}

} // namespace end
