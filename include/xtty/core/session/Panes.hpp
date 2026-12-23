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
##  @file Panes.hpp

File Description:
##  Sessions shown in the panes of a window
\**************************************************************/

#ifndef XTTY_PANES_H
    #define XTTY_PANES_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>       // _nodiscard
    #include "../layout/Layout.hpp"  // xtty::layout::PaneId
    #include "launch.hpp"            // xtty::session::Launcher
    #include <memory>                // std::shared_ptr
    #include <string>                // std::string
    #include <map>                   // std::map

namespace xtty::session { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Pane {
    xtty::host::Host host;
    xtty::ssh::SshOptions options;
    std::shared_ptr<x::term::Session> session;
};

//----------------------------------------------------------------//
/* FUNCTION */
// A session of a daemon, here or far: it outlives the pane and its link may be slow
_nodiscard inline bool durable(const xtty::session::Pane& pane) {return pane.host.transport == xtty::host::Transport::Direct || pane.host.persist == xtty::host::Persist::Auto;};

//----------------------------------------------------------------//
/* CLASS */
class Panes {
    private:
        std::map<xtty::layout::PaneId, xtty::session::Pane> _panes;
        xtty::session::Launcher _launcher;
        // ---------- Pre-Function -------- //
        _nodiscard std::string freeName_(const xtty::layout::PaneId pane, std::string_view host, const std::string& wanted) const;
    public:
        // ---------- Pre-Function -------- //
        // Throws what the launcher throws, nothing is kept then
        std::shared_ptr<x::term::Session> open(const xtty::layout::PaneId pane, const xtty::host::Host& host, const x::term::Size size, const xtty::ssh::SshOptions& options = {});
        // Same host again, for a connection lost: a durable session is found back
        std::shared_ptr<x::term::Session> reopen(const xtty::layout::PaneId pane, const x::term::Size size);
        bool close(const xtty::layout::PaneId pane);
        _nodiscard const xtty::session::Pane* find(const xtty::layout::PaneId pane) const;
        // Title given by the program, else the name of the host
        _nodiscard std::string title(const xtty::layout::PaneId pane) const;
        // ------------ Function ---------- //
        _nodiscard inline const std::map<xtty::layout::PaneId, xtty::session::Pane>& all(void) const {return this->_panes;};
        // ---------- Constructor --------- //
        explicit Panes(xtty::session::Launcher launcher);
};

} // namespace end

#endif /* XTTY_PANES_H */
