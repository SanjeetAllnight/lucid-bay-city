"""Rebuild the offline LUCID exhibit from existing paired runs."""
import argparse
from pathlib import Path

from lucid.exhibit import build

ROOT = Path(__file__).resolve().parents[1]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runs", type=Path, default=ROOT / "outputs")
    parser.add_argument("--out", type=Path, default=ROOT / "index.html")
    args = parser.parse_args()
    build(args.runs, args.out)
