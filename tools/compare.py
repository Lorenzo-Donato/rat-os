"""Compare output of balance csv. Each input is a CSV file or directory."""
import argparse
import csv
from collections import Counter
from math import ceil
from pathlib import Path
from statistics import mean, median

KEY = "level size terrain pace faults seed home away".split()
WAYS = "worth force monument knowledge economy territory".split()


def load(path):
    rows = {}
    for source in sorted(path.glob("*.csv")) if path.is_dir() else [path]:
        with source.open(newline="", encoding="utf8") as stream:
            for line, raw in enumerate(csv.DictReader(stream), 2):
                try:
                    r = {k: int(v) for k, v in raw.items()}
                    key = tuple(r[k] for k in KEY)
                    valid = (0 < r["turns"] <= r["limit"] and 0 <= r["way"] < len(WAYS)
                             and r["result"] in (-1, 0, 1))
                except (KeyError, TypeError, ValueError) as error:
                    raise ValueError(f"{source}:{line} invalid row") from error
                if key in rows or not valid:
                    raise ValueError(f"{source}:{line} duplicate or invalid match {key}")
                rows[key] = r
    if not rows:
        raise ValueError(f"{path} has no games")
    return rows


def ratio(a, b):
    return round(a / b, 2) if b else "N/A"


def metrics(rows):
    games = list(rows)
    n = len(games)
    turns = sorted(r["turns"] for r in games)
    ways = Counter(r["way"] for r in games)
    sides = [(r, side + "_") for r in games for side in "ab"]

    def total(k):
        return sum(r[p + k] for r, p in sides)

    costs = [r[p+"steps"] / units for r, p in sides
             if (units := r[p+"gathered"] + r[p+"produced"]) > 0]
    out = dict(games=n, mean=round(mean(turns), 2), median=median(turns),
               **{f"p{q}": turns[ceil(n*q/100)-1] for q in (10, 90, 95)},
               limit=sum(r["turns"] == r["limit"] for r in games),
               home=sum(r["result"] == 1 for r in games),
               away=sum(r["result"] == -1 for r in games),
               draws=sum(not r["result"] for r in games),
               **{way: ways[i] for i, way in enumerate(WAYS)},
               births=sum(r["births"] for r in games), mutations=sum(r["mutations"] for r in games),
               steps_per_rat_turn=ratio(total("steps"), total("active")),
               hunger_per_1000=ratio(1000*total("hungry"), total("active")),
               waste_per_1000=ratio(1000*total("waste"), total("active")),
               errors_except_0=sum(r[p+"errors"] for r, p in sides
                                   if r["home" if p == "a_" else "away"] != 0),
               equipped_pct=ratio(100*total("worn"), total("active")),
               units_per_100=ratio(100*(total("gathered")+total("produced")), total("active")),
               mean_cost=ratio(sum(costs), len(costs)), unavailable=len(sides)-len(costs),
               max_population=max(r[p+"peak"] for r, p in sides),
               idle_both=sum(not any(r[s+"gathered"] or r[s+"produced"] for s in ("a_", "b_")) for r in games))
    for k in "lost waste errors damage crafted traps disarmed sprung hungry delivered tech mastered".split():
        out[k] = total(k)
    # Older captures lack detailed reasons. Never treat missing counters as zero.
    for k in "blocked tired occupied poor orders reinforced mixed rests".split():
        if all(p+k in r for r, p in sides):
            out[k + "_per_1000"] = ratio(1000*total(k), total("active"))
    for k in "gathered produced spent built repaired ruined refused idle deliberate step_errors".split():
        if all(p+k in r for r, p in sides):
            out[k] = total(k)
    if "deliberate" in out:
        out["other_errors"] = out["errors"] - out["deliberate"]
        if "step_errors" in out:
            out["unclassified_errors"] = out["other_errors"] - out["step_errors"]
    if "rests_per_1000" in out:
        out["waste_and_rests_per_1000"] = ratio(1000*(total("waste")+total("rests")), total("active"))
    for bot in sorted({r["home"] for r in games} | {r["away"] for r in games}):
        own = [(r, p) for r, p in sides if r["home" if p == "a_" else "away"] == bot]
        for key in ("errors", "crafted", "hungry", "waste"):
            out[f"bot_{bot}_{key}"] = sum(r[p+key] for r, p in own)
        wins = Counter(WAYS[r["way"]] for r, p in own
                       if r["result"] == (1 if p == "a_" else -1))
        for way in WAYS:
            out[f"bot_{bot}_wins_{way}"] = wins[way]
        results = [r["result"] * (1 if side == "home" else -1)
                   for r in games for side in ("home", "away") if r[side] == bot]
        out[f"bot_{bot}_plays"] = len(results)
        out[f"bot_{bot}_wins"] = results.count(1)
        out[f"bot_{bot}_win_pct"] = ratio(100*results.count(1), len(results))
    return out


def compare(before, after, by_size=False):
    if before.keys() != after.keys() or any(before[k]["limit"] != after[k]["limit"] for k in before):
        raise ValueError("settings, seed, pairing or turn limit differ")
    print(("size," if by_size else "") + "metric,before,after,change,review")
    if by_size:
        for size in sorted({r["size"] for r in before.values()}):
            keys = [k for k, r in before.items() if r["size"] == size]
            report(metrics(before[k] for k in keys), metrics(after[k] for k in keys), f"{size},")
    else:
        report(metrics(before.values()), metrics(after.values()), "")


def report(a, b, prefix):
    watch = {"limit", "unavailable", "idle_both", "steps_per_rat_turn", "waste", "hungry", "errors", "errors_except_0",
             "hunger_per_1000", "waste_per_1000", "mean_cost"}
    for k, old in a.items():
        if k not in b:
            continue
        new = b[k]
        delta = "N/A" if "N/A" in (old, new) else round(new-old, 2)
        flag = k in watch and delta != "N/A" and delta > 0
        print(f"{prefix}{k},{old},{new},{delta},{'check' if flag else ''}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--by-size", action="store_true", help="report each map size separately")
    args = parser.parse_args()
    try:
        compare(load(args.before), load(args.after), args.by_size)
    except (ValueError, OSError, KeyError) as exc:
        parser.error(str(exc))
