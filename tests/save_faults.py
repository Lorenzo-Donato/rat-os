"""Exercise production I/O with isolated writers and fresh readers."""
from pathlib import Path
import subprocess
import sys
import tempfile

probe = Path(sys.argv[1]).resolve()
OLD = "name=Old\ncreated=1\n"
NEW = "name=New\ncreated=2\n"


def run(step, arg, expected=0):
    result = subprocess.run([probe, step, arg], cwd=root, capture_output=True, text=True)
    if result.returncode != expected:
        raise RuntimeError((step, arg, result.returncode, result.stderr))
    return result.stdout


def check(expected):
    actual = run("read", "save.ini", 0 if expected else 1)
    if actual != expected:
        raise RuntimeError((initial, fault, expected, actual))


cuts = ("partial", "written", "rotated", "published")
errors = ("open", "short", "sync", "close", "rotate", "publish")
for initial in ("empty", "normal", "backup", "temporary", "corrupt", "stale"):
    for fault in errors + cuts:
        if fault in ("rotate", "rotated") and initial not in ("normal", "corrupt", "stale"):
            continue
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            save = root / "save.ini"
            run("ok", NEW)
            new = run("read", save)
            run("ok", OLD)
            old = run("read", save)
            backup = root / "save.ini.bak"
            backup.unlink()
            if initial == "empty":
                save.unlink()
                old = ""
            elif initial == "temporary":
                save.rename(root / "save.ini.tmp")
            elif initial in ("backup", "corrupt", "stale"):
                save.rename(backup)
                if initial != "backup":
                    save.write_bytes(b"#sealed\nbad")
                if initial == "stale":
                    (root / "save.ini.tmp").write_bytes(b"#sealed\nincomplete")
            check(old)
            run(fault, NEW, 77 if fault in cuts else 1)
            only_new = (initial == "empty" and fault == "written") or (
                initial in ("corrupt", "stale") and fault in ("rotated", "publish"))
            check(new if fault == "published" or only_new else old)
            run("ok", NEW)
            check(new)

if sys.platform.startswith("linux") and Path("/dev/full").exists():
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        run("ok", OLD)
        old = run("read", "save.ini")
        (root / "save.ini.tmp").symlink_to("/dev/full")
        (root / "save.ini.new").symlink_to("/dev/full")
        run("ok", NEW, 1)
        check(old)
