#!/usr/bin/env python3
"""Stages and packs a RatOS build. Standard library only.

  package.py stage    --platform windows|linux|macos --build-dir DIR --out DIR
  package.py archive  --platform windows|linux --stage DIR --version X --out DIR
  package.py checksums DIR            (writes DIR/SHA256SUMS.txt)

`stage` lays out the portable tree (one folder named RatOS); `archive`
turns it into RatOS-<version>-<platform>-x64-portable.zip / .tar.gz.
The installer (Inno Setup), the AppImage and the disk image of the Mac
start from the same stage. On the Mac the programs are inside RatOS.app.
"""
import argparse
import hashlib
import os
import re
import shutil
import sys
import tarfile
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

PLAYER_README = """RatOS {version}
==============

{launcher} Nothing else needs to be installed: the game
brings its own runtime, and the C you write in RatStudio runs on the
RatVM that is inside it (it never reaches a compiler on your machine, and
it cannot touch your files or network).

Saves and settings live in:
  {data_dir}
They are kept when you update or remove the game.{portable}

{extra}
ratvm {ratvm_usage}
  Runs one C file on the same VM, outside the window (handy for testing).

RatKernel
  The "kernel" command in the game writes a folder with a small kernel and
  your code. Compiling it and starting it in QEMU is up to you: see docs/KERNEL.md.

memlab
  Used by the native laboratory of Rat Memories. It measures real allocators
  (jemalloc among them) with loads of its own, never with your code.

README.md   about the game, in Portuguese
docs/       player's guide, reference and architecture, in Portuguese
licenses/   RatOS-LICENSE.txt, the license of the game (Portuguese and English),
            and the licenses of what is bundled
"""

PORTABLE = """ To keep everything beside
the game instead (for a USB stick), create an empty file called portable.txt
next to {exe}; the game then uses the folder "data" there."""

MAC_LAUNCHER = """Drag RatOS to the Applications folder and open it from there."""

MAC_EXTRA = """The first time, macOS says that it cannot check the app, because RatOS has no
paid certificate from Apple. To open it anyway:
  1. Open RatOS once and close the warning.
  2. In System Settings > Privacy & Security, press "Open Anyway".
  In macOS 14 or older: right-click RatOS, choose Open, and Open again.

Na primeira vez, o macOS diz que não pode verificar o app, porque o RatOS não
tem o certificado pago da Apple. Para abrir mesmo assim:
  1. Abra o RatOS uma vez e feche o aviso.
  2. Em Ajustes do Sistema > Privacidade e Segurança, aperte "Abrir Mesmo Assim".
  No macOS 14 ou mais antigo: clique com o botão direito no RatOS, escolha
  Abrir, e Abrir de novo.

It runs on macOS {oldest} or newer, on Apple Silicon and Intel. Command works as
Ctrl, and Ctrl+1 to Ctrl+9 stand for F1 to F9.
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


def oldest_macos():
    with open(os.path.join(ROOT, "CMakeLists.txt"), encoding="utf-8") as f:
        return re.search(r"CMAKE_OSX_DEPLOYMENT_TARGET ([0-9.]+)", f.read())[1]


def finish_app(root, version):
    """What RatOS.app has besides the programs."""
    contents = os.path.join(root, "RatOS.app", "Contents")
    with open(os.path.join(ROOT, "packaging", "macos", "Info.plist.in"), encoding="utf-8") as f:
        plist = f.read().replace("@VERSION@", version.split("-")[0]).replace("@MACOS@", oldest_macos())
    with open(os.path.join(contents, "Info.plist"), "w", encoding="utf-8", newline="\n") as f:
        f.write(plist)
    copy(os.path.join(ROOT, "assets", "icons", "ratos.icns"), os.path.join(contents, "Resources", "ratos.icns"))
    # Again inside the app, which is all that most players keep.
    shutil.copytree(os.path.join(root, "licenses"), os.path.join(contents, "Resources", "licenses"))


def stage(a):
    win = a.platform == "windows"
    mac = a.platform == "macos"
    exe = ".exe" if win else ""
    root = os.path.join(a.out, "RatOS")
    programs = os.path.join(root, "RatOS.app", "Contents", "MacOS") if mac else root
    shutil.rmtree(root, ignore_errors=True)
    os.makedirs(root)
    for tool in ("ratos", "ratvm", "memlab"):
        copy(find_binary(a.build_dir, tool + exe), os.path.join(programs, tool + exe))
        if not win:
            os.chmod(os.path.join(programs, tool), 0o755)
    shutil.copytree(os.path.join(ROOT, "docs"), os.path.join(root, "docs"))
    # Beside docs/, as in the repository, so the links between them hold.
    for page in ("README.md", "BETA_READINESS.md"):
        copy(os.path.join(ROOT, page), os.path.join(root, page))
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
        text = PLAYER_README.format(version=a.version, launcher="Run ratos.exe to play.", portable=PORTABLE.format(exe="ratos.exe"),
                                    data_dir=r"%APPDATA%\RatOS", extra="",
                                    ratvm_usage="file.c   (run it from a terminal: ratvm.exe file.c)")
    elif mac:
        finish_app(root, a.version)
        text = PLAYER_README.format(version=a.version, launcher=MAC_LAUNCHER, portable="",
                                    data_dir="~/Library/Application Support/RatOS",
                                    extra=MAC_EXTRA.format(oldest=oldest_macos()),
                                    ratvm_usage="file.c   (/Applications/RatOS.app/Contents/MacOS/ratvm file.c)")
    else:
        copy(os.path.join(ROOT, "packaging", "linux", "ratos.desktop"), os.path.join(root, "ratos.desktop"))
        copy(os.path.join(ROOT, "packaging", "linux", "install-desktop.sh"), os.path.join(root, "install-desktop.sh"))
        os.chmod(os.path.join(root, "install-desktop.sh"), 0o755)
        text = PLAYER_README.format(version=a.version, launcher="Run ./ratos to play.", portable=PORTABLE.format(exe="ratos"),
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
    s.add_argument("--platform", choices=("windows", "linux", "macos"), required=True)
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
