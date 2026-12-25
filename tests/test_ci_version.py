"""Which release tags scripts/ci_version.py takes, and the names it gives."""
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
CMAKE = re.search(r"project\(RatOS\s+VERSION\s+([\d.]+)", (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")).group(1)


def name_of(tag):
    """The artifact version for that tag; None if the tag is refused."""
    run = subprocess.run([sys.executable, "-B", ROOT / "scripts/ci_version.py", tag], capture_output=True, text=True,
                         env={**os.environ, "GITHUB_SHA": "0123456789abcdef"})
    if run.returncode != 0:
        return None
    lines = dict(line.split("=", 1) for line in run.stdout.splitlines())
    return lines["name"] if lines["cmake"] == CMAKE else None


EXPECTED = {
    "": f"{CMAKE}-dev.0123456",
    f"v{CMAKE}": CMAKE,
    f"v{CMAKE}-beta.3": f"{CMAKE}-beta.3",
    f"v{CMAKE}-rc.12": f"{CMAKE}-rc.12",
    CMAKE: None,
    "v99.0.0": None,
    "v99.0.0-beta.1": None,
    f"v{CMAKE}-beta": None,
    f"v{CMAKE}-beta.0": None,
    f"v{CMAKE}-beta.3.1": None,
    f"v{CMAKE}-test.1": None,
    f"v{CMAKE}.1": None,
}

wrong = {tag: name_of(tag) for tag, name in EXPECTED.items() if name_of(tag) != name}
for tag, name in wrong.items():
    print(f"ci_version: tag {tag!r} gave {name}, expected {EXPECTED[tag]}")
print(f"ci_version: {len(EXPECTED)} tags, {len(wrong)} problems")
sys.exit(1 if wrong else 0)
