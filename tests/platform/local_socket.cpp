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
##  @file local_socket.cpp

File Description:
##  The socket of this computer, in a sandbox
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/platform/local_socket.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <chrono>
#include <string>

TEST(LocalSocket, CarriesBytesBothWays)
{
    const x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path() / "s.sock";
    xtty::platform::LocalListener listener(file);
    std::optional<xtty::platform::LocalStream> client = xtty::platform::connect_local(file);

    ASSERT_TRUE(client.has_value());

    std::optional<xtty::platform::LocalStream> server = listener.accept();
    std::string received;

    ASSERT_TRUE(server.has_value());
    ASSERT_TRUE(client->send("ping"));
    ASSERT_TRUE(server->receive(received, std::chrono::seconds(1)));
    EXPECT_EQ(received, "ping");
    client.reset();
    EXPECT_FALSE(server->receive(received, std::chrono::seconds(1)));
}

TEST(LocalSocket, ConnectsToNobodyAndRefusesASecondListener)
{
    const x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path() / "s.sock";

    EXPECT_FALSE(xtty::platform::connect_local(file).has_value());
    {
        const xtty::platform::LocalListener listener(file);

        EXPECT_THROW(xtty::platform::LocalListener second(file), utils::exception::ErrorException);
    }
    EXPECT_FALSE(std::filesystem::exists(file));
}
