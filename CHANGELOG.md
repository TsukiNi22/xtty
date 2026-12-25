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

## [pre-release]

### Added
- Idea document, architecture and roadmap (`docs/dev/`)
- 0.1.0: terminal and Qt interfaces with tabs and splits, SSH through the system OpenSSH, address book, import of `~/.ssh/config`, keys and ssh-agent listing, `--doctor`, completions
- 0.2.0: daemon keeping sessions alive (`attach`, `sessions`, `kill`, `daemon` with a systemd user unit), durable local panes, encrypted vault for the address book and imported keys
- 0.3.0: files of a host through the system `sftp` (`xtty sftp`, browser in the terminal and Qt interfaces), forwardings alone (`xtty tunnel`), snippets with variables (`xtty snippet`), search in the history
- 0.4.0: direct mode of the daemon (TLS and pairing: `xtty direct`, `pair`, `devices`, `login`, `logout`) for hosts without SSH, web client with touch keys, Android application (`android/app.conf`, shell of libx), notifications of the long commands and messages of programs (`xtty shell-integration`)
- 0.5.0: links to watch or take over a session (`xtty share`), audit log (`xtty audit`), input typed to several panes, recordings and transcripts in asciinema format (`xtty record`, `replay`), state of the hosts and Wake-on-LAN (`xtty status`, `wake`)
- 0.6.0: predictive echo on slow links for the durable sessions, in the terminal and Qt interfaces and the web client (`echo.prediction`: auto, always, never)
- Packages (RPM, DEB, Arch, Windows, APK), CI workflows on the reusable ones of libx, `setup.sh`, `xsuite.toml`, README and HTML documentation (`docs/`)
- Windows: `xtty-windows-x64-setup.exe` (NSIS: PATH, Start menu; refuses an occupied folder, uninstalls its own files only) and a portable zip with every DLL and its licence (built by the libx Windows scripts in CI), tried on `windows-latest` before a release

### Changed
- libx 0.8.0 required: the local socket, raw console, hidden input, detached daemon and stop signals come from libx (`platform/` removed)
- Qt window: the history search marks the line found; every paste (menu and middle click included) goes to all the panes typed to, and counts for the local echo
- Web client: the pairing code of a scanned link comes from the Android shell (`window.xPairingCode`, event `x-pairing-code`), no longer from the address
