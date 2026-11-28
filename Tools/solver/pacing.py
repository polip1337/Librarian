"""Pacing metric: median total rows completed when each upgrade is granted (D7)."""
from __future__ import annotations

import csv
import statistics
from pathlib import Path
from typing import Any

from .model import Model
from .sim import run_many


def _pct(vals: list[int], p: float) -> float:
    v = sorted(vals)
    return float(v[min(len(v) - 1, int(p * len(v)))])


def measure(m: Model, playouts: int = 1000, seed: int = 1) -> list[dict[str, Any]]:
    runs = run_many(m, playouts, seed, "random")
    rows: list[dict[str, Any]] = []
    spell_unlock = {rw["spell"]: rw["id"] for rw in m.rewards if rw["kind"] == "spell_unlock"}

    def collect(key: str) -> list[int]:
        return [r.events[key] for r in runs if key in r.events]

    for sp, spec in m.spells.items():
        rid = spell_unlock.get(sp)
        vals = collect(f"reward:{rid}") if rid else []
        lo, hi = spec["pacing_target_rows"]["min"], spec["pacing_target_rows"]["max"]
        med = statistics.median(vals) if len(vals) == len(runs) else float("nan")
        ok = lo <= med <= hi
        rows.append({"kind": "spell_unlock", "id": f"{sp}_L1", "reward": rid or "", "median": med, "p10": _pct(vals, .1) if vals else "",
                     "p90": _pct(vals, .9) if vals else "", "earliest": min(vals) if vals else "", "target_min": lo, "target_max": hi,
                     "pass": ok, "granted_in_runs": len(vals)})
    for rw in m.rewards:
        if rw["kind"] == "spell_unlock":
            continue
        vals = collect(f"reward:{rw['id']}")
        rows.append({"kind": rw["kind"], "id": rw["id"], "reward": rw["id"], "median": statistics.median(vals) if vals else float("nan"),
                     "p10": _pct(vals, .1) if vals else "", "p90": _pct(vals, .9) if vals else "", "earliest": min(vals) if vals else "",
                     "target_min": "", "target_max": "", "pass": len(vals) == len(runs), "granted_in_runs": len(vals)})
    for z in m.zones:
        vals = collect(f"zone:{z}")
        rows.append({"kind": "zone_open", "id": z, "reward": "", "median": statistics.median(vals) if vals else float("nan"),
                     "p10": _pct(vals, .1) if vals else "", "p90": _pct(vals, .9) if vals else "", "earliest": min(vals) if vals else "",
                     "target_min": "", "target_max": "", "pass": len(vals) == len(runs), "granted_in_runs": len(vals)})
    return rows


def write_csv(rows: list[dict[str, Any]], path: str | Path) -> None:
    p = Path(path)
    p.parent.mkdir(parents=True, exist_ok=True)
    cols = ["kind", "id", "reward", "median", "p10", "p90", "earliest", "target_min", "target_max", "pass", "granted_in_runs"]
    with p.open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=cols, lineterminator="\n")
        w.writeheader()
        for r in rows:
            w.writerow({k: (f"{v:.1f}" if isinstance(v, float) else v) for k, v in r.items()})


def failures(rows: list[dict[str, Any]]) -> list[str]:
    return [f"pacing: {r['id']} median {r['median']} outside [{r['target_min']}, {r['target_max']}]"
            for r in rows if r["kind"] == "spell_unlock" and not r["pass"]] + \
           [f"pacing: {r['id']} granted in only {r['granted_in_runs']} runs" for r in rows if r["kind"] != "spell_unlock" and not r["pass"]]
