#!/usr/bin/env python3
"""Prints `cmake=<version>` and `name=<artifact version>` for GitHub Actions.

The version lives in CMakeLists.txt (project(RatOS VERSION x.y.z)).  With a
release tag (vX.Y.Z) the tag must match it, or the run fails.  Without a
tag the artifact name gets the short commit so builds are never mistaken
for releases."""
import os
import re
import sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
text = open(os.path.join(root, "CMakeLists.txt"), encoding="utf-8").read()
m = re.search(r"project\(RatOS\s+VERSION\s+(\d+\.\d+\.\d+)", text)
if not m:
    sys.exit("ci_version.py: no project(RatOS VERSION x.y.z) in CMakeLists.txt")
cmake = m.group(1)
tag = sys.argv[1] if len(sys.argv) > 1 else ""
if tag:
    if tag != "v" + cmake:
        sys.exit(f"ci_version.py: tag {tag} does not match CMake version {cmake}; "
                 f"bump project(RatOS VERSION ...) first")
    name = cmake
else:
    name = cmake + "-dev." + os.environ.get("GITHUB_SHA", "local")[:7]
print(f"cmake={cmake}")
print(f"name={name}")
