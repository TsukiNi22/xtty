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
##  @file broadcast.cpp

File Description:
##  Input typed once and sent to several panes, after their list was confirmed
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/snippet/broadcast.hpp"
#include <algorithm>
#include <utility>

namespace xtty::snippet { // namespace start

bool Broadcast::ask(std::vector<xtty::layout::PaneId> panes)
{
    this->stop();
    if (panes.size() < 2) return false;
    this->_targets = std::move(panes);
    return true;
}

std::vector<xtty::layout::PaneId> Broadcast::route(const xtty::layout::PaneId focused) const
{
    if (!this->_on || std::ranges::find(this->_targets, focused) == this->_targets.end()) return {focused};
    return this->_targets;
}

void Broadcast::remove(const xtty::layout::PaneId pane)
{
    std::erase(this->_targets, pane);
    if (this->_targets.size() < 2) this->stop();
}

} // namespace end
