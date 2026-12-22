"""Regression checks for the standalone balance tools. Run with python3 -B."""
from contextlib import redirect_stdout
import io
import csv
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from championship import beta, frontier, matrix
from compare import KEY, compare, load, metrics


def game():
    row = dict.fromkeys(KEY, 0)
    row.update(size=12, seed=1, turns=150, limit=150, way=0, result=0, births=0, mutations=0)
    columns = ("active steps gathered produced peak worn lost waste errors damage crafted traps "
               "disarmed sprung hungry delivered tech mastered")
    for prefix in ["a_", "b_"]:
        row.update({prefix + key: 0 for key in columns.split()})
    return row


class BalanceTest(unittest.TestCase):
    def test_matrix(self):
        keys = [(level, size, terrain, pace, faults, seed, a, b)
                for level, size, terrain, n, count, pace, first, faults in matrix()
                for seed in range(first, first+n) for a in range(count) for b in range(count)]
        self.assertEqual(len(keys), 1024)
        self.assertEqual(len(set(keys)), len(keys))

    def test_frontier(self):
        games = [(size, seed, a, b) for _, size, _, _, count, _, seed, _ in frontier()
                 for a in range(count) for b in range(count)]
        self.assertEqual(len(games), 800)
        self.assertEqual(len(set(games)), 800)
        self.assertEqual({g[1] for g in games}, {210, 211, 1997, 2081})

    def test_beta(self):
        games = [(size, seed, a, b) for _, size, _, _, count, _, seed, _ in beta()
                 for a in range(count) for b in range(count)]
        self.assertEqual(len(games), 2400)
        self.assertEqual(len(set(games)), len(games))
        self.assertEqual({g[0] for g in games}, {12, 32, 64})
        self.assertEqual(set(games), {(s, seed, b, a) for s, seed, a, b in games})

    def test_errors_in_scatterbrain(self):
        r = dict(game(), home=0, away=3, a_errors=8, b_errors=2, a_deliberate=7, b_deliberate=0)
        self.assertEqual(metrics([r])["other_errors"], 3)
        self.assertNotIn("other_errors", metrics([game()]))
        self.assertNotIn("unclassified_errors", metrics([r]))
        r.update(a_step_errors=1, b_step_errors=1)
        self.assertEqual(metrics([r])["unclassified_errors"], 1)

    def test_profile_errors(self):
        r = dict(game(), home=0, away=3, a_errors=7, b_errors=2, a_active=20, b_active=30, b_hungry=2)
        m = metrics([r, dict(r, home=3, away=0)])
        won = metrics([dict(r, result=-1, way=3), dict(r, home=3, away=3, result=1, way=1)])
        self.assertEqual(won["bot_3_wins_knowledge"], 1)
        self.assertEqual(won["bot_3_wins_force"], 1)
        self.assertEqual(won["bot_0_wins_knowledge"], 0)
        self.assertEqual(m["errors"], 18)
        self.assertEqual(m["errors_except_0"], 9)
        self.assertEqual(m["bot_3_errors"], 9)
        self.assertEqual(m["hunger_per_1000"], 40)

    def test_idle_and_weighted_cost(self):
        r = game()
        self.assertEqual(metrics([r])["mean_cost"], "N/A")
        r.update(a_steps=200, a_active=2, b_steps=100, b_active=8, a_produced=5)
        result = metrics([r])
        self.assertEqual(result["steps_per_rat_turn"], 30)
        self.assertNotIn("rests_per_1000", result)
        detail = metrics([dict(r, a_waste=1, a_rests=2, b_rests=1)])
        self.assertEqual(detail["rests_per_1000"], 300)
        self.assertEqual(detail["waste_and_rests_per_1000"], 400)
        self.assertEqual(result["mean_cost"], 40)
        self.assertEqual(result["unavailable"], 1)

    def test_size_report(self):
        first = {1: game(), 2: dict(game(), size=32)}
        last = {1: game(), 2: dict(game(), size=32, b_hungry=4)}
        out = io.StringIO()
        with redirect_stdout(out):
            compare(first, last, by_size=True)
        rows = list(csv.DictReader(io.StringIO(out.getvalue())))
        self.assertEqual([(r["size"], r["change"]) for r in rows if r["metric"] == "hungry"],
                         [("12", "0"), ("32", "4")])

    def test_duplicate_and_unpaired(self):
        r = game()
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "test.csv"
            with path.open("w", newline="") as out:
                writer = csv.DictWriter(out, fieldnames=r)
                writer.writeheader()
                writer.writerows([r, r])
            with self.assertRaises(ValueError):
                load(path)
        with self.assertRaises(ValueError):
            compare({1: r}, {2: r})
        with self.assertRaises(ValueError):
            compare({1: r}, {1: dict(r, limit=300)})


if __name__ == "__main__":
    unittest.main()
