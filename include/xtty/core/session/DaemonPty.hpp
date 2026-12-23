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
##  @file DaemonPty.hpp

File Description:
##  A session of the daemon seen as a terminal of this process
\**************************************************************/

#ifndef XTTY_DAEMONPTY_H
    #define XTTY_DAEMONPTY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>     // _cold, _hot, _nodiscard
    #include "link.hpp"            // xtty::session::DaemonLink
    #include <x/term/pty/IPty.hpp> // x::term::IPty
    #include <filesystem>          // std::filesystem::path
    #include <atomic>              // std::atomic
    #include <thread>              // std::thread::id
    #include <memory>              // std::unique_ptr
    #include <string>              // std::string

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* CLASS */
// Ending it detaches: the session keeps running in the daemon
class DaemonPty final: public x::term::IPty {
    private:
        std::filesystem::path _socket;
        std::string _name;
        std::unique_ptr<xtty::session::DaemonLink> _link;
        std::string _buffer; // received, not read yet
        std::atomic<std::thread::id> _reader;
        std::atomic<bool> _ended = false;
        std::atomic<int> _code = 0;
        bool _start; // the daemon is started when none runs
    public:
        // ---------- Pre-Function -------- //
        _cold void start(const x::term::PtyOptions& options) override;
        _hot _nodiscard std::size_t read(std::span<char> out, const std::chrono::milliseconds timeout) override;
        _hot void write(std::string_view bytes) override;
        void resize(const x::term::Size size) override;
        void terminate(void) override;
        // ------------ Function ---------- //
        _nodiscard std::optional<int> exitCode(void) override {return this->_ended.load() ? std::optional<int>(this->_code.load()) : std::nullopt;};
        _nodiscard long long pid(void) const override         {return -1;};
        // ---------- Constructor --------- //
        DaemonPty(std::filesystem::path socket, std::string name, const bool start = true)
        : _socket{std::move(socket)}, _name{std::move(name)}, _start{start}
        { /* Nothing */ };
};

} // namespace end

#endif /* XTTY_DAEMONPTY_H */
