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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("players", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--jobs", type=int, default=2)
    profile = parser.add_mutually_exclusive_group()
    profile.add_argument("--beta", action="store_true", help="2400 games with ten profiles at all three sizes")
    profile.add_argument("--frontier", action="store_true", help="800 games with ten rivals and two held-out seeds")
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

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        list(pool.map(run, beta() if args.beta else frontier() if args.frontier else matrix()))


if __name__ == "__main__":
    main()
