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
##  @file process.hpp

File Description:
##  What the daemon asks of the system: starting itself, being told to stop
\**************************************************************/

#ifndef XTTY_PROCESS_H
    #define XTTY_PROCESS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _cold, _nodiscard
    #include <filesystem>      // std::filesystem::path
    #include <chrono>          // std::chrono::milliseconds
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xtty::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// The file of this program. Throws when the system does not give it
_cold _nodiscard std::filesystem::path own_executable(void);
// Left running on its own, without terminal. Throws when it cannot be started
_cold void spawn_detached(const std::filesystem::path& program, const std::vector<std::string>& arguments);
// Before any thread: the requests to stop are then only seen by wait_stop
_cold void catch_stop(void);
// Waits at most `timeout`; true: asked to stop
_nodiscard bool wait_stop(const std::chrono::milliseconds timeout);

} // namespace end

#endif /* XTTY_PROCESS_H */
