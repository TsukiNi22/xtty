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
##  @file share.cpp

File Description:
##  Links that open one session to a visitor, read only or with input
\**************************************************************/
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/share.hpp"
#include <x/security/crypto/random.hpp>
#include <x/security/crypto/hash.hpp>
#include <algorithm>
#include <chrono>
#include <string>

namespace xtty::session { // namespace start

static constexpr std::size_t TOKEN_BYTES = 16;

xtty::session::Share ShareBook::create(const std::string& session, const bool control)
{
    const auto it = std::ranges::find_if(this->_shares,
        [&](const xtty::session::Share& share) {return share.session == session && share.control == control;});

    if (it != this->_shares.end()) return *it;
    this->_shares.push_back({x::security::random_id(TOKEN_BYTES), session, control,
        std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count()});
    return this->_shares.back();
}

std::optional<xtty::session::Share> ShareBook::find(std::string_view token) const
{
    std::optional<xtty::session::Share> found;

    // Every link compared in constant time: the time taken tells nothing of a token
    for (const xtty::session::Share& share: this->_shares)
        if (x::security::constant_equal(share.token, token)) found = share;
    return found;
}

std::size_t ShareBook::revoke(std::string_view session)
{
    return std::erase_if(this->_shares, [session](const xtty::session::Share& share) {return share.session == session;});
}

} // namespace end
