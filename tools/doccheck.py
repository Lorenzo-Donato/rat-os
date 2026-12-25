#!/usr/bin/env python3
"""Checks the documentation against the source and against itself.

Four things are checked, all from the repository only:

  * every internal Markdown link and anchor resolves;
  * the counts the documents state (trail, missions, fields, lessons,
    classes, works, items, vocations, ways, techs, rounds, spells, rivals,
    tests/c programs, play scripts, balance tests) match the source;
  * docs/C17.md lists every VM limit with its value, every vm_* host API
    function, every library function and every printf format;
  * the current documents link to C17.md and VALIDACAO.md, every document
    is in its index, and phrases already corrected do not come back.

Prints one line per problem and exits nonzero if there is any. Runs as the
"docs" test of CTest; needs only the Python standard library.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

problems = []


def fail(message):
    problems.append(message)


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


# --- Markdown links and anchors ------------------------------------------------

SKIP_DIRS = {".git", "build", "dist", "out"}
LINK = re.compile(r"!?\[[^\]]*\]\(([^)]+)\)")
# README points at the GitHub Releases page, which is outside the repository.
ALLOWED_OUTSIDE = {"../../releases"}


def markdown_files():
    found = []
    for path in ROOT.rglob("*.md"):
        rel = path.relative_to(ROOT)
        if any(part in SKIP_DIRS or part.startswith("build-") for part in rel.parts):
            continue
        found.append(rel)
    return sorted(found)


def link_targets(text):
    for match in LINK.finditer(text):
        target = match.group(1).strip()
        if target.startswith("<") and ">" in target:
            target = target[1:target.index(">")]
        elif " " in target:
            target = target.split(" ")[0]
        yield target


def resolve(rel, target):
    """The repository path a link points at, or None when it leaves it."""
    parts = list(rel.parent.parts)
    for piece in target.split("/"):
        if piece in ("", "."):
            continue
        if piece == "..":
            if not parts:
                return None
            parts.pop()
        else:
            parts.append(piece)
    return "/".join(parts)


def slug(heading):
    # GitHub's anchor: lower case, punctuation out, spaces as hyphens.
    kept = []
    for ch in heading.strip().lower():
        if ch.isalnum() or ch in " _-":
            kept.append(ch)
    return "".join(kept).replace(" ", "-")


def anchors(path):
    seen = {}
    found = set()
    for line in read(path).splitlines():
        match = re.match(r"^#{1,6}\s+(.*?)\s*$", line)
        if not match:
            continue
        base = slug(match.group(1))
        count = seen.get(base, 0)
        found.add(base if count == 0 else f"{base}-{count}")
        seen[base] = count + 1
    return found


def check_links(files):
    cache = {}
    for rel in files:
        for target in link_targets(read(rel)):
            if re.match(r"^[a-zA-Z][a-zA-Z0-9+.-]*:", target):
                continue  # http:, https:, mailto:
            path_part, _, anchor = target.partition("#")
            dest = rel if not path_part else resolve(rel, path_part)
            if dest is None:
                if target not in ALLOWED_OUTSIDE:
                    fail(f"{rel}: link sai do repositório: {target}")
                continue
            if not (ROOT / dest).exists():
                fail(f"{rel}: link quebrado: {target}")
                continue
            if anchor:
                if Path(dest).suffix != ".md":
                    fail(f"{rel}: âncora em arquivo que não é Markdown: {target}")
                    continue
                known = cache.setdefault(dest, anchors(dest))
                if anchor not in known:
                    fail(f"{rel}: âncora desconhecida: {target}")


# --- counts from the source ----------------------------------------------------

def region(text, start, end="};"):
    begin = text.index(start)
    # The table ends at a line that is only "};": a hint string may contain
    # the same text in the middle of a line.
    match = re.compile(r"^" + re.escape(end), re.M).search(text, begin)
    if match is None:
        match = re.compile(re.escape(end)).search(text, begin)
    return text[begin:match.start()]


def table_entries(path, marker):
    body = region(read(path), marker)
    return len(re.findall(r'^\s+\{\{"', body, re.M))


def enum_members(text, name):
    match = re.search(r"typedef enum \{([^{}]*)\}\s*" + name + r"\s*;", text)
    body = re.sub(r"/\*.*?\*/", "", match.group(1), flags=re.S)
    members = []
    for piece in body.split(","):
        piece = piece.strip()
        if piece:
            members.append(re.sub(r"\s*=.*$", "", piece))
    return members


def trail_counts():
    steps = re.findall(r'\{STAGE_(MISSION|FIELD), "[^"]+", (\d+),', read("src/guide/trail.c"))
    acts = {}
    for kind, act in steps:
        acts.setdefault(int(act), {"MISSION": 0, "FIELD": 0})[kind] += 1
    total = len(steps)
    missions = sum(1 for kind, _ in steps if kind == "MISSION")
    return {"trail": total, "missions": missions, "trail_fields": total - missions, "acts": acts}


def counts():
    c = trail_counts()
    own = table_entries("src/arena/fields.c", "static const ArenaField fields[] = {")
    lessons = table_entries("src/arena/field_lessons.c", "const ArenaField field_lessons[FIELD_LESSONS] = {")
    c.update(own_fields=own, lessons=lessons, fields=own + lessons)
    c["rivals"] = table_entries("src/arena/rivals.c", "static const Rival rivals[] = {")
    c["tests_c"] = len(list((ROOT / "tests/c").glob("*.c")))
    c["play"] = len(list((ROOT / "tests/play").glob("*.txt")))
    c["balance_tests"] = len(re.findall(r"^\s*def test_", read("tests/test_balance.py"), re.M))
    c["screenshots"] = len(re.findall(r"--screenshot", read(".github/workflows/ci.yml")))

    arena = read("src/arena/world.h")
    kind = enum_members(arena, "Kind")
    item = enum_members(arena, "Item")
    c["buildings"] = kind.index("BUILD_END") - kind.index("BUILD_STORE")
    c["units"] = kind.index("KIND_END") - kind.index("UNIT_WORKER")
    c["items"] = item.index("ITEM_COUNT") - item.index("ITEM_NONE") - 1
    made = re.search(r"#define ITEMS_MADE (\w+)", arena).group(1)
    c["items_made"] = item.index(made) - item.index("ITEM_NONE") - 1
    c["items_found_only"] = c["items"] - c["items_made"]
    for key, name, first, last in [
        ("vocations", "Vocation", "VOCATION_NONE", "VOCATION_COUNT"),
        ("ways", "Way", "WAY_WORTH", "WAY_COUNT"),
        ("techs", "Tech", "TECH_MAP", "TECH_COUNT"),
        ("rounds", "RoundKind", "ROUND_CALM", "ROUND_KINDS"),
        ("spells", "Spell", "SPELL_NONE", "SPELL_COUNT"),
    ]:
        members = enum_members(arena, name)
        c[key] = members.index(last) - members.index(first)
        if first in ("VOCATION_NONE", "SPELL_NONE"):
            c[key] -= 1  # the "none" is not one of them
    act8 = c["acts"].get(8, {"FIELD": 0})
    c["act8_fields"] = act8["FIELD"]
    c["act7_fields"] = c["acts"].get(7, {"FIELD": 0})["FIELD"]
    c["act7_missions"] = c["acts"].get(7, {"MISSION": 0})["MISSION"]

    # New modes & audio engine counts directly from source headers/tables
    c["story_chapters"] = int(re.search(r"#define STORY_CHAPTERS (\d+)", read("src/story/story.h")).group(1))
    c["catalog_problems"] = int(re.search(r"#define CATALOG_PROBLEMS (\d+)", read("src/core/catalog.h")).group(1))
    c["catalog_achievements"] = int(re.search(r"#define CATALOG_ACHIEVEMENTS (\d+)", read("src/core/catalog.h")).group(1))
    memories = read("src/memories/memories.h")
    c["memories"] = int(re.search(r"#define MEMORIES_EXERCISES (\d+)", memories).group(1))
    c["memories_chapters"] = int(re.search(r"#define MEMORIES_CHAPTERS (\d+)", memories).group(1))
    c["guide_modules"] = int(re.search(r"#define GUIDE_MODULES (\d+)", read("src/guide/guide.h")).group(1))
    c["radio_tracks"] = int(re.search(r"#define RADIO_TRACK_COUNT (\d+)", read("src/core/radio.h")).group(1))
    return c


# --- what the documents claim --------------------------------------------------

WORDS = {
    "zero": 0, "um": 1, "dois": 2, "três": 3, "quatro": 4, "cinco": 5, "seis": 6,
    "sete": 7, "oito": 8, "nove": 9, "dez": 10, "onze": 11, "doze": 12, "treze": 13,
    "quatorze": 14, "catorze": 14, "quinze": 15, "dezesseis": 16, "dezessete": 17,
    "dezoito": 18, "dezenove": 19, "vinte": 20,
}


def number(text):
    text = text.lower()
    return int(text) if text.isdigit() else WORDS.get(text)


# (file, pattern with one group, count it must state, every time it appears)
CLAIMS = [
    ("docs/JOGAR.md", r"São (\d+) missões", "missions"),
    ("docs/JOGAR.md", r"(dez) rivais", "rivals"),
    ("docs/JOGAR.md", r"(cinco) vocações", "vocations"),
    ("docs/JOGAR.md", r"(oito) classes", "units"),
    ("docs/JOGAR.md", r"(quatorze) obras", "buildings"),
    ("docs/JOGAR.md", r"(seis) jeitos de vencer", "ways"),
    ("docs/JOGAR.md", r"São (oito) peças", "items"),
    ("docs/JOGAR.md", r"A oficina comum fabrica (cinco)", "items_made"),
    ("docs/ARENA.md", r"A trilha tem (\d+) etapas", "trail"),
    ("docs/ARENA.md", r"(quinze) lições", "lessons"),
    ("docs/ARENA.md", r"(quatorze) instalações", "buildings"),
    ("docs/ARENA.md", r"(oito) classes de ratos", "units"),
    ("docs/ARENA.md", r"(quatro) pesquisas", "techs"),
    ("docs/ARENA.md", r"(dez) projetos em C", "rivals"),
    ("docs/ARENA.md", r"(cinco) formações de ratos", "spells"),
    ("docs/ARENA.md", r"(seis) jeitos de vencer", "ways"),
    ("docs/ROADMAP.md", r"trilha de (\d+) etapas", "trail"),
    ("docs/ROADMAP.md", r"; (oito) classes;", "units"),
    ("docs/ROADMAP.md", r"(Dez) rivais", "rivals"),
    ("docs/ROADMAP.md", r"(\w+) missões sobre", "act7_missions"),
    ("docs/ROADMAP.md", r"(quatro) lições na Arena", "act7_fields"),
    ("docs/ROADMAP.md", r"(seis) campos de padrões", "act8_patterns"),
    ("docs/ROADMAP.md", r"(cinco) oficinas", "act8_workshops"),
    ("docs/ROADMAP.md", r"(Cinco) vocações", "vocations"),
    ("docs/ROADMAP.md", r"(seis) jeitos de vencer", "ways"),
    ("docs/VALIDACAO.md", r"os (\d+) programas de `tests/c`", "tests_c"),
    ("docs/VALIDACAO.md", r"os (\d+) roteiros", "play"),
    ("docs/VALIDACAO.md", r"os (\w+) testes das ferramentas", "balance_tests"),
    ("docs/VALIDACAO.md", r"(\d+) capturas de tela", "screenshots"),
    ("docs/historico/EXCELLENCE_ROADMAP.md", r"reúne (\d+) etapas", "trail"),
    ("docs/JOGAR.md", r"e (\d+) módulos interativos", "guide_modules"),
    ("docs/JOGAR.md", r"linear de (\d+) capítulos", "story_chapters"),
    ("docs/JOGAR.md", r"(\d+) problemas clássicos", "catalog_problems"),
    ("docs/JOGAR.md", r"e (\d+) conquistas puras", "catalog_achievements"),
    ("docs/CATALOGO.md", r"São (\d+) problemas", "catalog_problems"),
    ("docs/JOGAR.md", r"com (\d+) faixas originais", "radio_tracks"),
    ("docs/JOGAR.md", r"memória em C: (\d+) exercícios", "memories"),
    ("docs/MEMORIAS.md", r"São (\d+) exercícios", "memories"),
    ("docs/MEMORIAS.md", r"exercícios em (\d+) capítulos", "memories_chapters"),
    ("docs/AUDIO-PIPELINE.md", r"all (\d+) tracks", "radio_tracks"),
]

# The Act 8 workshops teach defense, traps, breath and logistics, not a design
# pattern; the count of pattern lessons is the rest of the act.
WORKSHOP_LESSONS = ("forte", "vigia", "folego", "remessa", "rodadas")

# Global rules: every "N etapas" outside the historical record is the trail.
GLOBAL = [(r"(\d+) etapas", "trail")]

# Phrases already corrected once; they must not come back.
FORBIDDEN = [
    ("docs/JOGAR.md", "duas só se acham"),
    ("docs/ARENA.md", "2048 slots"),
    ("docs/ARENA.md", "`float`, `unsigned`"),
    ("docs/ROADMAP.md", "só a Muralha busca uma vitória especial"),
    ("docs/ROADMAP.md", "três que só se acham"),
    ("docs/historico/EXCELLENCE_ROADMAP.md", "Faltam os resultados do CI Linux"),
]


def check_claims(c):
    c = dict(c)
    c["act8_patterns"] = c["act8_fields"] - len(WORKSHOP_LESSONS)
    c["act8_workshops"] = len(WORKSHOP_LESSONS)
    for rel, pattern, key in CLAIMS:
        hits = 0
        for match in re.finditer(pattern, read(rel), re.I):
            hits += 1
            stated = number(match.group(1))
            if stated != c[key]:
                fail(f"{rel}: '{match.group(0)}' diz {match.group(1)}, e o código tem {c[key]}")
        if hits == 0:
            fail(f"{rel}: não achei mais a frase de '{pattern}' (contagem {key})")
    for pattern, key in GLOBAL:
        for rel in markdown_files():
            if rel.name == "VALIDACAO-ARENA.md":
                continue  # historical record, with its numbers from the time
            for match in re.finditer(pattern, read(rel)):
                stated = number(match.group(1))
                if stated != c[key]:
                    fail(f"{rel}: '{match.group(0)}' diz {match.group(1)}, e o código tem {c[key]}")
    for rel, phrase in FORBIDDEN:
        if phrase in read(rel):
            fail(f"{rel}: frase antiga de volta: '{phrase}'")


REQUIRED_LINKS = [
    ("README.md", "docs/C17.md"),
    ("README.md", "docs/VALIDACAO.md"),
    ("docs/ARENA.md", "C17.md"),
    ("docs/ARENA.md", "VALIDACAO.md"),
    ("docs/ROADMAP.md", "C17.md"),
    ("docs/ROADMAP.md", "VALIDACAO.md"),
    ("docs/TREINO.md", "C17.md"),
    ("docs/TREINO.md", "VALIDACAO.md"),
    ("docs/FRONTIER.md", "C17.md"),
    ("docs/FRONTIER.md", "VALIDACAO.md"),
    ("docs/historico/EXCELLENCE_ROADMAP.md", "../C17.md"),
    ("docs/historico/EXCELLENCE_ROADMAP.md", "../VALIDACAO.md"),
    ("docs/VALIDACAO-ARENA.md", "VALIDACAO.md"),
]


def check_required_links():
    for rel, target in REQUIRED_LINKS:
        if f"]({target})" not in read(rel):
            fail(f"{rel}: falta o link para {target}")


def check_indexes():
    """Every document is listed in its index, so none is left unreachable."""
    for index, pattern in [("docs/README.md", "docs/*.md"), ("docs/README.md", "docs/historico/*.md"),
                           ("docs/adr/README.md", "docs/adr/*.md")]:
        folder = (ROOT / index).parent
        for path in sorted(ROOT.glob(pattern)):
            name = path.relative_to(folder).as_posix()
            if name != "README.md" and f"]({name}" not in read(index):
                fail(f"{index}: falta o link para {name}")


# --- the RatVM reference against its source ------------------------------------

def check_c17():
    doc = read("docs/C17.md")
    vm = read("src/vm/vm.h")
    limits = re.findall(r"^#define (VM_[A-Z0-9_]+)\s+(\S+)", vm, re.M)
    for name, value in limits:
        rows = re.findall(r"\| `" + name + r"` \| ([^|]+?) \|", doc)
        if not rows:
            fail(f"docs/C17.md: falta o limite {name}")
            continue
        wanted = int(value, 0)
        seen = []
        for row in rows:
            try:
                seen.append(int(row.strip(), 0))
            except ValueError:
                continue
        if wanted not in seen:
            fail(f"docs/C17.md: {name} vale {seen or rows}, e a VM diz {value}")
    if len(limits) < 30:
        fail(f"src/vm/vm.h: só achei {len(limits)} limites VM_*; o leitor quebrou?")
    for name in sorted(set(re.findall(r"\b(vm_[a-z_]+)\s*\(", vm))):
        if name not in doc:
            fail(f"docs/C17.md: falta a função de hospedeiro {name}")
    for name in re.findall(r'\{"([a-z]+)", T_', read("src/vm/lib.c")):
        if name not in doc:
            fail(f"docs/C17.md: falta a função de biblioteca {name}")
    for letter in "diuocsxXpfeg":
        if f"%{letter}" not in doc:
            fail(f"docs/C17.md: falta o formato %{letter}")
    if "%%" not in doc:
        fail("docs/C17.md: falta o formato %%")
    sources = "".join(p.read_text(encoding="utf-8") for p in (ROOT / "src/vm").glob("*.c"))
    for keyword in ("union", "_Static_assert", "_Alignof", "short", "long", "float", "double", "goto", "__VA_ARGS__"):
        if f'"{keyword}"' not in sources or f"`{keyword}`" not in doc:
            fail(f"docs/C17.md e RatVM devem incluir {keyword}")
    cli = read("tools/ratvm.c")
    for token in ("124", "125", "0xFF"):
        if token not in cli:
            fail(f"tools/ratvm.c: o comportamento '{token}' mudou; revise docs/C17.md")
        if token not in doc:
            fail(f"docs/C17.md: falta o comportamento '{token}' do ratvm")
    source_bytes = int(re.search(r"#define SOURCE_BYTES (\d+)", cli).group(1))
    for value in (source_bytes, source_bytes - 1):
        if str(value) not in doc:
            fail(f"docs/C17.md: falta o tamanho {value} do fonte do ratvm")


# --- main ----------------------------------------------------------------------

def check_training():
    steps = re.findall(r'\{STAGE_(MISSION|FIELD), "([^"]+)"', read("src/guide/trail.c"))
    expected = [(str(i), "M" if kind == "MISSION" else "C", name)
                for i, (kind, name) in enumerate(steps, 1)]
    rows = re.findall(r"^\| (\d+) \| ([MC]) \| (\w+) \| ([^|]+) \|", read("docs/TREINO.md"), re.M)
    if not expected or [r[:3] for r in rows] != expected:
        fail("docs/TREINO.md: confira a ordem, o tipo e os IDs da matriz da trilha")
    for number, _, name, refs in rows:
        if refs == "início" and number == "1":
            continue
        if any(not ref.isdecimal() or not 0 < int(ref) < int(number) for ref in refs.split(", ")):
            fail(f"docs/TREINO.md: pré-requisito inválido em {name}")
    panel = read("src/scenes/arena/side_panels.c").split("} hints[] = {")[-1].split("};", 1)[0]
    if sorted(re.findall(r'^    \{"(\w+)",', panel, re.M)) != sorted(name for kind, name in steps if kind == "FIELD"):
        fail("side_panels.c: confira a cobertura das dicas de estratégia e algoritmo")


def main():
    files = markdown_files()
    check_links(files)
    c = counts()
    if c["trail"] != c["missions"] + c["fields"]:
        fail(f"trilha com {c['trail']} etapas, mas {c['missions']} missões + {c['fields']} campos")
    if c["trail_fields"] != c["fields"]:
        fail(f"a trilha tem {c['trail_fields']} campos, e as tabelas têm {c['fields']}")
    if c["items_found_only"] != 3:
        fail(f"{c['items_found_only']} itens fora da oficina comum; os documentos dizem três")
    prov_tracks = len(re.findall(r"^\| `\d{2} · ", read("docs/AUDIO-PROVENANCE.md"), re.M))
    if prov_tracks != c["radio_tracks"]:
        fail(f"docs/AUDIO-PROVENANCE.md lista {prov_tracks} faixas, e radio.h define {c['radio_tracks']}")
    check_claims(c)
    check_required_links()
    check_indexes()
    check_c17()
    check_training()
    if problems:
        for problem in problems:
            print("FALHA " + problem)
        print(f"{len(problems)} problema(s) na documentação")
        return 1
    print(f"documentação OK: {len(files)} arquivos, trilha com {c['trail']} etapas "
          f"({c['missions']} missões + {c['fields']} campos), {c['rivals']} rivais, "
          f"{c['story_chapters']} caps história, {c['catalog_problems']} problemas catálogo "
          f"({c['catalog_achievements']} conquistas), {c['guide_modules']} módulos Academia, "
          f"{c['radio_tracks']} faixas RAT-FM")
    return 0


if __name__ == "__main__":
    sys.exit(main())
