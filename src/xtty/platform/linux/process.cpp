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
##  @file process.cpp

File Description:
##  Starting a detached program and catching the signals to stop: Linux
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/platform/process.hpp"
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <csignal>
#include <cstring>
#include <cerrno>
#include <string>
#include <vector>
#include <ctime>

namespace xtty::platform { // namespace start

static sigset_t stop_signals(void)
{
    sigset_t set;

    (void)sigemptyset(&set);
    (void)sigaddset(&set, SIGINT);
    (void)sigaddset(&set, SIGTERM);
    (void)sigaddset(&set, SIGHUP);
    return set;
}

std::filesystem::path own_executable(void) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return std::filesystem::read_symlink("/proc/self/exe");
}

void spawn_detached(const std::filesystem::path& program, const std::vector<std::string>& arguments)
{
    const std::string file = program.string();
    std::vector<char*> argv = {const_cast<char*>(file.c_str())};

    for (const std::string& argument: arguments)
        argv.push_back(const_cast<char*>(argument.c_str()));
    argv.push_back(nullptr);

    const pid_t child = ::fork(); // xstyle: ignore LU-SYSCALL

    if (child == -1) throw utils::exception::ErrorException(utils::exception::InternalCode::Process, std::strerror(errno));
    if (child == 0) {
        // Forked twice and in its own session: no terminal, no zombie; only calls safe after fork
        (void)::setsid();
        if (::fork() != 0) ::_exit(0); // xstyle: ignore LU-SYSCALL

        const int null = ::open("/dev/null", O_RDWR);
        sigset_t none;

        (void)::dup2(null, 0); // xstyle: ignore LU-SYSCALL
        (void)::dup2(null, 1); // xstyle: ignore LU-SYSCALL
        (void)::dup2(null, 2); // xstyle: ignore LU-SYSCALL
        (void)::close_range(3, ~0U, 0);
        (void)sigemptyset(&none);
        (void)::sigprocmask(SIG_SETMASK, &none, nullptr);
        (void)::chdir("/");
        (void)::execv(file.c_str(), argv.data());
        ::_exit(127);
    }
    (void)::waitpid(child, nullptr, 0);
}

void catch_stop(void)
{
    const sigset_t set = stop_signals();

    (void)::sigprocmask(SIG_BLOCK, &set, nullptr);
}

bool wait_stop(const std::chrono::milliseconds timeout)
{
    const sigset_t set = stop_signals();
    const struct timespec wait = {
        static_cast<time_t>(timeout.count() / 1000),
        static_cast<long>((timeout.count() % 1000) * 1000000),
    };

    return ::sigtimedwait(&set, nullptr, &wait) > 0;
}

} // namespace end
