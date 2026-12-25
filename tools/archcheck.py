#!/usr/bin/env python3
"""Checks that the code keeps the architecture it was given.

Fitness tests, all from the repository only:

  * layers: each folder of src/ includes only the folders LAYERS allows;
  * a header named *_parts.h stays inside its folder;
  * no cycles: no file includes itself through others;
  * raylib stays in the window, the terminal renderer and the sound;
  * the operating system is reached from a few files, and only one of them
    starts another program: the player's C runs on the RatVM;
  * the rules of the game (src/vm, src/arena) read no clock and no rand();
  * the RatKernel in kernel/ includes nothing from src/;
  * every .c file in src/ is compiled by some target of CMakeLists.txt;
  * whoever keeps something of the open save (x_forget) is told when another
    one opens, so that two saves never mix;
  * complexity: a new function has at most COMPLEXITY_MAX paths.

What already broke a rule when it was written is a known debt, listed below
(includes) and in tools/complexity.txt (functions). Debts may shrink, never
grow: a new one fails, and so does one that was paid and is still listed.
"tools/archcheck.py --update" rewrites the list of functions, for a debt
that shrank; it refuses to add one or to raise its number.

Prints one line per problem and exits nonzero if there is any. Runs as the
"architecture" test of CTest; needs only the Python standard library.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
COMPLEXITY_MAX = 15
COMPLEXITY_LIST = "tools/complexity.txt"

# Who may include whom, from the bottom up. "main" is src/main.c.
LAYERS = {
    "term": set(),
    "vm": {"core"},
    "core": {"term", "vm"},
    "arena": {"core", "vm"},
    "memories": {"core", "vm"},
    "memlab": {"memories"},
    "kernel": {"core", "vm"},
    "shell": {"arena", "core", "term"},
    "fx": {"core"},
    "app": {"core", "fx", "term"},
    "scenes": {"app", "arena", "core", "kernel", "memories", "shell", "term", "vm"},
    "main": {"app", "core", "scenes", "term"},
}

# Folders that see another only through one door.
DOORS = {
    ("vm", "core"): {"src/core/i18n.h"},
    ("memlab", "memories"): {"src/memories/native_names.h"},
    ("fx", "core"): {"src/core/radio.h"},
}

# Includes against the layers: file, and the folder it should not know.
LAYER_DEBTS = {
    ("src/app/display.c", "scenes"),
    ("src/app/startup.c", "scenes"),
    ("src/core/activity.c", "arena"),
    ("src/core/activity.c", "memories"),
    ("src/core/battles.c", "arena"),
    ("src/core/battles.h", "arena"),
    ("src/core/bench.c", "arena"),
    ("src/core/bench.h", "arena"),
    ("src/core/brain.c", "arena"),
    ("src/core/difficulty.h", "arena"),
    ("src/core/handbook_memories.c", "memories"),
    ("src/core/league.h", "arena"),
    ("src/core/project.c", "arena"),
    ("src/core/route.c", "arena"),
    ("src/core/route.c", "memories"),
    ("src/core/run_script.c", "arena"),
    ("src/core/run_script.h", "arena"),
    ("src/core/saves.c", "arena"),
    ("src/core/saves.c", "memories"),
    ("src/core/story.c", "arena"),
    ("src/core/story.h", "arena"),
    ("src/core/topics.c", "memories"),
    ("src/core/trail.c", "arena"),
}

# A *_parts.h seen from outside its folder: the header, and who may.
PARTS_DEBTS = {
    ("src/core/campaign_parts.h", "memories"),
    ("src/arena/bot_parts.h", "scenes"),
}

WINDOW = ("src/main.c", "src/app/", "src/fx/", "src/scenes/", "src/term/render.")
SYSTEM_FILES = {"src/core/files.c", "src/core/process.c", "src/core/saves.c", "src/memlab/os.c"}
SYSTEM_HEADERS = re.compile(r"(windows|unistd|direct|io|fcntl|spawn|process|psapi|dirent|signal|pthread|dlfcn|sys/\w+)\.h$")
STARTS_PROGRAMS = re.compile(
    r"\b(system|_?popen|_?exec[lv]p?e?|v?fork|posix_spawnp?|CreateProcess[AW]?|ShellExecute\w*|WinExec|dlopen|LoadLibrary\w*)\s*\(")
STARTER = "src/core/process.c"
DETERMINISTIC = ("src/vm/", "src/arena/")
CHANCE = re.compile(r"\b(time|clock|clock_gettime|timespec_get|s?rand|GetTickCount\w*)\s*\(")

FORGETS = re.compile(r"^void (\w+_forget)\(void\);", re.M)
FORGETTER = "src/scenes/game.c"

INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*(?:"([^"]+)"|<([^>]+)>)', re.M)
TOKEN = re.compile(
    r"//[^\n]*|/\*.*?\*/"                     # comments
    r'|"(?:\\.|[^"\\\n])*"'                   # strings
    r"|'(?:\\.|[^'\\\n])*'",                  # characters
    re.S)
DIRECTIVE = re.compile(r"^[ \t]*#(?:[^\n\\]|\\.)*", re.M | re.S)
WORD = re.compile(r"[A-Za-z_]\w*|&&|\|\||[^\s\w]")
BRANCHES = {"if", "for", "while", "switch", "&&", "||", "?"}


# --- reading C -------------------------------------------------------------------

def without_comments(text):
    """The text with comments blanked out; strings stay."""
    return TOKEN.sub(lambda m: " " if m.group()[0] == "/" else m.group(), text)


def only_code(text):
    """The text without comments, strings, characters and directives."""
    return DIRECTIVE.sub(" ", TOKEN.sub(lambda m: " " if m.group()[0] == "/" else "0", text))


def functions(text):
    """(name, complexity) of each function defined in a C file.

    Complexity is one plus the decisions: if, for, while, ?:, && and ||. A
    switch counts once, whatever its cases: a flat table of cases is read
    as one decision.
    """
    words = WORD.findall(only_code(text))
    found = []
    depth = 0
    name = None         # of the function being read
    count = 0
    since = 0           # where the current declaration starts
    for i, word in enumerate(words):
        if word == "{":
            if depth == 0:
                name = function_name(words[since:i])
                count = 1
            depth += 1
        elif word == "}":
            depth -= 1
            if depth == 0:
                if name is not None:
                    found.append((name, count))
                name = None
                since = i + 1
        elif depth == 0 and word == ";":
            since = i + 1
        elif name is not None and word in BRANCHES:
            count += 1
    return found


def function_name(head):
    """The name in "static int f(int a)", or None for a struct or a table."""
    if "=" in head or "(" not in head or head[-1] != ")":
        return None
    at = head.index("(")
    return head[at - 1] if at > 0 else None


# --- the rules -------------------------------------------------------------------

def folder(path):
    parts = path.split("/")
    return parts[1] if len(parts) > 2 else "main"


def resolve(path, name, files):
    """The file of src/ that #include "name" means in path, or None."""
    beside = path.rsplit("/", 1)[0] + "/" + name
    for option in (beside, "src/" + name):
        if option in files:
            return option
    return None


def include_graph(files):
    graph = {}
    for path, text in files.items():
        names = (m.group(1) for m in INCLUDE.finditer(without_comments(text)) if m.group(1))
        graph[path] = sorted({t for t in (resolve(path, n, files) for n in names) if t})
    return graph


def check_layers(files, debts):
    problems = []
    owed = set()
    for path, targets in sorted(include_graph(files).items()):
        here = folder(path)
        if here not in LAYERS:
            problems.append(f"{path}: the folder src/{here} is not in LAYERS")
            continue
        for target in targets:
            there = folder(target)
            if there == here:
                continue
            if there not in LAYERS[here]:
                if (path, there) in debts:
                    owed.add((path, there))
                else:
                    problems.append(f"{path}: {here}/ must not include {there}/ ({target})")
            elif target not in DOORS.get((here, there), {target}):
                problems.append(f"{path}: {here}/ sees {there}/ only through "
                                f"{', '.join(sorted(DOORS[here, there]))}, not {target}")
    for path, there in sorted(debts - owed):
        problems.append(f"{path}: no longer includes {there}/; take it out of LAYER_DEBTS")
    return problems


def check_parts(files, debts):
    problems = []
    owed = set()
    for path, targets in sorted(include_graph(files).items()):
        for target in targets:
            if target.endswith("_parts.h") and folder(target) != folder(path):
                owed.add((target, folder(path)))
                if (target, folder(path)) not in debts:
                    problems.append(f"{path}: {target} is internal to {folder(target)}/")
    for target, here in sorted(debts - owed):
        problems.append(f"{target}: {here}/ no longer includes it; take it out of PARTS_DEBTS")
    return problems


def check_cycles(files):
    """Depth first; a file met again while still open closes a cycle."""
    graph = include_graph(files)
    done = set()
    problems = []

    def visit(path, trail):
        if path in trail:
            problems.append("include cycle: " + " -> ".join(trail[trail.index(path):] + [path]))
        elif path not in done:
            for target in graph[path]:
                visit(target, trail + [path])
            done.add(path)

    for path in sorted(graph):
        visit(path, [])
    return problems


def check_borders(files):
    problems = []
    for path, text in sorted(files.items()):
        headers = [m.group(1) or m.group(2) for m in INCLUDE.finditer(without_comments(text))]
        code = only_code(text)
        for header in headers:
            if header in ("raylib.h", "rlgl.h", "raymath.h") and not path.startswith(WINDOW):
                problems.append(f"{path}: raylib stays in the window ({', '.join(WINDOW)})")
            if SYSTEM_HEADERS.match(header) and path not in SYSTEM_FILES:
                problems.append(f"{path}: <{header}> belongs in {', '.join(sorted(SYSTEM_FILES))}")
        started = STARTS_PROGRAMS.search(code)
        if started and path != STARTER:
            problems.append(f"{path}: only {STARTER} starts a program, not {started.group(1)}()")
        chance = CHANCE.search(code)
        if chance and path.startswith(DETERMINISTIC):
            problems.append(f"{path}: {chance.group(1)}() would make matches and replays differ")
    return problems


def check_kernel(kernel, files):
    """The player builds that folder alone, far from the game's source."""
    problems = []
    for path, text in sorted(kernel.items()):
        for match in INCLUDE.finditer(without_comments(text)):
            name = match.group(1)
            if name and "kernel/" + name not in kernel and (name.startswith("..") or "src/" + name in files):
                problems.append(f"{path}: the RatKernel must not include the game ({name})")
    return problems


def check_built(files, cmake):
    listed = set(re.findall(r"src/[\w./]+\.c\b", re.sub(r"#[^\n]*", "", cmake)))
    return [f"{path}: no target of CMakeLists.txt compiles it"
            for path in sorted(files) if path.endswith(".c") and path not in listed]


def check_forgotten(files):
    """run_forget of the scenes is another thing: it deletes a file."""
    told = only_code(files.get(FORGETTER, ""))
    return [f"{path}: {FORGETTER} does not call {name}() when another save opens"
            for path, text in sorted(files.items()) if path.endswith(".h") and not path.startswith("src/scenes/")
            for name in FORGETS.findall(text) if name + "()" not in told]


def complex_functions(files):
    """{(path, name): complexity} above the limit."""
    found = {}
    for path, text in files.items():
        for name, count in functions(text):
            if count > COMPLEXITY_MAX:
                found[path, name] = max(count, found.get((path, name), 0))
    return found


def check_complexity(found, debts):
    problems = []
    for (path, name), count in sorted(found.items()):
        limit = debts.get((path, name), COMPLEXITY_MAX)
        if count > limit:
            problems.append(f"{path}: {name}() has complexity {count}, and the limit is {limit}: split it")
    for path, name in sorted(debts.keys() - found.keys()):
        problems.append(f"{path}: {name}() is simple now, or gone; run tools/archcheck.py --update")
    return problems


# --- the list of functions ---------------------------------------------------------

LIST_HEAD = f"""\
# Functions above the complexity limit ({COMPLEXITY_MAX}) of tools/archcheck.py.
# A debt that may shrink and never grow. After simplifying one, run
# python3 tools/archcheck.py --update
"""


def read_debts(text):
    debts = {}
    for line in text.splitlines():
        if line and not line.startswith("#"):
            count, path, name = line.split()
            debts[path, name] = int(count)
    return debts


def write_debts(debts):
    rows = sorted(debts.items(), key=lambda item: (-item[1], item[0]))
    return LIST_HEAD + "".join(f"{count} {path} {name}\n" for (path, name), count in rows)


def shrunk(found, debts):
    """The debts that are left, none of them new or larger."""
    return {key: min(found[key], limit) for key, limit in debts.items() if key in found}


# --- running -----------------------------------------------------------------------

def read_tree(top):
    return {path.relative_to(ROOT).as_posix(): path.read_text(encoding="utf-8")
            for path in sorted((ROOT / top).rglob("*"))
            if path.suffix in (".c", ".h", ".S")}


def main(arguments):
    files = read_tree("src")
    kernel = read_tree("kernel")
    listing = ROOT / COMPLEXITY_LIST
    debts = read_debts(listing.read_text(encoding="utf-8"))
    found = complex_functions(files | kernel)
    if arguments == ["--update"]:
        debts = shrunk(found, debts)
        listing.write_text(write_debts(debts), encoding="utf-8", newline="\n")
    elif arguments:
        print("usage: archcheck.py [--update]")
        return 2
    problems = (check_layers(files, LAYER_DEBTS) + check_parts(files, PARTS_DEBTS) + check_cycles(files) + check_borders(files) +
                check_kernel(kernel, files) + check_built(files, (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")) +
                check_forgotten(files) + check_complexity(found, debts))
    for problem in problems:
        print(problem)
    print(f"archcheck: {len(files) + len(kernel)} files, {len(LAYER_DEBTS)} layer debts, "
          f"{len(debts)} complex functions, {len(problems)} problems")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
