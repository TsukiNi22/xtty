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
##  @file Settings.hpp

File Description:
##  Settings of xtty, settings.toml
\**************************************************************/

#ifndef XTTY_SETTINGS_H
    #define XTTY_SETTINGS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _cold, _nodiscard
    #include <filesystem>      // std::filesystem::path
    #include <cstdint>         // std::uint16_t
    #include <string>          // std::string

namespace xtty::settings { // namespace start

//----------------------------------------------------------------//
/* DEFINE */
inline constexpr std::uint16_t DIRECT_PORT = 47920; // of the direct mode

//----------------------------------------------------------------//
/* STRUCT */
struct Settings {
    std::string prefix = "ctrl+q"; // key of the commands of the terminal interface
    std::string language = "auto"; // en, fr
    std::string theme = "auto";    // dark, light
    int fontSize = 11;             // of the graphical interface
    bool persist = false;          // new hosts keep their sessions

    // direct mode: the daemon listens with TLS, off until enabled
    bool direct = false;
    std::string directAddress = "0.0.0.0";
    int directPort = xtty::settings::DIRECT_PORT;
    std::string directApproval = "untrusted"; // confirmation on the host: untrusted, always, never

    bool transcripts = false; // may hold secrets
    int transcriptDays = 14;

    int notifySeconds = 10; // a command longer than this tells its end, 0 = never
    std::string prediction = "auto"; // local echo on a slow link: auto, always, never

    bool operator==(const xtty::settings::Settings& other) const = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Missing or wrong values keep their default, a damaged file throws Parser
_nodiscard xtty::settings::Settings load_settings(const std::filesystem::path& file);
// Comments of the file are kept
void save_settings(const std::filesystem::path& file, const xtty::settings::Settings& settings);

} // namespace end

#endif /* XTTY_SETTINGS_H */
