"""Deterministic greybox coordinates for the library. All distances are centimetres.

The generator stores the returned dict as layout_graph.json["placement"]. Nothing in
here is typed per bookcase: every position comes from the constants and the grid.

Constants:
- FloorToFloor: 450. A zone's anchor Z is min(levels) * FloorToFloor. Each level in
  the zone's levels list is another floor at level * FloorToFloor.
- Anchors (x, y) are the lowest floor of the zone. Zones are separated in XY except
  Z6, which sits on Z1's anchor at level 1 (the mezzanine over the foyer).
- Bookcases of one zone form a grid on the lowest floor only. Pitch is 380, the
  first case sits margin 200 from the anchor, and cases follow bookcases.json order.
- Rows of a bookcase run along local +Y, 70 apart, on a shelf 90 above that floor.
- A zone AABB is every row of that zone, plus the zone anchor, expanded by 50.
  The anchor is included so the floor slab covers the foyer player start. Z1 and Z6
  share XY and stay apart in Z.
"""
from __future__ import annotations

import math
from typing import Any

FLOOR_TO_FLOOR = 450
BOOKCASE_PITCH = 380
MARGIN = 200
ROW_SPACING = 70
SHELF_HEIGHT = 90
AABB_PADDING = 50

# Lowest-floor XY. Levels come from zones.json; Z is min(levels) * FLOOR_TO_FLOOR.
ANCHORS_XY: dict[str, tuple[int, int]] = {
    "Z1": (0, 0),
    "Z2": (5200, 0),
    "Z3": (-5200, 0),
    "Z4": (0, -5200),
    "Z5": (5200, -5200),
    "Z6": (0, 0),
    "Z7": (-5200, 5200),
    "Z8": (5200, 6400),
    "Z9": (5200, 5200),
    "Z10": (0, -7800),
}

# Foyer waystone and the plaque grid. One formula for every plaque, not a per-zone list.
WAYSTONE_OFFSET = (400, 400, 90)
PLAQUE_COLUMNS = 5
PLAQUE_PITCH_X = 180
PLAQUE_PITCH_Z = 45
PLAQUE_HEIGHT = 150
PLAQUE_INSET_X = 80

FLAG_KEYS = (
    "one_way",
    "books_only",
    "internal",
    "shortcut",
    "fast_travel",
    "carry_limited",
    "requires",
    "opens_when",
)


def _columns(count: int) -> int:
    return max(1, math.ceil(math.sqrt(count)))


def _zone_number(zone_id: str) -> int:
    return int(zone_id[1:])


def _aabb(points: list[tuple[int, int, int]]) -> dict[str, list[int]]:
    pad = AABB_PADDING
    return {
        "min": [min(p[i] for p in points) - pad for i in range(3)],
        "max": [max(p[i] for p in points) + pad for i in range(3)],
    }


def _midpoint(a: tuple[int, int, int], b: tuple[int, int, int]) -> list[int]:
    return [(a[i] + b[i]) // 2 for i in range(3)]


def place(files: dict[str, Any]) -> dict[str, Any]:
    """Return the placement dict for layout_graph.json."""
    zones_in = files["zones.json"]
    bookcases_in = files["bookcases.json"]
    rows_in = files["rows.json"]
    connectors_in = files["connectors.json"]

    by_zone: dict[str, list[dict[str, Any]]] = {}
    for bookcase in bookcases_in:
        by_zone.setdefault(bookcase["zone"], []).append(bookcase)
    rows_by_id = {row["id"]: row for row in rows_in}

    zone_records: list[dict[str, Any]] = []
    bookcase_records: list[dict[str, Any]] = []
    row_records: list[dict[str, Any]] = []
    anchors: dict[str, tuple[int, int, int]] = {}

    for zone in zones_in:
        zone_id = zone["id"]
        if zone_id not in ANCHORS_XY:
            raise ValueError(f"layout has no anchor for {zone_id}")
        levels = [int(level) for level in zone["levels"]]
        if not levels:
            raise ValueError(f"{zone_id} has no levels")
        ax, ay = ANCHORS_XY[zone_id]
        az = min(levels) * FLOOR_TO_FLOOR
        anchors[zone_id] = (ax, ay, az)
        floors = [level * FLOOR_TO_FLOOR for level in levels]

        cases = by_zone.get(zone_id, [])
        columns = _columns(len(cases))
        points: list[tuple[int, int, int]] = [(ax, ay, az)]
        for index, bookcase in enumerate(cases):
            column = index % columns
            line = index // columns
            origin = (
                ax + MARGIN + column * BOOKCASE_PITCH,
                ay + MARGIN + line * BOOKCASE_PITCH,
                az + SHELF_HEIGHT,
            )
            bookcase_records.append({"id": bookcase["id"], "zone": zone_id, "position": list(origin)})
            for row_index, row_id in enumerate(bookcase["rows"]):
                row = rows_by_id.get(row_id)
                if row is None:
                    raise ValueError(f"bookcase {bookcase['id']} names missing row {row_id}")
                position = (origin[0], origin[1] + row_index * ROW_SPACING, origin[2])
                points.append(position)
                row_records.append({
                    "id": row_id,
                    "zone": row["zone"],
                    "bookcase": bookcase["id"],
                    "position": list(position),
                })

        zone_records.append({
            "id": zone_id,
            "name": zone["name"],
            "levels": levels,
            "anchor": [ax, ay, az],
            "floors": floors,
            "aabb": _aabb(points),
        })

    foyer = anchors.get("Z1")
    if foyer is None:
        raise ValueError("layout requires zone Z1")

    connector_records: list[dict[str, Any]] = []
    for connector in connectors_in:
        source = connector["from"]
        dest = connector["to"]
        if connector.get("internal") or (source == dest and source in anchors):
            levels = next(zone["levels"] for zone in zone_records if zone["id"] == source)
            mid_level = sorted(levels)[(len(levels) - 1) // 2]
            anchor = anchors[source]
            position = [anchor[0], anchor[1], mid_level * FLOOR_TO_FLOOR]
        elif source == "*" or dest == "*" or connector["kind"] == "waystone":
            position = [foyer[0] + WAYSTONE_OFFSET[0], foyer[1] + WAYSTONE_OFFSET[1], foyer[2] + WAYSTONE_OFFSET[2]]
        else:
            if source not in anchors or dest not in anchors:
                raise ValueError(f"connector {connector['id']} joins unknown zones {source} -> {dest}")
            position = _midpoint(anchors[source], anchors[dest])
        record: dict[str, Any] = {
            "id": connector["id"],
            "from": source,
            "to": dest,
            "kind": connector["kind"],
            "position": position,
        }
        for key in FLAG_KEYS:
            record[key] = connector.get(key)
        connector_records.append(record)

    foyer_zone = next(zone for zone in zone_records if zone["id"] == "Z1")
    wall_y = foyer_zone["aabb"]["max"][1]
    x0 = foyer_zone["aabb"]["min"][0] + PLAQUE_INSET_X
    z0 = foyer[2] + PLAQUE_HEIGHT
    ordered = sorted((zone["id"] for zone in zone_records), key=_zone_number)
    plaques = []
    for index, zone_id in enumerate(ordered):
        column = index % PLAQUE_COLUMNS
        line = index // PLAQUE_COLUMNS
        plaques.append({
            "zone": zone_id,
            "position": [x0 + column * PLAQUE_PITCH_X, wall_y, z0 + line * PLAQUE_PITCH_Z],
        })

    return {
        "units": "cm",
        "floor_to_floor": FLOOR_TO_FLOOR,
        "bookcase_pitch": BOOKCASE_PITCH,
        "margin": MARGIN,
        "row_spacing": ROW_SPACING,
        "shelf_height": SHELF_HEIGHT,
        "aabb_padding": AABB_PADDING,
        "zones": zone_records,
        "bookcases": bookcase_records,
        "rows": row_records,
        "connectors": connector_records,
        "plaques": plaques,
    }
