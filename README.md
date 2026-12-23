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
xtty sftp web ls /var/www                   # files of a host: ls, get, put, mkdir, rm, mv
xtty tunnel web L:8080:localhost:80         # forwardings alone
xtty snippet add logs 'journalctl -n {{lines:50}} -f'
xtty snippet run logs web lines=100         # run a snippet on a host
xtty attach --create build                  # durable session, Ctrl+\ detaches
xtty sessions                               # what the daemon keeps running
xtty vault create                           # encrypt the address book
xtty pair                                   # open this computer to a phone or a browser
xtty login box                              # pair with a computer without SSH
eval "$(xtty shell-integration bash)"       # be told when long commands end
xtty --doctor                               # what is missing on this computer
```

In the terminal interface the commands follow a prefix, `Ctrl+Q` by default: `Ctrl+Q` then `?` lists them.

In the window (`xtty -g`): `Ctrl+Shift+B` files of the host, `+P` snippets, `+F` search in the history, `+U` tunnel.

## Documentation
- [Idea](docs/dev/IDEA.md)
- [Architecture](docs/dev/ARCHITECTURE.md)
- [Roadmap](docs/dev/ROADMAP.md)

## License
[MIT](LICENSE)
