"""Run tools/stalemate.c and sum up why 12 x 12 battles reach the last turn."""
import argparse
import csv
import subprocess
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

WAYS = ["valor", "força", "monumento", "saber", "economia", "território"]
SIDES = ("home_", "away_")


def play(binary, extra, jobs, seed):
    def part(k):
        out = subprocess.run([binary, str(extra), str(k), str(jobs), str(seed)], capture_output=True, text=True, check=True)
        return list(csv.DictReader(out.stdout.splitlines()))
    with ThreadPoolExecutor(jobs) as pool:
        rows = [row for rows in pool.map(part, range(jobs)) for row in rows]
    return {(r["config"], r["home"], r["away"]): r for r in rows}


def best(row, name):
    return max(int(row[side + name]) for side in SIDES)


def share(rows, test):
    n = sum(1 for r in rows if test(r))
    return f"{n} ({100 * n / len(rows):.1f}%)"


def standing(row, test):
    return any(test(int(row[side + "monument"])) for side in SIDES)


def report(games):
    limit = [r for r in games.values() if r["way"] == "0"]
    decided = [r for r in games.values() if r["way"] != "0"]
    print(f"{len(games)} partidas:", dict(Counter(WAYS[int(r["way"])] for r in games.values()).most_common()))
    print("no limite:", share(list(games.values()), lambda r: r["way"] == "0"))
    print("dessas, a contagem de território começou:", share(limit, lambda r: best(r, "hold_runs") > 0))
    print("  melhor sequência:", sorted(Counter(best(r, "hold_best") for r in limit).items()))
    print("  monumento de pé no fim:", share(limit, lambda r: standing(r, lambda w: w == 0)))
    print("  monumento em obra no fim:", share(limit, lambda r: standing(r, lambda w: w > 0)))
    for name, label in [("farms", "duas fazendas"), ("made", "produção"), ("stock", "estoque"), ("rich_best", "os três juntos")]:
        print(f"  economia, {label} em algum turno:", share(limit, lambda r: best(r, name) > 0))
    for name in ("hp", "lost", "damage", "barracks", "mastered"):
        def mean(rows):
            return sum(int(r[side + name]) for r in rows for side in SIDES) / (2 * len(rows))
        print(f"  {name} por lado: {mean(limit):.2f} no limite, {mean(decided):.2f} nas decididas")
    for column in ("level", "terrain", "pace", "faults"):
        rates = {}
        for value in sorted({r[column] for r in games.values()}):
            rates[value] = share([r for r in games.values() if r[column] == value], lambda r: r["way"] == "0")
        print(f"  {column}:", rates)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--extra", type=int, nargs="*", default=[60, 150], help="turns granted beyond the limit, for diagnosis")
    parser.add_argument("--seed", type=int, default=4101, help="first of the 24 seeds")
    args = parser.parse_args()
    binary = args.binary.resolve()
    games = play(binary, 0, args.jobs, args.seed)
    report(games)
    limit = [k for k, r in games.items() if r["way"] == "0"]
    for extra in args.extra:
        longer = play(binary, extra, args.jobs, args.seed)
        ways = Counter(WAYS[int(longer[k]["way"])] for k in limit)
        same = sum(longer[k]["outcome"] == games[k]["outcome"] for k in limit)
        print(f"com +{extra} turnos, as mesmas {len(limit)}: {dict(ways.most_common())}, mesmo vencedor em {same}")


if __name__ == "__main__":
    main()
