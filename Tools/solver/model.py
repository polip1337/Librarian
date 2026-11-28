"""Data model and primitive rules shared by every solver check."""
from __future__ import annotations

import json
from copy import deepcopy
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

SPELLS = ("sort", "shelf_guide", "insight", "assemble", "auto_shelving")


@dataclass
class Model:
    zones: dict[str, dict[str, Any]]
    gates: dict[str, dict[str, Any] | None]
    bookcases: dict[str, dict[str, Any]]
    rewards: list[dict[str, Any]]
    connectors: list[dict[str, Any]]
    books: list[dict[str, Any]]
    spells: dict[str, dict[str, Any]]
    start_zone: str = "Z1"
    starter_bookcase: str | None = None
    keystone_bookcases: set[str] = field(default_factory=set)

    @staticmethod
    def load(data_dir: str | Path) -> "Model":
        d = Path(data_dir)

        def j(name: str):
            return json.loads((d / name).read_text(encoding="utf-8"))

        zones = {z["id"]: z for z in j("zones.json")}
        gates = {g["zone"]: g["condition"] for g in j("gates.json")}
        bcs = {b["id"]: b for b in j("bookcases.json")}
        rows = {r["id"]: r for r in j("rows.json")}
        for b in bcs.values():
            b["row_count"] = len(b["rows"])
            assert all(r in rows for r in b["rows"])
        series = {s["id"]: s for s in j("series.json")}
        starter = next((b["id"] for b in bcs.values() if any(series[rows[r]["expected_series"][0]]["starter"] for r in b["rows"])), None)
        m = Model(zones, gates, bcs, j("rewards.json"), j("connectors.json"), j("books.json"),
                  {s["id"]: s for s in j("spells.json")}, starter_bookcase=starter)
        m.refresh()
        return m

    def refresh(self) -> None:
        self.keystone_bookcases = {r["bookcase"] for r in self.rewards}

    def clone(self) -> "Model":
        m = deepcopy(self)
        m.refresh()
        return m

    @property
    def total_rows(self) -> int:
        return sum(b["row_count"] for b in self.bookcases.values())


def reward_abilities(rw: dict[str, Any]) -> list[str]:
    if rw["kind"] in ("minor", "utility"):
        return [rw["ability"]]
    s, rank = rw["spell"], rw["rank"]
    return ([f"spell_{s}"] if rank == 1 else []) + [f"spell_{s}@{rank}"]


def reward_prereq(rw: dict[str, Any]) -> str | None:
    """A spell rank above 1 stays sealed until the previous rank is owned."""
    if rw["kind"] == "spell_rank" and rw["rank"] > 1:
        return f"spell_{rw['spell']}@{rw['rank'] - 1}"
    return None


def is_spell_ability(a: str) -> bool:
    return a.startswith("spell_")


@dataclass
class State:
    done: set[str] = field(default_factory=set)
    rows: int = 0
    abilities: set[str] = field(default_factory=set)
    open_zones: set[str] = field(default_factory=set)
    keystones_done: int = 0

    def copy(self) -> "State":
        return State(set(self.done), self.rows, set(self.abilities), set(self.open_zones), self.keystones_done)


def eval_cond(c: dict[str, Any] | None, s: State) -> bool:
    if c is None:
        return True
    t = c["type"]
    if t == "RowsCompletedTotal":
        return s.rows >= c["n"]
    if t == "AbilityOwned":
        return c["ability"] in s.abilities
    if t == "BookcaseComplete":
        return c["bookcase"] in s.done
    if t == "KeystoneBookcasesCompleted":
        return s.keystones_done >= c["n"]
    if t == "And":
        return all(eval_cond(x, s) for x in c["args"])
    if t == "Or":
        return any(eval_cond(x, s) for x in c["args"])
    if t == "Not":
        return not eval_cond(c["arg"], s)
    raise ValueError(f"unknown condition type {t}")


def update_zones(m: Model, s: State, forced_closed: frozenset[str] = frozenset(), block_spells: bool = False) -> list[str]:
    """Open every zone whose gate holds; returns newly opened zone ids."""
    newly = []
    for zid in m.zones:
        if zid in s.open_zones or zid in forced_closed:
            continue
        if eval_cond(m.gates.get(zid), s):
            s.open_zones.add(zid)
            newly.append(zid)
    return newly


def reachable_zones(m: Model, s: State, books: bool = False) -> set[str]:
    seen = {m.start_zone}
    stack = [m.start_zone]
    edges = [c for c in m.connectors if not c.get("internal") and not c.get("fast_travel")
             and (books or not c.get("books_only"))]
    while stack:
        z = stack.pop()
        for c in edges:
            ends = [(c["from"], c["to"])] + ([] if c.get("one_way") else [(c["to"], c["from"])])
            for a, b in ends:
                if a != z or b in seen or b not in s.open_zones:
                    continue
                if c.get("requires") and c["requires"] not in s.abilities:
                    continue
                if c.get("opens_when") and not eval_cond(c["opens_when"], s):
                    continue
                seen.add(b)
                stack.append(b)
    return seen


def complete_bookcase(m: Model, s: State, bc_id: str) -> None:
    s.done.add(bc_id)
    s.rows += m.bookcases[bc_id]["row_count"]
    if bc_id in m.keystone_bookcases:
        s.keystones_done += 1


def grant_rewards(m: Model, s: State, block_spells: bool = False) -> list[dict[str, Any]]:
    """Grant every reward whose bookcase is done and whose prerequisite rank is owned."""
    granted = []
    changed = True
    while changed:
        changed = False
        for rw in m.rewards:
            if rw["bookcase"] not in s.done:
                continue
            abil = reward_abilities(rw)
            if all(a in s.abilities for a in abil):
                continue
            if block_spells and is_spell_ability(abil[-1]):
                continue
            pre = reward_prereq(rw)
            if pre and pre not in s.abilities:
                continue
            s.abilities.update(abil)
            granted.append(rw)
            changed = True
    return granted


def closure(m: Model, forced_closed: frozenset[str] = frozenset(), block_spells: bool = False) -> State:
    """Maximal state when the player completes every available bookcase (monotone fixed point)."""
    s = State()
    s.open_zones.add(m.start_zone)
    while True:
        before = (s.rows, len(s.abilities), len(s.open_zones), len(s.done))
        update_zones(m, s, forced_closed)
        reach = reachable_zones(m, s)
        for bc_id, bc in m.bookcases.items():
            if bc_id not in s.done and bc["zone"] in reach:
                complete_bookcase(m, s, bc_id)
        grant_rewards(m, s, block_spells)
        update_zones(m, s, forced_closed)
        if (s.rows, len(s.abilities), len(s.open_zones), len(s.done)) == before:
            return s
