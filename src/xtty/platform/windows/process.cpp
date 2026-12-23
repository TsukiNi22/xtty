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
##  Starting a detached program and catching the requests to stop: Windows
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/platform/process.hpp"
#include <windows.h>
#include <string>
#include <vector>
#include <array>

namespace xtty::platform { // namespace start

static HANDLE stop_event(void)
{
    static const HANDLE event = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);

    return event;
}

static BOOL WINAPI consoleHandler(const DWORD)
{
    (void)::SetEvent(stop_event());
    return TRUE;
}

// Quoted the way the C runtime reads a command line back
static std::wstring quoted(const std::wstring& argument)
{
    std::wstring out = L"\"";
    std::size_t backslashes = 0;

    for (const wchar_t c: argument) {
        if (c == L'"') out.append(backslashes + 1, L'\\');
        backslashes = c == L'\\' ? backslashes + 1 : 0;
        out.push_back(c);
    }
    out.append(backslashes, L'\\');
    out.push_back(L'"');
    return out;
}

std::filesystem::path own_executable(void)
{
    std::array<wchar_t, 32768> path;
    const DWORD length = ::GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));

    if (length == 0 || length >= path.size())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "the path of this program is unknown");
    return std::filesystem::path(std::wstring(path.data(), length));
}

void spawn_detached(const std::filesystem::path& program, const std::vector<std::string>& arguments)
{
    std::wstring line = quoted(program.wstring());
    STARTUPINFOW startup = {};
    PROCESS_INFORMATION process = {};

    for (const std::string& argument: arguments)
        line += L" " + quoted(std::filesystem::path(argument).wstring());
    startup.cb = sizeof(startup);
    if (!::CreateProcessW(program.c_str(), line.data(), nullptr, nullptr, FALSE,
        DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP, nullptr, nullptr, &startup, &process))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "cannot start " + program.string());
    (void)::CloseHandle(process.hThread);
    (void)::CloseHandle(process.hProcess);
}

void catch_stop(void)
{
    (void)::SetConsoleCtrlHandler(&consoleHandler, TRUE);
}

bool wait_stop(const std::chrono::milliseconds timeout) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return ::WaitForSingleObject(stop_event(), static_cast<DWORD>(timeout.count())) == WAIT_OBJECT_0;
}

} // namespace end
