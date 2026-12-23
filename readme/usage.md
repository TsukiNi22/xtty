# Usage of xtty

## Command line
| Command | Effect |
| ------- | ------ |
| `connect <host>` | open a host or `user@address:port` |
| `host list`, `add`, `remove` | address book |
| `import [file]` | hosts of an OpenSSH config |
| `keys` | key files and ssh-agent |
| `attach [--create] [name]` | follow a durable session |
| `sessions`, `kill <name>` | list and end sessions |
| `share <session> [--control]` | link to watch or type |
| `unshare <session>`, `shares` | end the links, list them |
| `record <session> [file]` | asciinema recording |
| `record stop <session>` | end the recording |
| `recordings`, `replay <file>` | list and play them |
| `audit [--count N]` | who did what on the sessions |
| `status [hosts]`, `wake <host>` | which answer, Wake-on-LAN |
| `sftp <host> [ls, get, put...]` | files of a host |
| `tunnel <host> L:port:host:port` | forwardings without a shell |
| `snippet list`, `add`, `run` | commands kept, with variables |
| `vault create`, `status`... | encrypted address book |
| `daemon start`, `stop`, `enable` | session daemon and its service |
| `direct on`, `pair`, `devices` | open this computer to devices |
| `login <host>`, `logout <host>` | pair with a direct host |
| `shell-integration bash` | tell when commands end |

```bash
xtty snippet add logs 'journalctl -n {{lines:50}} -f'
xtty snippet run logs web lines=100
xtty host add nas admin@192.168.1.20 --mac 00:11:22:33:44:55
eval "$(xtty shell-integration bash)"
```

## Terminal interface
Commands follow the prefix, `Ctrl+Q` by default.

| Key | Effect |
| --- | ------ |
| `c`, `n`, `p`, `1`-`9` | tabs |
| `v`, `s`, `x` | split right, split down, close |
| arrows, `o` | focus another pane |
| `H` `J` `K` `L` | resize the pane |
| `r` | reconnect |
| `u`, `d` | history up, down |
| `f` | files of the host |
| `i` | insert a snippet |
| `/` | search the history |
| `t` | tunnel |
| `b` | type in every pane |
| `R` | record the pane |
| `q` | quit |
| `?` | help |

## Window
| Shortcut | Effect |
| -------- | ------ |
| `Ctrl+Shift+T` | tab on the selected host |
| `Ctrl+Shift+D`, `+E` | split right, down |
| `Ctrl+Shift+W` | close the pane |
| `Ctrl+Shift+R` | reconnect |
| `Ctrl+Shift+H` | filter the hosts |
| `Ctrl+Shift+B` | files of the host |
| `Ctrl+Shift+P` | snippets |
| `Ctrl+Shift+F` | search the history |
| `Ctrl+Shift+U` | tunnel |
| `Ctrl+Shift+A` | type in every pane |
| `Ctrl+Shift+S` | record |
| `Ctrl+Shift+PgUp`, `PgDown` | previous, next tab |

## Settings
`settings.toml`, in the configuration folder of xtty.

| Key | Default | Effect |
| --- | ------- | ------ |
| `prefix` | `ctrl+q` | prefix of the terminal interface |
| `language` | `auto` | `en`, `fr` |
| `theme` | `auto` | `dark`, `light` |
| `font_size` | `11` | window font |
| `persist` | `false` | new hosts keep their sessions |
| `direct.enabled` | `false` | listen for paired devices |
| `direct.address`, `direct.port` | `0.0.0.0`, `47920` | where it listens |
| `direct.approval` | `untrusted` | `untrusted`, `always`, `never` |
| `transcripts.enabled` | `false` | keep what sessions show, may hold secrets |
| `transcripts.days` | `14` | how long they are kept |
| `notify.seconds` | `10` | longer commands tell their end, `0` never |
| `echo.prediction` | `auto` | local echo: `auto`, `always`, `never` |
