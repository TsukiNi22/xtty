# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

| Scope | Content |
| ----- | ------- |
| `In Progress` | Work that hasn't been completed yet (typically listed under [pre-release]) |
| `Added`       | New features, files, or sections introduced in this release |
| `Removed`     | Existing features, files, or sections that have been deleted |
| `Changed`     | Existing features or sections that were modified (behavior, structure, or content) |
| `Fixed`       | Bugs or issues that have been resolved |

---

## [v0.6.0] - 2026-12-25

First release.

### Added
- Terminal and Qt interfaces with tabs and splits, SSH through the system OpenSSH, address book, import of `~/.ssh/config`, keys and ssh-agent listing, `--doctor`, completions
- Daemon keeping sessions alive (`attach`, `sessions`, `kill`, `daemon` with a systemd user unit), durable local panes, encrypted vault for the address book and imported keys
- Files of a host through the system `sftp` (`xtty sftp`, browser in the terminal and Qt interfaces), forwardings alone (`xtty tunnel`), snippets with variables (`xtty snippet`), search in the history
- Direct mode of the daemon (TLS and pairing: `xtty direct`, `pair`, `devices`, `login`, `logout`) for hosts without SSH, web client with touch keys, Android application, notifications of the long commands and messages of programs (`xtty shell-integration`)
- Links to watch or take over a session (`xtty share`), audit log (`xtty audit`), input typed to several panes, recordings and transcripts in asciinema format (`xtty record`, `replay`), state of the hosts and Wake-on-LAN (`xtty status`, `wake`)
- Predictive echo on slow links for the durable sessions, in the terminal and Qt interfaces and the web client (`echo.prediction`: auto, always, never)
- Packages: RPM, DEB, Arch, APK, `setup.sh`
- Windows: `xtty-windows-x64-setup.exe` (PATH, Start menu; refuses an occupied folder, uninstalls its own files only) and a portable zip with every DLL and its licence
