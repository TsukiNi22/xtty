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
##  Typing in several panes: only after a confirmation, stopped when one is left
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/snippet/broadcast.hpp"
#include <gtest/gtest.h>
#include <vector>

using Panes = std::vector<xtty::layout::PaneId>;

TEST(BroadcastTest, SendsNothingElsewhereBeforeTheConfirmation)
{
    xtty::snippet::Broadcast broadcast;

    ASSERT_TRUE(broadcast.ask({1, 2, 3}));
    EXPECT_FALSE(broadcast.on());
    EXPECT_EQ(broadcast.route(1), (Panes{1}));
    broadcast.confirm();
    EXPECT_EQ(broadcast.route(2), (Panes{1, 2, 3}));
    EXPECT_EQ(broadcast.route(9), (Panes{9}));
}

TEST(BroadcastTest, NeedsTwoPanes)
{
    xtty::snippet::Broadcast broadcast;

    EXPECT_FALSE(broadcast.ask({1}));
    broadcast.confirm();
    EXPECT_FALSE(broadcast.on());
}

TEST(BroadcastTest, StopsWhenOnePaneIsLeft)
{
    xtty::snippet::Broadcast broadcast;

    ASSERT_TRUE(broadcast.ask({1, 2, 3}));
    broadcast.confirm();
    broadcast.remove(3);
    EXPECT_TRUE(broadcast.on());
    broadcast.remove(2);
    EXPECT_FALSE(broadcast.on());
    EXPECT_EQ(broadcast.route(1), (Panes{1}));
}
