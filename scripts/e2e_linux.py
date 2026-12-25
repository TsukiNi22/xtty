#!/usr/bin/env python3
"""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  25/12/2026 by Tsukini

File Name:
##  e2e_linux.py

File Description:
##  The manual tests a machine can run alone, on the installed package: daemon, vault and ssh-agent,
##  SSH (host key, ProxyJump, sftp, tunnel) against a sshd of its own. It writes in ~/.ssh of the account it
##  runs as: only for a container thrown away afterwards (XTTY_E2E_THROWAWAY=1)
"""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""

##### Import #####
from fcntl import ioctl
from pathlib import Path
from select import select
import os
import pty
import pwd
import re
import shutil
import signal
import socket
import struct
import subprocess
import sys
import tempfile
import termios
import threading
import time

##### Constant #####
SSH_PORT = 2222
LOCAL_PORT = 18080
REMOTE_PORT = 18081
PASSPHRASE = "thrown away with the container"
DETACH = "\x1c"  # ctrl+\
# Colours, cursor moves and titles: what is left holds every word drawn
ESCAPES = re.compile(r"\x1b\[[0-?]*[ -/]*[@-~]|\x1b\][^\x07\x1b]*(?:\x07|\x1b\\)|\x1b[()][A-Z0-9]|\x1b.")

##### Class #####
class Terminal:
    """A program in a pseudo terminal of 40 rows and 120 columns"""

    def __init__(self, argv: list[str], env: dict[str, str]) -> None:
        self.text = ""
        self.status: int | None = None
        self.pid, self.fd = pty.fork()
        if self.pid == 0:
            os.execvpe(argv[0], argv, env)
        ioctl(self.fd, termios.TIOCSWINSZ, struct.pack("HHHH", 40, 120, 0, 0))

    def read(self, seconds: float) -> None:
        ready, _, _ = select([self.fd], [], [], seconds)
        if not ready:
            return
        try:
            data = os.read(self.fd, 65536)
        except OSError:  # the program ended
            time.sleep(seconds)
            return
        self.text += data.decode("utf-8", "replace")

    def seen(self, needle: str, seconds: float) -> bool:
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            if needle in ESCAPES.sub("", self.text):
                return True
            self.read(0.2)
        return False

    def expect(self, needle: str, seconds: float = 30) -> None:
        if not self.seen(needle, seconds):
            raise AssertionError(f"'{needle}' never shown, the last of the screen:\n{ESCAPES.sub('', self.text)[-3000:]}")

    def send(self, keys: str) -> None:
        os.write(self.fd, keys.encode())

    def run(self, command: str, needle: str) -> None:
        """Types a command until its output shows: keys typed before the shell is ready are lost"""
        for _ in range(10):
            self.send(command + "\r")
            if self.seen(needle, 3):
                return
        self.expect(needle, 1)

    def wait(self, seconds: float = 30) -> int:
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            done, status = os.waitpid(self.pid, os.WNOHANG)
            if done:
                self.status = os.waitstatus_to_exitcode(status)
                return self.status
            self.read(0.2)
        raise AssertionError(f"the program does not end:\n{ESCAPES.sub('', self.text)[-3000:]}")

    def hang_up(self) -> None:
        """Closes the terminal, as closing its window does"""
        os.close(self.fd)
        if self.status is not None:
            return
        for _ in range(50):
            done, _ = os.waitpid(self.pid, os.WNOHANG)
            if done:
                return
            time.sleep(0.1)
        os.kill(self.pid, signal.SIGKILL)
        os.waitpid(self.pid, 0)

##### Function #####
def check(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)

def call(argv: list[str], env: dict[str, str], status: int = 0) -> str:
    result = subprocess.run(argv, env=env, capture_output=True, text=True, timeout=60)
    check(result.returncode == status, f"{' '.join(argv)} ended with {result.returncode}, not {status}:\n{result.stdout}{result.stderr}")
    return result.stdout

def done(step: str) -> None:
    print(f"ok: {step}", flush=True)

def test_daemon(env: dict[str, str]) -> None:
    call(["xtty", "daemon", "start"], env)
    try:
        client = Terminal(["xtty", "attach", "--create", "demo"], env)
        client.run("echo first-$((6*7))", "first-42")
        client.hang_up()
        client = Terminal(["xtty", "attach", "demo"], env)
        client.expect("first-42")
        done("a session survives its terminal, the screen is back")
        client.run("echo second-$((6*7))", "second-42")
        client.send(DETACH)
        check(client.wait() == 0, "detach did not end well")
        client.hang_up()
        check("demo" in call(["xtty", "sessions"], env), "the session ended with the detach")
        done("ctrl+\\ detaches, the session stays")
        call(["xtty", "kill", "demo"], env)
    finally:
        call(["xtty", "daemon", "stop"], env)

def ask_secret(argv: list[str], env: dict[str, str], prompts: list[str]) -> None:
    terminal = Terminal(argv, env)
    for prompt in prompts:
        terminal.expect(prompt)
        time.sleep(0.5)  # the echo is turned off after the prompt
        terminal.send(PASSPHRASE + "\r")
        terminal.text = ""
    status = terminal.wait(60)
    check(status == 0, f"{' '.join(argv)} ended with {status}:\n{ESCAPES.sub('', terminal.text)}")
    terminal.hang_up()

def test_vault(env: dict[str, str], work: Path) -> None:
    key = work / "vault_key"
    agent_socket = work / "agent.sock"
    env = env | {"SSH_AUTH_SOCK": str(agent_socket)}
    call(["ssh-keygen", "-q", "-t", "ed25519", "-N", "", "-f", str(key)], env)
    agent = subprocess.Popen(["ssh-agent", "-D", "-a", str(agent_socket)], stdout=subprocess.DEVNULL)
    try:
        for _ in range(50):
            if agent_socket.exists():
                break
            time.sleep(0.1)
        ask_secret(["xtty", "vault", "create"], env, ["New password of the vault:", "Again:"])
        ask_secret(["xtty", "vault", "add-key", str(key), "e2e"], env, ["Vault password:"])
        ask_secret(["xtty", "vault", "load", "--ttl", "8"], env, ["Vault password:"])
        check("ED25519" in call(["ssh-add", "-l"], env), "the key is not in the agent")
        time.sleep(12)
        call(["ssh-add", "-l"], env, status=1)
        done("vault: a key is loaded in the agent, then dropped after its time")
    finally:
        agent.terminate()
        agent.wait(10)

def start_sshd(work: Path, host_key: str) -> subprocess.Popen:
    config = work / "sshd_config"
    config.write_text(
        f"Port {SSH_PORT}\nListenAddress 127.0.0.1\nHostKey {work / host_key}\nPidFile {work / 'sshd.pid'}\n"
        "PermitRootLogin prohibit-password\nPasswordAuthentication no\nUsePAM no\nStrictModes no\n"
        f"AuthorizedKeysFile {work / 'client_key.pub'}\nSubsystem sftp internal-sftp\n", encoding="utf-8")
    server = subprocess.Popen(["/usr/sbin/sshd", "-D", "-e", "-f", str(config)], stderr=(work / "sshd.log").open("a"))
    for _ in range(100):
        check(server.poll() is None, f"sshd did not start:\n{(work / 'sshd.log').read_text(encoding='utf-8')}")
        try:
            socket.create_connection(("127.0.0.1", SSH_PORT), 0.2).close()
            return server
        except OSError:
            time.sleep(0.1)
    raise AssertionError("sshd does not listen")

def serve_forwarded(listener: socket.socket) -> None:
    while True:
        try:
            peer, _ = listener.accept()
        except OSError:  # closed: the test is over
            return
        with peer:
            peer.sendall(b"e2e-forwarded\n")

def read_forwarded() -> bytes:
    for _ in range(60):
        try:
            with socket.create_connection(("127.0.0.1", LOCAL_PORT), 1) as peer:
                peer.settimeout(5)
                return peer.recv(64)
        except OSError:
            time.sleep(0.5)
    return b""

def write_ssh_config(folder: Path, identity: Path) -> None:
    common = f"    HostName 127.0.0.1\n    Port {SSH_PORT}\n    User {pwd.getpwuid(os.getuid()).pw_name}\n    IdentityFile {identity}\n"
    blocks = [
        "Host box\n" + common,
        "Host far\n" + common + "    ProxyJump box\n",
        "Host tun\n" + common + f"    LocalForward {LOCAL_PORT} 127.0.0.1:{REMOTE_PORT}\n",
    ]
    (folder / "config").write_text("\n".join(blocks), encoding="utf-8")

def test_sftp(env: dict[str, str], work: Path) -> None:
    local = work / "local.txt"
    remote = work / "remote"
    back = work / "back"
    local.write_text("carried there and back\n", encoding="utf-8")
    call(["xtty", "sftp", "box", "mkdir", str(remote)], env)
    call(["xtty", "sftp", "box", "put", str(local), str(remote)], env)
    check("local.txt" in call(["xtty", "sftp", "box", "ls", str(remote)], env), "the file sent is not listed")
    call(["xtty", "sftp", "box", "get", str(remote / "local.txt"), str(back)], env)
    check((back / "local.txt").read_bytes() == local.read_bytes(), "the file came back changed")
    done("sftp: mkdir, put, ls, get")

def test_ssh(env: dict[str, str], work: Path) -> None:
    home = Path(pwd.getpwuid(os.getuid()).pw_dir)  # where ssh looks, whatever HOME says
    folder = home / ".ssh"
    identity = work / "client_key"
    env = env | {"HOME": str(home)}
    check(not (folder / "config").exists(), f"{folder / 'config'} exists: not a container to throw away")
    folder.mkdir(mode=0o700, exist_ok=True)
    for name in ("client_key", "host_key", "other_host_key"):
        call(["ssh-keygen", "-q", "-t", "ed25519", "-N", "", "-f", str(work / name)], env)
    write_ssh_config(folder, identity)
    server = start_sshd(work, "host_key")
    try:
        call(["xtty", "import"], env)

        client = Terminal(["xtty", "connect", "box"], env)
        client.expect("fingerprint")
        client.send("yes\r")
        client.run("echo direct-$((6*7))", "direct-42")
        client.hang_up()
        done("an unknown host key is asked, then the shell opens")

        client = Terminal(["xtty", "connect", "far"], env)
        client.run("echo jumped-$((6*7))", "jumped-42")
        client.hang_up()
        done("a host behind a ProxyJump of the imported configuration")

        test_sftp(env, work)

        listener = socket.create_server(("127.0.0.1", REMOTE_PORT))
        threading.Thread(target=serve_forwarded, args=(listener,), daemon=True).start()
        client = Terminal(["xtty", "tunnel", "tun"], env)
        check(read_forwarded() == b"e2e-forwarded\n", f"nothing came through the tunnel:\n{ESCAPES.sub('', client.text)}")
        client.hang_up()
        listener.close()
        done("tunnel: the forwarding of the configuration carries")

        server.terminate()
        server.wait(10)
        server = start_sshd(work, "other_host_key")
        client = Terminal(["xtty", "connect", "box"], env)
        client.expect("IDENTIFICATION")
        client.hang_up()
        done("a changed host key is refused and said")
    except AssertionError:
        print((work / "sshd.log").read_text(encoding="utf-8")[-3000:], flush=True)
        raise
    finally:
        server.terminate()
        server.wait(10)
        # The sessions of the "remote" side, started by the durable command in the default folders
        remote = {name: value for name, value in env.items() if name != "XTTY_HOME"}
        subprocess.run(["xtty", "daemon", "stop"], env=remote, capture_output=True, timeout=30)

##### Main #####
def main() -> int:
    if os.environ.get("XTTY_E2E_THROWAWAY") != "1":
        sys.stderr.write("e2e_linux.py writes in ~/.ssh: only in a container thrown away (XTTY_E2E_THROWAWAY=1)\n")
        return 2
    work = Path(tempfile.mkdtemp(prefix="e2e-", dir="/tmp"))  # short: a local socket has a small path limit
    env = {name: value for name, value in os.environ.items() if not name.startswith(("XTTY_", "SSH_"))}
    env |= {"TERM": "xterm-256color", "LANG": "C.UTF-8", "SHELL": "/bin/bash"}
    try:
        test_daemon(env | {"XTTY_HOME": str(work / "daemon")})
        test_vault(env | {"XTTY_HOME": str(work / "vault")}, work)
        test_ssh(env | {"XTTY_HOME": str(work / "ssh")}, work)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("e2e ok")
    return 0

if __name__ == "__main__":
    sys.exit(main())
