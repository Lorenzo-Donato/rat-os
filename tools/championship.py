"""Reproduce the paired 1,024-game free-mode benchmark."""
import argparse
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path


def matrix():
    # level, size, terrain, seed count, profiles, pace, first seed, faults
    for seed in range(1, 49, 4):
        yield 1, 12, 0, 4, 4, 2, seed, 0
    for i, (terrain, pace) in enumerate([(0, 0), (1, 2), (2, 3), (0, 2)]):
        yield 3, 12, terrain, 2, 4, pace, 51 + 2*i, 0
    for i, (level, size, terrain, pace, faults) in enumerate([
        (0, 12, 1, 1, 1), (2, 12, 2, 3, 1), (1, 32, 0, 2, 0), (1, 32, 1, 2, 1),
        (2, 32, 2, 3, 0), (3, 32, 0, 0, 0), (3, 64, 1, 2, 0), (1, 64, 2, 3, 1)
    ]):
        yield level, size, terrain, 1, 4, pace, 70 + i, faults


def frontier():
    # Original comparisons from #33, then independent ruins and plains.
    for size in (32, 64):
        for terrain, seed, faults in [(0, 210, 0), (1, 211, 1), (2, 1997, 1), (0, 2081, 0)]:
            yield 3, size, terrain, 1, 10, 2, seed, faults


def beta():
    # Ten profiles in both seats. Hold out the last two seeds at each size.
    for size in (12, 32, 64):
        for level, terrain, seed, faults in [(3, 0, 210, 0), (3, 1, 211, 1), (3, 2, 1997, 1),
                                             (3, 0, 2081, 0), (0, 1, 3111, 0), (2, 2, 3112, 1),
                                             (1, 0, 3113, 0), (3, 2, 3114, 1)]:
            yield level, size, terrain, 1, 10, 2, seed, faults


def campaign_tuning():
    # 72 independent configs (7,200 games, 2,400 per size) isolating size,
    # terrain (0..2), difficulty (0..3), pace (1..3) and faults (0..1).
    # Half are Purist (level 3) to isolate pure map/rule/AI balance cleanly.
    specs = [
        # 12 Purist configs covering all terrains x paces x faults
        (3, 0, 2, 0), (3, 1, 2, 0), (3, 2, 2, 0),
        (3, 0, 2, 1), (3, 1, 2, 1), (3, 2, 2, 1),
        (3, 0, 1, 0), (3, 1, 3, 0), (3, 2, 1, 1),
        (3, 0, 3, 1), (3, 1, 1, 0), (3, 2, 3, 1),
        # 12 non-Purist configs across difficulties 0, 1, 2 x terrains x paces x faults
        (0, 0, 2, 0), (0, 1, 2, 1), (0, 2, 1, 0), (0, 0, 3, 1),
        (1, 0, 2, 0), (1, 1, 2, 0), (1, 2, 2, 1), (1, 1, 3, 1),
        (2, 0, 2, 1), (2, 1, 1, 0), (2, 2, 2, 0), (2, 2, 3, 1),
    ]
    for s_idx, size in enumerate((12, 32, 64)):
        base_seed = 4101 + s_idx * 100
        for i, (level, terrain, pace, faults) in enumerate(specs):
            yield level, size, terrain, 1, 10, pace, base_seed + i, faults


def campaign_holdout():
    # 36 unseen validation configs (3,600 games, 1,200 per size).
    specs = [
        (3, 0, 2, 0), (3, 1, 2, 1), (3, 2, 2, 0),
        (3, 0, 1, 1), (3, 1, 3, 0), (3, 2, 3, 1),
        (0, 1, 2, 0), (0, 2, 2, 1),
        (1, 0, 2, 1), (1, 2, 1, 0),
        (2, 0, 3, 0), (2, 1, 2, 1),
    ]
    for s_idx, size in enumerate((12, 32, 64)):
        base_seed = 5101 + s_idx * 100
        for i, (level, terrain, pace, faults) in enumerate(specs):
            yield level, size, terrain, 1, 10, pace, base_seed + i, faults


def campaign():
    yield from campaign_tuning()
    yield from campaign_holdout()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("players", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--jobs", type=int, default=2)
    profile = parser.add_mutually_exclusive_group()
    profile.add_argument("--beta", action="store_true", help="2400 games with ten profiles at all three sizes")
    profile.add_argument("--frontier", action="store_true", help="800 games with ten rivals and two held-out seeds")
    profile.add_argument("--tuning", action="store_true", help="7200 tuning games with ten profiles at all three sizes")
    profile.add_argument("--holdout", action="store_true", help="3600 held-out validation games at all three sizes")
    profile.add_argument("--campaign", action="store_true", help="10800 full campaign games (7200 tuning + 3600 holdout)")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("jobs must be positive")
    args.output.mkdir(parents=True, exist_ok=False)

    def run(job):
        params = list(map(str, job))
        target = args.output / ("_".join(params) + ".csv")
        partial = target.with_suffix(".tmp")
        with partial.open("w") as dest:
            subprocess.run([args.binary.resolve(), "csv", *params[:4], args.players, *params[4:]],
                           stdout=dest, check=True)
        partial.rename(target)

    jobs = (campaign() if args.campaign
            else campaign_tuning() if args.tuning
            else campaign_holdout() if args.holdout
            else beta() if args.beta
            else frontier() if args.frontier
            else matrix())
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        list(pool.map(run, jobs))


if __name__ == "__main__":
    main()
