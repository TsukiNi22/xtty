# xtty

SSH client and terminal sessions that survive disconnects, for desktop, web and Android.

> [!NOTE]
> In development: nothing is released yet.

## Features
Planned:

- **SSH:** any server, your `~/.ssh` keys and config
- **Durable sessions:** detach, lose the network, resume
- **Work:** tabs, splits, SFTP, tunnels, snippets
- **Sharing:** watch or take over a session, audit log

## Usage
```bash
xtty                                        # hosts, tabs and splits
xtty connect admin@example.org:2222         # a destination typed by hand
xtty host add web admin@example.org         # keep it in the address book
xtty import                                 # the hosts of ~/.ssh/config
xtty keys                                   # key files and ssh-agent
xtty attach --create build                  # durable session, Ctrl+\ detaches
xtty sessions                               # what the daemon keeps running
xtty vault create                           # encrypt the address book
xtty --doctor                               # what is missing on this computer
```

In the terminal interface the commands follow a prefix, `Ctrl+Q` by default: `Ctrl+Q` then `?` lists them.

## Documentation
- [Idea](docs/dev/IDEA.md)
- [Architecture](docs/dev/ARCHITECTURE.md)
- [Roadmap](docs/dev/ROADMAP.md)

## License
[MIT](LICENSE)
