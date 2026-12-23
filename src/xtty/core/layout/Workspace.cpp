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
##  @file Workspace.cpp

File Description:
##  Tabs: open, split, close, select
\**************************************************************/

#include "xtty/core/layout/Workspace.hpp"
#include <algorithm>
#include <optional>
#include <vector>

namespace xtty::layout { // namespace start

xtty::layout::PaneId Workspace::openTab(void)
{
    this->_tabs.emplace_back(++this->_last);
    this->_current = this->_tabs.size() - 1;
    return this->_last;
}

xtty::layout::PaneId Workspace::split(const xtty::layout::Split split)
{
    if (this->_tabs.empty()) return this->openTab();
    this->_tabs[this->_current].split(++this->_last, split);
    return this->_last;
}

bool Workspace::close(const xtty::layout::PaneId pane)
{
    const std::optional<std::size_t> tab = this->tabOf(pane);

    if (!tab.has_value()) return false;
    (void)this->_tabs[*tab].remove(pane);
    if (this->_tabs[*tab].empty()) {
        this->_tabs.erase(this->_tabs.begin() + static_cast<std::ptrdiff_t>(*tab));
        if (this->_current > *tab || this->_current >= this->_tabs.size())
            this->_current = this->_current == 0 ? 0 : this->_current - 1;
    }
    return true;
}

void Workspace::selectNext(const int step)
{
    if (this->_tabs.empty()) return;

    const long long count = static_cast<long long>(this->_tabs.size());
    this->_current = static_cast<std::size_t>(((static_cast<long long>(this->_current) + step) % count + count) % count);
}

std::optional<std::size_t> Workspace::tabOf(const xtty::layout::PaneId pane) const
{
    for (std::size_t i = 0; i < this->_tabs.size(); ++i) {
        const std::vector<xtty::layout::PaneId> panes = this->_tabs[i].panes();
        if (std::ranges::find(panes, pane) != panes.end()) return i;
    }
    return std::nullopt;
}

} // namespace end
