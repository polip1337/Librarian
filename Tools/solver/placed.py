"""Check the placed greybox graph. Run from Tools/: python -m solver.placed

Default input is Data/layout_graph.json (the "placement" object). A file that already
is a placement export (zones, bookcases, rows, connectors at the top) is accepted too.
Does not touch pacing or docs/solver/pacing.csv.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

REQUIRED_KINDS = (
    "arch",
    "door",
    "stairs",
    "lift",
    "secret_door",
    "ladder",
    "spiral",
    "ledge",
    "bridge",
    "chute",
    "waystone",
)
REQUIRED_LEVELS = (-1, 0, 1, 2, 3)
WALK_ABILITIES = frozenset({"high_jump", "sprint"})


def _load_json(path: Path) -> Any:
    return json.loads(path.read_text(encoding="utf-8"))


def load_placement(path: Path) -> dict[str, Any]:
    data = _load_json(path)
    if isinstance(data, dict) and "placement" in data:
        placed = data["placement"]
    else:
        placed = data
    if not isinstance(placed, dict):
        raise ValueError(f"{path} has no placement object")
    return placed


def _aabb_overlap(a: dict[str, list[float]], b: dict[str, list[float]]) -> bool:
    for axis in range(3):
        if a["max"][axis] <= b["min"][axis] or b["max"][axis] <= a["min"][axis]:
            return False
    return True


def _inside(point: list[float], box: dict[str, list[float]]) -> bool:
    return all(box["min"][axis] <= point[axis] <= box["max"][axis] for axis in range(3))


def _player_edges(connectors: list[dict[str, Any]], blocked_requires: set[str]) -> list[tuple[str, str]]:
    """Walk edges. Books-only and fast-travel connectors are never edges. requires is an edge only when not blocked."""
    edges: list[tuple[str, str]] = []
    for connector in connectors:
        if connector.get("books_only") or connector.get("fast_travel"):
            continue
        source = connector["from"]
        dest = connector["to"]
        if source == "*" or dest == "*":
            continue
        requires = connector.get("requires")
        if requires and requires in blocked_requires:
            continue
        edges.append((source, dest))
        if not connector.get("one_way") and source != dest:
            edges.append((dest, source))
    return edges


def _reach(start: str, edges: list[tuple[str, str]], zones: set[str]) -> set[str]:
    adj: dict[str, list[str]] = {}
    for source, dest in edges:
        adj.setdefault(source, []).append(dest)
    seen = {start}
    stack = [start]
    while stack:
        zone = stack.pop()
        for nxt in adj.get(zone, []):
            if nxt in zones and nxt not in seen:
                seen.add(nxt)
                stack.append(nxt)
    return seen


def _dirs(connector: dict[str, Any]) -> list[tuple[str, str]]:
    source, dest = connector["from"], connector["to"]
    if source == "*" or dest == "*":
        return []
    pairs = [(source, dest)]
    if not connector.get("one_way") and source != dest:
        pairs.append((dest, source))
    return pairs


def check_placement(placement: dict[str, Any], data_dir: Path) -> list[str]:
    """Return a list of failures. Empty means the placed graph is acceptable."""
    errors: list[str] = []

    def fail(msg: str) -> None:
        errors.append(msg)

    zones = placement.get("zones") or []
    bookcases = placement.get("bookcases") or []
    rows = placement.get("rows") or []
    connectors = placement.get("connectors") or []
    if len(zones) != 10:
        fail(f"expected 10 zones, found {len(zones)}")
    if len(bookcases) != 85:
        fail(f"expected 85 bookcases, found {len(bookcases)}")
    if len(rows) != 400:
        fail(f"expected 400 rows, found {len(rows)}")

    levels: set[int] = set()
    boxes: dict[str, dict[str, list[float]]] = {}
    zone_ids: list[str] = []
    for zone in zones:
        zone_ids.append(zone["id"])
        levels.update(int(level) for level in zone.get("levels", []))
        boxes[zone["id"]] = zone["aabb"]
    missing_levels = [level for level in REQUIRED_LEVELS if level not in levels]
    if missing_levels:
        fail(f"levels used are missing {missing_levels}")
    if "Z1" not in boxes or "Z6" not in boxes:
        fail("Z1 and Z6 must both exist")
    elif _aabb_overlap(boxes["Z1"], boxes["Z6"]):
        fail("Z1 and Z6 AABBs overlap")

    ids = list(boxes)
    for i, left in enumerate(ids):
        for right in ids[i + 1:]:
            if _aabb_overlap(boxes[left], boxes[right]):
                fail(f"zone AABBs overlap: {left} and {right}")

    rows_file = _load_json(data_dir / "rows.json")
    expected_rows = {row["id"]: row for row in rows_file}
    seen_rows: set[str] = set()
    for row in rows:
        row_id = row["id"]
        if row_id in seen_rows:
            fail(f"row {row_id} is placed more than once")
        seen_rows.add(row_id)
        expected = expected_rows.get(row_id)
        if expected is None:
            fail(f"placed row {row_id} is not in rows.json")
            continue
        if row.get("zone") != expected["zone"]:
            fail(f"row {row_id} zone {row.get('zone')} != rows.json {expected['zone']}")
        box = boxes.get(row.get("zone"))
        if box is None:
            fail(f"row {row_id} is in unknown zone {row.get('zone')}")
        elif not _inside(row["position"], box):
            fail(f"row {row_id} is outside its zone AABB")
    missing_rows = sorted(set(expected_rows) - seen_rows)
    if missing_rows:
        fail(f"{len(missing_rows)} rows.json ids are not placed (first {missing_rows[:4]})")

    connectors_file = _load_json(data_dir / "connectors.json")
    expected_connectors = {connector["id"]: connector for connector in connectors_file}
    seen_connectors: set[str] = set()
    kinds: set[str] = set()
    books_only = 0
    fast_travel = 0
    for connector in connectors:
        connector_id = connector["id"]
        seen_connectors.add(connector_id)
        kinds.add(connector["kind"])
        if connector.get("books_only"):
            books_only += 1
        if connector.get("fast_travel"):
            fast_travel += 1
        expected = expected_connectors.get(connector_id)
        if expected is None:
            fail(f"placed connector {connector_id} is not in connectors.json")
            continue
        for field in ("from", "to", "kind"):
            if connector.get(field) != expected.get(field):
                fail(f"connector {connector_id} {field} {connector.get(field)!r} != {expected.get(field)!r}")
    missing_connectors = sorted(set(expected_connectors) - seen_connectors)
    if missing_connectors:
        fail(f"connectors missing from the placement: {missing_connectors}")
    missing_kinds = [kind for kind in REQUIRED_KINDS if kind not in kinds]
    if missing_kinds:
        fail(f"connector kinds missing: {missing_kinds}")
    if books_only < 1:
        fail("books-only chutes are not present")
    if fast_travel < 1:
        fail("fast-travel waystone is not present")

    zone_set = set(zone_ids)
    start = "Z1" if "Z1" in zone_set else (zone_ids[0] if zone_ids else "")
    full_edges = _player_edges(connectors, blocked_requires=set())
    # high_jump is not granted. sprint is granted, and nothing else is blocked:
    # a connector whose requires is high_jump is not a walk; other requires (sprint) stay open.
    no_jump_edges = _player_edges(connectors, blocked_requires={"high_jump"})
    # Confirm books-only and fast-travel never became walk edges.
    walk_pairs = set(full_edges)
    for connector in connectors:
        if connector.get("books_only") or connector.get("fast_travel"):
            for pair in _dirs(connector):
                if pair in walk_pairs:
                    fail(f"{connector['id']} ({connector['kind']}) was used as a player walk edge")

    reached = _reach(start, full_edges, zone_set)
    missing_reach = sorted(zone_set - reached)
    if missing_reach:
        fail(f"unreachable even with high_jump and sprint: {missing_reach}")

    reached_no_jump = _reach(start, no_jump_edges, zone_set)
    # A zone may be missing here only when every walk into it from the reached set needs high_jump.
    # Z5 staying reachable (other stairs) is success, not a failure.
    for zone in sorted(zone_set - reached_no_jump):
        opened_without_jump = False
        for connector in connectors:
            if connector.get("books_only") or connector.get("fast_travel"):
                continue
            if connector.get("requires") == "high_jump":
                continue
            for source, dest in _dirs(connector):
                if dest == zone and source in reached_no_jump and source != zone:
                    opened_without_jump = True
        if opened_without_jump:
            fail(f"{zone} is unreachable without high_jump but a walk that does not need it exists")

    return errors


def main(argv: list[str] | None = None) -> int:
    root = Path(__file__).resolve().parents[2]
    parser = argparse.ArgumentParser(prog="solver.placed")
    parser.add_argument("--graph", default=str(root / "Data" / "layout_graph.json"))
    parser.add_argument("--data", default=str(root / "Data"))
    args = parser.parse_args(argv)
    graph = Path(args.graph)
    data = Path(args.data)
    try:
        placement = load_placement(graph)
    except (OSError, ValueError, json.JSONDecodeError) as exc:
        print(f"placed: FAILED ({exc})", file=sys.stderr)
        return 1
    errors = check_placement(placement, data)
    zones = placement.get("zones") or []
    rows = placement.get("rows") or []
    connectors = placement.get("connectors") or []
    kinds = sorted({connector["kind"] for connector in connectors})
    books_only = sum(1 for connector in connectors if connector.get("books_only"))
    fast_travel = sum(1 for connector in connectors if connector.get("fast_travel"))
    print(
        f"placed: zones={len(zones)} rows={len(rows)} connectors={len(connectors)} "
        f"kinds={len(kinds)} books_only={books_only} fast_travel={fast_travel}"
    )
    if errors:
        print("placed: FAILED", file=sys.stderr)
        for error in errors:
            print("  " + error, file=sys.stderr)
        return 1
    print("placed: OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
