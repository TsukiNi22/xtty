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
##  @file Browser.cpp

File Description:
##  A remote folder being looked at: what both interfaces show of sftp, its actions run beside them
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/transfer/Browser.hpp"
#include "xtty/core/reason.hpp"

namespace xtty::transfer { // namespace start

// The name of a server is one part of a local path, nothing that could leave the folder
static std::filesystem::path local_name(const std::string& name)
{
    const std::filesystem::path path(name);

    if (name.empty() || name == "." || name == ".." || path.filename() != path)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Not a file name of this computer: " + name);
    return path;
}

Browser::Browser(std::vector<std::string> arguments, xtty::transfer::SftpRunner runner, std::function<void(void)> changed)
: _sftp{std::move(arguments), std::move(runner), this->_stop.get_token()}, _changed{std::move(changed)}
{ /* Nothing */ }

Browser::~Browser()
{
    (void)this->_stop.request_stop();
    this->wait();
}

xtty::transfer::BrowserState Browser::state(void) const
{
    const std::lock_guard lock(this->_lock);

    return this->_state;
}

void Browser::run_(const xtty::transfer::BrowserAction& action, const std::string& folder)
{
    std::pair<std::string, std::string> done;
    std::vector<xtty::transfer::RemoteFile> files;
    std::string error;

    try {
        done = action(folder);
        files = this->_sftp.list(done.first);
    } catch (const std::exception& failure) {
        error = xtty::reason(failure);
    }
    {
        const std::lock_guard lock(this->_lock);
        this->_state.busy = false;
        this->_state.failed = !error.empty();
        this->_state.message = error.empty() ? done.second : error;
        if (error.empty()) {
            this->_state.folder = done.first;
            this->_state.files = std::move(files);
        }
        ++this->_state.version;
    }
    if (this->_changed) this->_changed();
}

bool Browser::start_(xtty::transfer::BrowserAction action)
{
    std::string folder;

    {
        const std::lock_guard lock(this->_lock);
        if (this->_state.busy) return false;
        this->_state.busy = true;
        this->_state.message.clear();
        ++this->_state.version;
        folder = this->_state.folder;
    }
    this->wait();
    this->_worker = std::jthread([this, action = std::move(action), folder](void) {this->run_(action, folder);});
    return true;
}

bool Browser::open(const std::string& path)
{
    return this->start_([this, path](const std::string& folder) {
        if (path.empty()) return std::make_pair(folder.empty() ? this->_sftp.where() : folder, std::string());
        return std::make_pair(xtty::transfer::join_remote(folder, path), std::string());
    });
}

bool Browser::up(void)
{
    return this->start_([](const std::string& folder) {return std::make_pair(xtty::transfer::parent_remote(folder), std::string());});
}

bool Browser::refresh(void)
{
    return this->start_([](const std::string& folder) {return std::make_pair(folder, std::string());});
}

bool Browser::download(const xtty::transfer::RemoteFile& file, const std::filesystem::path& local)
{
    return this->start_([this, file, local](const std::string& folder) {
        const std::filesystem::path target = local / local_name(file.name);
        std::filesystem::create_directories(local);
        this->_sftp.get(xtty::transfer::join_remote(folder, file.name), target, file.folder());
        return std::make_pair(folder, target.string());
    });
}

bool Browser::upload(const std::filesystem::path& local)
{
    return this->start_([this, local](const std::string& folder) {
        this->_sftp.put(local, folder);
        return std::make_pair(folder, local.filename().string());
    });
}

bool Browser::makeFolder(const std::string& name)
{
    return this->start_([this, name](const std::string& folder) {
        this->_sftp.makeFolder(xtty::transfer::join_remote(folder, name));
        return std::make_pair(folder, name);
    });
}

bool Browser::remove(const xtty::transfer::RemoteFile& file)
{
    return this->start_([this, file](const std::string& folder) {
        this->_sftp.remove(xtty::transfer::join_remote(folder, file.name), file.folder());
        return std::make_pair(folder, file.name);
    });
}

bool Browser::rename(const xtty::transfer::RemoteFile& file, const std::string& name)
{
    return this->start_([this, file, name](const std::string& folder) {
        this->_sftp.rename(xtty::transfer::join_remote(folder, file.name), xtty::transfer::join_remote(folder, name));
        return std::make_pair(folder, name);
    });
}

} // namespace end
