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
##  @file Host.cpp

File Description:
##  Hosts: checks and destinations
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/host/Host.hpp"
#include <gtest/gtest.h>

TEST(Destination, ReadsUserAddressAndPort)
{
    xtty::host::Host host;

    ASSERT_TRUE(xtty::host::parse_destination("admin@example.org:2222", host));
    EXPECT_EQ(host.user, "admin");
    EXPECT_EQ(host.address, "example.org");
    EXPECT_EQ(host.port, 2222);
}

TEST(Destination, KeepsABareIpv6Address)
{
    xtty::host::Host host;

    ASSERT_TRUE(xtty::host::parse_destination("2001:db8::1", host));
    EXPECT_EQ(host.address, "2001:db8::1");
    EXPECT_EQ(host.port, 0);
    ASSERT_TRUE(xtty::host::parse_destination("[2001:db8::1]:22", host));
    EXPECT_EQ(host.address, "2001:db8::1");
    EXPECT_EQ(host.port, 22);
}

TEST(Destination, RefusesWrongText)
{
    xtty::host::Host host;

    for (const char* text: {"", "@host", "host:", "host:0", "host:70000", "host:ab", "[::1", "[::1]x"})
        EXPECT_FALSE(xtty::host::parse_destination(text, host)) << text;
}

TEST(HostCheck, RefusesANameReadAsAnOption)
{
    xtty::host::Host host;

    host.name = "web";
    host.address = "example.org";
    EXPECT_FALSE(xtty::host::check_host(host).has_value());
    host.address = "-oProxyCommand=id";
    EXPECT_TRUE(xtty::host::check_host(host).has_value());
    host.address = "example.org";
    host.name = "";
    EXPECT_TRUE(xtty::host::check_host(host).has_value());
}
