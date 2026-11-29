"""Placement counts, connector kinds, AABB separation and the placed-graph checker."""
from __future__ import annotations

import json

REQUIRED_KINDS = {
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
}


def _placement(data_dir):
    graph = json.loads((data_dir / "layout_graph.json").read_text(encoding="utf-8"))
    return graph["placement"]


def _overlap_xy(a, b) -> bool:
    for axis in range(2):
        if a["max"][axis] <= b["min"][axis] or b["max"][axis] <= a["min"][axis]:
            return False
    return True


def test_placement_counts_and_kinds(data_dir):
    placed = _placement(data_dir)
    assert len(placed["zones"]) == 10
    assert len(placed["bookcases"]) == 85
    assert len(placed["rows"]) == 400
    assert {connector["kind"] for connector in placed["connectors"]} >= REQUIRED_KINDS
    assert [plaque["zone"] for plaque in placed["plaques"]] == [f"Z{i}" for i in range(1, 11)]
    levels = {level for zone in placed["zones"] for level in zone["levels"]}
    assert levels >= {-1, 0, 1, 2, 3}


def test_zone_aabbs_do_not_overlap(data_dir):
    placed = _placement(data_dir)
    boxes = {zone["id"]: zone["aabb"] for zone in placed["zones"]}
    assert "Z1" in boxes and "Z6" in boxes
    ids = list(boxes)
    for index, left in enumerate(ids):
        for right in ids[index + 1:]:
            a, b = boxes[left], boxes[right]
            separated = any(
                a["max"][axis] <= b["min"][axis] or b["max"][axis] <= a["min"][axis] for axis in range(3)
            )
            assert separated, f"{left} overlaps {right}"
            # Z1 and Z6 share XY by design (mezzanine). Every other pair stays apart in XY too.
            if {left, right} == {"Z1", "Z6"}:
                continue
            assert not _overlap_xy(a, b), f"{left} overlaps {right} in XY"


def test_rows_inside_zone_and_z5_without_ledge(data_dir):
    from solver.placed import _player_edges, _reach, check_placement

    placed = _placement(data_dir)
    errors = check_placement(placed, data_dir)
    assert errors == []
    zones = {zone["id"] for zone in placed["zones"]}
    reached = _reach("Z1", _player_edges(placed["connectors"], blocked_requires={"high_jump"}), zones)
    assert "Z5" in reached


def test_placed_cli():
    from solver.placed import main

    assert main([]) == 0
