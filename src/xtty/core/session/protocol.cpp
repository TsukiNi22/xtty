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
##  @file protocol.cpp

File Description:
##  Frames and messages between the xtty daemon and its clients
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/protocol.hpp"
#include <string>

namespace xtty::session { // namespace start

static constexpr std::size_t HEADER = 5;

std::optional<xtty::session::Frame> FrameReader::next(void)
{
    if (this->_buffer.size() < HEADER) return std::nullopt;

    std::size_t length = 0;

    for (std::size_t i = 0; i < 4; ++i)
        length = (length << 8) | static_cast<std::uint8_t>(this->_buffer[i]);

    const std::uint8_t type = static_cast<std::uint8_t>(this->_buffer[4]);

    if (length > FrameReader::MAX_PAYLOAD || (type != 1 && type != 2))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "bad frame of the daemon protocol");
    if (this->_buffer.size() < HEADER + length) return std::nullopt;

    xtty::session::Frame frame{static_cast<xtty::session::FrameType>(type), this->_buffer.substr(HEADER, length)};

    this->_buffer.erase(0, HEADER + length);
    return frame;
}

std::string encode_frame(const xtty::session::FrameType type, std::string_view payload)
{
    std::string frame;

    frame.reserve(HEADER + payload.size());
    for (int shift = 24; shift >= 0; shift -= 8)
        frame.push_back(static_cast<char>((payload.size() >> shift) & 0xFF));
    frame.push_back(static_cast<char>(type));
    frame.append(payload);
    return frame;
}

std::string encode_control(const x::app::Value& message)
{
    return xtty::session::encode_frame(xtty::session::FrameType::Control,
        message.dump(-1, ' ', false, x::app::Value::error_handler_t::replace));
}

std::optional<x::app::Value> parse_control(std::string_view text)
{
    x::app::Value message = x::app::Value::parse(text, nullptr, false);

    if (!message.is_object() || !message.contains("t") || !message["t"].is_string()) return std::nullopt;
    return message;
}

std::string text_member(const x::app::Value& message, const char* key)
{
    const auto it = message.find(key);

    return it != message.end() && it->is_string() ? it->get<std::string>() : std::string();
}

int number_member(const x::app::Value& message, const char* key, const int low, const int high, const int fallback)
{
    const auto it = message.find(key);

    if (it == message.end() || !it->is_number_integer()) return fallback;

    const long long value = it->get<long long>();

    return value < low || value > high ? fallback : static_cast<int>(value);
}

} // namespace end
