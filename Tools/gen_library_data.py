#!/usr/bin/env python3
"""Generate Data/*.json deterministically.  Usage: python Tools/gen_library_data.py [--seed N] [--out Data]"""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from shelfwright import design, generator  # noqa: E402


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--seed", type=int, default=design.SEED_DEFAULT)
    ap.add_argument("--out", default=str(Path(__file__).resolve().parent.parent / "Data"))
    args = ap.parse_args()
    hashes = generator.write(args.out, args.seed)
    for name, h in sorted(hashes.items()):
        print(f"{h[:12]}  {name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
