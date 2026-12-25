"""The architecture check catches what it says it does. Run with python3 -B."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import archcheck


class ReadingC(unittest.TestCase):
    def complexity(self, code):
        return dict(archcheck.functions(code))

    def test_counts_decisions(self):
        code = "int f(int a, int b)\n{\n    if (a && b) { return a ? 1 : 2; }\n    while (a--) { }\n    return 0;\n}\n"
        self.assertEqual(self.complexity(code), {"f": 5})

    def test_switch_counts_once(self):
        code = "int f(int a) { switch (a) { case 1: return 2; case 2: return 3; default: return 0; } }"
        self.assertEqual(self.complexity(code), {"f": 2})

    def test_text_is_not_code(self):
        code = '#define TWICE(x) ((x) ? 2 : \\\n 0)\n/* if */ // while\nchar *f(void) { return "if (a && b) {"; }'
        self.assertEqual(self.complexity(code), {"f": 1})

    def test_tables_are_not_functions(self):
        code = "static const Row rows[] = {{1, f(2)}};\nstruct S { int a; };\nstatic void g(void) { }\n"
        self.assertEqual(self.complexity(code), {"g": 1})


class Rules(unittest.TestCase):
    def assert_one(self, problems, words):
        self.assertEqual(len(problems), 1, problems)
        self.assertIn(words, problems[0])

    def test_layers(self):
        files = {"src/vm/a.c": '#include "arena/b.h"\n', "src/arena/b.h": ""}
        self.assert_one(archcheck.check_layers(files, set()), "vm/ must not include arena/")
        debt = {("src/vm/a.c", "arena")}
        self.assertEqual(archcheck.check_layers(files, debt), [])
        files["src/vm/a.c"] = '/* #include "arena/b.h" */\n'
        self.assert_one(archcheck.check_layers(files, debt), "take it out")

    def test_order(self):
        self.assertEqual(archcheck.check_order(archcheck.LAYERS), [])
        layers = archcheck.LAYERS | {"core": archcheck.LAYERS["core"] | {"progress"}}
        self.assertIn("core", archcheck.check_order(layers)[0])
        self.assert_one(archcheck.check_order({"a": {"b"}, "b": {"c"}, "c": {"a"}}), "a -> b -> c -> a")

    def test_doors(self):
        files = {"src/vm/a.c": '#include "core/saves.h"\n', "src/core/saves.h": ""}
        self.assert_one(archcheck.check_layers(files, set()), "only through src/core/i18n.h")

    def test_new_folder(self):
        self.assert_one(archcheck.check_layers({"src/net/a.c": ""}, set()), "not in LAYERS")

    def test_parts(self):
        files = {"src/arena/a.c": '#include "core/b_parts.h"\n', "src/core/b_parts.h": ""}
        self.assert_one(archcheck.check_parts(files, set()), "internal to core/")
        debt = {("src/core/b_parts.h", "arena")}
        self.assertEqual(archcheck.check_parts(files, debt), [])
        self.assert_one(archcheck.check_parts({"src/core/b_parts.h": ""}, debt), "take it out")

    def test_cycles(self):
        files = {"src/core/a.h": '#include "core/b.h"\n', "src/core/b.h": '#include "a.h"\n'}
        self.assert_one(archcheck.check_cycles(files), "src/core/a.h -> src/core/b.h -> src/core/a.h")

    def test_borders(self):
        for path, code, words in (
            ("src/core/a.c", "#include <raylib.h>", "raylib stays"),
            ("src/core/a.c", "#include <windows.h>", "belongs in"),
            ("src/shell/a.c", "void f(void) { system(line); }", "starts a program"),
            ("src/arena/a.c", "void f(void) { srand(1); }", "replays differ"),
        ):
            with self.subTest(words):
                self.assert_one(archcheck.check_borders({path: code + "\n"}), words)
        allowed = {"src/scenes/a.c": '#include "raylib.h"\n', "src/arena/b.c": 'char *f(void) { return "rand()"; }\n'}
        self.assertEqual(archcheck.check_borders(allowed), [])

    def test_kernel(self):
        files = {"src/core/files.h": ""}
        kernel = {"kernel/a.c": '#include "console.h"\n#include "core/files.h"\n', "kernel/console.h": ""}
        self.assert_one(archcheck.check_kernel(kernel, files), "must not include the game")

    def test_built(self):
        files = {"src/core/a.c": "", "src/core/b.c": "", "src/core/b.h": ""}
        self.assert_one(archcheck.check_built(files, "add_library(x src/core/a.c) # src/core/b.c"), "src/core/b.c")

    def test_forgotten(self):
        files = {"src/core/a.h": "void farm_forget(void);\nvoid gate_forget(void);  /* the save closed */\n",
                 "src/scenes/game.c": "static void f(void) { farm_forget(); /* gate_forget(); */ }"}
        self.assert_one(archcheck.check_forgotten(files), "gate_forget")


class Complexity(unittest.TestCase):
    KEY = ("src/a.c", "f")

    def test_only_shrinks(self):
        over = archcheck.COMPLEXITY_MAX + 5
        self.assertEqual(len(archcheck.check_complexity({self.KEY: over}, {})), 1)
        self.assertEqual(archcheck.check_complexity({self.KEY: over}, {self.KEY: over}), [])
        self.assertEqual(len(archcheck.check_complexity({self.KEY: over + 1}, {self.KEY: over})), 1)
        self.assertEqual(len(archcheck.check_complexity({}, {self.KEY: over})), 1)

    def test_update_never_raises(self):
        found = {self.KEY: 30, ("src/b.c", "new"): 40}
        debts = {self.KEY: 25, ("src/c.c", "gone"): 20}
        self.assertEqual(archcheck.shrunk(found, debts), {self.KEY: 25})

    def test_list_reads_back(self):
        debts = {self.KEY: 20, ("src/b.c", "g"): 33}
        self.assertEqual(archcheck.read_debts(archcheck.write_debts(debts)), debts)


if __name__ == "__main__":
    unittest.main()
