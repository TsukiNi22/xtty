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
##  Socket of this computer (AF_UNIX): Linux
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/platform/local_socket.hpp"
#include <sys/socket.h>
#include <sys/stat.h>
#include <algorithm>
#include <sys/un.h>
#include <unistd.h>
#include <utility>
#include <cstring>
#include <cerrno>
#include <poll.h>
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
    struct pollfd entry = {fd, events, 0};

    return ::poll(&entry, 1, static_cast<int>(timeout.count())) > 0;
}

static int new_socket(void)
{
    const int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0); // xstyle: ignore LU-SOCKET

    if (fd == -1) refuse(utils::exception::InternalCode::Socket, std::strerror(errno));
    return fd;
}

void LocalStream::close_(void) noexcept
{
    if (this->_fd != -1) (void)::close(this->_fd);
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
        const ssize_t count = ::send(this->_fd, this->_pending.data() + sent, this->_pending.size() - sent, MSG_DONTWAIT | MSG_NOSIGNAL);

        if (count > 0) {
            sent += static_cast<std::size_t>(count);
            continue;
        }
        if (errno == EINTR) continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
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
    const ssize_t count = ::recv(this->_fd, buffer.data(), buffer.size(), MSG_DONTWAIT);

    if (count > 0) {
        out.append(buffer.data(), static_cast<std::size_t>(count));
        return true;
    }
    return count < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK);
}

LocalListener::LocalListener(std::filesystem::path file)
: _file{std::move(file)}
{
    const struct sockaddr_un address = address_of(this->_file);

    if (xtty::platform::connect_local(this->_file).has_value())
        refuse(utils::exception::InternalCode::InvalidAction, "a daemon already listens on " + this->_file.string());
    (void)::unlink(this->_file.c_str()); // left by a daemon that was killed
    this->_fd = new_socket();

    const mode_t mask = ::umask(0177);
    const int bound = ::bind(this->_fd, reinterpret_cast<const struct sockaddr*>(&address), sizeof(address));

    (void)::umask(mask);
    if (bound != 0 || ::listen(this->_fd, 16) != 0) {
        const std::string reason = std::strerror(errno);

        (void)::close(this->_fd);
        refuse(utils::exception::InternalCode::Socket, this->_file.string() + ": " + reason);
    }
}

LocalListener::~LocalListener()
{
    (void)::close(this->_fd);
    (void)::unlink(this->_file.c_str());
}

std::optional<xtty::platform::LocalStream> LocalListener::accept(void)
{
    if (!wait_for(this->_fd, POLLIN, std::chrono::milliseconds(0))) return std::nullopt;

    const int fd = ::accept4(this->_fd, nullptr, nullptr, SOCK_CLOEXEC);

    if (fd == -1) return std::nullopt;

    struct ucred credentials = {};
    socklen_t length = sizeof(credentials);

    // The mode of the file already refuses other accounts, checked again here
    if (::getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &credentials, &length) != 0 || credentials.uid != ::getuid()) {
        (void)::close(fd);
        return std::nullopt;
    }
    return xtty::platform::LocalStream(fd);
}

std::optional<xtty::platform::LocalStream> connect_local(const std::filesystem::path& file)
{
    const struct sockaddr_un address = address_of(file);
    xtty::platform::LocalStream stream(new_socket());

    if (::connect(stream.fd(), reinterpret_cast<const struct sockaddr*>(&address), sizeof(address)) != 0) return std::nullopt;
    return stream;
}

} // namespace end
