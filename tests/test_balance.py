"""Regression checks for the standalone balance tools. Run with python3 -B."""
import csv
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from championship import matrix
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

    def test_idle_and_weighted_cost(self):
        r = game()
        self.assertEqual(metrics([r])["mean_cost"], "N/A")
        r.update(a_steps=200, a_active=2, b_steps=100, b_active=8, a_produced=5)
        result = metrics([r])
        self.assertEqual(result["steps_per_rat_turn"], 30)
        self.assertEqual(result["mean_cost"], 40)
        self.assertEqual(result["unavailable"], 1)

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
