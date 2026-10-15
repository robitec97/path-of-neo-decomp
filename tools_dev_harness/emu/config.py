"""Configuration tables in config/.

A table `config/NAME.tsv` may be extended by any number of files in
`config/NAME.d/*.tsv` with the same columns. Work on one translation unit
keeps its entries in its own file there (e.g. config/names.manual.d/SX3Player.tsv),
so parallel work never edits the same file.
"""
import fcntl
import glob
import re
import os
from contextlib import contextmanager


def paths(root, name):
    stem = os.path.splitext(name)[0]
    out = [os.path.join(root, "config", name)]
    out += sorted(f for f in glob.glob(os.path.join(root, "config", stem + ".d", "*.tsv"))
                  if not re.search(r" \d+$", os.path.splitext(os.path.basename(f))[0]))  # iCloud conflict copies
    return [p for p in out if os.path.exists(p)]


def lines(root, name):
    """Every line of the table and its extensions."""
    for p in paths(root, name):
        with open(p) as f:
            yield from f


def rows(root, name):
    """Data rows (no comments, no header) split on tabs."""
    for line in lines(root, name):
        if line.strip() and not line.startswith(("#", "address", "symbol")):
            yield line.rstrip("\n").split("\t")


@contextmanager
def locked(root, what="build"):
    """Exclusive lock (build/.NAME.lock) around shared read-modify-write steps."""
    os.makedirs(os.path.join(root, "build"), exist_ok=True)
    with open(os.path.join(root, "build", f".{what}.lock"), "w") as f:
        fcntl.flock(f, fcntl.LOCK_EX)
        try:
            yield
        finally:
            fcntl.flock(f, fcntl.LOCK_UN)
