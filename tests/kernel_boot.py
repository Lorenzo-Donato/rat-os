#!/usr/bin/env python3
"""Compiles the RatKernel the game writes and starts it in QEMU.

usage: kernel_boot.py path/to/kernel_export [--require] [--build-only]

The folder comes from kernel_export, with a player's three functions in it,
and is compiled by its own build script. The kernel reads its screen back
and sends it over the serial port, so what is compared here is what those
functions left in the memory of the screen. Without the tools it needs, it
exits with 77 (skipped); with --require, it fails.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
import threading

WINDOWS = os.name == "nt"
# Regular expressions, each for a line of the screen.
WANTED = {
    "pt": [r"\(o\.o\)  RatKernel 0\.1$", "passou pelo seu codigo", "Tela de texto em 0xB8000$", r"Memoria alta \(KiB\): \d{4,}$",
           "O processador dorme"],
    "en": [r"\(o\.o\)  RatKernel 0\.1$", "went through your code", "Text screen at 0xB8000$", r"Upper memory \(KiB\): \d{4,}$",
           "The processor sleeps"],
}


def fail(message):
    print(f"kernel_boot: {message}")
    sys.exit(1)


def build(folder, path):
    command = (["powershell", "-ExecutionPolicy", "Bypass", "-File", "build.ps1", "-BuildOnly"] if WINDOWS
               else ["sh", "build.sh", "--build-only"])
    done = subprocess.run(command, cwd=folder, env=dict(os.environ, PATH=path), capture_output=True, text=True)
    if done.returncode != 0 or not os.path.exists(os.path.join(folder, "ratkernel.elf")):
        fail(f"the build failed:\n{done.stdout}{done.stderr}")
    if "warning" in done.stdout + done.stderr:
        fail(f"the build has warnings:\n{done.stdout}{done.stderr}")


def boot(folder):
    """What came out of the serial port, up to the line that ends the screen."""
    qemu = subprocess.Popen(["qemu-system-i386", "-kernel", "ratkernel.elf", "-serial", "stdio", "-display", "none", "-no-reboot"],
                            cwd=folder, stdout=subprocess.PIPE, stdin=subprocess.DEVNULL)
    alarm = threading.Timer(60, qemu.kill)
    alarm.start()
    lines = []
    for raw in qemu.stdout:
        lines.append(raw.decode("ascii", "replace").rstrip())
        if lines[-1] == "[RatKernel]":
            break
    alarm.cancel()
    qemu.kill()
    qemu.wait()
    return lines


def without_clang(folder):
    """A PATH where build.sh only finds gcc and ld."""
    tools = os.path.join(folder, "bin")
    os.makedirs(tools)
    for name in ("sh", "dirname", "gcc", "ld", "as"):
        os.symlink(shutil.which(name), os.path.join(tools, name))
    return tools


def check_screen(folder, lang):
    screen = boot(folder)
    for line in WANTED[lang]:
        if not any(re.search(line, got) for got in screen):
            fail(f"'{line}' is not on the screen:\n" + "\n".join(screen))
    if len(screen) != 26:
        fail(f"{len(screen)} lines came out, not the 25 of the screen and its end")


def main():
    export = os.path.abspath(sys.argv[1])
    clang = WINDOWS or (shutil.which("clang") and shutil.which("ld.lld"))
    gcc = not WINDOWS and shutil.which("gcc") and shutil.which("ld") and shutil.which("as")
    starts = "--build-only" not in sys.argv
    if (starts and not shutil.which("qemu-system-i386")) or not (clang or gcc):
        print("kernel_boot: needs qemu-system-i386 and clang + lld or gcc + ld")
        sys.exit(1 if "--require" in sys.argv else 77)
    with tempfile.TemporaryDirectory() as root:
        # Both languages, and both toolchains where there are two.
        paths = [os.environ["PATH"]] + ([without_clang(root)] if clang and gcc else [])
        for i, lang in enumerate(WANTED):
            folder = os.path.join(root, lang)
            if subprocess.run([export, folder, lang]).returncode != 0:
                fail("kernel_export failed")
            build(folder, paths[i % len(paths)])
            if starts:
                check_screen(folder, lang)
            tools = "clang" if clang and i % len(paths) == 0 else "gcc"
            print(f"ok   {lang}, {tools}: {'started in QEMU' if starts else 'built'}")


if __name__ == "__main__":
    main()
