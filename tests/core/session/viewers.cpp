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
##  Who follows a session, by host and name
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/viewers.hpp"
#include <gtest/gtest.h>

TEST(ViewerBoardTest, KeepsTheLastCountOfEachSession)
{
    xtty::session::ViewerBoard board;

    EXPECT_EQ(board.count("main"), 0);
    board.set("main", 2);
    board.set("main", 1);
    EXPECT_EQ(board.count("main"), 1);
    EXPECT_EQ(board.count("logs"), 0);
}

TEST(ViewerBoardTest, TellsApartTheSessionsOfTwoHosts)
{
    xtty::host::Host host;
    host.name = "server";

    EXPECT_EQ(xtty::session::viewer_key(host, "main"), "main");
    host.transport = xtty::host::Transport::Direct;
    EXPECT_EQ(xtty::session::viewer_key(host, "main"), "server/main");
}
