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
##  @file Workspace.hpp

File Description:
##  Tabs of a window, each one with its splits
\**************************************************************/

#ifndef XTTY_WORKSPACE_H
    #define XTTY_WORKSPACE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _cold, _nodiscard
    #include "Layout.hpp"      // xtty::layout::Layout
    #include <optional>        // std::optional
    #include <vector>          // std::vector

namespace xtty::layout { // namespace start

//----------------------------------------------------------------//
/* CLASS */
// Ids of panes are given here, the terminal behind each one belongs to the caller
class Workspace {
    private:
        std::vector<xtty::layout::Layout> _tabs;
        std::size_t _current = 0;
        xtty::layout::PaneId _last = 0;
    public:
        // ---------- Pre-Function -------- //
        _nodiscard xtty::layout::PaneId openTab(void);
        // A tab is opened when there is none
        _nodiscard xtty::layout::PaneId split(const xtty::layout::Split split);
        // The tab of the last pane closes with it
        bool close(const xtty::layout::PaneId pane);
        void selectNext(const int step);
        _nodiscard std::optional<std::size_t> tabOf(const xtty::layout::PaneId pane) const;
        // ------------ Function ---------- //
        inline void select(const std::size_t tab)                                   {if (tab < this->_tabs.size()) this->_current = tab;};
        _nodiscard inline xtty::layout::PaneId focused(void) const                  {return this->_tabs.empty() ? 0 : this->_tabs[this->_current].focused();};
        _nodiscard inline std::size_t current(void) const                           {return this->_current;};
        _nodiscard inline std::size_t count(void) const                             {return this->_tabs.size();};
        _nodiscard inline const std::vector<xtty::layout::Layout>& tabs(void) const {return this->_tabs;};
        _nodiscard inline xtty::layout::Layout* active(void)                        {return this->_tabs.empty() ? nullptr : &this->_tabs[this->_current];};
};

} // namespace end

#endif /* XTTY_WORKSPACE_H */
