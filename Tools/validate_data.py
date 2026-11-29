#!/usr/bin/env python3
"""Validate Data/*.json against Tools/schemas and the hard count/structure asserts.

Usage: python Tools/validate_data.py [--data Data]   (exit code 1 on any failure)
"""
from __future__ import annotations

import argparse
import json
import sys
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

from shelfwright import design  # noqa: E402

FILES = ["sections", "series", "books", "rows", "zones", "bookcases", "gates", "connectors", "rewards", "layout_graph",
         "spells", "keys", "progression", "evaluation", "achievements", "catalogue_blurbs", "traps", "manifest"]


def load(data: Path, name: str):
    return json.loads((data / f"{name}.json").read_text(encoding="utf-8"))


def validate(data_dir: str | Path) -> list[str]:
    import jsonschema

    data = Path(data_dir)
    errors: list[str] = []
    docs: dict[str, object] = {}
    for name in FILES:
        path = data / f"{name}.json"
        if not path.exists():
            errors.append(f"missing {path}")
            continue
        docs[name] = load(data, name)
        schema = json.loads((HERE / "schemas" / f"{name}.schema.json").read_text(encoding="utf-8"))
        v = jsonschema.Draft202012Validator(schema)
        for e in sorted(v.iter_errors(docs[name]), key=lambda e: list(e.absolute_path))[:5]:
            errors.append(f"{name}.json {'/'.join(map(str, e.absolute_path))}: {e.message[:160]}")
    if errors:
        return errors

    sections, series, books, rows = docs["sections"], docs["series"], docs["books"], docs["rows"]
    zones, bookcases, rewards = docs["zones"], docs["bookcases"], docs["rewards"]

    def check(cond: bool, msg: str) -> None:
        if not cond:
            errors.append(msg)

    group = {s["id"]: s["group"] for s in sections}
    check(sum(1 for s in sections if s["group"] == "magic") == 14, "magic sections must be 14")
    check(sum(1 for s in sections if s["group"] == "society") == 17, "society sections must be 17")
    ser_group = Counter(group[s["section"]] for s in series)
    check(ser_group["magic"] == design.MAGIC_ROWS, f"magic series {ser_group['magic']} != {design.MAGIC_ROWS}")
    check(ser_group["society"] == design.SOCIETY_ROWS, f"society series {ser_group['society']} != {design.SOCIETY_ROWS}")
    vol = Counter()
    for s in series:
        vol[group[s["section"]]] += s["volumes"]
    check(vol["magic"] == design.MAGIC_BOOKS, f"magic volumes {vol['magic']} != {design.MAGIC_BOOKS}")
    check(vol["society"] == design.SOCIETY_BOOKS, f"society volumes {vol['society']} != {design.SOCIETY_BOOKS}")
    check(len(books) == design.TOTAL_BOOKS, f"books {len(books)} != {design.TOTAL_BOOKS}")
    check(len(rows) == design.TOTAL_ROWS, f"rows {len(rows)} != {design.TOTAL_ROWS}")
    check(len({b["id"] for b in books}) == len(books), "book ids are not unique")
    check(len({s["id"] for s in series}) == len(series), "series ids are not unique")
    check(len({s["title"] for s in series}) == len(series), "duplicate series titles")
    by_series: dict[str, list[int]] = {}
    for b in books:
        by_series.setdefault(b["series"], []).append(b["volume"])
    for s in series:
        check(sorted(by_series.get(s["id"], [])) == list(range(1, s["volumes"] + 1)), f"{s['id']}: volumes not contiguous 1..N")
    ser_by_id = {s["id"]: s for s in series}
    for r in rows:
        cap = sum(ser_by_id[x]["volumes"] for x in r["expected_series"])
        check(r["capacity"] == cap, f"row {r['id']}: capacity {r['capacity']} != volume count {cap}")
        check(ser_by_id[r["expected_series"][0]]["section"] == r["section"], f"row {r['id']}: series not in its section")
    sec_rows = Counter(r["section"] for r in rows)
    for s in sections:
        check(sec_rows[s["id"]] == s["rows"], f"section {s['id']}: {sec_rows[s['id']]} rows != declared {s['rows']}")
    bc_rows = Counter()
    for b in bookcases:
        bc_rows[b["section"]] += len(b["rows"])
        check(3 <= len(b["rows"]) <= 6, f"bookcase {b['id']} has {len(b['rows'])} rows")
    for s in sections:
        check(bc_rows[s["id"]] == s["rows"], f"section {s['id']}: bookcase rows {bc_rows[s['id']]} != section rows {s['rows']}")
    z_rows = Counter(r["zone"] for r in rows)
    check(sum(z["rows"] for z in zones) == design.TOTAL_ROWS, "zone rows must sum to 400")
    check(sum(z["rows"] for z in zones if z["group"] == "magic") == design.MAGIC_ROWS, "magic zone rows must sum to 172")
    check(sum(z["rows"] for z in zones if z["group"] == "society") == design.SOCIETY_ROWS, "society zone rows must sum to 228")
    for z in zones:
        check(z_rows[z["id"]] == z["rows"], f"zone {z['id']} rows mismatch")
    check(80 <= len(bookcases) <= 90, f"expected about 85 bookcases, got {len(bookcases)}")
    check(len(rewards) == design.KEYSTONE_COUNT, f"keystones {len(rewards)} != {design.KEYSTONE_COUNT}")
    kinds = Counter(r["kind"] for r in rewards)
    check(kinds["minor"] == 4 and kinds["spell_unlock"] == 5 and kinds["spell_rank"] == 15 and kinds["utility"] == 2,
          f"keystone mix must be 4/5/15/2, got {dict(kinds)}")
    bc_ids = {b["id"] for b in bookcases}
    for r in rewards:
        check(r["bookcase"] in bc_ids, f"reward {r['id']} names missing bookcase")
    check(len({r["bookcase"] for r in rewards}) == len(rewards), "two rewards share a bookcase")
    for z in zones:
        zone_books = sum(1 for b in books if b["home_zone"] == z["id"])
        zone_series = sum(ser_by_id[r["expected_series"][0]]["volumes"] for r in rows if r["zone"] == z["id"])
        check(zone_books == zone_series, f"zone {z['id']} home books {zone_books} != row capacities {zone_series}")
    return errors


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", default=str(HERE.parent / "Data"))
    args = ap.parse_args()
    errors = validate(args.data)
    if errors:
        print("validate_data: FAILED", file=sys.stderr)
        for e in errors:
            print("  " + e, file=sys.stderr)
        return 1
    print("validate_data: OK (schemas + count/structure asserts)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
