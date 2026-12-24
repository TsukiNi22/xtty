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
##  @file sftp.cpp

File Description:
##  Files of a host through the sftp program, one batch per action
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/transfer/sftp.hpp"
#include <system_error>
#include <algorithm>
#include <charconv>
#include <sstream>
#include <utility>

namespace xtty::transfer { // namespace start

static constexpr std::size_t OUTPUT_LIMIT = 16 * 1024 * 1024; // a folder of some 100 000 entries

[[noreturn]] static void refuse(const std::string& reason)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, reason);
}

static std::string sftp_quoted(std::string_view path)
{
    const std::optional<std::string> word = xtty::transfer::sftp_quote(path);

    if (!word.has_value()) refuse("A path cannot hold a line break");
    return *word;
}

// What sftp said last, without the commands it repeats
static std::string last_line(const std::string& output)
{
    std::istringstream stream(output);
    std::string last;

    for (std::string line; std::getline(stream, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty() && !line.starts_with("sftp>")) last = line;
    }
    return last;
}

// run_command cannot be stopped: the output is read here, so that a transfer can be cut
static x::app::CommandResult run_sftp(const std::vector<std::string>& arguments, const std::string& batch, const std::chrono::milliseconds timeout, const std::stop_token& stop)
{
    x::app::CommandOptions options;
    x::app::CommandResult result;
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;

    options.input = batch;
    try {
        x::app::Command command("sftp", arguments, options);
        while (command.read(result.output, std::chrono::milliseconds(100))) {
            result.timedOut = std::chrono::steady_clock::now() >= deadline;
            result.truncated = result.output.size() > OUTPUT_LIMIT;
            if (stop.stop_requested() || result.timedOut || result.truncated) {
                command.kill();
                return result;
            }
        }
        result.code = command.wait();
    } catch (const utils::exception::IException&) {
        result.code = -1; // sftp is not installed
    }
    return result;
}

xtty::transfer::SftpRunner process_sftp(const std::chrono::milliseconds timeout)
{
    return [timeout](const std::vector<std::string>& arguments, const std::string& batch, const std::stop_token& stop) {
        return run_sftp(arguments, batch, timeout, stop);
    };
}

std::optional<std::string> sftp_quote(std::string_view path)
{
    std::string word = "\"";

    for (const char c: path) {
        if (c == '\n' || c == '\r' || c == '\0') return std::nullopt;
        if (c == '"' || c == '\\') word += '\\';
        word += c;
    }
    return word + "\"";
}

// Takes the next field of a line, the spaces before it skipped
static std::string_view field(std::string_view& line)
{
    const std::size_t start = std::min(line.find_first_not_of(' '), line.size());
    const std::size_t end = std::min(line.find(' ', start), line.size());
    const std::string_view found = line.substr(start, end - start);

    line.remove_prefix(end);
    return found;
}

std::vector<xtty::transfer::RemoteFile> parse_listing(std::string_view output)
{
    std::vector<xtty::transfer::RemoteFile> files;
    std::istringstream stream{std::string(output)};

    for (std::string text; std::getline(stream, text);) {
        if (!text.empty() && text.back() == '\r') text.pop_back();

        std::string_view line = text;
        xtty::transfer::RemoteFile file;
        file.mode = field(line);
        if (file.mode.size() < 10 || std::string_view("-dlbcps").find(file.mode.front()) == std::string_view::npos) continue;

        (void)field(line); // links
        (void)field(line); // owner
        (void)field(line); // group
        const std::string_view size = field(line);
        if (std::from_chars(size.data(), size.data() + size.size(), file.size).ec != std::errc()) continue;

        const std::string month(field(line));
        const std::string day(field(line));
        const std::string time(field(line));
        if (line.size() < 2) continue;

        file.date = month + " " + day + " " + time;
        file.name = xtty::transfer::remote_name(line.substr(1)); // one space, then the name, spaces included
        if (file.name != "." && file.name != "..") files.push_back(std::move(file));
    }
    std::ranges::sort(files, [](const xtty::transfer::RemoteFile& a, const xtty::transfer::RemoteFile& b) {
        return a.folder() != b.folder() ? a.folder() : a.name < b.name;
    });
    return files;
}

std::string join_remote(std::string_view folder, std::string_view name)
{
    if (folder.empty() || folder == "." || name.starts_with('/')) return std::string(name);
    return std::string(folder) + (folder.ends_with('/') ? "" : "/") + std::string(name);
}

std::string remote_name(std::string_view path)
{
    while (path.size() > 1 && path.ends_with('/'))
        path.remove_suffix(1);

    const std::size_t slash = path.rfind('/');
    return std::string(slash == std::string_view::npos || path.size() == 1 ? path : path.substr(slash + 1));
}

std::string parent_remote(std::string_view folder)
{
    while (folder.size() > 1 && folder.ends_with('/'))
        folder.remove_suffix(1);

    const std::size_t slash = folder.rfind('/');
    if (slash == std::string_view::npos) return ".";
    return std::string(folder.substr(0, std::max<std::size_t>(slash, 1)));
}

std::string Sftp::run_(const std::string& batch) const
{
    const x::app::CommandResult result = this->_runner(this->_arguments, batch, this->_stop);

    if (result.code == 0 && !result.truncated) return result.output;

    std::string said = last_line(result.output);
    if (this->_stop.stop_requested()) said = "stopped";
    else if (result.timedOut) said = "timed out";
    else if (result.truncated) said = "too much to read";
    else if (said.empty()) said = "sftp could not be run";
    throw utils::exception::ErrorException(utils::exception::InternalCode::Process, said);
}

// The '@' keeps sftp from repeating the command in its output
std::vector<xtty::transfer::RemoteFile> Sftp::list(std::string_view path) const
{
    std::string batch = "@ls -lan\n";

    if (!path.empty() && path != ".") batch = "@cd " + sftp_quoted(path) + "\n" + batch;
    return xtty::transfer::parse_listing(this->run_(batch));
}

std::string Sftp::where(void) const
{
    const std::string output = this->run_("@pwd\n");
    const std::string_view label = "Remote working directory: ";
    const std::size_t start = output.find(label);

    if (start == std::string::npos) return ".";

    const std::size_t from = start + label.size();
    const std::size_t end = output.find_first_of("\r\n", from);
    return output.substr(from, end == std::string::npos ? std::string::npos : end - from);
}

void Sftp::get(std::string_view remote, const std::filesystem::path& local, const bool folder) const // xstyle: ignore CPP-SINGLE-STATEMENT - writes the batch with the static sftp_quoted() of this file
{
    (void)this->run_(std::string("@get ") + (folder ? "-R " : "") + "-p " + sftp_quoted(remote) + " " + sftp_quoted(local.string()) + "\n");
}

void Sftp::put(const std::filesystem::path& local, std::string_view remote) const
{
    std::error_code error;

    if (!std::filesystem::exists(local, error)) refuse("No such file: " + local.string());

    const bool folder = std::filesystem::is_directory(local, error);
    (void)this->run_(std::string("@put ") + (folder ? "-R " : "") + "-p " + sftp_quoted(local.string()) + " " + sftp_quoted(remote) + "\n");
}

void Sftp::makeFolder(std::string_view path) const // xstyle: ignore CPP-SINGLE-STATEMENT - writes the batch with the static sftp_quoted() of this file
{
    (void)this->run_("@mkdir " + sftp_quoted(path) + "\n");
}

void Sftp::remove(std::string_view path, const bool folder) const // xstyle: ignore CPP-SINGLE-STATEMENT - writes the batch with the static sftp_quoted() of this file
{
    (void)this->run_(std::string(folder ? "@rmdir " : "@rm ") + sftp_quoted(path) + "\n");
}

void Sftp::rename(std::string_view from, std::string_view to) const // xstyle: ignore CPP-SINGLE-STATEMENT - writes the batch with the static sftp_quoted() of this file
{
    (void)this->run_("@rename " + sftp_quoted(from) + " " + sftp_quoted(to) + "\n");
}

} // namespace end
