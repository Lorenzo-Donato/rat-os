#!/usr/bin/env python3
"""Stages and packs a RatOS build. Standard library only.

  package.py stage    --platform windows|linux --build-dir DIR --out DIR
  package.py archive  --platform windows|linux --stage DIR --version X --out DIR
  package.py checksums DIR            (writes DIR/SHA256SUMS.txt)

`stage` lays out the portable tree (one folder named RatOS); `archive`
turns it into RatOS-<version>-<platform>-x64-portable.zip / .tar.gz.
The installer (Inno Setup) and the AppImage start from the same stage.
"""
import argparse
import hashlib
import os
import shutil
import sys
import tarfile
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

PLAYER_README = """RatOS {version}
==============

Run {launcher} to play. Nothing else needs to be installed: the game
brings its own runtime, and the C you write in RatStudio runs on the
RatVM that is inside it (it never reaches a compiler on your machine, and
it cannot touch your files or network).

Saves and settings live in:
  {data_dir}
They are kept when you update or remove the game. To keep everything beside
the game instead (for a USB stick), create an empty file called portable.txt
next to {exe}; the game then uses the folder "data" there.

{extra}
ratvm {ratvm_usage}
  Runs one C file on the same VM, outside the window (handy for testing).

RatKernel
  The "kernel" command in the game writes a folder with a small kernel and
  your code. Compiling it and starting it in QEMU is up to you: see docs/KERNEL.md.

memlab
  Used by the native laboratory of Rat Memories. It measures real allocators
  (jemalloc among them) with loads of its own, never with your code.

docs/       manual, Arena and roadmap
licenses/   licenses of what is bundled
"""


def copy(src, dst):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(src, dst)


def find_binary(build_dir, name):
    for sub in ("", "Release", "bin"):
        p = os.path.join(build_dir, sub, name)
        if os.path.isfile(p):
            return p
    sys.exit(f"package.py: {name} not found in {build_dir}")


def stage(a):
    win = a.platform == "windows"
    exe = ".exe" if win else ""
    root = os.path.join(a.out, "RatOS")
    shutil.rmtree(root, ignore_errors=True)
    os.makedirs(root)
    for tool in ("ratos", "ratvm", "memlab"):
        copy(find_binary(a.build_dir, tool + exe), os.path.join(root, tool + exe))
        if not win:
            os.chmod(os.path.join(root, tool), 0o755)
    shutil.copytree(os.path.join(ROOT, "docs"), os.path.join(root, "docs"))
    copy(os.path.join(ROOT, "BETA_READINESS.md"), os.path.join(root, "BETA_READINESS.md"))
    # Keep the existing docs/README.md location and its links relative to it.
    with open(os.path.join(ROOT, "README.md"), encoding="utf-8") as source:
        readme = source.read().replace("](docs/", "](").replace("](BETA_READINESS.md)", "](../BETA_READINESS.md)")
    with open(os.path.join(root, "docs", "README.md"), "w", encoding="utf-8") as output:
        output.write(readme)
    copy(os.path.join(ROOT, "assets", "fonts", "OFL.txt"), os.path.join(root, "licenses", "FONT-OFL.txt"))
    copy(os.path.join(ROOT, "third_party", "jemalloc", "COPYING"), os.path.join(root, "licenses", "JEMALLOC-COPYING.txt"))
    for lic in ("LICENSE", "LICENSE.txt"):
        if os.path.isfile(os.path.join(ROOT, lic)):
            copy(os.path.join(ROOT, lic), os.path.join(root, "licenses", "RatOS-" + lic))
    notices = os.path.join(ROOT, "packaging", "THIRD-PARTY.txt")
    if os.path.isfile(notices):
        copy(notices, os.path.join(root, "licenses", "THIRD-PARTY.txt"))
    copy(os.path.join(ROOT, "assets", "icons", "ratos.png"), os.path.join(root, "ratos.png"))
    if win:
        copy(os.path.join(ROOT, "assets", "icons", "ratos.ico"), os.path.join(root, "ratos.ico"))
        text = PLAYER_README.format(version=a.version, launcher="ratos.exe", exe="ratos.exe",
                                    data_dir=r"%APPDATA%\RatOS", extra="",
                                    ratvm_usage="file.c   (run it from a terminal: ratvm.exe file.c)")
    else:
        copy(os.path.join(ROOT, "packaging", "linux", "ratos.desktop"), os.path.join(root, "ratos.desktop"))
        copy(os.path.join(ROOT, "packaging", "linux", "install-desktop.sh"), os.path.join(root, "install-desktop.sh"))
        os.chmod(os.path.join(root, "install-desktop.sh"), 0o755)
        text = PLAYER_README.format(version=a.version, launcher="./ratos", exe="ratos",
                                    data_dir="$XDG_CONFIG_HOME/ratos (usually ~/.config/ratos)",
                                    extra="The window needs a desktop session (X11 or Wayland/XWayland) with\nOpenGL 3.3. Run ./install-desktop.sh to add a menu entry and icon.\n",
                                    ratvm_usage="file.c   (./ratvm file.c)")
    with open(os.path.join(root, "README.txt"), "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("staged", root)


def archive(a):
    root = os.path.join(a.stage, "RatOS")
    if not os.path.isdir(root):
        sys.exit(f"package.py: {root} does not exist (run stage first)")
    os.makedirs(a.out, exist_ok=True)
    base = f"RatOS-{a.version}-{a.platform}-x64-portable"
    if a.platform == "windows":
        path = os.path.join(a.out, base + ".zip")
        with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            for d, _, files in os.walk(root):
                for n in sorted(files):
                    full = os.path.join(d, n)
                    z.write(full, os.path.relpath(full, a.stage).replace(os.sep, "/"))
    else:
        path = os.path.join(a.out, base + ".tar.gz")
        with tarfile.open(path, "w:gz") as t:
            t.add(root, arcname="RatOS")  # keeps the executable bits
    print("wrote", path)


def checksums(a):
    lines = []
    for n in sorted(os.listdir(a.dir)):
        p = os.path.join(a.dir, n)
        if n == "SHA256SUMS.txt" or not os.path.isfile(p):
            continue
        h = hashlib.sha256()
        with open(p, "rb") as f:
            for block in iter(lambda: f.read(1 << 20), b""):
                h.update(block)
        lines.append(f"{h.hexdigest()}  {n}")
    with open(os.path.join(a.dir, "SHA256SUMS.txt"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("\n".join(lines))


def main():
    p = argparse.ArgumentParser()
    sub = p.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("stage")
    s.add_argument("--platform", choices=("windows", "linux"), required=True)
    s.add_argument("--build-dir", required=True)
    s.add_argument("--out", required=True)
    s.add_argument("--version", default="dev")
    s.set_defaults(fn=stage)
    r = sub.add_parser("archive")
    r.add_argument("--platform", choices=("windows", "linux"), required=True)
    r.add_argument("--stage", required=True)
    r.add_argument("--version", required=True)
    r.add_argument("--out", required=True)
    r.set_defaults(fn=archive)
    c = sub.add_parser("checksums")
    c.add_argument("dir")
    c.set_defaults(fn=checksums)
    a = p.parse_args()
    a.fn(a)


if __name__ == "__main__":
    main()
