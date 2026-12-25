#!/usr/bin/env python3
"""Prints `cmake=<version>` and `name=<artifact version>` for GitHub Actions.

The version lives in CMakeLists.txt (project(RatOS VERSION x.y.z)).  With a
release tag the tag must match it, or the run fails: vX.Y.Z, or a version
that comes before it, vX.Y.Z-beta.N or vX.Y.Z-rc.N.  Without a tag the
artifact name gets the short commit so builds are never mistaken for
releases."""""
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
    if not re.fullmatch(rf"v{re.escape(cmake)}(-(beta|rc)\.[1-9][0-9]*)?", tag):
        sys.exit(f"ci_version.py: tag {tag} does not match CMake version {cmake}: "
                 f"use v{cmake}, v{cmake}-beta.N or v{cmake}-rc.N, or bump project(RatOS VERSION ...) first")
    name = tag[1:]
else:
    name = cmake + "-dev." + os.environ.get("GITHUB_SHA", "local")[:7]
print(f"cmake={cmake}")
print(f"name={name}")
