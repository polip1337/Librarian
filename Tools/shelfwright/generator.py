"""Seeded generator that turns Shelfwright's design constants into Data/*.json."""
from __future__ import annotations

import hashlib
import json
import random
from typing import Any

from . import GENERATOR_VERSION, design as D, textgen
from .layout import place


def _rnd(r: random.Random, n: int) -> int:
    return int(r.random() * n)


def _weighted(r: random.Random, weights: dict[int, float]) -> int:
    total = sum(weights.values())
    x = r.random() * total
    for k in sorted(weights):
        x -= weights[k]
        if x <= 0:
            return k
    return max(weights)


def _split(rows: int, cases: int, override: list[int] | None) -> list[int]:
    if override:
        assert sum(override) == rows and len(override) == cases
        return list(override)
    base, extra = divmod(rows, cases)
    return [base + (1 if i < extra else 0) for i in range(cases)][::-1] if extra else [base] * cases


def _repair_sizes(r: random.Random, sizes: list[int], fixed: set[int], target: int) -> None:
    guard = 0
    while sum(sizes) != target:
        guard += 1
        if guard > 200000:
            raise RuntimeError("size repair did not converge")
        i = _rnd(r, len(sizes))
        if i in fixed:
            continue
        delta = 1 if sum(sizes) < target else -1
        if D.MIN_VOLUMES <= sizes[i] + delta <= D.MAX_VOLUMES:
            sizes[i] += delta


def build_series(seed: int) -> tuple[list[dict[str, Any]], list[dict[str, Any]]]:
    r = random.Random(seed)
    used_titles: set[str] = set()
    used_blurbs: set[str] = set()
    hand: dict[str, list[tuple[str, str, str]]] = {}
    for sec, title, decoy, topic in D.TRAP_SERIES:
        hand.setdefault(sec, []).append((title, decoy, topic))
        used_titles.add(title)
    starter_title = "Whiskers at the Reading Desk"
    used_titles.add(starter_title)

    series: list[dict[str, Any]] = []
    for sec in D.SECTIONS:
        sid = sec["id"]
        entries: list[dict[str, Any]] = []
        if sid == "1A":
            entries.append({"title": starter_title, "decoy": None, "topic": "a cat who sorts the reading room", "starter": True})
        for title, decoy, topic in hand.get(sid, []):
            entries.append({"title": title, "decoy": decoy, "topic": topic, "starter": False})
        while len(entries) < sec["rows"]:
            title = textgen.make_title(sid, r, used_titles)
            entries.append({"title": title, "decoy": None, "topic": title.lower(), "starter": False})
        assert len(entries) == sec["rows"], sid
        for e in entries:
            palette = sec["palette"]
            if e["starter"]:
                color = "white"
            else:
                color = palette[_rnd(r, len(palette))]
            series.append({
                "section": sid, "title": e["title"], "cover_color": color, "starter": e["starter"],
                "decoy_section": e["decoy"], "topic": e["topic"],
            })

    weights_by_section = {s["id"]: s["w"] for s in D.SECTIONS}
    for group, target in (("magic", D.MAGIC_BOOKS), ("society", D.SOCIETY_BOOKS)):
        idx = [i for i, s in enumerate(series) if next(x for x in D.SECTIONS if x["id"] == s["section"])["group"] == group]
        sizes = []
        fixed: set[int] = set()
        for j, i in enumerate(idx):
            if series[i]["starter"]:
                sizes.append(D.STARTER_SERIES_VOLUMES)
                fixed.add(j)
            else:
                sizes.append(_weighted(r, weights_by_section[series[i]["section"]]))
        _repair_sizes(r, sizes, fixed, target)
        for j, i in enumerate(idx):
            series[i]["volumes"] = sizes[j]

    blurbs = []
    for n, s in enumerate(series, start=1):
        s["id"] = f"S{n:03d}"
        blurbs.append({"series_id": s["id"], "blurb": textgen.make_blurb(s["topic"], r, used_blurbs)})
    return series, blurbs


def build_structure(series: list[dict[str, Any]]):
    sec_by_id = {s["id"]: s for s in D.SECTIONS}
    rows: list[dict[str, Any]] = []
    bookcases: list[dict[str, Any]] = []
    sec_row_no: dict[str, int] = {}
    for sec in D.SECTIONS:
        sid = sec["id"]
        in_sec = [s for s in series if s["section"] == sid]
        cases = D.BOOKCASES_PER_SECTION[sid]
        sizes = _split(sec["rows"], cases, D.BOOKCASE_SPLIT_OVERRIDES.get(sid))
        assert all(3 <= x <= 6 for x in sizes), (sid, sizes)
        pos = 0
        for b, n in enumerate(sizes, start=1):
            bc_id = f"{sec['zone']}-{sid}-B{b:02d}"
            row_ids = []
            for k in range(1, n + 1):
                s = in_sec[pos]
                pos += 1
                sec_row_no[sid] = sec_row_no.get(sid, 0) + 1
                row_id = f"{bc_id}-R{k}"
                row_ids.append(row_id)
                rows.append({
                    "id": row_id, "code": f"{sid}-{sec_row_no[sid]:02d}", "section": sid, "zone": sec["zone"],
                    "bookcase": bc_id, "capacity": s["volumes"], "expected_series": [s["id"]],
                })
            bookcases.append({"id": bc_id, "zone": sec["zone"], "section": sid, "order": b, "rows": row_ids, "keystone": None})
        assert pos == len(in_sec)
    return rows, bookcases


def build_books(series: list[dict[str, Any]], rows: list[dict[str, Any]], seed: int):
    r = random.Random(seed + 7)
    zone_of_series = {}
    for row in rows:
        zone_of_series[row["expected_series"][0]] = row["zone"]
    threshold = {"Z1": 0, **D.GATE_ROWS}
    books = []
    for s in series:
        for v in range(1, s["volumes"] + 1):
            books.append({"id": f"{s['id']}-V{v:02d}", "series": s["id"], "volume": v, "home_zone": zone_of_series[s["id"]],
                          "start_zone": zone_of_series[s["id"]], "stray": False})
    order = list(range(len(books)))
    for i in range(len(order) - 1, 0, -1):
        j = _rnd(r, i + 1)
        order[i], order[j] = order[j], order[i]
    foyer = 0
    for i in order:
        b = books[i]
        home = b["home_zone"]
        if home == "Z1" or r.random() >= D.STRAY_FRACTION:
            continue
        hosts = [z for z in threshold if z != home and threshold[z] < threshold[home]]
        if foyer >= D.FOYER_STRAY_CAP:
            hosts = [z for z in hosts if z != "Z1"]
        if not hosts:
            continue
        host = hosts[_rnd(r, len(hosts))]
        if host == "Z1":
            foyer += 1
        b["start_zone"] = host
        b["stray"] = True
    return books


def build_rewards(bookcases: list[dict[str, Any]]):
    by_id = {b["id"]: b for b in bookcases}
    rewards = []
    for n, (bc_id, name, spec) in enumerate(D.KEYSTONES, start=1):
        parts = spec.split(":")
        kind = parts[0]
        rid = f"K{n:02d}"
        rec: dict[str, Any] = {"id": rid, "bookcase": bc_id, "name": name, "kind": kind}
        if kind in ("minor", "utility"):
            rec["ability"] = parts[1]
        elif kind == "spell_unlock":
            rec["spell"] = parts[1]
            rec["rank"] = 1
        elif kind == "spell_rank":
            rec["spell"] = parts[1]
            rec["rank"] = int(parts[2])
        else:
            raise ValueError(spec)
        rewards.append(rec)
        by_id[bc_id]["keystone"] = rid
    return rewards


def build_connectors():
    out = []
    for c in D.CONNECTORS:
        rec = {"id": c["id"], "name": c["name"], "kind": c["kind"], "from": c["from"], "to": c["to"],
               "one_way": bool(c.get("one_way")), "books_only": bool(c.get("books_only")),
               "internal": bool(c.get("internal")), "shortcut": bool(c.get("shortcut")),
               "fast_travel": bool(c.get("fast_travel")), "carry_limited": bool(c.get("carry_limited")),
               "requires": c.get("requires"), "opens_when": c.get("opens_when")}
        out.append(rec)
    return out


def generate(seed: int = D.SEED_DEFAULT) -> dict[str, Any]:
    series, blurbs = build_series(seed)
    rows, bookcases = build_structure(series)
    books = build_books(series, rows, seed)
    rewards = build_rewards(bookcases)
    conds = D.gate_conditions()

    sections = []
    for s in D.SECTIONS:
        sections.append({"id": s["id"], "name": s["name"], "group": s["group"], "zone": s["zone"], "rows": s["rows"],
                         "cover_palette": s["palette"], "classic_floor": 1 if s["group"] == "magic" else 2})
    zones = []
    for z in D.ZONES:
        zid = z["id"]
        zrows = [r_ for r_ in rows if r_["zone"] == zid]
        zones.append({"id": zid, "name": z["name"], "levels": z["levels"], "start": bool(z.get("start")),
                      "sections": [s["id"] for s in D.SECTIONS if s["zone"] == zid],
                      "rows": len(zrows), "bookcases": sum(1 for b in bookcases if b["zone"] == zid),
                      "group": "magic" if zid in ("Z1", "Z2", "Z3", "Z4", "Z5") else "society",
                      "unlock_rows": 0 if zid == "Z1" else D.GATE_ROWS[zid]})
    gates = [{"zone": zid, "condition": cond} for zid, cond in conds.items()]
    series_out = [{"id": s["id"], "title": s["title"], "section": s["section"], "volumes": s["volumes"],
                   "cover_color": s["cover_color"], "starter": s["starter"], "decoy_section": s["decoy_section"]} for s in series]
    spells = [{"id": s["id"], "cooldown_s": s["cooldown_s"], "hotkey": s["hotkey"], "classic_max_level": D.SPELL_MAX_LEVEL_CLASSIC,
               "expanded_max_level": D.SPELL_MAX_LEVEL_EXPANDED, "classic_unlock_rows": s["classic_unlock_rows"],
               "pacing_target_rows": {"min": s["target"][0], "max": s["target"][1]}, "classic_level_cost": "level_number",
               "major": bool(s["major"]), "loose_books_per_level": int(s["loose_books_per_level"]),
               "radius_cm": int(s["radius_cm"])}
              for s in D.SPELLS]
    progression = dict(D.PROGRESSION)
    keys = [
        {"id": "key_high_jump", "grants": "high_jump", "classic_only": True},
        {"id": "key_sprint", "grants": "sprint", "classic_only": True},
        {"id": "key_carry_plus_3", "grants": "carry_plus_3", "classic_only": True},
        {"id": "key_carry_plus_2", "grants": "carry_plus_2", "classic_only": True},
    ]
    evaluation = {
        "weights": {"valid_rows": 0.7, "placement_accuracy": 0.2, "speed": 0.1},
        "grades": [{"grade": "S", "min": 0.95}, {"grade": "A", "min": 0.85}, {"grade": "B", "min": 0.70},
                   {"grade": "C", "min": 0.50}, {"grade": "D", "min": 0.0}],
        "endings": [{"id": "perfect", "when": "valid_rows == 400"}, {"id": "fired", "when": "valid_rows == 0"},
                    {"id": "passing", "when": "otherwise"}],
        "exit_requires_all_books_shelved": True,
        "confirm_if_invalid_rows": True,
        "exit_record": ["validRows", "shelvedBooks", "elapsedSeconds", "bUsedMajorMagic"],
        "atmosphere": {
            "total_books": len(books),
            "total_rows": len(rows),
            "speed_full_seconds": 10800,
            "reverb_min": 0.15,
            "reverb_max": 1.0,
            "music_min": 0.25,
            "music_max": 1.0,
            "ambience_min": 0.45,
            "ambience_max": 1.0,
            "chime_seconds": 0.35,
            "glow": 6.0,
            "zone_presets": [
                {"id": z["id"], "pitch": round(0.85 + i * 0.03, 2), "wet": round(0.2 + i * 0.06, 2)}
                for i, z in enumerate(zones)
            ],
        },
    }
    def ach(id_, key, award, condition, title, detail, extra=False):
        row = {"id": id_, "name_key": key, "award": award, "condition": condition, "title": title, "detail": detail, "extra": extra}
        row["variant"] = "expanded" if extra else "both"
        return row

    achievements = [
        ach("ach_first_row", "ACH_FIRST_ROW", "on_reach", {"kind": "valid_rows_reached", "n": 1}, "First ordered shelf", "One shelf stands in the right order."),
        ach("ach_novice_mage", "ACH_FIRST_SPELL", "on_reach", {"kind": "spells_unlocked", "n": 1}, "One working spell", "One spell is unlocked."),
        ach("ach_intermediate", "ACH_ROWS_50", "on_reach", {"kind": "valid_rows_reached", "n": 50}, "Fifty shelves", "Fifty shelves stand in order."),
        ach("ach_veteran", "ACH_ROWS_200", "on_reach", {"kind": "valid_rows_reached", "n": 200}, "Two hundred shelves", "Two hundred shelves stand in order."),
        ach("ach_grand", "ACH_ROWS_400", "on_reach", {"kind": "valid_rows_reached", "n": 400}, "Whole library", "Every shelf stands in order."),
        ach("ach_sage", "ACH_ALL_SPELLS", "on_reach", {"kind": "spells_unlocked", "n": 5}, "Five workings", "All five spells are unlocked."),
        ach("ach_archmage", "ACH_MAX_SPELLS", "on_reach", {"kind": "all_spells_max_level"}, "Peak workings", "Every spell is at its highest rank for this variant."),
        ach("ach_life_hack", "ACH_ALL_MINOR", "on_reach", {"kind": "minor_abilities_owned", "n": 4}, "Four small talents", "All four minor talents are owned."),
        ach("ach_overtime", "ACH_SPECIAL_STAGE", "on_ultimate", {"kind": "special_stage_ultimate_used"}, "Last pile", "The special pile was settled in one press."),
        ach("ach_fired", "ACH_FIRED", "on_exit", {"kind": "exit", "shelved_books": 3072, "valid_rows": 0}, "Sent home", "Every book is shelved, no shelf is in order, and no earlier exit had an ordered shelf."),
        ach("ach_efficiency", "ACH_FAST_CLEAR", "on_exit", {"kind": "exit", "valid_rows": 400, "elapsed_seconds_lt": 10800}, "Before the late bell", "Every shelf in order in under three hours."),
        ach("ach_antimagic", "ACH_NO_MAJOR_MAGIC", "on_exit", {"kind": "exit", "valid_rows": 400, "used_major_magic": False}, "Quiet working", "Every shelf in order without a great working."),
        ach("ach_cartographer", "ACH_ALL_ZONES", "on_reach", {"kind": "zones_opened", "n": len(zones)}, "Every wing", "Every zone is open.", True),
        ach("ach_keystones", "ACH_ALL_KEYSTONES", "on_reach", {"kind": "keystones_granted", "n": 26}, "Every sigil", "All 26 keystones are granted.", True),
        ach("ach_curious", "ACH_ALL_CURIOSITIES", "on_reach", {"kind": "curiosities_found", "n": len(zones)}, "Every odd find", "One odd find from every zone.", True),
    ]
    layout = {
        "version": 1,
        "note": "Topology plus placement. Coordinates live in placement and are produced by Tools/shelfwright/layout.py, never by hand.",
        "zones": [{"id": z["id"], "levels": z["levels"], "bookcases": [b["id"] for b in bookcases if b["zone"] == z["id"]]} for z in zones],
        "connectors": [{"id": c["id"], "from": c["from"], "to": c["to"], "kind": c["kind"]} for c in build_connectors()],
        "bookcases": [{"id": b["id"], "zone": b["zone"], "section": b["section"], "order": b["order"], "rows": b["rows"]} for b in bookcases],
    }

    files: dict[str, Any] = {
        "sections.json": sections, "series.json": series_out, "books.json": books, "rows.json": rows,
        "zones.json": zones, "bookcases.json": bookcases, "gates.json": gates, "connectors.json": build_connectors(),
        "rewards.json": rewards, "layout_graph.json": layout, "spells.json": spells, "keys.json": keys,
        "progression.json": progression,
        "evaluation.json": evaluation, "achievements.json": achievements, "catalogue_blurbs.json": blurbs,
        "traps.json": D.TRAPS,
    }
    files["layout_graph.json"]["placement"] = place(files)
    files["manifest.json"] = {
        "generator_version": GENERATOR_VERSION, "seed": seed,
        "counts": {"sections": len(sections), "series": len(series_out), "books": len(books), "rows": len(rows),
                   "bookcases": len(bookcases), "zones": len(zones), "keystones": len(rewards),
                   "strays": sum(1 for b in books if b["stray"])},
    }
    return files


def dumps(data: Any) -> str:
    if isinstance(data, list):
        return "[\n" + ",\n".join(json.dumps(x, ensure_ascii=False, separators=(",", ":")) for x in data) + "\n]\n"
    return json.dumps(data, ensure_ascii=False, indent=1) + "\n"


def write(out_dir, seed: int = D.SEED_DEFAULT) -> dict[str, str]:
    from pathlib import Path

    out = Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)
    files = generate(seed)
    hashes = {}
    for name, data in files.items():
        text = dumps(data)
        (out / name).write_text(text, encoding="utf-8", newline="\n")
        hashes[name] = hashlib.sha256(text.encode("utf-8")).hexdigest()
    return hashes
