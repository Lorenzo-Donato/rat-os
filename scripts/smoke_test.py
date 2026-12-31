#!/usr/bin/env python3
"""Smoke test of a packaged RatOS tree (the portable folder, the installed
folder, or an extracted AppImage). Standard library only.

  smoke_test.py --dir PATH/RatOS [--gui] [--appimage FILE]

On the Mac, PATH/RatOS is the disk image, mounted or copied: the programs
are inside RatOS.app.

Always checks: the layout, and that code written by a player compiles and
runs on the bundled RatVM, is stopped when it never ends, gets a diagnosis
when it is wrong and cannot reach the host. Everything runs from a
different working directory than the game's, with a throw-away home.

--gui also starts the game window with a key script (needs a display; on
Linux CI that is xvfb) and checks that saves and settings land in the
OS-appropriate folder and not beside the game."""
import argparse
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SMOKE = os.path.join(ROOT, "tests", "smoke")
WIN = os.name == "nt"
MAC = sys.platform == "darwin"
failures = []


def check(ok, what):
    print(("ok   " if ok else "FAIL ") + what)
    if not ok:
        failures.append(what)


def run(cmd, env, cwd, timeout=60):
    return subprocess.run(cmd, env=env, cwd=cwd, capture_output=True, timeout=timeout)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dir", required=True)
    ap.add_argument("--gui", action="store_true")
    ap.add_argument("--appimage")
    ap.add_argument("--version")
    ap.add_argument("--insert", help="on the Mac, a library to load into the game's window (ci_mac_gl.sh)")
    a = ap.parse_args()
    game = os.path.abspath(a.dir)
    exe = ".exe" if WIN else ""
    programs = "RatOS.app/Contents/MacOS/" if MAC else ""
    ratos, ratvm, memlab = (os.path.join(game, programs + n + exe) for n in ("ratos", "ratvm", "memlab"))

    for rel in (programs + "ratos" + exe, programs + "ratvm" + exe, programs + "memlab" + exe, "README.txt", "README.md", "BETA_READINESS.md", "docs/JOGAR.md", "docs/ARENA.md", "docs/ROADMAP.md",
                "docs/README.md", "licenses/RatOS-LICENSE.txt", "licenses/FONT-OFL.txt", "licenses/JEMALLOC-COPYING.txt", "ratos.png"):
        check(os.path.exists(os.path.join(game, rel)), f"packaged: {rel}")

    with tempfile.TemporaryDirectory() as home, tempfile.TemporaryDirectory() as elsewhere:
        env = dict(os.environ)
        if WIN:
            env["APPDATA"] = home
            env["USERPROFILE"] = home
        else:
            env["HOME"] = home
            if MAC:
                os.mkdir(os.path.join(home, "Library"))  # every user has one
            env.pop("XDG_CONFIG_HOME", None)

        # --- the player's code, on the bundled VM, from another directory ---
        def vm(name):
            return run([ratvm, os.path.join(SMOKE, name)], env, elsewhere)

        r = vm("player_ok.c")
        check(r.returncode == 3 and r.stdout.decode().strip() == "sum=55",
              f"player code compiles and runs (exit {r.returncode}, {r.stdout.decode().strip()!r})")
        r = vm("player_loop.c")
        check(r.returncode == 124 and b"passos" in r.stderr,
              f"endless loop is stopped by the step limit (exit {r.returncode})")
        r = vm("player_syntax.c")
        check(r.returncode == 124 and b"player_syntax.c:3" in r.stderr,
              "syntax error is diagnosed with file and line")
        r = vm("player_escape.c")
        check(r.returncode == 124 and b"escaped" not in r.stdout + r.stderr.replace(b"echo escaped", b""),
              "system() is refused, host shell is unreachable")
        check(os.listdir(elsewhere) == [], "running player code writes nothing to the working directory")

        # --- the native laboratory: the real jemalloc is in the package ---
        r = run([memlab, "same", "jemalloc"], env, elsewhere)
        said = r.stdout.decode().split()
        check(r.returncode == 0 and "missing" not in said and said[2:4] == ["allocator", "jemalloc"] and said[-1] == "end",
              f"memlab measures the real jemalloc (exit {r.returncode}, {' '.join(said)!r})")
        r = run([memlab, os.path.join(SMOKE, "player_ok.c"), "system"], env, elsewhere)
        check(r.returncode == 2 and r.stdout == b"", "memlab runs nothing but its own loads")

        if not WIN or a.gui:
            r = run([ratos, "--version"], env, elsewhere)
            check(r.returncode == 0 and b"RatOS" in r.stdout and
                  (a.version is None or a.version.encode() in r.stdout),
                  f"ratos --version: {r.stdout.decode().strip()!r}")

        if a.appimage:
            r = run([a.appimage, "--appimage-extract-and-run", "--version"], env, elsewhere)
            check(r.returncode == 0 and b"RatOS" in r.stdout, "AppImage starts and reports its version")

        if a.gui:
            script = os.path.join(ROOT, "tests", "play", "1-primeiro-dia.txt")
            cmd = [a.appimage, "--appimage-extract-and-run"] if a.appimage else [ratos]
            cmd += ["--no-audio", "--reduce-motion", "--lang", "pt", "--script", script]
            if a.insert:
                env["DYLD_INSERT_LIBRARIES"] = a.insert
            r = run(cmd, env, elsewhere, timeout=300)
            check(r.returncode == 0, f"game plays a key script from another directory (exit {r.returncode})")
            if r.returncode != 0:
                print(r.stderr.decode(errors="replace")[-2000:])
            if WIN:
                data = os.path.join(home, "RatOS")
            elif MAC:
                data = os.path.join(home, "Library", "Application Support", "RatOS")
            else:
                data = os.path.join(home, ".config", "ratos")
            check(os.path.isdir(data) and os.listdir(data), f"saves/settings live in {data}")
            check(not os.path.exists(os.path.join(game, programs, "data")), "nothing written beside the game")

    if failures:
        print(f"\n{len(failures)} smoke check(s) failed")
        return 1
    print("\nsmoke test passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
