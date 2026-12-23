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
##  @file Browser.hpp

File Description:
##  A remote folder being looked at: what both interfaces show of sftp, its actions run beside them
\**************************************************************/

#ifndef XTTY_BROWSER_H
    #define XTTY_BROWSER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include "sftp.hpp"        // xtty::transfer::Sftp
    #include <filesystem>      // std::filesystem::path
    #include <functional>      // std::function
    #include <cstdint>         // std::uint64_t
    #include <utility>         // std::pair
    #include <thread>          // std::jthread
    #include <string>          // std::string
    #include <vector>          // std::vector
    #include <mutex>           // std::mutex

namespace xtty::transfer { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
// An action of the browser: from the folder shown, the folder to show then and what was done
using BrowserAction = std::function<std::pair<std::string, std::string>(const std::string&)>;

//----------------------------------------------------------------//
/* STRUCT */
struct BrowserState {
    std::string folder;
    std::vector<xtty::transfer::RemoteFile> files;
    std::string message; // what the last action did, or why it failed
    bool failed = false;
    bool busy = false;
    std::uint64_t version = 0; // grows with every change
};

//----------------------------------------------------------------//
/* CLASS */
/*
 * One action at a time: every one of them returns false while another is under way. The folder is listed again after
 * each, a failed one leaves the view as it was
*/
class Browser {
    private:
        std::stop_source _stop;
        xtty::transfer::Sftp _sftp;
        std::function<void(void)> _changed; // called from the thread of the action
        mutable std::mutex _lock;
        xtty::transfer::BrowserState _state;
        std::jthread _worker;

        // ---------- Pre-Function -------- //
        bool start_(xtty::transfer::BrowserAction action);
        void run_(const xtty::transfer::BrowserAction& action, const std::string& folder);

    public:
        // ---------- Pre-Function -------- //
        bool open(const std::string& path = {}); // relative to the folder shown; empty: where the connection starts
        bool up(void);
        bool refresh(void);
        bool download(const xtty::transfer::RemoteFile& file, const std::filesystem::path& folder); // into this local folder
        bool upload(const std::filesystem::path& local); // into the folder shown
        bool makeFolder(const std::string& name);
        bool remove(const xtty::transfer::RemoteFile& file);
        bool rename(const xtty::transfer::RemoteFile& file, const std::string& name);
        _nodiscard xtty::transfer::BrowserState state(void) const;

        // ------------ Function ---------- //
        inline void wait(void) {if (this->_worker.joinable()) this->_worker.join();}; // until the action under way ends

        // ---------- Constructor --------- //
        Browser(std::vector<std::string> arguments, xtty::transfer::SftpRunner runner, std::function<void(void)> changed = {});
        Browser(const Browser& other) = delete;
        Browser(Browser&& other) = delete;

        // ------------ Operator ---------- //
        Browser& operator=(const Browser& other) = delete;
        Browser& operator=(Browser&& other) = delete;

        // ----------- Destructor --------- //
        ~Browser(); // cuts the action under way
};

} // namespace end

#endif /* XTTY_BROWSER_H */
