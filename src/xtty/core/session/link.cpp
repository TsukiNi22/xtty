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
##  @file link.cpp

File Description:
##  The client side of a daemon, of this computer or of another one
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/link.hpp"
#include <x/app/process/Command.hpp>
#include <x/app/paths/files.hpp>
#include <x/app/paths/Paths.hpp>
#include <algorithm>
#include <thread>
#include <memory>
#include <string>

namespace xtty::session { // namespace start

static constexpr std::size_t CHUNK = 64 * 1024;
static constexpr std::chrono::milliseconds SEND_TIMEOUT{5000};

void DaemonLink::write_(const std::string& frame)
{
    const std::lock_guard lock(this->_sending);

    if (!this->_stream.send(frame) || !this->_stream.drain(SEND_TIMEOUT))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Socket, "the daemon does not answer anymore");
}

void DaemonLink::sendData(std::string_view bytes)
{
    for (std::size_t at = 0; at < bytes.size(); at += CHUNK)
        this->write_(xtty::session::encode_frame(xtty::session::FrameType::Data, bytes.substr(at, CHUNK)));
}

std::optional<xtty::session::Frame> DaemonLink::receive(const std::chrono::milliseconds timeout)
{
    std::optional<xtty::session::Frame> frame = this->_reader.next();

    if (frame.has_value() || this->_closed) return frame;

    std::string bytes;

    this->_closed = !this->_stream.receive(bytes, timeout);
    this->_reader.feed(bytes);
    return this->_reader.next();
}

std::optional<x::app::Value> ILink::request(const x::app::Value& message, const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;

    this->send(message);
    while (std::chrono::steady_clock::now() < end) {
        const std::optional<xtty::session::Frame> frame = this->receive(std::chrono::milliseconds(50));

        if (frame.has_value() && frame->type == xtty::session::FrameType::Control) return xtty::session::parse_control(frame->payload);
        if (!frame.has_value() && this->closed()) break;
    }
    return std::nullopt;
}

std::unique_ptr<xtty::session::DaemonLink> reach_daemon(const std::filesystem::path& socket, const bool start)
{
    std::optional<x::net::LocalStream> stream = x::net::connect_local(socket);

    if (!stream.has_value() && start) {
        x::app::make_private_folder(socket.parent_path());
        x::app::DetachedOptions options;

        options.folder = socket.root_path(); // holds no folder of the caller
        options.console = false;             // no window on Windows
        (void)x::app::start_detached(x::app::executable_path().string(), {"daemon", "run"}, options);
        for (int i = 0; i < 100 && !stream.has_value(); ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
            stream = x::net::connect_local(socket);
        }
    }
    if (!stream.has_value()) return nullptr;
    return std::make_unique<xtty::session::DaemonLink>(std::move(*stream));
}

} // namespace end
