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
##  @file Layout.hpp

File Description:
##  Splits of one tab: a tree whose leaves are panes
\**************************************************************/

#ifndef XTTY_LAYOUT_H
    #define XTTY_LAYOUT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>       // _cold, _nodiscard
    #include <x/term/grid/Grid.hpp>  // x::term::Rect
    #include <memory>                // std::unique_ptr
    #include <vector>                // std::vector

namespace xtty::layout { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using PaneId = int; // > 0

//----------------------------------------------------------------//
/* ENUM */
enum class Split {
    Columns, // side by side
    Rows,    // one above the other
};

enum class Direction {
    Left,
    Right,
    Up,
    Down,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Node {
    xtty::layout::PaneId pane = 0; // leaf when the children are empty
    xtty::layout::Split split = xtty::layout::Split::Columns;
    int share = 50; // of the first child, percents
    std::unique_ptr<xtty::layout::Node> first;
    std::unique_ptr<xtty::layout::Node> second;
};

struct Place {
    xtty::layout::PaneId pane = 0;
    x::term::Rect area;
};

struct Border {
    xtty::layout::Split split = xtty::layout::Split::Columns;
    x::term::Rect area; // one column or one row
};

struct Arrangement {
    std::vector<xtty::layout::Place> panes;
    std::vector<xtty::layout::Border> borders;
};

//----------------------------------------------------------------//
/* CLASS */
class Layout {
    private:
        std::unique_ptr<xtty::layout::Node> _root;
        xtty::layout::PaneId _focus = 0;
    public:
        static constexpr int STEP = 5; // percents of one resize
        // ---------- Pre-Function -------- //
        // The focused pane is cut in two, the new one takes the focus
        void split(const xtty::layout::PaneId pane, const xtty::layout::Split split);
        // The neighbour takes the place; false when the pane is not here
        bool remove(const xtty::layout::PaneId pane);
        bool focus(const xtty::layout::PaneId pane);
        void focusNext(void);
        // The nearest pane in this direction, for the given drawing size
        void focusToward(const xtty::layout::Direction direction, const x::term::Rect& area);
        // Moves the border of the focused pane in this direction
        void resize(const xtty::layout::Direction direction);
        _nodiscard std::vector<xtty::layout::PaneId> panes(void) const;
        // A column or a row is kept for each border
        _nodiscard xtty::layout::Arrangement arrange(const x::term::Rect& area) const;
        // ------------ Function ---------- //
        _nodiscard inline bool empty(void) const                     {return this->_root == nullptr;};
        _nodiscard inline xtty::layout::PaneId focused(void) const   {return this->_focus;};
        _nodiscard inline const xtty::layout::Node* root(void) const {return this->_root.get();};
        // ---------- Constructor --------- //
        explicit Layout(const xtty::layout::PaneId pane);
};

} // namespace end

#endif /* XTTY_LAYOUT_H */
