# xtty

> [!TIP]
> Documentation [TsukiNi22/xtty](https://tsukini22.github.io/xtty/docs/) (v0.6.0).

SSH client and terminal sessions that survive disconnects, for desktop, web and Android.

### Table of Contents
 - [Features](#features)
 - [Dependencies](#dependencies)
 - [Packages](#packages)
 - [Quick Setup 1 (All)](#quick-setup---1-all)
 - [Quick Setup 2 (Limited)](#quick-setup---2-limited)
 - [Windows](#windows)
 - [Usage](#usage)
 - [Unit tests](#unit-tests)
 - [Workflows/Release](#workflowsrelease)
 - [License](#license)

## Features
- **SSH:** the system OpenSSH, with your keys, agent, config and jump hosts
- **Durable sessions:** detach, lose the network, resume, type ahead of a slow link
- **Work:** tabs, splits, SFTP, tunnels, snippets, history search
- **Sharing:** links to watch or take over a session, audit log, recordings
- **Several hosts:** type once into many panes, see which answer, wake them
- **Everywhere:** terminal and Qt interfaces, web client, Android application

## Dependencies
> [!CAUTION]
> This project's license does not apply to the content of the dependencies used by `xtty`.

| Name + Link | Status | Last Update |
| ----------- | ------ | ----------- |
| [libutils](https://github.com/TsukiNi22/libutils) | ![](https://github.com/TsukiNi22/libutils/actions/workflows/dispatch.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libutils) |
| [libx](https://github.com/TsukiNi22/libx) | ![](https://github.com/TsukiNi22/libx/actions/workflows/ci.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libx) |

Build requirements (only needed for the [Quick Setup 1](#quick-setup---1-all)):

| Name | Version | Fedora (`dnf`) | Debian/Ubuntu (`apt`) |
| ---- | ------- | -------------- | --------------------- |
| clang | C++20 | `clang` | `clang` |
| CMake | 3.20 | `cmake` | `cmake` |
| libutils | 5.0 | `libutils` | from sources |
| libx | 0.8 | `libx` | from sources |
| OpenSSL | 3.0 | `openssl-devel` | `libssl-dev` |
| nlohmann/json | 3 | `json-devel` | `nlohmann-json3-dev` |
| Python | 3 | `python3` | `python3` |
| Qt (window) | 6.5 | `libx-ui-dev` | `qt6-base-dev` |

OpenSSH (`ssh`, `sftp`, `ssh-agent`) is needed to run it.

## Packages
> [!NOTE]
> `<name>-pre` is the pre-release of `<name>`.

| File Name | Content |
| --------- | ------- |
| `xtty` | program, completions, desktop entry |
| `mingw64-xtty` | Windows build in the MinGW sysroot |
| `xtty-windows-x64-setup.exe` | Windows installer |
| `xtty-windows-x64.zip` | Windows program and its DLLs, portable |
| `xtty.apk` | Android application |

## Quick Setup - 1 (all)
> Setup into `/usr/local`

### Clone the repository
```bash
git clone https://github.com/TsukiNi22/xtty.git
cd xtty
```

### Build & install
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Optimized
sudo cmake --build build --target install --parallel $(nproc)
```

## Quick Setup - 2 (Limited)
> Setup into `/usr`

> [!WARNING]
> Fedora, Debian and Arch based distributions only.

```bash
curl -fsSL https://raw.githubusercontent.com/TsukiNi22/xtty/main/setup.sh | bash -s -- --install
```

or with `wget`:
```bash
wget -qO- https://raw.githubusercontent.com/TsukiNi22/xtty/main/setup.sh | bash -s -- --install
```

| Argument | Effect |
| -------- | ------ |
| `--install` | install `xtty` after adding its repository |
| `--no-sudo` | run as root without `sudo` |

## Windows

Download from the [latest release](https://github.com/TsukiNi22/xtty/releases/latest) and check against `SHA256SUMS` (`Get-FileHash`):

- **Setup:** `xtty-windows-x64-setup.exe` (`/S` silent): PATH, Start menu, own folder.
- **Portable:** unzip `xtty-windows-x64.zip` and run `xtty.exe` from that folder.

Hosts and settings stay in `%LOCALAPPDATA%\xtty` after an uninstall. Before an update or an uninstall, close xtty and run `xtty daemon stop`: a running program is never stopped by the setup.

> [!NOTE]
> Neither file is signed: SmartScreen warns on the first start (*More info*, then *Run anyway*).

**Cross build from Linux:** MinGW-w64 toolchain, `mingw64-libx*` and the `mingw64-` packages of the [dependencies](#dependencies).

```bash
cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain/mingw-w64.cmake -DCMAKE_BUILD_TYPE=Optimized
cmake --build build-win --parallel 4

# zip with every DLL, then setup.exe (mingw32-nsis), with the scripts of a libx checkout
bash ../libx/ci/scripts/bundle-windows.sh xtty.exe build-win/xtty-windows-x64.zip LICENSE THIRD_PARTY_NOTICES.md
bash ../libx/ci/scripts/make-setup.sh --name xtty --icon cmake/windows/xtty.ico --license LICENSE \
    --shortcut 'xtty|--gui' --path build-win/xtty-windows-x64.zip
```

**Limits on Windows:**
- No background service (`xtty daemon enable`): the daemon starts by itself when needed.

## Usage
```bash
xtty                                  # hosts, tabs and splits
xtty -g                               # the same in a window
xtty connect admin@example.org:2222   # a destination typed by hand
xtty host add web admin@example.org   # keep it in the address book
xtty import                           # the hosts of ~/.ssh/config
xtty attach --create build            # durable session, Ctrl+\ detaches
xtty share build                      # a link to watch it, --control to type
xtty pair                             # open this computer to a phone or a browser
xtty --doctor                         # what is missing on this computer
```

| Interface | Commands |
| --------- | -------- |
| Terminal | `Ctrl+Q` then `?` lists them |
| Window | `Ctrl+Shift+` shortcuts |
| Command line | `xtty --help` |

Keys, settings and every command: [readme/usage.md](readme/usage.md).

Android application and direct mode: [readme/android.md](readme/android.md).

## Unit tests
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build build --parallel $(nproc)
ctest --test-dir build --output-on-failure
```

The CI also runs them under wine for Windows, without the local socket test.

What can only be tried by hand: [MANUAL-TESTS](docs/dev/MANUAL-TESTS.md).

## Workflows/Release
### Workflows
- `ci.yml`: lint, tests, packages, APK, release and documentation
- `[windows]` in the commit message: packages and APK built and tested, nothing published
- With the packages: daemon, vault and SSH tried end to end by `scripts/e2e_linux.py`

### Pre-Release (unstable)
Tag `vX.Y.Z-pre`, or `[build]` in the commit message.

### Release (stable)
Tag `vX.Y.Z`.

## License
[MIT](LICENSE), third-party files in [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md)
