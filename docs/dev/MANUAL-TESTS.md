# Manual tests

What a unit test or the CI cannot prove: a real screen, server, phone or slow link. Use a server of your own.

## Terminal and window
1. `xtty` and `xtty -g`: split, resize, scroll, run `htop` and `vim` (drawing, mouse, `stty size`).
2. `Ctrl+Q` then `b` (`Ctrl+Shift+A` in the window): keys, input method and paste reach every pane listed.

## SSH
`scripts/e2e_linux.py` (CI) covers the host key asked and refused, `ProxyJump`, `sftp` and `tunnel` against a local `sshd`.

1. Cut the network: the pane ends within about a minute and `r` connects again.
2. A FIDO2 `sk-` key asks for its touch.
3. The file browser against a real server.

## Daemon and vault
The same script covers the session that survives its terminal, detach, and a vault key loaded then dropped by `ssh-agent`.

1. `top` in a session, close the terminal, attach again: the full screen is drawn as before.
2. `xtty daemon enable`, log out and in: `xtty daemon status` says running.

## Direct mode, web client, phone
1. `xtty pair`: a browser on another computer pairs after `y`; create a session, reload: it is back.
2. Keys bar on a touch screen: Esc, Tab, Ctrl then `c`, arrows in `htop`.
3. `xtty share demo`, then `--control`: the link watches, then types; `xtty unshare demo` turns it away.
4. APK: scan the QR code, confirm the certificate, connect and type.
5. Phone in the background or screen off for 10 minutes: `sleep 600` still notifies; leaving the app removes the notice.

## Predictive echo and Windows
1. A direct host behind a slow link (`tc netem delay 200ms` on a test machine): text underlined then plain, in the terminal, the window and the page.
2. There, `read -s secret`, a `sudo` prompt and `vim`: nothing is guessed.
3. Windows: `xtty` and `xtty -g` on a real desktop, `connect` with the OpenSSH of Windows.
