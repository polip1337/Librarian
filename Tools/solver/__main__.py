"""CLI: python -m solver [--data Data] [--out docs/solver] [--playouts 1000] [--seed 1]  (run from Tools/)."""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

from . import pacing
from .checks import run_all
from .model import Model


def main(argv: list[str] | None = None) -> int:
    root = Path(__file__).resolve().parents[2]
    ap = argparse.ArgumentParser(prog="solver")
    ap.add_argument("--data", default=str(root / "Data"))
    ap.add_argument("--out", default=str(root / "docs" / "solver"))
    ap.add_argument("--playouts", type=int, default=1000)
    ap.add_argument("--seed", type=int, default=1)
    args = ap.parse_args(argv)

    m = Model.load(args.data)
    rep = run_all(m)
    rows = pacing.measure(m, args.playouts, args.seed)
    pacing.write_csv(rows, Path(args.out) / "pacing.csv")
    for f in pacing.failures(rows):
        rep.failures.append(f"[6 pacing] {f}")
    for r in rows:
        if r["kind"] == "spell_unlock":
            print(f"pacing {r['id']:<18} median {r['median']:>6.1f}  window [{r['target_min']}, {r['target_max']}]  {'ok' if r['pass'] else 'FAIL'}")
    if rep.ok:
        print(f"solver: all checks passed ({args.playouts} playouts); wrote {Path(args.out) / 'pacing.csv'}")
        return 0
    print("solver: FAILED", file=sys.stderr)
    for f in rep.failures:
        print("  " + f, file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
