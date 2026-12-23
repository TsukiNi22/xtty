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
##  @file status.cpp

File Description:
##  status and wake
\**************************************************************/
#define _Arguments
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/host/status.hpp"
#include "xtty/ui/cli/commands.hpp"
#include <algorithm>
#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include <chrono>

namespace xtty::cli { // namespace start

static constexpr std::chrono::milliseconds TIMEOUT{2000};

int status_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    std::vector<xtty::host::Host> hosts;

    for (std::size_t i = 1; i < request.words.size(); ++i) {
        const std::optional<xtty::host::Host> host = xtty::cli::host_named(context, request.words[i]);

        if (!host.has_value() || xtty::host::check_host(*host).has_value()) return xtty::cli::usage_error("xtty status [hosts...]");
        hosts.push_back(*host);
    }
    if (request.words.size() == 1) hosts = context.hosts().search("");

    const std::vector<xtty::host::Reach> found = xtty::host::reach_all(hosts, TIMEOUT);

    if (request.common.json) {
        x::app::Value list = x::app::Value::array();

        for (std::size_t i = 0; i < hosts.size(); ++i)
            list.push_back({{"name", hosts[i].name}, {"status", std::string(xtty::host::reach_name(found[i]))}});
        std::cout << list.dump(2) << std::endl;
        return 0;
    }

    std::size_t width = 0;

    for (const xtty::host::Host& host: hosts)
        width = std::max(width, host.name.size());
    for (std::size_t i = 0; i < hosts.size(); ++i)
        std::cout << hosts[i].name << std::string(width - hosts[i].name.size() + 2, ' ') << xtty::host::reach_name(found[i]) << std::endl;
    return std::ranges::find(found, xtty::host::Reach::Down) == found.end() ? 0 : 1;
}

int wake_command(xtty::context::Context& context, const xtty::cli::Request& request)
{
    const std::optional<xtty::host::Host> host = context.hosts().find(request.word(1));

    if (request.words.size() != 2 || !host.has_value()) return xtty::cli::usage_error("xtty wake <host of the book>");

    const std::optional<xtty::host::Mac> mac = xtty::host::parse_mac(host->mac);

    if (!mac.has_value()) {
        std::cerr << "xtty: " << host->name << " has no MAC address: xtty host add " << host->name << " --mac aa:bb:cc:dd:ee:ff" << std::endl;
        return 1;
    }
    xtty::host::wake(*mac);
    // The protocol has no answer: only `xtty status` can tell
    std::cout << "wake up packet sent to " << host->name << " on the local network" << std::endl;
    return 0;
}

} // namespace end
