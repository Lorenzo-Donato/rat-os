"""Exercise the hidden raylib window and report per-process resource samples."""
import argparse
import csv
from pathlib import Path
import subprocess
import tempfile
import time

PLAY = Path(__file__).resolve().parents[1] / "tests/play"
PROFILES = {"30m": 1800, "2h": 7200, "6h": 21600}


def sample(pid):
    proc = Path("/proc") / str(pid)
    try:
        rss = next(line.split()[1] for line in (proc / "status").read_text().splitlines()
                   if line.startswith("VmRSS:"))
        fds = list((proc / "fdinfo").iterdir())
    except (OSError, StopIteration):
        return "", "", ""
    # DRM clients can have several descriptors for the same device.
    clients = {}
    for fd in fds:
        try:
            fields = dict(line.split(":", 1) for line in fd.read_text().splitlines() if ":" in line)
        except OSError:
            continue
        value = fields.get("drm-memory-vram", "").split()
        if len(value) == 2 and value[1] == "KiB" and "drm-client-id" in fields:
            clients[fields.get("drm-pdev"), fields["drm-client-id"]] = int(value[0])
    return rss, len(fds), sum(clients.values()) if clients else ""


def run(args, log, start, script, folder, *options):
    command = [args.binary.resolve(), "--lang", "pt", "--data", folder, "--script", script, *options]
    if "--soak" not in options:
        command.append("--reduce-motion")  # fixed waits in tests/play assume this
    if not args.audio:
        command.append("--no-audio")
    before = time.monotonic()
    with subprocess.Popen(command, cwd=folder) as child:
        try:
            while child.poll() is None:
                now = time.monotonic()
                log.writerow([round(now - start, 3), script.name, child.pid, round(now - before, 3),
                              *sample(child.pid), "running"])
                if now - before > args.timeout:
                    raise TimeoutError(f"{script.name} exceeded {args.timeout}s")
                try:
                    child.wait(timeout=0.5)
                except subprocess.TimeoutExpired:
                    pass
        finally:
            if child.poll() is None:
                child.kill()
            code = child.wait()
            now = time.monotonic()
            log.writerow([round(now - start, 3), script.name, child.pid, round(now - before, 3),
                          "", "", "", code])
        if code:
            raise SystemExit(f"{script.name} exited with status {code}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("csv", type=Path)
    duration = parser.add_mutually_exclusive_group()
    duration.add_argument("--profile", choices=PROFILES, default="30m")
    duration.add_argument("--seconds", type=int)
    parser.add_argument("--timeout", type=int, default=300, help="seconds per process")
    parser.add_argument("--loops", type=int, default=30, help="scene changes per continuous session")
    parser.add_argument("--audio", action="store_true", help="require an actual audio device and music")
    args = parser.parse_args()
    seconds = args.seconds if args.seconds is not None else PROFILES[args.profile]
    if min(seconds, args.loops, args.timeout) < 1:
        parser.error("duration, timeout and loops must be positive")
    start = time.monotonic()
    rounds = 0
    with args.csv.open("x", newline="", buffering=1) as out:
        log = csv.writer(out)
        log.writerow(["elapsed_s", "script", "pid", "process_s", "rss_kib", "fds", "vram_kib", "status"])
        while not rounds or time.monotonic() - start < seconds:
            with tempfile.TemporaryDirectory(prefix="RatOS sessão ") as temp:
                root = Path(temp)
                for name in ("story", "mission", "match", "run", "loop"):
                    (root / name).mkdir()
                run(args, log, start, PLAY / "1-primeiro-dia.txt", root / "story")
                run(args, log, start, PLAY / "2-saves.txt", root / "story")
                run(args, log, start, PLAY / "6-retorno.txt", root / "mission", "--scene", "studio", "--mission", "racao")
                for script, name in [("15-replay", "match"), ("18-run", "run"), ("19-run-guardada", "run")]:
                    run(args, log, start, PLAY / (script + ".txt"), root / name, "--scene", "desk")
                loop = root / "loop.txt"
                loop.write_text((PLAY.parent / "soak.txt").read_text(encoding="utf8") * args.loops, encoding="utf8")
                run(args, log, start, loop, root / "loop", "--scene", "desk", "--soak")
            rounds += 1
    print(f"{rounds} complete cycles, {time.monotonic() - start:.1f}s")


if __name__ == "__main__":
    main()
