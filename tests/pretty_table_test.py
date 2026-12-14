"""Play the README scenario in two pseudo-terminals and check both views."""
from contextlib import contextmanager
import os
import pty
import re
import select
import subprocess
import sys
import time


@contextmanager
def terminal(*args):
    master, slave = pty.openpty()
    env = os.environ.copy()
    env.pop("NO_COLOR", None)
    process = subprocess.Popen(
        [sys.argv[1], "--pretty", f"--room=pretty-{os.getpid()}", *args],
        stdin=slave, stdout=slave, stderr=slave, env=env,
    )
    os.close(slave)
    try:
        yield master
    finally:
        process.terminate()
        process.wait(timeout=5)
        os.close(master)


def expect(fd, ending, *parts):
    data = bytearray()
    deadline = time.monotonic() + 5
    while any(part.encode() not in data for part in (ending, *parts)):
        remaining = deadline - time.monotonic()
        if remaining <= 0 or not select.select([fd], [], [], remaining)[0]:
            raise AssertionError(f"waiting for {ending!r}: {data.decode()}")
        data.extend(os.read(fd, 8192))
    plain = re.sub(r"\x1b\[[0-9;]*m", "", data.decode())
    for part in parts:
        assert part in plain, plain
    return data


def command(fd, line):
    os.write(fd, (line + "\n").encode())


deck = "W4,R1,G3,Y4,B2,G5,Y6,B7,R2,Y3,G4,B5,R6,G8,R5,Y1,Y2,Y5,Y8"
with terminal("--deck=" + deck, "--name=Host") as host:
    expect(host, "uno(lobby)> ")
    with terminal("--join", "--name=Alice") as alice:
        for fd in (host, alice):
            expect(fd, "#1 Alice")
        command(host, "start")
        for fd, hand, hidden in ((host, "[W4]", "[B7]"), (alice, "[B7]", "[W4]")):
            data = expect(fd, "uno(game)> ", hand, "UNO 牌桌")
            assert b"\x1b[" in data and hidden.encode() not in data
        command(host, "play W4 blue")
        expect(alice, "challenge yes / challenge no", "有效颜色 blue")
        command(alice, "challenge yes")
        expect(alice, "轮到你", "质疑成立", "Host · 10 张")
        command(alice, "play B7")
        expect(alice, "swap <座位号>", "Alice（你） · 6 张", "[G8]")
        command(alice, "cards")
        hand = expect(alice, "[G8]", "[R2]")
        assert b"[B7]" not in hand
        command(alice, "swap 0")
        expect(alice, "[Y8]", "Alice（你） · 10 张", "交换了手牌")
        expect(host, "[G8]", "Host（你） · 6 张", "交换了手牌")
