"""Deep scientific analysis of Rats: Arena balance campaigns (10,800+ matches).

Usage:
    python3 -B tools/analyze_campaign.py build/campaign-before
    python3 -B tools/analyze_campaign.py build/campaign-before build/campaign-after
"""
import argparse
import csv
import sys
from collections import Counter, defaultdict
from math import ceil
from pathlib import Path
from statistics import mean, median

NAMES = [
    "Distraida", "Coletora", "Muralha", "Enxame", "Aranha",
    "Saqueadora", "Cartografa", "Engenheira", "Parasita", "Oraculo",
]
WAYS = ["worth", "force", "monument", "knowledge", "economy", "territory"]
TERRAINS = {0: "Planicie", 1: "Cavernas", 2: "Ruinas"}
LEVELS = {0: "Iniciante", 1: "Intermediario", 2: "Avancado", 3: "Purista"}


def load_rows(path: Path):
    rows = []
    for p in sorted(path.glob("*.csv")) if path.is_dir() else [path]:
        with p.open(newline="", encoding="utf8") as f:
            for r in csv.DictReader(f):
                rows.append({k: int(v) for k, v in r.items()})
    return rows


def pct(num, den):
    return (100.0 * num / den) if den else 0.0


def summarize_subset(rows, label):
    n = len(rows)
    if n == 0:
        return
    turns = sorted(r["turns"] for r in rows)
    ways = Counter(r["way"] for r in rows)
    lim = sum(r["turns"] == r["limit"] for r in rows)
    home = sum(r["result"] == 1 for r in rows)
    away = sum(r["result"] == -1 for r in rows)
    draw = sum(r["result"] == 0 for r in rows)
    p50 = median(turns)
    p95 = turns[ceil(n * 0.95) - 1]
    print(f"=== {label} (n={n}) ===")
    print(f"  Turns: mean={mean(turns):.2f}  median={p50:.1f}  p95={p95}  at_limit={lim} ({pct(lim,n):.1f}%)")
    print(f"  Seats: home={home} ({pct(home,n):.1f}%)  away={away} ({pct(away,n):.1f}%)  draws={draw} ({pct(draw,n):.1f}%)")
    way_str = "  ".join(f"{w}={ways[i]}({pct(ways[i],n):.1f}%)" for i, w in enumerate(WAYS))
    print(f"  Ways:  {way_str}")


def detailed_report(rows, title):
    print(f"\n#################### {title} ####################")
    if not rows:
        print(f"error: no match rows found in '{title}' (empty directory or missing CSV files).", file=sys.stderr)
        return False
    summarize_subset(rows, "ALL")
    for sz in (12, 32, 64):
        summarize_subset([r for r in rows if r["size"] == sz], f"SIZE {sz}x{sz}")

    # Isolate Purist only (no difficulty bonuses)
    purist = [r for r in rows if r["level"] == 3]
    if purist:
        print("\n--- Purist Only (no difficulty bonuses) ---")
        summarize_subset(purist, "PURIST ALL")
        for sz in (12, 32, 64):
            summarize_subset([r for r in purist if r["size"] == sz], f"PURIST {sz}x{sz}")

    # Split Tuning (4xxx) vs Holdout (5xxx)
    tuning = [r for r in rows if 4000 <= r["seed"] < 5000]
    holdout = [r for r in rows if 5000 <= r["seed"] < 6000]
    if tuning and holdout:
        print("\n--- Tuning vs Holdout ---")
        summarize_subset(tuning, "TUNING (4xxx)")
        summarize_subset(holdout, "HOLDOUT (5xxx)")

    # Per-bot breakdown
    print("\n--- Per-Profile Win Rates & Victory Ways ---")
    print(f"{'Bot':<12} {'All%':>6} {'12%':>6} {'32%':>6} {'64%':>6} {'Pur%':>6} {'Hold%':>6}  "
          f"{'Wor':>4} {'For':>4} {'Mon':>4} {'Kno':>4} {'Eco':>4} {'Ter':>4}  {'StepErr':>7} {'Delib':>6} {'Hung/1k':>7} {'Wast/1k':>7} {'Stp/RT':>6}")
    for b in range(10):
        def win_rate(sub):
            plays = 0
            wins = 0
            for r in sub:
                if r["home"] == b:
                    plays += 1
                    wins += (r["result"] == 1)
                if r["away"] == b:
                    plays += 1
                    wins += (r["result"] == -1)
            return pct(wins, plays)

        way_wins = Counter()
        step_err = delib = hungry = waste = active = steps = 0
        for r in rows:
            for side, p in (("home", "a_"), ("away", "b_")):
                if r[side] == b:
                    if r["result"] == (1 if side == "home" else -1):
                        way_wins[r["way"]] += 1
                    step_err += r.get(p + "step_errors", 0)
                    delib += r.get(p + "deliberate", 0)
                    hungry += r.get(p + "hungry", 0)
                    waste += r.get(p + "waste", 0)
                    active += r.get(p + "active", 0)
                    steps += r.get(p + "steps", 0)
        print(f"{NAMES[b]:<12} {win_rate(rows):6.2f} {win_rate([r for r in rows if r['size']==12]):6.2f} "
              f"{win_rate([r for r in rows if r['size']==32]):6.2f} {win_rate([r for r in rows if r['size']==64]):6.2f} "
              f"{win_rate(purist):6.2f} {win_rate(holdout) if holdout else 0.0:6.2f}  "
              f"{way_wins[0]:4d} {way_wins[1]:4d} {way_wins[2]:4d} {way_wins[3]:4d} {way_wins[4]:4d} {way_wins[5]:4d}  "
              f"{step_err:7d} {delib:6d} {1000*hungry/active if active else 0:7.2f} "
              f"{1000*waste/active if active else 0:7.2f} {steps/active if active else 0:6.1f}")

    # Isolate factors: terrain, difficulty, pace, faults
    print("\n--- Factor Isolation (Limit% & Home%) ---")
    for label, key, mapping in [
        ("Terrain", "terrain", TERRAINS),
        ("Difficulty", "level", LEVELS),
        ("Pace", "pace", {1: "Calmo", 2: "Normal", 3: "Intenso"}),
        ("Faults", "faults", {0: "Off", 1: "On"}),
    ]:
        parts = []
        for k, name in mapping.items():
            sub = [r for r in rows if r[key] == k]
            if not sub:
                continue
            lim = pct(sum(r["turns"] == r["limit"] for r in sub), len(sub))
            hm = pct(sum(r["result"] == 1 for r in sub), len(sub))
            parts.append(f"{name}: lim={lim:.1f}% home={hm:.1f}% (n={len(sub)})")
        print(f"  {label:<10}: " + " | ".join(parts))

    # Overall resource/compute totals
    tot_active = sum(r["a_active"] + r["b_active"] for r in rows)
    tot_steps = sum(r["a_steps"] + r["b_steps"] for r in rows)
    tot_hungry = sum(r["a_hungry"] + r["b_hungry"] for r in rows)
    tot_waste = sum(r["a_waste"] + r["b_waste"] for r in rows)
    tot_blocked = sum(r.get("a_blocked", 0) + r.get("b_blocked", 0) for r in rows)
    tot_refused = sum(r.get("a_refused", 0) + r.get("b_refused", 0) for r in rows)
    tot_step_err = sum(r.get("a_step_errors", 0) + r.get("b_step_errors", 0) for r in rows)
    non_d_step_err = sum(
        (r.get("a_step_errors", 0) if r["home"] != 0 else 0) +
        (r.get("b_step_errors", 0) if r["away"] != 0 else 0)
        for r in rows
    )
    print(f"\n--- Compute & Economy ---")
    if tot_active > 0:
        print(f"  steps/rat-turn={tot_steps/tot_active:.2f}  hungry/1k={1000*tot_hungry/tot_active:.2f}  "
              f"waste/1k={1000*tot_waste/tot_active:.2f}  blocked+refused/1k={1000*(tot_blocked+tot_refused)/tot_active:.2f}")
    else:
        print("  steps/rat-turn=n/a (no active rat turns recorded)")
    print(f"  step_errors: total={tot_step_err}  non-Distraida={non_d_step_err}")
    return True


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("dirs", nargs="+", type=Path)
    args = ap.parse_args()
    ok = True
    for d in args.dirs:
        if not d.exists():
            print(f"error: path does not exist: {d}", file=sys.stderr)
            ok = False
            continue
        if not detailed_report(load_rows(d), str(d)):
            ok = False
    sys.exit(0 if ok else 1)
