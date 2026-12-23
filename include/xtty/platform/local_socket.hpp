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
##  @file local_socket.hpp

File Description:
##  Socket of this computer (AF_UNIX) between the daemon and its clients
\**************************************************************/

#ifndef XTTY_LOCAL_SOCKET_H
    #define XTTY_LOCAL_SOCKET_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _cold, _hot, _nodiscard
    #include <string_view>     // std::string_view
    #include <filesystem>      // std::filesystem::path
    #include <optional>        // std::optional
    #include <chrono>          // std::chrono::milliseconds
    #include <string>          // std::string

namespace xtty::platform { // namespace start

//----------------------------------------------------------------//
/* CLASS */
// One connected side; nothing blocks unless a timeout says so
class LocalStream {
    private:
        std::string _pending; // not sent yet
        int _fd = -1;
        // ---------- Pre-Function -------- //
        void close_(void) noexcept;
    public:
        // ---------- Pre-Function -------- //
        // Queues and sends what can be; false: the other side is gone
        _hot _nodiscard bool send(std::string_view bytes);
        _hot _nodiscard bool flush(void);
        // Waits until everything is sent; false: gone or not sent in time
        _nodiscard bool drain(const std::chrono::milliseconds timeout);
        // Appends what arrived, waits at most `timeout` for it; false: closed
        _hot _nodiscard bool receive(std::string& out, const std::chrono::milliseconds timeout);
        // ------------ Function ---------- //
        _nodiscard inline std::size_t pending(void) const {return this->_pending.size();};
        _nodiscard inline int fd(void) const              {return this->_fd;};
        // ---------- Operator ------------ //
        xtty::platform::LocalStream& operator=(xtty::platform::LocalStream&& other) noexcept;
        xtty::platform::LocalStream& operator=(const xtty::platform::LocalStream& other) = delete;
        // ---------- Constructor --------- //
        explicit LocalStream(const int fd): _fd{fd} { /* Nothing */ };
        LocalStream(xtty::platform::LocalStream&& other) noexcept;
        LocalStream(const xtty::platform::LocalStream& other) = delete;
        // ---------- Destructor ---------- //
        ~LocalStream() {this->close_();};
};

class LocalListener {
    private:
        std::filesystem::path _file;
        int _fd = -1;
    public:
        // ---------- Pre-Function -------- //
        // nullopt: nobody waiting
        _nodiscard std::optional<xtty::platform::LocalStream> accept(void);
        // ------------ Function ---------- //
        _nodiscard inline int fd(void) const {return this->_fd;};
        // ---------- Operator ------------ //
        xtty::platform::LocalListener& operator=(const xtty::platform::LocalListener& other) = delete;
        // ---------- Constructor --------- //
        // Only for the user of this account. Throws when another process listens there or the path is too long
        explicit LocalListener(std::filesystem::path file);
        LocalListener(const xtty::platform::LocalListener& other) = delete;
        // ---------- Destructor ---------- //
        // Removes the file of the socket
        ~LocalListener();
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// nullopt: nobody listens there
_nodiscard std::optional<xtty::platform::LocalStream> connect_local(const std::filesystem::path& file);

} // namespace end

#endif /* XTTY_LOCAL_SOCKET_H */
