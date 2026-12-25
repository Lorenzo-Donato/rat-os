"""Keep ONE game process open for hours and report its resources.

The script of keys goes through a pipe, a round at a time, so the process
never restarts. Every round visits the desk, the RatStudio, the Arena, a
battle, Story mode, the Catalog, the Academy and the radio, and expects to
find what earlier rounds saved. The CRT and the RAT-FM must be on: the game
refuses to start a --soak session without them.

usage: soak_single.py path/to/ratos report-folder [--seconds N] [--mute]
Linux and Windows. Needs a display and an audio device; on Linux a null
sink is enough: pulseaudio --start && pactl load-module module-null-sink
--mute plays everything at volume zero, for a computer in use.
"""
import argparse
import csv
from pathlib import Path
import statistics
import subprocess
import sys
import threading
import time

from soak_host import KeyPipe, keep_awake, sample

ROUNDS = Path(__file__).resolve().parents[1] / "tests/soak"
SAMPLE_SECONDS = 5
STALL_SECONDS = 600  # no key read for this long: the game is stuck
WARM_UP = 600        # caches fill in the first minutes


class Player(threading.Thread):
    """Writes the rounds; the pipe is small, so a write waits for the game."""

    def __init__(self, pipe, seconds):
        super().__init__(daemon=True)
        self.pipe, self.seconds = pipe, seconds
        self.rounds, self.moved, self.times = 0, time.monotonic(), []

    def feed(self, out, name):
        for line in (ROUNDS / name).read_text(encoding="utf8").splitlines(keepends=True):
            out.write(line)
            self.moved = time.monotonic()

    def run(self):
        start = time.monotonic()
        try:
            with self.pipe as out:
                self.feed(out, "primeira.txt")
                while time.monotonic() - start < self.seconds:
                    before = time.monotonic()
                    self.feed(out, "volta.txt")
                    self.rounds += 1
                    self.times.append(time.monotonic() - before)
        except BrokenPipeError:
            pass  # the game closed: its status tells why


def slope(rows, key):
    """Least squares, in units per hour."""
    return statistics.linear_regression([r["elapsed_s"] / 3600 for r in rows], [r[key] for r in rows]).slope


def watch(game, player, start, out):
    rows = []
    table = None
    while game.poll() is None:
        try:
            row = {"elapsed_s": round(time.monotonic() - start, 1), "rounds": player.rounds, **sample(game)}
        except (OSError, KeyError):
            break  # it is closing
        if table is None:
            table = csv.DictWriter(out, row)
            table.writeheader()
        table.writerow(row)
        rows.append(row)
        if time.monotonic() - player.moved > STALL_SECONDS and player.is_alive():
            game.kill()
            raise SystemExit(f"stuck: no key was read for {STALL_SECONDS} s, at {row['elapsed_s']} s")
        try:
            game.wait(SAMPLE_SECONDS)
        except subprocess.TimeoutExpired:
            pass
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("binary", type=Path)
    parser.add_argument("report", type=Path)
    parser.add_argument("--seconds", type=int, default=7200)
    parser.add_argument("--mute", action="store_true")
    args = parser.parse_args()
    args.report.mkdir(parents=True)
    if not keep_awake():
        print("warning: the computer may sleep or turn the screen off", file=sys.stderr)
    save, pipe = args.report / "save", KeyPipe(args.report)
    save.mkdir()
    if args.mute:
        (save / "settings.ini").write_text("volume=0\n", encoding="utf8")
    options = ["--data", save.resolve(), "--lang", "pt", "--scene", "desk"]
    command = [args.binary.resolve(), *options, "--script", pipe.name, "--soak"]
    start = time.monotonic()
    player = Player(pipe, args.seconds)
    with (args.report / "samples.csv").open("w", newline="", buffering=1) as out, \
            (args.report / "game.log").open("w") as log:
        player.start()
        with subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT) as game:
            rows = watch(game, player, start, out)
    lines = [f"exit={game.returncode} seconds={time.monotonic() - start:.0f} rounds={player.rounds}"]
    steady = [r for r in rows if r["elapsed_s"] >= WARM_UP]
    if len(steady) > 2:
        for key in [k for k in ("private_kib", "rss_kib", "threads", "fds") if k in steady[0]]:
            values = [r[key] for r in steady]
            lines.append(f"{key}: min={min(values)} max={max(values)} last={values[-1]} "
                         f"slope={slope(steady, key):+.1f}/h")
    if player.times:
        tenth = max(1, len(player.times) // 10)
        lines.append(f"round_s: first={statistics.mean(player.times[:tenth]):.1f} "
                     f"last={statistics.mean(player.times[-tenth:]):.1f} max={max(player.times):.1f}")
    told = (args.report / "game.log").read_text(errors="replace").strip().splitlines()
    totals = next((i for i, line in enumerate(told) if line.startswith("frames=")), len(told) - 1)
    lines += told[totals:]
    if game.returncode == 0:  # what was saved opens in a new process
        again = subprocess.run([command[0], *options, "--script", ROUNDS / "conferir.txt", "--no-audio",
                                "--reduce-motion"], capture_output=True, text=True)
        lines.append(f"reopened={'ok' if again.returncode == 0 else again.stderr.strip()}")
        game.returncode = again.returncode
    print("\n".join(lines))
    (args.report / "summary.txt").write_text("\n".join(lines) + "\n", encoding="utf8")
    return 1 if game.returncode else 0


if __name__ == "__main__":
    raise SystemExit(main())
