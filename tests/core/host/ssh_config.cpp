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
##  @file ssh_config.cpp

File Description:
##  Import of an OpenSSH configuration, from a temporary home
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/host/ssh_config.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>

TEST(SshConfig, NamesTheHostsAndSkipsPatterns)
{
    const x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path("config");

    std::ofstream(file) << "# hosts\n"
        << "Host web\n  HostName example.org\n  User admin\n  Port 2222\n"
        << "Host *\n  ServerAliveInterval 30\n"
        << "Host plain\n";

    const xtty::host::SshImport import = xtty::host::read_ssh_config(file);
    ASSERT_EQ(import.hosts.size(), 2U);
    for (const xtty::host::Host& host: import.hosts) {
        EXPECT_EQ(host.source, xtty::host::Source::SshConfig);
        if (host.name != "web") continue;
        EXPECT_EQ(host.address, "example.org");
        EXPECT_EQ(host.user, "admin");
        EXPECT_EQ(host.port, 2222);
    }
}

TEST(SshConfig, MissingFileImportsNothing)
{
    const x::testkit::Sandbox sandbox;

    EXPECT_TRUE(xtty::host::read_ssh_config(sandbox.path("absent")).hosts.empty());
}
