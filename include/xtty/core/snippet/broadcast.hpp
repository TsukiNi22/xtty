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
##  @file broadcast.hpp

File Description:
##  Input typed once and sent to several panes, after their list was confirmed
\**************************************************************/
#ifndef XTTY_BROADCAST_H
    #define XTTY_BROADCAST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>             // _cold, _hot, _nodiscard
    #include "xtty/core/layout/Layout.hpp" // xtty::layout::PaneId
    #include <vector>                      // std::vector

namespace xtty::snippet { // namespace start

//----------------------------------------------------------------//
/* CLASS */
// Off -> ask(targets) -> confirm(): from there what is typed goes to every target
class Broadcast {
    private:
        std::vector<xtty::layout::PaneId> _targets;
        bool _on = false;
    public:
        // ---------- Pre-Function -------- //
        // The panes to show before anything is sent; false: less than two
        _cold _nodiscard bool ask(std::vector<xtty::layout::PaneId> panes);
        // The panes receiving what is typed in `focused`: the targets when it is one of them, else itself
        _hot _nodiscard std::vector<xtty::layout::PaneId> route(const xtty::layout::PaneId focused) const;
        // A pane closed: the input stops when less than two are left
        void remove(const xtty::layout::PaneId pane);
        // ------------ Function ---------- //
        inline void confirm(void)                                                      {this->_on = this->_targets.size() > 1;};
        inline void stop(void)                                                         {this->_on = false; this->_targets.clear();};
        _nodiscard inline bool on(void) const                                          {return this->_on;};
        _nodiscard inline const std::vector<xtty::layout::PaneId>& targets(void) const {return this->_targets;};
};

} // namespace end

#endif /* XTTY_BROADCAST_H */
