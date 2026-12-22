"""Test automatic layout with the hidden desktop window. Requires a display."""
from pathlib import Path
import subprocess
import sys
import tempfile

SIZES = [(1024, 768), (1280, 720), (1366, 768), (1600, 900), (1920, 1080),
         (2560, 1440), (3840, 2160), (1440, 900), (2560, 1080)]


def check(binary, root, width, height, scene, commands, marker):
    scale = max(1, min(width // 800, height // 480))
    cols = min(144, max(100, width // (8 * scale)))
    rows = min(48, max(30, height // (16 * scale)))
    folder = root / f"{width}x{height}-{scene}"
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


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="RatOS janelas ") as tmp:
        for w, h in SIZES:
            for scene, keys, text in [
                ("title", "", "Novo jogo"),
                ("boot", "key Space\nwait 3\nkey Space\nwait 3\nkey Down\nkey Enter\nwait 4\n", "R-07 · 1/13"),
                ("arena", "key F2\nkey F4\nkey F1\nwait 2\n", "O primeiro passo"),
                ("studio", "key F10\nwait 2\nkey Ctrl+F2\n", "missao1.c"),
            ]:
                check(Path(sys.argv[1]).resolve(), Path(tmp), w, h, scene, keys, text)
            print(f"{w}x{h} OK", flush=True)
