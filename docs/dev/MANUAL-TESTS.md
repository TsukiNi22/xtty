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

## Files, tunnels, snippets, history
1. `xtty sftp <host> ls`, then `get`, `put`, `mkdir`, `rm`: replacing and removing ask first; a name with spaces and `*` stays one file.
2. `Ctrl+Q` then `f`: browse, take a file (into `~/Downloads`), send one, close during a large transfer: it stops.
3. Host with a password and no key: the browser says why it cannot open (no prompt inside the interface).
4. `xtty tunnel <host> L:8080:localhost:80`: the port answers; closing the pane closes it. An exposed forwarding asks first.
5. `Ctrl+Q` then `i`: the snippet is typed without Enter. `Ctrl+Q` then `/`, twice the same words: older match.
6. `xtty -g`: `Ctrl+Shift+B`, `+P`, `+F`, `+U` do the same.

## Direct mode, web client, phone
1. `xtty pair`: confirms, shows a QR code and a code; a browser on another computer pairs with it after `y`.
2. In the page: create a session, run `top`, reload: the session is back. Keys bar: Esc, Tab, Ctrl then `c`, arrows in `htop`.
3. `xtty devices untrust <id>`, then `ban`: the device is asked again, then refused.
4. `xtty host add box <address> --direct` on another computer, `xtty login box`, `xtty connect box`.
5. `eval "$(xtty shell-integration bash)"`, then `sleep 15` with the page hidden: a notification; `printf '\e]9;hi\a'` too.
6. `<libx>/android/shell/build_apk.sh android/app.conf`: scan the QR code, confirm the certificate, type with the keys bar.
7. Phone in the background or screen off for 10 minutes: `sleep 600` still notifies; leaving the app removes the notice.

## Sharing, audit, multi-host input
1. `xtty direct on`, `xtty share demo`: a browser that opens the link watches, cannot type, and follows the size of the owner.
2. Same with `--control`: it types too. `xtty unshare demo`: the page is turned away at once.
3. `xtty audit`: who joined, typed commands of the daemon and left, with no key stroke of a session.
4. `Ctrl+Q` then `b` with two panes: the list is asked first; what is typed reaches both; `Ctrl+Q` `b` stops.
5. `xtty -g`: `Ctrl+Shift+A` does the same, with the keyboard, the input method and a paste from the keys.

## Recordings, state, Wake-on-LAN
1. `Ctrl+Q` then `R` (`Ctrl+Shift+S` in the window), run `top`, stop: `xtty replay <file>` draws the same.
2. `xtty record demo`, detach, run a command, attach, `xtty record stop demo`; `asciinema play` reads the file.
3. `xtty status`: a running host is up, a stopped one down; the button of the host panel says the same.
4. `xtty host add nas admin@<address> --mac <mac>`, suspend it, `xtty wake nas`.

## Predictive echo and Windows
1. `xtty connect` a direct host behind a slow link (`tc netem delay 200ms` on a test machine): typed text appears at once, underlined, then plain; same in `xtty -g` and in the page.
2. There, `read -s secret` and a `sudo` prompt: nothing typed is ever drawn. `vim`: no guess.
3. `echo.prediction = never` in the settings: nothing is guessed.
4. Windows (cross build): `xtty`, a local shell, `connect` with the OpenSSH of Windows, `daemon run` then `attach`, `vault create`, `xtty -g`.
