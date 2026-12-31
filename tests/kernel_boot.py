#!/usr/bin/env python3
"""Compiles the RatKernel the game writes and starts it in QEMU.

usage: kernel_boot.py path/to/kernel_export [--require] [--build-only] [--gcc NAME]

The folder comes from kernel_export, with a player's functions in it,
and is compiled by its own build script. The kernel reads its screen back
and sends it over the serial port, so what is compared here is what those
functions left in the memory of the screen: once after a whole start, which
scrolls, and once after a panic. Then it types on the keyboard, looks at the
clock twice, fills and empties the heap,
watches the rats, talks to the shell, tries the
paging, starts from the disk and runs an instruction that does not exist. At last, the kernel
starts with only the first parts, and then with one more at a time. On
Windows, build.ps1 also starts QEMU by itself, as the player would. Without
the tools it needs, it
exits with 77 (skipped); with --require, it fails. --gcc asks for one more
round, with a GCC of that name: each version optimizes in its own way.
"""
import json
import os
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import threading
import time

WINDOWS = os.name == "nt"
# The installer of QEMU does not put it on the PATH of Windows.
QEMU = shutil.which("qemu-system-i386") or shutil.which(
    "qemu-system-i386", path=os.path.join(os.environ.get("ProgramFiles", ""), "qemu"))
POWERSHELL = ["powershell", "-ExecutionPolicy", "Bypass", "-File", "build.ps1"]
# Regular expressions, each for a line of the screen.
WANTED = {
    "pt": [r"\(o\.o\)  RatKernel 0\.8$", "^bit 31: 0x80000000 = 2147483648$", "passou pelo seu codigo", "Tela de texto em 0xB8000$", r"Memoria alta \(KiB\): \d{4,}$", r"Paginas livres: \d{4,}$", r"Paginas mapeadas: \d{4}$",
           "Digite: cada tecla"],
    "en": [r"\(o\.o\)  RatKernel 0\.8$", "^bit 31: 0x80000000 = 2147483648$", "went through your code", "Text screen at 0xB8000$", r"Upper memory \(KiB\): \d{4,}$", r"Free pages: \d{4,}$", r"Pages mapped: \d{4}$",
           "Type: each key"],
}
# How to keep a note, a talk with the shell, what it leaves on the screen, and
# the command that panics.
SHELL = {
    "pt": ("guarda ", "limpa\nabx<c\n  eco oi  rato\nguarda dois ratos\nnotas\n",
           ["rato> abc", "Nao conheco: abc", "rato>   eco oi  rato", "oi rato", "rato> guarda dois ratos", "Guardei em 0x", "rato> notas",
            "dois ratos", "rato>"], "panico\n", "Panico pedido no shell."),
    "en": ("keep ", "clear\nabx<c\n  echo hi  rat\nkeep two rats\nnotes\n",
           ["rat> abc", "I do not know: abc", "rat>   echo hi  rat", "hi rat", "rat> keep two rats", "Kept at 0x", "rat> notes",
            "two rats", "rat>"], "panic\n", "A panic was asked for in the shell."),
}
# What to type about paging, and what the panic of address 0 says.
PAGING = {
    "pt": ("limpa\nguarda oi\nfisico b8000\nfisico c0000008\nfisico d0000000\nenche\nnotas\n", "nulo\n", ", tocando 0x0"),
    "en": ("clear\nkeep oi\nphysical b8000\nphysical c0000008\nphysical d0000000\nfill\nnotes\n", "null\n", ", touching 0x0"),
}
# What the kernel says of who loaded it, and how to see the boot sector.
DISK = {"pt": ("Carregado por: ", "limpa\ndisco 0\n"), "en": ("Loaded by: ", "clear\ndisk 0\n")}
SCROLLED_AWAY = "^bit 0:"
EXCEPTION = {"pt": "Excecao 6 em 0x", "en": "Exception 6 at 0x"}
REASON = {"pt": "Panico pedido em -append.", "en": "A panic was asked for in -append."}


PROMPT = r"(?:rato> |rat> )?"
KEYS = {" ": "spc", "\n": "ret", "<": "backspace"}


def fail(message):
    print(f"kernel_boot: {message}")
    sys.exit(1)


def build(folder, path):
    command = ([*POWERSHELL, "-BuildOnly"] if WINDOWS else ["sh", "build.sh", "--build-only"])
    done = subprocess.run(command, cwd=folder, env=dict(os.environ, PATH=path), capture_output=True, text=True)
    if done.returncode != 0 or not os.path.exists(os.path.join(folder, "ratkernel.img")):
        fail(f"the build failed:\n{done.stdout}{done.stderr}")
    if "warning" in done.stdout + done.stderr:
        fail(f"the build has warnings:\n{done.stdout}{done.stderr}")


def free_port():
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        return probe.getsockname()[1]


def screen_from(stream):
    """What comes out of the serial port, up to the line that ends the screen."""
    lines = []
    for raw in stream:
        lines.append(raw.decode("ascii", "replace").rstrip())
        if lines[-1] == "[RatKernel]":
            break
    return lines


class Machine:
    """The kernel running in QEMU: its serial port, and its monitor. With kernel,
    QEMU loads it; without, the machine starts from the disk."""

    def __init__(self, folder, *options, kernel=True):
        self.port = free_port()
        self.qemu = subprocess.Popen(
            [QEMU, *(["-kernel", "ratkernel.elf"] if kernel else []),
             "-drive", "file=ratkernel.img,format=raw,if=ide", "-serial", "stdio", "-display", "none", "-no-reboot",
             "-qmp", f"tcp:127.0.0.1:{self.port},server=on,wait=off", *options],
            cwd=folder, stdout=subprocess.PIPE, stdin=subprocess.DEVNULL)
        self.alarm = threading.Timer(60, self.qemu.kill)
        self.alarm.start()

    def __enter__(self):
        return self

    def __exit__(self, *error):
        self.alarm.cancel()
        self.qemu.kill()
        self.qemu.wait()

    def boot(self):
        return screen_from(self.qemu.stdout)

    def monitor(self, *commands):
        """Runs commands of the QEMU monitor and returns what they print."""
        answers = []
        with socket.create_connection(("127.0.0.1", self.port)) as link:
            stream = link.makefile("rw")
            requests = [{"execute": "qmp_capabilities"}] + [
                {"execute": "human-monitor-command", "arguments": {"command-line": c}} for c in commands]
            stream.readline()  # the greeting
            for request in requests:
                stream.write(json.dumps(request) + "\n")
                stream.flush()
                answer = {}
                while "return" not in answer and "error" not in answer:  # events come in between
                    answer = json.loads(stream.readline())
                answers.append(answer.get("return"))
        return answers[1:]

    def screen(self):
        """The 25 rows, straight from the memory of the screen."""
        dump = self.monitor("xp /2000hx 0xb8000")[0]
        cells = [int(c, 16) & 0xFF for line in dump.splitlines() for c in line.split(":")[1].split()]
        text = "".join(map(chr, cells))
        return [text[i:i + 80] for i in range(0, 2000, 80)]


def boot(folder, *options, kernel=True):
    with Machine(folder, *options, kernel=kernel) as machine:
        return machine.boot()


def only_gcc(folder, gcc):
    """A PATH where build.sh finds that gcc and ld, and no clang."""
    tools = os.path.join(folder, "bin-" + gcc)
    os.makedirs(tools)
    os.symlink(shutil.which(gcc), os.path.join(tools, "gcc"))
    for name in ("sh", "dirname", "ld", "as", "uname"):
        os.symlink(shutil.which(name), os.path.join(tools, name))
    return tools


def check_screen(folder, lang):
    screen = boot(folder)
    for line in WANTED[lang]:
        if not any(re.search(line, got) for got in screen):
            fail(f"'{line}' is not on the screen:\n" + "\n".join(screen))
    if len(screen) != 26:
        fail(f"{len(screen)} lines came out, not the 25 of the screen and its end")
    if any(re.search(SCROLLED_AWAY, got) for got in screen):
        fail("the first lines should have scrolled away:\n" + "\n".join(screen))


def check_script(folder, lang):
    """build.ps1 finds QEMU and starts it, as the player would: from the disk, and with -Append."""
    for options, wanted in (([], DISK[lang][0] + "RatLoader"), (["-Append", "panic"], REASON[lang])):
        script = subprocess.Popen([*POWERSHELL, *options], cwd=folder, stdout=subprocess.PIPE, stdin=subprocess.DEVNULL)
        stop = ["taskkill", "/F", "/T", "/PID", str(script.pid)]  # and the QEMU it started
        alarm = threading.Timer(120, subprocess.run, [stop])
        alarm.start()
        screen = screen_from(script.stdout)
        alarm.cancel()
        subprocess.run(stop, capture_output=True)
        script.wait()
        if wanted not in screen or screen[-1] != "[RatKernel]":
            fail(f"build.ps1 {' '.join(options)} did not start the kernel:\n" + "\n".join(screen))


def check_panic(folder, lang):
    """The reason, the line of kernel.c that asked for it, and nothing else."""
    with open(os.path.join(folder, "kernel.c"), encoding="utf-8") as source:
        line = next(n for n, text in enumerate(source, 1) if "PANIC(SAY_ASKED)" in text)
    screen = boot(folder, "-append", "panic")
    if screen != [REASON[lang], f"kernel.c:{line}"] + [""] * 23 + ["[RatKernel]"]:
        fail("this is not the panic screen:\n" + "\n".join(screen))


def check_devices(folder):
    """Typed keys show on the screen, and the clock in the corner moves."""
    with Machine(folder) as machine:
        machine.boot()
        for key in ("r", "a", "t", "shift-o", "s", "7", "ret", "o", "k"):
            machine.monitor(f"sendkey {key} 20")
            time.sleep(0.05)
        times = []
        for _ in range(60):
            rows = machine.screen()
            clock = rows[0][-8:]
            if re.fullmatch(r"\d\d:\d\d:\d\d", clock) and clock not in times:
                times.append(clock)
            typed = [row.rstrip() for row in rows if re.fullmatch(PROMPT + "(ratOs7|ok) *", row)]
            if [row.split()[-1] for row in typed] == ["ratOs7", "ok"] and len(times) >= 3 and times == sorted(times):
                return
            time.sleep(0.1)
        fail(f"clock: {times}, screen:\n" + "\n".join(rows))


def type_keys(machine, text):
    """Each letter is a key; "<" is backspace."""
    for c in text:
        machine.monitor(f"sendkey {KEYS.get(c, c)} 20")
        time.sleep(0.05)
    time.sleep(0.4)


def kept_lines(machine, count, command=""):
    """Types that many lines; address and bytes left for each one kept."""
    type_keys(machine, "".join(f"{command}{chr(ord('a') + i)}\n" for i in range(count)))
    found = [re.match(r"(?:Guardei em|Kept at) 0x([0-9A-F]+), bytes (?:livres|free): (\d+)", row) for row in machine.screen()]
    return [(int(m[1], 16), int(m[2])) for m in found if m]


def check_heap(folder, keep):
    """Four lines are kept; the fifth takes the block the first gave back."""
    with Machine(folder) as machine:
        machine.boot()
        kept = kept_lines(machine, 6, keep)
    addresses = [address for address, _ in kept]
    if len(kept) != 6 or len(set(addresses[:4])) != 4 or addresses[4:] != addresses[:2] or kept[5][1] != kept[3][1]:
        fail(f"the heap does not give blocks back: {kept}")


def rat_places(machine, looks):
    """The columns where each of the three rats was seen."""
    seen = [set(), set(), set()]
    for _ in range(looks):
        rows = machine.screen()
        for i, places in enumerate(seen):
            places.add(rows[i + 1].find("~~(__^.>", 60))
        time.sleep(0.05)
    return seen


def check_tasks(folder, keep):
    """The three rats run, and the kernel still hears the keyboard."""
    with Machine(folder) as machine:
        machine.boot()
        time.sleep(0.3)
        seen = rat_places(machine, 30)
        if any(-1 in places or len(places) < 3 for places in seen):
            fail(f"the rats should be running: {seen}")
        if len(kept_lines(machine, 2, keep)) != 2:
            fail("with the rats running, the keyboard went silent")


def check_shell(folder, lang):
    """Backspace, an unknown command, two words, a note and its list."""
    _, talk, wanted, stop, reason = SHELL[lang]
    with Machine(folder) as machine:
        machine.boot()
        type_keys(machine, talk)
        # The first row starts after the "\\n" of the Enter; the corner has the clock and the rats.
        rows = [row[:60].rstrip() for row in machine.screen()[:len(wanted)]]
        if not all(got.startswith(want) for got, want in zip(rows, wanted)) or rows[-1] != wanted[-1]:
            fail("the shell answered otherwise:\n" + "\n".join(rows))
        type_keys(machine, stop)
        rows = machine.screen()
        if not rows[0].startswith(reason) or not rows[1].startswith("commands.c:"):
            fail("the panic of the shell is wrong:\n" + "\n".join(rows))


def check_paging(folder, lang):
    """The heap grows as it is touched, in addresses of its own; address 0 panics."""
    talk, null, touched = PAGING[lang]
    with Machine(folder) as machine:
        machine.boot()
        type_keys(machine, talk)
        time.sleep(0.5)
        rows = [row[:60].rstrip() for row in machine.screen()]
        text = "\n".join(rows)
        used = [int(n) for n in re.findall(r"(?:Paginas em uso|Pages in use): (\d+)", text)]
        if not re.search(r"0xC0000008, bytes (?:livres|free): 1048\d{3}", text):
            fail("the heap should be at 0xC0000000, with 1 MiB:\n" + text)
        if "0xB8000" not in rows or not any(re.fullmatch(r"0x1[0-9A-F]{4}8", row) for row in rows):
            fail("traduz should know where the screen and the heap are:\n" + text)
        if not re.search("nao tem pagina|has no page", text) or rows.count("oi") != 1:
            fail("an address with no page, or the note, went wrong:\n" + text)
        if len(used) != 2 or not 20 <= used[1] - used[0] <= 26:
            fail(f"filling 100 KiB should take some 25 pages: {used}\n" + text)
        type_keys(machine, null)
        rows = machine.screen()
        if not rows[0].rstrip().endswith(touched) or " 14 " not in rows[0]:
            fail("touching address 0 should be a panic:\n" + "\n".join(rows))


def check_disk(folder, lang):
    """The machine starts from the disk, with no help, and has the same memory."""
    says, talk = DISK[lang]
    by_qemu = boot(folder)
    with Machine(folder, kernel=False) as machine:
        by_disk = machine.boot()
        if says + "RatLoader" not in by_disk or says + "qemu" not in by_qemu:
            fail("who loaded the kernel is wrong:\n" + "\n".join(by_disk))
        if [row for row in by_disk if says not in row] != [row for row in by_qemu if says not in row]:
            fail("started from the disk, the screen is another:\n" + "\n".join(by_disk))
        type_keys(machine, talk)
        with open(os.path.join(folder, "ratkernel.img"), "rb") as image:
            sector = image.read(512)
        rows = "\n".join(machine.screen())
        for part in (sector[:16], sector[-16:]):
            if " ".join(f"{byte:02X}" for byte in part) not in rows:
                fail("the boot sector should be on the screen:\n" + rows)


def check_fault(folder, lang):
    """An exception of the processor becomes a panic that says where."""
    screen = boot(folder, "-append", "fault")
    if not re.fullmatch(re.escape(EXCEPTION[lang]) + "1[0-9A-F]{5}", screen[0]) or not screen[1].startswith("interrupts.c:"):
        fail("this is not the panic of an exception:\n" + "\n".join(screen))


# What the screen shows from each number of parts on, and until then.
GROWS = [
    (3, r"^bit \d+: 0x[0-9A-F]+ = \d+$", r"^bit \?: 0x\? = \?$"),
    (2, r"^  \(o\.o\)  RatKernel", None),
    (4, "^bit 31: ", None),
    (6, "Digite: cada tecla", "O processador dorme"),
    (18, r"^Paginas mapeadas: \d{4}$", None),
    (9, r"^Paginas livres: \d{4,}$", r"^Paginas livres: [0?]$"),
]


def check_growth(root, export, path, first, total):
    """The kernel starts with the first parts, and each new one shows."""
    for parts in range(first, total):
        folder = os.path.join(root, f"parts{parts}")
        if subprocess.run([export, folder, "pt", str(parts)]).returncode != 0:
            fail(f"kernel_export failed with {parts} parts")
        build(folder, path)
        with Machine(folder) as machine:
            screen = machine.boot()
            for needs, with_it, without in GROWS:
                wanted = with_it if parts >= needs else without
                if wanted and not any(re.search(wanted, got) for got in screen):
                    fail(f"with {parts} parts, '{wanted}' is not on the screen:\n" + "\n".join(screen))
            if parts >= 6:
                time.sleep(0.3)
                rats = [{-1}] * 3 if parts < 13 else [{60}] * 3
                if parts < 14 and rat_places(machine, 5) != rats:
                    fail(f"with {parts} parts, the rats should be {'still' if parts == 13 else 'missing'}")
                machine.monitor("sendkey r 20")
                time.sleep(0.5)
                rows = machine.screen()
                clock = r"\d\d:\d\d:\d\d" if parts >= 7 else r"\?{8}"
                if not re.search(clock + "$", rows[0]) or not any(row.rstrip() == ("rato> " if parts >= 16 else "") + ("r" if parts >= 8 else "?") for row in rows):
                    fail(f"with {parts} parts, the clock or the key is wrong:\n" + "\n".join(rows))
            if parts >= 10:
                machine.monitor("sendkey ret 20")
                time.sleep(0.3)
                if parts == 10 and not any(row.startswith("Sem memoria") for row in machine.screen()):
                    fail("without kmalloc, there should be no memory")
                kept = kept_lines(machine, 6) if parts == 11 else []
                if parts == 11 and (len(kept) < 6 or [left for _, left in kept] != sorted((left for _, left in kept), reverse=True)):
                    fail(f"without kfree, the memory should only shrink: {kept}")
            if parts >= 14:
                type_keys(machine, "ra<oi\n")
                rows = [row[:60].rstrip() for row in machine.screen()]
                if {14: "raoi", 15: "roi"}.get(parts, "rato> roi") not in rows or ("Nao conheco: roi" in rows) != (parts >= 16):
                    fail(f"with {parts} parts, the line typed is wrong:\n" + "\n".join(rows))
            if parts >= 17:
                type_keys(machine, "fisico b8000\nenche\nnulo\n")
                rows = [row.rstrip() for row in machine.screen()]
                stopped = rows[0].endswith(PAGING["pt"][2])
                if stopped != (parts >= 18) or (not stopped and "Sem memoria para guardar." not in rows):
                    fail(f"with {parts} parts, paging is wrong:\n" + "\n".join(rows))
        if parts == 20:
            with Machine(folder) as machine:
                machine.boot()
                type_keys(machine, "disco 0\n")
                if not any(row.startswith("O disco nao respondeu.") for row in machine.screen()):
                    fail("without pedido, the disk should not answer")
        panic = boot(folder, "-append", "panic")
        if not panic[0].startswith(REASON["pt"]) or (panic[1:2] == [""]) or len(panic) != 26:
            fail(f"with {parts} parts, the panic is wrong:\n" + "\n".join(panic))


def check_guarded(folder, export, path):
    """A defensive null check in carrega() still boots from the disk."""
    if subprocess.run([export, folder, "pt"]).returncode != 0:
        fail("kernel_export failed for the guarded carrega")
    carrega = os.path.join(folder, "carrega.c")
    with open(carrega, encoding="utf-8") as source:
        text = source.read()
    entry = "    int prontos = 0;\n"
    if entry not in text:
        fail("carrega.c is not shaped as expected")
    guard = "    if (!memoria) { return 0; }\n"
    with open(carrega, "w", encoding="utf-8") as out:
        out.write(text.replace(entry, guard + entry, 1))
    build(folder, path)
    screen = boot(folder, kernel=False)
    if not any("Carregado por: RatLoader" in row for row in screen):
        fail("a null check in carrega() stopped the boot from the disk:\n" + "\n".join(screen))


def main():
    export = os.path.abspath(sys.argv[1])
    clang = WINDOWS or (shutil.which("clang") and shutil.which("ld.lld"))
    gcc = not WINDOWS and sys.platform != "darwin" and shutil.which("gcc") and shutil.which("ld") and shutil.which("as")
    extra = sys.argv[sys.argv.index("--gcc") + 1] if "--gcc" in sys.argv else None
    if extra and not shutil.which(extra):
        fail(f"there is no {extra} here")
    starts = "--build-only" not in sys.argv
    if (starts and not QEMU) or not (clang or gcc):
        print("kernel_boot: needs qemu-system-i386 and clang + lld or gcc + ld")
        sys.exit(1 if "--require" in sys.argv else 77)
    with tempfile.TemporaryDirectory() as root:
        # Every toolchain there is, and both languages.
        gccs = [name for name in ("gcc" if gcc else None, extra) if name]
        tools = ([("clang", os.environ["PATH"])] if clang else []) + [(name, only_gcc(root, name)) for name in gccs]
        rounds = [(lang, *tools[i % len(tools)]) for i, lang in enumerate(WANTED)]
        rounds += [("pt", *tool) for tool in tools[len(WANTED):]]
        for lang, tool, path in rounds:
            folder = os.path.join(root, f"{lang}-{tool}")
            if subprocess.run([export, folder, lang]).returncode != 0:
                fail("kernel_export failed")
            build(folder, path)
            if starts:
                check_screen(folder, lang)
                check_panic(folder, lang)
                check_fault(folder, lang)
                check_devices(folder)
                check_heap(folder, SHELL[lang][0])
                check_tasks(folder, SHELL[lang][0])
                check_shell(folder, lang)
                check_paging(folder, lang)
                check_disk(folder, lang)
                if WINDOWS:
                    check_script(folder, lang)
            print(f"ok   {lang}, {tool}: {'started in QEMU' if starts else 'built'}")
        if starts:
            check_growth(root, export, tools[0][1], 2, 22)
            print("ok   from 2 to 21 parts: started in QEMU")
            check_guarded(os.path.join(root, "guarded"), export, tools[0][1])
            print("ok   carrega with a null guard: started in QEMU from the disk")


if __name__ == "__main__":
    main()
