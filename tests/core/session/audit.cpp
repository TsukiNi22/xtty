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
##  @file audit.cpp

File Description:
##  The audit log read back: the last entries of all the days, in order
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/audit.hpp"
#include <x/app/log/AuditLog.hpp>
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <fstream>
#include <string>
#include <vector>

TEST(AuditTest, GivesTheLastEntriesOldestFirst)
{
    const x::testkit::Sandbox sandbox;

    {
        std::ofstream before(sandbox.path("audit-2000-01-01.jsonl"));
        before << "{\"ts\":0,\"cat\":\"session\",\"session\":\"old\",\"msg\":\"first\"}\n{\"ts\":1,\"cat\":\"attach\",\"msg\":\"second\"}\n{\"ts\":2";
        std::ofstream other(sandbox.path("other-2000-01-02.jsonl"));
        other << "{\"msg\":\"not ours\"}\n";
    }

    x::app::AuditLog log(sandbox.path(), "audit");
    (void)log.write(x::app::Level::Info, "share", "main", "third");

    const std::vector<x::app::Value> entries = xtty::session::read_audit(sandbox.path(), 2);
    ASSERT_EQ(entries.size(), 2U);
    EXPECT_EQ(entries.front().value("msg", ""), "second");
    EXPECT_EQ(entries.back().value("msg", ""), "third");
    EXPECT_EQ(xtty::session::read_audit(sandbox.path(), 10).size(), 3U);
    EXPECT_TRUE(xtty::session::read_audit(sandbox.path("none"), 10).empty());
}

TEST(AuditTest, WritesAnEntryOnOneLine)
{
    const std::string line = xtty::session::audit_line({{"ts", 0}, {"cat", "attach"}, {"session", "main"}, {"msg", "from phone"}});

    EXPECT_TRUE(line.starts_with("1970-01-01 00:00:00  attach"));
    EXPECT_TRUE(line.ends_with("from phone"));
    EXPECT_FALSE(xtty::session::audit_line({{"ts", "no"}}).empty());
}
