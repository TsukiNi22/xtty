# Manual tests

What needs a real terminal, screen or server. Use a server of your own.

## Terminal and window
1. `xtty` opens the host list; `This computer` gives a shell; `exit` closes the pane.
2. `Ctrl+Q` then `s`, `v`, the arrows and `x`: splits are drawn, focus moves, the pane closes.
3. `xtty -g`: same with `Ctrl+Shift+D` / `E` / `W`; resizing the window resizes the shell (`stty size`).
4. Mouse wheel scrolls the history; a full screen program (`htop`, `vim`) draws and takes the mouse.

## SSH
1. `xtty connect user@server`: unknown host key is asked by OpenSSH in the pane.
2. Change the server host key: the connection is refused and the pane says why.
3. Cut the network: the pane ends within about a minute and offers to connect again (`r`).
4. A host of `~/.ssh/config` with `ProxyJump` connects after `xtty import`.
5. A FIDO2 `sk-` key asks for its touch.

## Daemon and vault
1. `xtty attach --create demo`, run `top`, `Ctrl+\`, attach again from another terminal: the screen is back.
2. Close the terminal window while attached: `xtty sessions` still lists the session.
3. Two terminals on the same session: both see the output, the last resize wins.
4. `xtty daemon enable`, log out and in: `xtty daemon status` says running.
5. `xtty vault create`, then `xtty` and `xtty -g`: the password is asked; `hosts.json` is gone.
6. `xtty vault add-key <test key>`, `xtty vault load`, `ssh-add -l` lists it and drops it after the time given.
