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
##  @file protocol.hpp

File Description:
##  Frames and messages between the xtty daemon and its clients
\**************************************************************/

#ifndef XTTY_PROTOCOL_H
    #define XTTY_PROTOCOL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _cold, _hot, _nodiscard
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <string_view>               // std::string_view
    #include <optional>                  // std::optional
    #include <cstdint>                   // std::uint8_t
    #include <string>                    // std::string

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class FrameType: std::uint8_t {
    Control = 1, // a JSON object with its kind in "t"
    Data = 2,    // bytes of the terminal
};

//----------------------------------------------------------------//
/* STRUCT */
// On the wire: length of the payload (4 bytes, big endian), type (1 byte), payload
struct Frame {
    xtty::session::FrameType type = xtty::session::FrameType::Control;
    std::string payload;
};

//----------------------------------------------------------------//
/* CLASS */
class FrameReader {
    private:
        std::string _buffer;
    public:
        static constexpr std::size_t MAX_PAYLOAD = 1024 * 1024;
        // ---------- Pre-Function -------- //
        // The next whole frame; throws InvalidArgument on an unknown type or a payload too large
        _hot _nodiscard std::optional<xtty::session::Frame> next(void);
        // ------------ Function ---------- //
        inline void feed(std::string_view bytes) {this->_buffer.append(bytes);};
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_hot _nodiscard std::string encode_frame(const xtty::session::FrameType type, std::string_view payload);
// The text of a control message, without the frame
_nodiscard inline std::string control_text(const x::app::Value& message)   {return message.dump(-1, ' ', false, x::app::Value::error_handler_t::replace);};
_nodiscard inline std::string encode_control(const x::app::Value& message) {return xtty::session::encode_frame(xtty::session::FrameType::Control, xtty::session::control_text(message));};
// nullopt: not a JSON object with a text "t"
_nodiscard std::optional<x::app::Value> parse_control(std::string_view text);
// The text of a member, "" when absent or not a text
_nodiscard std::string text_member(const x::app::Value& message, const char* key);
// The number of a member inside [low, high], fallback when absent or out of them
_nodiscard int number_member(const x::app::Value& message, const char* key, const int low, const int high, const int fallback);

} // namespace end

#endif /* XTTY_PROTOCOL_H */
