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
##  @file local_socket.cpp

File Description:
##  Socket of this computer (AF_UNIX): Windows 10 and after
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/platform/local_socket.hpp"
#include <winsock2.h>
#include <windows.h>
#include <afunix.h>
#include <utility>
#include <cstring>
#include <string>
#include <array>

namespace xtty::platform { // namespace start

static constexpr std::size_t CHUNK = 64 * 1024;

[[noreturn]] static void refuse(const utils::exception::InternalCode code, const std::string& info)
{
    throw utils::exception::ErrorException(code, info);
}

static struct sockaddr_un address_of(const std::filesystem::path& file)
{
    struct sockaddr_un address = {};
    const std::string path = file.string();

    address.sun_family = AF_UNIX;
    if (path.size() >= sizeof(address.sun_path))
        refuse(utils::exception::InternalCode::InvalidArgument, "path of the socket too long: " + path);
    std::memcpy(address.sun_path, path.c_str(), path.size() + 1);
    return address;
}

static bool wait_for(const int fd, const short events, const std::chrono::milliseconds timeout)
{
    WSAPOLLFD entry = {static_cast<SOCKET>(fd), events, 0};

    return ::WSAPoll(&entry, 1, static_cast<int>(timeout.count())) > 0;
}

static int new_socket(void)
{
    static const int started = [](void) {
        WSADATA data;

        return ::WSAStartup(MAKEWORD(2, 2), &data);
    }();
    const SOCKET socket = ::socket(AF_UNIX, SOCK_STREAM, 0); // xstyle: ignore LU-SOCKET
    u_long nonBlocking = 1;

    if (started != 0 || socket == INVALID_SOCKET) refuse(utils::exception::InternalCode::Socket, "no local socket");
    (void)::ioctlsocket(socket, FIONBIO, &nonBlocking);
    return static_cast<int>(socket);
}

void LocalStream::close_(void) noexcept
{
    if (this->_fd != -1) (void)::closesocket(static_cast<SOCKET>(this->_fd));
    this->_fd = -1;
}

LocalStream::LocalStream(xtty::platform::LocalStream&& other) noexcept
: _pending{std::move(other._pending)}, _fd{std::exchange(other._fd, -1)}
{ /* Nothing */ }

xtty::platform::LocalStream& LocalStream::operator=(xtty::platform::LocalStream&& other) noexcept
{
    if (this == &other) return *this;
    this->close_();
    this->_pending = std::move(other._pending);
    this->_fd = std::exchange(other._fd, -1);
    return *this;
}

bool LocalStream::send(std::string_view bytes)
{
    this->_pending.append(bytes);
    return this->flush();
}

bool LocalStream::flush(void)
{
    std::size_t sent = 0;

    while (sent < this->_pending.size()) {
        const int count = ::send(static_cast<SOCKET>(this->_fd), this->_pending.data() + sent, static_cast<int>(this->_pending.size() - sent), 0);

        if (count > 0) {
            sent += static_cast<std::size_t>(count);
            continue;
        }
        if (::WSAGetLastError() == WSAEWOULDBLOCK) break;
        return false;
    }
    this->_pending.erase(0, sent);
    return true;
}

bool LocalStream::drain(const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;

    while (this->flush()) {
        if (this->_pending.empty()) return true;

        const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(end - std::chrono::steady_clock::now());

        if (left.count() <= 0 || !wait_for(this->_fd, POLLOUT, left)) break;
    }
    return false;
}

bool LocalStream::receive(std::string& out, const std::chrono::milliseconds timeout)
{
    if (!wait_for(this->_fd, POLLIN, timeout)) return true;

    std::array<char, CHUNK> buffer;
    const int count = ::recv(static_cast<SOCKET>(this->_fd), buffer.data(), static_cast<int>(buffer.size()), 0);

    if (count > 0) {
        out.append(buffer.data(), static_cast<std::size_t>(count));
        return true;
    }
    return count < 0 && ::WSAGetLastError() == WSAEWOULDBLOCK;
}

LocalListener::LocalListener(std::filesystem::path file)
: _file{std::move(file)}
{
    const struct sockaddr_un address = address_of(this->_file);
    std::error_code error;

    if (xtty::platform::connect_local(this->_file).has_value())
        refuse(utils::exception::InternalCode::InvalidAction, "a daemon already listens on " + this->_file.string());
    std::filesystem::remove(this->_file, error); // left by a daemon that was killed
    this->_fd = new_socket();
    // The folder of the socket is in the profile of the user: its ACL keeps the other accounts out
    if (::bind(static_cast<SOCKET>(this->_fd), reinterpret_cast<const struct sockaddr*>(&address), sizeof(address)) != 0
        || ::listen(static_cast<SOCKET>(this->_fd), 16) != 0) {
        (void)::closesocket(static_cast<SOCKET>(this->_fd));
        refuse(utils::exception::InternalCode::Socket, "cannot listen on " + this->_file.string());
    }
}

LocalListener::~LocalListener()
{
    std::error_code error;

    (void)::closesocket(static_cast<SOCKET>(this->_fd));
    std::filesystem::remove(this->_file, error);
}

std::optional<xtty::platform::LocalStream> LocalListener::accept(void)
{
    if (!wait_for(this->_fd, POLLIN, std::chrono::milliseconds(0))) return std::nullopt;

    const SOCKET socket = ::accept(static_cast<SOCKET>(this->_fd), nullptr, nullptr);
    u_long nonBlocking = 1;

    if (socket == INVALID_SOCKET) return std::nullopt;
    (void)::ioctlsocket(socket, FIONBIO, &nonBlocking);
    return xtty::platform::LocalStream(static_cast<int>(socket));
}

std::optional<xtty::platform::LocalStream> connect_local(const std::filesystem::path& file)
{
    const struct sockaddr_un address = address_of(file);
    xtty::platform::LocalStream stream(new_socket());

    if (::connect(static_cast<SOCKET>(stream.fd()), reinterpret_cast<const struct sockaddr*>(&address), sizeof(address)) != 0
        && (::WSAGetLastError() != WSAEWOULDBLOCK || !wait_for(stream.fd(), POLLOUT, std::chrono::milliseconds(1000))))
        return std::nullopt;
    return stream;
}

} // namespace end
