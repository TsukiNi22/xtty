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
##  @file doctor.cpp

File Description:
##  --doctor: what xtty needs on this computer
\**************************************************************/

#define _Arguments
#define _Exception
#include <utils/utils.hpp>
#include "xtty/platform/local_socket.hpp"
#include "xtty/core/session/link.hpp"
#include "xtty/ui/cli/commands.hpp"
#include <x/app/doctor/Doctor.hpp>
#include <x/term/pty/Pty.hpp>
#include <filesystem>
#include <iostream>
#include <optional>
#include <cstdlib>
#include <string>
#include <vector>

namespace xtty::cli { // namespace start

static void add_program(x::app::Doctor& doctor, const std::string& program, const x::app::Health missing, const std::string& hint)
{
    doctor.add(program, [program, missing, hint]() {
        const std::optional<std::filesystem::path> found = x::app::find_program(program);

        if (found.has_value()) return x::app::CheckResult{x::app::Health::Ok, found->string(), ""};
        return x::app::CheckResult{missing, "not found", hint};
    });
}

int doctor_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    x::app::Doctor doctor;

    add_program(doctor, "ssh", x::app::Health::Failure, "install the OpenSSH client");
    add_program(doctor, "ssh-add", x::app::Health::Warning, "install the OpenSSH client");
    doctor.add("terminal", []() {
        if (x::term::Pty::available()) return x::app::CheckResult{x::app::Health::Ok, "pseudo-terminals", ""};
        return x::app::CheckResult{x::app::Health::Failure, "no pseudo-terminal", ""};
    });
    doctor.add("ssh agent", []() {
        #if defined(_WIN32)
            // The agent of the OpenSSH of Windows listens on a named pipe, no variable points to it
            std::error_code error;
            const bool running = std::filesystem::exists(R"(\\.\pipe\openssh-ssh-agent)", error);
        #else
            const bool running = std::getenv("SSH_AUTH_SOCK") != nullptr;
        #endif

        if (running) return x::app::CheckResult{x::app::Health::Ok, "running", ""};
        return x::app::CheckResult{x::app::Health::Warning, "none", "start ssh-agent to type a passphrase once"};
    });
    doctor.add("hosts", [&context]() {
        return x::app::CheckResult{x::app::Health::Ok, std::to_string(context.hosts().hosts().size()) + " in " + context.hostsFile().string(), ""};
    });

    doctor.add("daemon", [&context]() {
        const bool running = xtty::platform::connect_local(xtty::session::daemon_socket(context.paths())).has_value();

        return x::app::CheckResult{x::app::Health::Ok, running ? "running" : "stopped (started when needed)", ""};
    });
    doctor.add("vault", [&context]() {
        return x::app::CheckResult{x::app::Health::Ok, context.vault().exists() ? "encrypted address book" : "none", ""};
    });

    const std::vector<x::app::Finding> findings = doctor.run();
    if (request.common.json) std::cout << x::app::report_json(findings).dump(2) << std::endl;
    else std::cout << x::app::report_text(findings);
    return x::app::healthy(findings) ? 0 : 1;
}

} // namespace end
