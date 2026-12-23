# xtty: idea

Status: idea validated on 2026-12-23, no code. `(assumed)` = decided by the writer, not yet confirmed.

## Goal
A terminal-only remote tool for any SSH server, from a desktop, a browser or a phone.
Sessions stay alive through network loss and closed windows.

## Users
Someone with several machines (servers, desktop, laptop) who also wants to reach them from a phone.

## Position beside xdesk
xdesk already gives remote terminals, but only to a PC running xdesk, next to its screen sharing. xtty adds:

| xtty | xdesk |
| ---- | ----- |
| Any SSH server, nothing to install there | xdesk host required |
| Sessions survive the client | terminals live with the connection |
| Hosts, keys, tunnels, SFTP | screen, mouse, clipboard |

Shared through libx: pairing, TLS, PTY, terminal widgets. Without the SSH side, this app would not be justified:
a "terminals only" mode of xdesk would do.

## What exists

| Tool | Strength | Missing |
| ---- | -------- | ------- |
| Termius (paid sync) | every platform, synced hosts | closed, cloud account |
| Tabby, WezTerm (open) | good desktop terminals | no Android app |
| ConnectBot, Termux (open) | Android SSH | no desktop, no shared sessions |
| tmux, mosh | persistence, roaming | setup on the server, no host vault, no phone UI |

Gap: one open, account-free tool covering desktop + phone + browser with durable sessions.

## Features

| Feature | Milestone |
| ------- | --------- |
| SSH to any server, tabs, splits | M1 |
| Import of `~/.ssh/config`, `ssh-agent` and existing keys, FIDO2 `sk` keys | M1 |
| Durable sessions: resume after network loss or close | M2 |
| Encrypted vault of hosts and keys | M2 |
| SFTP, port forwarding, jump hosts | M3 |
| Snippet library with variables, search in history | M3 |
| End-of-command notification | M4 |
| Android app with touch keys (Ctrl, Esc, arrows), web client | M4 |
| Shared session (watch / take over), audit log and transcripts | M5 |
| Input to several hosts at once (with a confirmation guard) | M5 |
| Host status and Wake-on-LAN, record / replay (asciinema) | M5 |
| Predictive local echo on bad links | M6 |

All of it is wanted for the first version: that is large. M1 to M3 already make a usable tool.

## Durable sessions
```text
client ──SSH──> server ──> `xtty attach` ──local socket──> xtty daemon (holds the PTYs)
client ──TLS 1.3 + pairing code───────────────────────────> xtty daemon (no SSH server there)
client ──SSH──> server without xtty ──> tmux if present, else a plain shell
```
The daemon is the same binary. Over SSH it opens no network port.

## Platforms

| Front-end | Linux | Windows | Android | macOS |
| --------- | :---: | :-----: | :-----: | :---: |
| TTY | first | next | - | not a target |
| Qt window | first | next | - | not a target |
| Web (served by the daemon or the app) | first | next | - | browser only |
| APK | - | - | M4 | - |

A browser cannot open SSH itself: the web client always goes through an xtty daemon or app.

## Architecture
```text
include/xtty/ and src/xtty/
  core/        settings, hosts, snippets
  ssh/         backend interface, openssh/, libssh/
  session/     daemon/, attach/, share/, record/
  transfer/    sftp/, forward/
  vault/
  platform/{linux,windows}/
  ui/{tty,gui}/
web/           xterm.js client
android/
tests/         same tree
```

## Libraries

| Need | Choice | Licence |
| ---- | ------ | ------- |
| SSH, first milestone | system OpenSSH in a PTY `(assumed)`: config, agent, FIDO2, post-quantum exchange for free | BSD |
| SSH on Android, SFTP | libssh (>= 0.12 for ML-KEM), dynamic link `(assumed)` | LGPL |
| Terminal emulation | libvterm (native), xterm.js (web, APK) | MIT |
| Crypto, TLS | OpenSSL through libx | Apache 2.0 |

mosh is GPL: its idea (predictive echo) is rewritten, its code is not linked.

## Security
- Host keys checked and pinned; a changed key blocks the connection.
- Vault: Argon2id + AES-256-GCM; `~/.ssh` keys are used in place, never copied by default.
- Daemon socket `0600`; direct mode off until the user enables it; pairing, trust and ban as in xdesk.
- Sharing is read-only by default, shown on screen, revocable at once.
- Transcripts may contain secrets: off by default `(assumed)`, stored `0600`, with a retention limit.
- Multi-host input shows the list of targets and asks before the first line.

## Risks and hard limits

| Risk | Note |
| ---- | ---- |
| Version 1 too big | strict milestone order |
| Notifications on Android | need a foreground service or a self-hosted push; no cloud push |
| Predictive echo | only through the daemon, hard to get right |
| Durable sessions without the daemon | only as good as tmux on the server |
| Overlap with xdesk terminals | share code through libx |

## Decisions

| Round | Decision |
| ----- | -------- |
| 1 | Name `xtty`; SSH client + durable sessions daemon with xdesk-like pairing |
| 1 | Keys: `~/.ssh` and agent, encrypted vault for the rest |
| 1-2 | Feature list above, including the nine extras proposed |

## Open points
- `xtty` is also a small PyPI package (no Linux distribution package found).
- Host sync between your devices: not asked; parked.
