"""Reference model of the exit and achievement rules (D6), mirrored later by C++ automation tests."""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any

TOTAL_BOOKS = 3072
TOTAL_ROWS = 400


@dataclass
class ExitRecord:
    valid_rows: int
    shelved_books: int
    elapsed_seconds: float
    used_major_magic: bool


@dataclass
class Progress:
    awarded: set[str] = field(default_factory=set)
    max_valid_rows: int = 0
    special_stage_unlocked: bool = False
    exits: list[ExitRecord] = field(default_factory=list)
    ever_valid_exit: bool = False
    spells_unlocked: int = 0
    all_spells_max: bool = False
    minors: int = 0
    zones_open: int = 0
    keystones: int = 0
    curiosities: int = 0
    classic: bool = False


def can_exit(shelved_books: int) -> bool:
    """The door opens when no book is loose anywhere, regardless of row validity."""
    return shelved_books == TOTAL_BOOKS


def needs_confirmation(valid_rows: int) -> bool:
    return valid_rows < TOTAL_ROWS


def ending(valid_rows: int) -> str:
    if valid_rows == TOTAL_ROWS:
        return "perfect"
    return "fired" if valid_rows == 0 else "passing"


def on_valid_rows_changed(ach: list[dict[str, Any]], p: Progress, valid_rows: int) -> list[str]:
    """Awarded when reached, not at exit."""
    p.max_valid_rows = max(p.max_valid_rows, valid_rows)
    out = []
    for a in ach:
        c = a["condition"]
        if a["award"] == "on_reach" and c["kind"] == "valid_rows_reached" and p.max_valid_rows >= c["n"] and a["id"] not in p.awarded:
            p.awarded.add(a["id"])
            out.append(a["id"])
    return out


def on_exit(ach: list[dict[str, Any]], p: Progress, rec: ExitRecord) -> list[str]:
    if not can_exit(rec.shelved_books):
        raise ValueError("exit door is closed while any book is loose")
    p.exits.append(rec)
    if rec.valid_rows == TOTAL_ROWS:
        p.special_stage_unlocked = True
    out = []
    for a in ach:
        c = a["condition"]
        if a["award"] != "on_exit" or a["id"] in p.awarded:
            continue
        ok = rec.valid_rows == c.get("valid_rows", rec.valid_rows) and rec.shelved_books >= c.get("shelved_books", 0)
        if "elapsed_seconds_lt" in c:
            ok = ok and rec.elapsed_seconds < c["elapsed_seconds_lt"]
        if "used_major_magic" in c:
            ok = ok and rec.used_major_magic == c["used_major_magic"]
        if c.get("valid_rows") == 0 and p.ever_valid_exit:
            ok = False
        if ok:
            p.awarded.add(a["id"])
            out.append(a["id"])
    if rec.valid_rows > 0:
        p.ever_valid_exit = True
    return out


def _reach(ach: list[dict[str, Any]], p: Progress, kind: str, value: int, flag: bool = False) -> list[str]:
    out = []
    for a in ach:
        c = a["condition"]
        if a["award"] != "on_reach" or a["id"] in p.awarded or c["kind"] != kind:
            continue
        if a.get("extra") and (p.classic or a.get("variant") != "expanded"):
            continue
        met = flag if kind == "all_spells_max_level" else value >= c["n"]
        if met:
            p.awarded.add(a["id"])
            out.append(a["id"])
    return out


def on_spells(ach: list[dict[str, Any]], p: Progress, unlocked: int, all_max: bool) -> list[str]:
    p.spells_unlocked = unlocked
    p.all_spells_max = all_max
    return _reach(ach, p, "spells_unlocked", unlocked) + _reach(ach, p, "all_spells_max_level", 0, all_max)


def on_minors(ach: list[dict[str, Any]], p: Progress, count: int) -> list[str]:
    p.minors = count
    return _reach(ach, p, "minor_abilities_owned", count)


def on_zones(ach: list[dict[str, Any]], p: Progress, count: int) -> list[str]:
    p.zones_open = count
    return _reach(ach, p, "zones_opened", count)


def on_keystones(ach: list[dict[str, Any]], p: Progress, count: int) -> list[str]:
    p.keystones = count
    return _reach(ach, p, "keystones_granted", count)


def on_curiosities(ach: list[dict[str, Any]], p: Progress, count: int) -> list[str]:
    p.curiosities = count
    return _reach(ach, p, "curiosities_found", count)


def on_ultimate_used(ach: list[dict[str, Any]], p: Progress) -> list[str]:
    if not p.special_stage_unlocked:
        raise ValueError("the Special Stage unlocks after an exit with 400 valid rows")
    out = []
    for a in ach:
        if a["award"] == "on_ultimate" and a["id"] not in p.awarded:
            p.awarded.add(a["id"])
            out.append(a["id"])
    return out
