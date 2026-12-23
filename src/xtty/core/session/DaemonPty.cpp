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
##  @file DaemonPty.cpp

File Description:
##  A session of the daemon seen as a terminal of this process
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/DaemonPty.hpp"
#include <algorithm>
#include <optional>
#include <cstring>
#include <string>

namespace xtty::session { // namespace start

void DaemonPty::start(const x::term::PtyOptions& options)
{
    if (this->_link != nullptr)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "session already started");
    this->_link = this->_open();
    if (this->_link == nullptr)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "the xtty daemon cannot be reached");
    // The daemon tells the viewers of a session only when there are some
    if (this->_viewers != nullptr) this->_viewers->set(this->_key, 0);

    const std::optional<x::app::Value> answer = this->_link->request({
        {"t", "attach"}, {"name", this->_name}, {"create", true},
        {"program", options.program}, {"arguments", options.arguments}, {"folder", options.folder.string()},
        {"cols", options.size.cols}, {"rows", options.size.rows},
    });

    if (!answer.has_value() || xtty::session::text_member(*answer, "t") != "attached")
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process,
            answer.has_value() ? xtty::session::text_member(*answer, "message") : std::string("the daemon did not answer"));
}

std::size_t DaemonPty::read(std::span<char> out, const std::chrono::milliseconds timeout)
{
    this->_reader.store(std::this_thread::get_id());
    if (this->_link == nullptr) return x::term::IPty::CLOSED;
    if (this->_buffer.empty() && !this->_ended.load()) {
        const std::optional<xtty::session::Frame> frame = this->_link->receive(timeout);

        if (!frame.has_value()) {
            if (this->_link->closed()) this->_ended.store(true);
        } else if (frame->type == xtty::session::FrameType::Data) {
            this->_buffer = frame->payload;
        } else if (const std::optional<x::app::Value> message = xtty::session::parse_control(frame->payload)) {
            if (xtty::session::text_member(*message, "t") == "exit") {
                this->_code.store(xtty::session::number_member(*message, "code", 0, 255, 0));
                this->_ended.store(true);
            }
            if (this->_viewers != nullptr && xtty::session::text_member(*message, "t") == "viewers")
                this->_viewers->set(this->_key, message->value("watching", 0) + message->value("controlling", 0));
        }
    }
    if (this->_buffer.empty()) {
        if (!this->_ended.load()) return 0;
        if (this->_viewers != nullptr) this->_viewers->set(this->_key, 0);
        return x::term::IPty::CLOSED;
    }

    const std::size_t count = std::min(out.size(), this->_buffer.size());

    std::memcpy(out.data(), this->_buffer.data(), count);
    this->_buffer.erase(0, count);
    return count;
}

void DaemonPty::write(std::string_view bytes)
{
    // Written by the reading thread: answers of the screen to a query, which the daemon gave already
    if (std::this_thread::get_id() == this->_reader.load() || this->_link == nullptr || this->_ended.load()) return;
    try {
        this->_link->sendData(bytes);
    } catch (const utils::exception::IException&) {
        this->_ended.store(true);
    }
}

void DaemonPty::resize(const x::term::Size size)
{
    if (this->_link == nullptr || this->_ended.load()) return;
    try {
        this->_link->send({{"t", "resize"}, {"cols", size.cols}, {"rows", size.rows}});
    } catch (const utils::exception::IException&) {
        this->_ended.store(true);
    }
}

void DaemonPty::terminate(void)
{
    if (this->_link == nullptr || this->_ended.exchange(true)) return;
    try {
        this->_link->send({{"t", "detach"}});
    } catch (const utils::exception::IException&) {
        return; // the daemon is gone, nothing to detach from
    }
}

} // namespace end
