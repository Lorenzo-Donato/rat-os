"""Compare the generated programs with a native C17 compiler."""
import argparse
from pathlib import Path
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("generator", type=Path)
    parser.add_argument("compiler")
    parser.add_argument("--seed", type=int, default=311)
    parser.add_argument("--count", type=int, default=256)
    args = parser.parse_args()
    if not 1 <= args.count <= 4096 or not 0 <= args.seed <= 2**32 - args.count:
        parser.error("use 1..4096 cases within the 32-bit seed range")
    with tempfile.TemporaryDirectory() as temp:
        source = Path(temp) / "cases.c"
        binary = Path(temp) / "cases.exe"
        vm = subprocess.check_output([args.generator.resolve(), str(args.count),
                                      str(args.seed), source]).splitlines()
        subprocess.run([args.compiler, "-std=c17", "-O1", source, "-o", binary], check=True)
        native = subprocess.check_output([binary]).splitlines()
        if len(vm) != args.count or len(native) != args.count:
            raise SystemExit("incomplete output")
        for seed, (a, b) in enumerate(zip(vm, native), args.seed):
            if a != b:
                raise SystemExit(f"seed {seed}, RatVM {a!r}, {args.compiler} {b!r}")
        print(f"{len(vm)} cases matched {args.compiler} from seed {args.seed}")


if __name__ == "__main__":
    main()
