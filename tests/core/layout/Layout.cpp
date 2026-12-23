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
##  @file Layout.cpp

File Description:
##  Splits and tabs
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/layout/Workspace.hpp"
#include <gtest/gtest.h>
#include <vector>

TEST(Layout, CutsTheFocusedPaneInTwo)
{
    xtty::layout::Layout layout(1);

    layout.split(2, xtty::layout::Split::Columns);
    EXPECT_EQ(layout.focused(), 2);

    const xtty::layout::Arrangement arrangement = layout.arrange({0, 0, 81, 24});
    ASSERT_EQ(arrangement.panes.size(), 2U);
    ASSERT_EQ(arrangement.borders.size(), 1U);
    EXPECT_EQ(arrangement.panes[0].area.w, 40);
    EXPECT_EQ(arrangement.borders[0].area.x, 40);
    EXPECT_EQ(arrangement.panes[1].area.x, 41);
    EXPECT_EQ(arrangement.panes[1].area.w, 40);
}

TEST(Layout, MovesTheFocusTowardAPane)
{
    xtty::layout::Layout layout(1);

    layout.split(2, xtty::layout::Split::Columns);
    layout.focusToward(xtty::layout::Direction::Left, {0, 0, 81, 24});
    EXPECT_EQ(layout.focused(), 1);
    layout.focusToward(xtty::layout::Direction::Left, {0, 0, 81, 24});
    EXPECT_EQ(layout.focused(), 1);
}

TEST(Layout, CollapsesTheSplitOfARemovedPane)
{
    xtty::layout::Layout layout(1);

    layout.split(2, xtty::layout::Split::Rows);
    EXPECT_TRUE(layout.remove(2));
    EXPECT_FALSE(layout.remove(2));
    EXPECT_EQ(layout.focused(), 1);
    EXPECT_EQ(layout.panes(), std::vector<xtty::layout::PaneId>{1});
    EXPECT_TRUE(layout.remove(1));
    EXPECT_TRUE(layout.empty());
}

TEST(Workspace, ClosesATabWithItsLastPane)
{
    xtty::layout::Workspace workspace;
    const xtty::layout::PaneId first = workspace.openTab();
    const xtty::layout::PaneId second = workspace.openTab();

    EXPECT_EQ(workspace.count(), 2U);
    EXPECT_EQ(workspace.current(), 1U);
    workspace.selectNext(1);
    EXPECT_EQ(workspace.focused(), first);
    workspace.selectNext(-1);
    EXPECT_TRUE(workspace.close(second));
    EXPECT_EQ(workspace.count(), 1U);
    EXPECT_EQ(workspace.focused(), first);
    EXPECT_FALSE(workspace.close(second));
}
