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
##  @file transfer.cpp

File Description:
##  Commands of the transfers: the files of a host, its forwardings alone
\**************************************************************/

#include "xtty/core/transfer/forward.hpp"
#include "xtty/core/transfer/sftp.hpp"
#include "xtty/ui/cli/commands.hpp"
#include <filesystem>
#include <iostream>
#include <optional>
#include <iomanip>
#include <string>
#include <vector>

namespace xtty::cli { // namespace start

static constexpr const char* SFTP_USAGE = "xtty sftp <host> [ls [path]|get <remote> [folder]|put <local> [folder]|mkdir <path>|rm <path>|rmdir <path>|mv <from> <to>]";

static int list_files(const xtty::transfer::Sftp& sftp, const xtty::cli::Request& request)
{
    const std::vector<xtty::transfer::RemoteFile> files = sftp.list(request.word(3));

    if (request.common.json) {
        x::app::Value array = x::app::Value::array();
        for (const xtty::transfer::RemoteFile& file: files)
            array.push_back({{"name", file.name}, {"mode", file.mode}, {"size", file.size}, {"date", file.date}});
        std::cout << array.dump(2) << std::endl;
        return 0;
    }
    for (const xtty::transfer::RemoteFile& file: files)
        std::cout << file.mode << "  " << std::setw(12) << file.size << "  " << file.date << "  " << file.name << (file.folder() ? "/" : "") << std::endl;
    return 0;
}

static int get_file(const xtty::transfer::Sftp& sftp, const xtty::cli::Request& request)
{
    const std::filesystem::path folder = request.word(4).empty() ? std::filesystem::path(".") : std::filesystem::path(request.word(4));
    const std::filesystem::path target = folder / xtty::transfer::remote_name(request.word(3));

    if (std::filesystem::exists(target) && !xtty::cli::confirmed(request, "Replace " + target.string() + "?")) return 1;
    std::filesystem::create_directories(folder);
    sftp.get(request.word(3), folder, true);
    std::cout << target.string() << std::endl;
    return 0;
}

static int put_file(const xtty::transfer::Sftp& sftp, const xtty::cli::Request& request)
{
    const std::filesystem::path local = request.word(3);
    const std::string folder = request.word(4).empty() ? std::string(".") : request.word(4);
    const std::string name = local.filename().string();

    for (const xtty::transfer::RemoteFile& file: sftp.list(folder))
        if (file.name == name && !xtty::cli::confirmed(request, "Replace " + name + " on the host?")) return 1;
    sftp.put(local, folder);
    return 0;
}

int sftp_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::optional<xtty::host::Host> host = xtty::cli::host_named(context, request.word(1));
    const std::string action = request.word(2).empty() ? std::string("ls") : request.word(2);
    const std::string first = request.word(3);

    if (request.word(1).empty() || !host.has_value()) return xtty::cli::usage_error(SFTP_USAGE);

    // On the terminal of the user: ssh may ask a password or to trust the host
    const xtty::transfer::Sftp sftp(xtty::ssh::sftp_arguments(*host, context.lookup(), true), xtty::transfer::process_sftp());

    if (action == "ls") return list_files(sftp, request);
    if (first.empty()) return xtty::cli::usage_error(SFTP_USAGE);
    if (action == "get") return get_file(sftp, request);
    if (action == "put") return put_file(sftp, request);
    if (action == "mkdir") sftp.makeFolder(first);
    else if (action == "rm" || action == "rmdir") {
        if (!xtty::cli::confirmed(request, "Remove " + first + " from " + host->name + "?")) return 1;
        sftp.remove(first, action == "rmdir");
    } else if (action == "mv" && !request.word(4).empty()) sftp.rename(first, request.word(4));
    else return xtty::cli::usage_error(SFTP_USAGE);
    return 0;
}

int tunnel_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::string usage = "xtty tunnel <host> [L:port:host:port|R:port:host:port|D:port...]";
    std::optional<xtty::host::Host> host = xtty::cli::host_named(context, request.word(1));

    if (request.word(1).empty() || !host.has_value() || host->transport != xtty::host::Transport::Ssh)
        return xtty::cli::usage_error(usage);
    for (std::size_t i = 2; i < request.words.size(); ++i)
        host->forwards.push_back(request.words[i]);
    // An imported host has its forwardings in the configuration of ssh
    if (host->forwards.empty() && host->source != xtty::host::Source::SshConfig) return xtty::cli::usage_error(usage);
    // ssh takes the forwardings of the command line for an imported host too
    if (host->source == xtty::host::Source::SshConfig && request.words.size() > 2) return xtty::cli::usage_error("xtty tunnel <imported host>");
    for (const std::string& text: host->forwards) {
        const std::optional<xtty::transfer::Forward> forward = xtty::transfer::parse_forward(text);
        if (forward.has_value() && xtty::transfer::is_exposed(*forward)
                && !xtty::cli::confirmed(request, "The forwarding " + text + " is reachable by other computers. Open it?"))
            return 1;
    }

    xtty::ssh::SshOptions options;
    options.forwardsOnly = true;
    return xtty::cli::open_interface(context, request, host, options);
}

} // namespace end
