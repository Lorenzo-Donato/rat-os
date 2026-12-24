"""Kill the game without warning and see what a new process finds.

The steps go through a pipe: when they end, the game stops at the read and
SIGKILL lands on a known frame. Then a sweep of kills at random moments of
tests/soak/volta.txt, where nothing earned before may be lost.

usage: crash_recovery.py path/to/ratos [--kills N] [--seed N]
Linux only. Needs a display; in CI it runs under xvfb.
"""
import argparse
import os
from pathlib import Path
import random
import subprocess
import tempfile
import time

SOAK = Path(__file__).resolve().parent / "soak"
CHECKIN = "type academia\nkey Enter\nwait 5\ntype 1\nwait 2\ntype 1\nwait 2\ntype 1\nwait 2\nkey Enter\nwait 3\n"
WIN = ("type void on_turn_started(void) { if (my_cargo() < cargo_max()) { if (look(my_x() + 1, my_y()) == CRUMBS) "
       "gather(EAST); else move(EAST); } else { if (look(my_x() - 1, my_y()) == NEST) drop(WEST); else move(WEST); } }\n")
PAIRS = next(line + "\n" for line in (SOAK / "primeira.txt").read_text(encoding="utf8").splitlines()
             if "int j = n - 1; j > 0" in line)
STORY = "type historia\nkey Enter\nwait 5\nkey Enter\nwait 5\nkey F2\nwait 3\nkey Ctrl+A\n"
CATALOG = "type catalogo\nkey Enter\nwait 5\nkey Enter\nwait 5\nkey Ctrl+A\n"
STUDIO = "type estudio\nkey Enter\nwait 5\n"
MEMORIES = "type memorias\nkey Enter\nwait 3\n"
DRILLS = "type treino-api\nkey Enter\nwait 5\nkey Enter\nwait 3\n"
SETTLED = "wait 60\n"      # a second after a change of settings
AUTOSAVED = "wait 900\n"   # longer than the interval of the automatic save

# name: what is played, the script of the new process, and its language (None: the saved one)
CASES = {
    "academy profile": (CHECKIN + SETTLED, "type academia\nkey Enter\nwait 5\nabsent Passo 1/3\nexpect Perfil: Explorador", "pt"),
    "settings": ("key F1\n" + SETTLED, "expect F1 language", None),
    "story victory": (STORY + WIN + "key F5\nwait 3\nkey F1\ntype ++++++\nkey M\nkey M\nuntil 6/6\nwait 2\n",
                      "type historia\nkey Enter\nwait 5\nexpect 1 de 10\nkey Up\nkey Enter\nwait 5\nkey F2\nwait 3\n"
                      "expect my_cargo() < cargo_max()", "pt"),
    "catalog answer": (CATALOG + PAIRS + "key F5\nwait 5\nexpect Primeiro AC\n",
                       "type catalogo\nkey Enter\nwait 5\nexpect 1/50 AC\nkey Enter\nwait 5\nexpect int j = n - 1", "pt"),
    "story code, never run": (STORY + "type /* marca */\n" + AUTOSAVED, STORY.replace("key Ctrl+A\n", "expect marca"), "pt"),
    "catalog code, never run": (CATALOG + "type /* marca */\n" + AUTOSAVED,
                                CATALOG.replace("key Ctrl+A\n", "expect marca"), "pt"),
    "memories answer": (MEMORIES + "key PgDn\n" * 11 + "key Down\nwait 2\nkey Enter\nwait 2\ntype 1 2 0\nkey Enter\nwait 2\n"
                        "expect Resposta da máquina: 1 2 0\n", MEMORIES + "expect ARQUIVO · 1/107", "pt"),
    "api drill": (DRILLS + "key Ctrl+A\ntype void on_turn_started(void) { share(0, my_x()); share(1, my_y()); }\nkey F5\nwait 3\n",
                  "type treino-api\nkey Enter\nwait 5\nexpect 1/111", "pt"),
    "api code, never run": (DRILLS + "key Ctrl+A\ntype /* marca */\n" + AUTOSAVED, DRILLS + "expect marca", "pt"),
    "campaign code, never run": (STUDIO + "key Ctrl+A\ntype /* marca */\n" + AUTOSAVED, STUDIO + "expect marca", "pt"),
}
EARNED = (SOAK / "conferir.txt").read_text(encoding="utf8").split("type estudio")[0]


def command(ratos, save, script, lang):
    options = ["--no-audio", "--reduce-motion", "--scene", "desk", "--data", save, "--script", script]
    return [ratos, *options, *(["--lang", lang] if lang else [])]


def cpu(pid):
    ticks = Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()
    return int(ticks[11]) + int(ticks[12])


def wait_idle(game):
    """The steps ran out: the game sleeps on the pipe and spends no time for a
    second. How much it spent before says nothing: a short case is quick."""
    still = 0
    before = -1
    while still < 10:
        time.sleep(0.1)
        if game.poll() is not None:
            raise RuntimeError(game.stderr.read())
        now = cpu(game.pid)
        still = still + 1 if now == before else 0
        before = now


def play_and_kill(ratos, save, steps, after=None):
    with tempfile.TemporaryDirectory() as folder:
        pipe = Path(folder) / "keys"
        os.mkfifo(pipe)
        with subprocess.Popen(command(ratos, save, pipe, "pt"), stderr=subprocess.PIPE, text=True) as game:
            with open(pipe, "wb", buffering=0) as out:
                out.write(steps.encode())
                if after is None:
                    wait_idle(game)
                else:
                    time.sleep(after)
                game.kill()


def reopen(ratos, save, script, lang):
    with tempfile.TemporaryDirectory() as folder:
        file = Path(folder) / "script.txt"
        file.write_text(script + "\n", encoding="utf8")
        done = subprocess.run(command(ratos, save, file, lang), capture_output=True, text=True, timeout=120)
        return "" if done.returncode == 0 else done.stderr or f"status {done.returncode}"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("ratos", type=Path)
    parser.add_argument("--kills", type=int, default=12)
    parser.add_argument("--seed", type=int, default=2026)
    args = parser.parse_args()
    ratos = args.ratos.resolve()
    failures = 0
    for name, (steps, check, lang) in CASES.items():
        with tempfile.TemporaryDirectory() as save:
            play_and_kill(ratos, save, steps)
            trouble = reopen(ratos, save, check, lang)
            failures += bool(trouble)
            print("FAIL" if trouble else "ok  ", name, trouble)
    dice = random.Random(args.seed)
    with tempfile.TemporaryDirectory() as save:
        trouble = reopen(ratos, save, (SOAK / "primeira.txt").read_text(encoding="utf8"), "pt")
        for kill in range(args.kills):
            if trouble:
                break
            after = dice.uniform(0.2, 6.0)
            play_and_kill(ratos, save, (SOAK / "volta.txt").read_text(encoding="utf8"), after)
            trouble = reopen(ratos, save, EARNED, "pt")
            print("FAIL" if trouble else "ok  ", f"kill {kill + 1} after {after:.2f} s", trouble)
        failures += bool(trouble)
        if trouble and args.kills:
            print(trouble)
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
