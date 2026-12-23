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
##  @file viewers.cpp

File Description:
##  How many follow the sessions of this interface through a link, as the daemons tell it
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/viewers.hpp"

namespace xtty::session { // namespace start

void ViewerBoard::set(const std::string& key, const int count)
{
    const std::lock_guard lock(this->_lock);

    this->_counts[key] = count;
}

int ViewerBoard::count(const std::string& key) const
{
    const std::lock_guard lock(this->_lock);
    const auto it = this->_counts.find(key);

    return it == this->_counts.end() ? 0 : it->second;
}

} // namespace end
