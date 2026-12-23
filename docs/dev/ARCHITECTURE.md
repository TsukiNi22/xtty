# Architecture

Rules: [common architecture of xsuite](https://github.com/TsukiNi22/libx/blob/main/docs/dev/ARCHITECTURE.md).

```text
xtty/
├── include/xtty/ · src/xtty/ · tests/
│   ├── core/                 no interface
│   │   ├── host/             hosts, import of ~/.ssh/config, status, Wake-on-LAN
│   │   ├── session/          daemon, attach, share, record, history
│   │   ├── direct/           TLS listener and client of the daemon, without SSH
│   │   ├── notify/           end of command and messages read from the output
│   │   ├── ssh/              backend interface: openssh, libssh
│   │   ├── transfer/         SFTP, port forwarding, jump hosts
│   │   ├── vault/            keys and hosts, encrypted
│   │   └── snippet/          command library, multi-host input
│   └── ui/
│       ├── tty/              terminal front-end
│       └── gui/              Qt front-end
├── web/                      xterm.js client
└── android/                  application of the libx shell around web/: notifications
```

| Replaced by libx | In xtty |
| ---------------- | ------- |
| `term` (PTY, VT, TUI widgets) | terminals of `session/` and `ui/tty/` |
| `security` (pairing, TLS, secret store) | direct mode, base of `vault/` |
| `net` (server, discovery, exposure) | daemon listener, web client |
| `app`, `ui`, `web`, `apk` shell, `suite` | settings, audit log, themes, packaging, detached daemon, service |
| `net`, `term` | local socket of the daemon, raw console |
