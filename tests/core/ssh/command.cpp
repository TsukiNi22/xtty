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
##  @file command.cpp

File Description:
##  Arguments given to ssh
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/ssh/command.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace {

xtty::host::Host web(void)
{
    xtty::host::Host host;

    host.name = "web";
    host.address = "example.org";
    host.user = "admin";
    host.port = 2222;
    return host;
}

std::optional<xtty::host::Host> nothing(std::string_view)                {return std::nullopt;};
bool has(const std::vector<std::string>& words, const std::string& word) {return std::ranges::find(words, word) != words.end();};

} // namespace

TEST(SshCommand, PutsTheAddressAfterTheOptionsEnd)
{
    const std::vector<std::string> words = xtty::ssh::ssh_arguments(web(), nothing);

    ASSERT_GE(words.size(), 2U);
    EXPECT_EQ(words.back(), "example.org");
    EXPECT_EQ(words[words.size() - 2], "--");
    EXPECT_TRUE(has(words, "-p"));
    EXPECT_TRUE(has(words, "2222"));
    EXPECT_FALSE(has(words, "StrictHostKeyChecking=no"));
}

TEST(SshCommand, LeavesAnImportedHostToOpenSsh)
{
    xtty::host::Host host = web();

    host.source = xtty::host::Source::SshConfig;

    const std::vector<std::string> words = xtty::ssh::ssh_arguments(host, nothing);
    EXPECT_EQ(words.back(), "web");
    EXPECT_FALSE(has(words, "-p"));
}

TEST(SshCommand, AsksATerminalForADurableSession)
{
    xtty::host::Host host = web();

    host.persist = xtty::host::Persist::Auto;

    const std::vector<std::string> words = xtty::ssh::ssh_arguments(host, nothing);
    EXPECT_TRUE(has(words, "-t"));
    EXPECT_NE(words.back().find("xtty attach --create"), std::string::npos);
}

TEST(SshCommand, RefusesADirectHostAndAWrongSession)
{
    xtty::host::Host host = web();

    host.transport = xtty::host::Transport::Direct;
    EXPECT_ANY_THROW((void)xtty::ssh::ssh_arguments(host, nothing));
    EXPECT_FALSE(xtty::ssh::is_session_name("a; rm -rf /"));
    EXPECT_TRUE(xtty::ssh::is_session_name("main"));
}

TEST(SshCommand, QuotesAWordForTheShell)
{
    EXPECT_EQ(xtty::ssh::shell_quote("it's"), "'it'\\''s'");
}
