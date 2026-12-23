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
##  Read and write of settings.toml
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/settings/Settings.hpp"
#include <x/app/settings/Document.hpp>
#include <x/app/settings/Schema.hpp>
#include <filesystem>
#include <string>

namespace xtty::settings { // namespace start

static x::app::Schema<xtty::settings::Settings> schema(void)
{
    x::app::Schema<xtty::settings::Settings> schema;

    schema.field("prefix", &xtty::settings::Settings::prefix)
        .field("language", &xtty::settings::Settings::language, x::app::one_of<std::string>({"auto", "en", "fr"}))
        .field("theme", &xtty::settings::Settings::theme, x::app::one_of<std::string>({"auto", "dark", "light"}))
        .field("font_size", &xtty::settings::Settings::fontSize, x::app::clamp(6, 48))
        .field("persist", &xtty::settings::Settings::persist)
        .field("direct.enabled", &xtty::settings::Settings::direct)
        .field("direct.address", &xtty::settings::Settings::directAddress)
        .field("direct.port", &xtty::settings::Settings::directPort, x::app::clamp(1, 65535))
        .field("direct.approval", &xtty::settings::Settings::directApproval, x::app::one_of<std::string>({"untrusted", "always", "never"}))
        .field("transcripts.enabled", &xtty::settings::Settings::transcripts)
        .field("transcripts.days", &xtty::settings::Settings::transcriptDays, x::app::clamp(1, 3650))
        .field("notify.seconds", &xtty::settings::Settings::notifySeconds, x::app::clamp(0, 86400))
        .field("echo.prediction", &xtty::settings::Settings::prediction, x::app::one_of<std::string>({"auto", "always", "never"}));
    return schema;
}

xtty::settings::Settings load_settings(const std::filesystem::path& file)
{
    x::app::Document document(file);
    xtty::settings::Settings settings;

    if (document.load()) schema().read(document.values(), settings);
    return settings;
}

void save_settings(const std::filesystem::path& file, const xtty::settings::Settings& settings)
{
    x::app::Document document(file);

    (void)document.load();
    schema().write(settings, document.values());
    document.save();
}

} // namespace end
