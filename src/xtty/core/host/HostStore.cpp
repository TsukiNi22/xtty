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
##  @file HostStore.cpp

File Description:
##  The address book: JSON list of hosts
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/host/HostStore.hpp"
#include <x/app/settings/access.hpp>
#include <x/app/paths/files.hpp>
#include <x/app/text.hpp>
#include <algorithm>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace xtty::host { // namespace start

void FileStorage::write(const std::string& content)
{
    x::app::make_private_folder(this->_file.parent_path());
    x::app::write_file(this->_file, content);
}

std::vector<xtty::host::Host>::iterator HostStore::lower_(std::string_view name)
{
    return std::lower_bound(this->_hosts.begin(), this->_hosts.end(), name, [](const xtty::host::Host& host, std::string_view wanted) {return host.name < wanted;});
}

void HostStore::save_(void)
{
    x::app::Value list = x::app::Value::array();

    for (const xtty::host::Host& host: this->_hosts)
        list.push_back(xtty::host::to_value(host));
    this->_storage.write(x::app::Value({{"hosts", list}}).dump(2) + "\n");
}

void HostStore::load(void)
{
    const std::optional<std::string> content = this->_storage.read();
    std::vector<xtty::host::Host> hosts;

    if (content.has_value()) {
        const x::app::Value value = x::app::Value::parse(*content, nullptr, false);
        if (value.is_discarded() || !value.is_object() || !value.contains("hosts") || !value["hosts"].is_array())
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "The address book is damaged, it was left as it is");
        for (const x::app::Value& entry: value["hosts"])
            hosts.push_back(xtty::host::host_of(entry));
    }
    std::ranges::sort(hosts, {}, &xtty::host::Host::name);
    this->_hosts = std::move(hosts);
}

void HostStore::put(const xtty::host::Host& host)
{
    if (const std::optional<std::string> error = xtty::host::check_host(host))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, *error);

    auto it = this->lower_(host.name);

    if (it != this->_hosts.end() && it->name == host.name) *it = host;
    else this->_hosts.insert(it, host);
    this->save_();
}

bool HostStore::remove(std::string_view name)
{
    auto it = this->lower_(name);

    if (it == this->_hosts.end() || it->name != name) return false;
    this->_hosts.erase(it);
    this->save_();
    return true;
}

std::optional<xtty::host::Host> HostStore::find(std::string_view name) const
{
    for (const xtty::host::Host& host: this->_hosts) {
        if (host.name == name) return host;
    }
    return std::nullopt;
}

std::size_t HostStore::import(const std::vector<xtty::host::Host>& hosts)
{
    std::size_t changed = 0;

    for (const xtty::host::Host& host: hosts) {
        if (xtty::host::check_host(host).has_value()) continue;

        auto it = this->lower_(host.name);

        if (it == this->_hosts.end() || it->name != host.name) {
            this->_hosts.insert(it, host);
            ++changed;
        } else if (it->source == xtty::host::Source::SshConfig) {
            // What xtty added to an imported host stays
            xtty::host::Host merged = host;
            merged.tags = it->tags;
            merged.mac = it->mac;
            merged.persist = it->persist;
            if (merged == *it) continue;
            *it = merged;
            ++changed;
        }
    }
    if (changed != 0) this->save_();
    return changed;
}

std::vector<xtty::host::Host> HostStore::search(std::string_view query) const
{
    std::istringstream stream(x::app::lower(query));
    std::vector<std::string> words;
    std::vector<xtty::host::Host> found;

    for (std::string word; stream >> word;)
        words.push_back(word);
    for (const xtty::host::Host& host: this->_hosts) {
        std::string text = host.name + " " + host.address + " " + host.user;
        for (const std::string& tag: host.tags)
            text += " " + tag;
        text = x::app::lower(text);
        if (std::ranges::all_of(words, [&text](const std::string& word) {return text.find(word) != std::string::npos;}))
            found.push_back(host);
    }
    return found;
}

} // namespace end
