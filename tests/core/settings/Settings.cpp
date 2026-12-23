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
##  @file Settings.cpp

File Description:
##  Settings file: defaults and round trip
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/settings/Settings.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <fstream>

TEST(Settings, MissingFileGivesTheDefaults)
{
    const x::testkit::Sandbox sandbox;

    EXPECT_EQ(xtty::settings::load_settings(sandbox.path("settings.toml")), xtty::settings::Settings{});
}

TEST(Settings, ReadsBackWhatItWrote)
{
    const x::testkit::Sandbox sandbox;
    xtty::settings::Settings settings;

    settings.prefix = "ctrl+a";
    settings.persist = true;
    settings.directPort = 50000;
    xtty::settings::save_settings(sandbox.path("settings.toml"), settings);
    EXPECT_EQ(xtty::settings::load_settings(sandbox.path("settings.toml")), settings);
}
