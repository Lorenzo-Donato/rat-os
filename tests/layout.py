"""Test automatic layout with the hidden desktop window. Requires a display."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys
import tempfile

SIZES = [(1024, 768), (1280, 720), (1366, 768), (1600, 900), (1920, 1080),
         (2560, 1440), (3840, 2160), (1440, 900), (2560, 1080)]


def check(binary, root, width, height, name, scene, commands, marker):
    scale = max(1, min(width // 800, height // 480))
    cols = min(144, max(100, width // (8 * scale)))
    rows = min(48, max(30, height // (16 * scale)))
    folder = root / f"{width}x{height}-{name}"
    folder.mkdir()
    script = folder / "layout.txt"
    dump = folder / "grid.txt"
    script.write_text(f"resize {width}x{height}\nwait 3\n{commands}expect {marker}\n", encoding="utf8")
    args = [binary, "--data", folder, "--lang", "pt", "--no-audio", "--reduce-motion",
            "--scene", scene, "--script", script, "--soak", "--dump-grid", dump]
    if scene == "arena":
        args.extend(["--field", "passo"])
    subprocess.run(args, cwd=folder, check=True, timeout=45, stdout=subprocess.DEVNULL)
    lines = dump.read_text(encoding="utf8").splitlines()
    if len(lines) != 2 * rows or any(len(line) != cols for line in lines[:rows]):
        raise ValueError(f"{folder.name}: expected {cols}x{rows}, got {len(lines[0])}x{len(lines)//2}")
    if marker not in "\n".join(lines[:rows]) or not lines[rows - 1].strip():
        raise ValueError(f"{folder.name}: missing content or shortcuts")


BATTLE = "type batalha\nkey Enter\nwait 5\nkey Down\nkey Down\nkey Left\nwait 2\n"
FREE = "type batalha\nkey Enter\nwait 5\nkey Left\nwait 2\nkey Left\nwait 2\n"
CASES = [
    ("title", "title", "", "Novo jogo"),
    ("boot", "boot", "key Space\nwait 3\nkey Space\nwait 3\nkey Down\nkey Enter\nwait 4\n", "R-07 · 1/13"),
    ("arena", "arena", "key F2\nkey F4\nkey F1\nwait 2\n", "O primeiro passo"),
    ("studio", "studio", "key F10\nwait 2\nkey Ctrl+F2\n", "missao1.c"),
    ("setup", "desk", BATTLE, "BATALHA DE COLÔNIAS"),
    ("task", "desk", BATTLE + "key Enter\nwait 5\n", "A TAREFA:"),
    ("bench", "desk", FREE + "key C\nwait 3\n", "BANCADA"),
    ("monitor", "desk", FREE + "key Enter\nwait 5\nkey F3\nwait 2\nkey 3\nwait 2\n", "Economia"),
]


def check_size(binary, root, size):
    for name, scene, commands, marker in CASES:
        check(binary, root, *size, name, scene, commands, marker)
    print(f"{size[0]}x{size[1]} OK", flush=True)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="RatOS janelas ") as tmp, ThreadPoolExecutor(4) as pool:
        binary = Path(sys.argv[1]).resolve()
        list(pool.map(lambda size: check_size(binary, Path(tmp), size), SIZES))
