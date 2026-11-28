"""Randomised and adversarial playouts over the model."""
from __future__ import annotations

import random
from dataclasses import dataclass, field
from typing import Any, Callable

from .model import Model, State, closure, complete_bookcase, grant_rewards, reachable_zones, update_zones

POLICIES = ("random", "newest_zone", "oldest_zone", "avoid_keystones", "keystones_first", "smallest_first", "largest_first")


@dataclass
class Playout:
    events: dict[str, int] = field(default_factory=dict)
    final_rows: int = 0
    deadlock: bool = False
    stuck_at_rows: int | None = None
    steps: int = 0


def _available(m: Model, s: State) -> list[str]:
    reach = reachable_zones(m, s)
    return [b for b, bc in m.bookcases.items() if b not in s.done and bc["zone"] in reach]


def _choose(m: Model, avail: list[str], policy: str, rng: random.Random, opened_at: dict[str, int]) -> str:
    def pick(cands: list[str]) -> str:
        return cands[int(rng.random() * len(cands))]

    if policy == "random":
        return pick(avail)
    if policy in ("newest_zone", "oldest_zone"):
        key = (lambda b: opened_at.get(m.bookcases[b]["zone"], 0))
        best = (max if policy == "newest_zone" else min)(key(b) for b in avail)
        return pick([b for b in avail if key(b) == best])
    if policy == "avoid_keystones":
        non = [b for b in avail if b not in m.keystone_bookcases]
        return pick(non or avail)
    if policy == "keystones_first":
        ks = [b for b in avail if b in m.keystone_bookcases]
        return pick(ks or avail)
    size = lambda b: m.bookcases[b]["row_count"]  # noqa: E731
    best = (min if policy == "smallest_first" else max)(size(b) for b in avail)
    return pick([b for b in avail if size(b) == best])


def playout(m: Model, rng: random.Random, policy: str = "random", starter_first: bool = True) -> Playout:
    s = State()
    s.open_zones.add(m.start_zone)
    out = Playout()
    opened_at = {m.start_zone: 0}
    out.events[f"zone:{m.start_zone}"] = 0
    order = 0

    def record() -> None:
        nonlocal order
        for z in update_zones(m, s):
            order += 1
            opened_at[z] = order
            out.events.setdefault(f"zone:{z}", s.rows)
        for rw in grant_rewards(m, s):
            out.events.setdefault(f"reward:{rw['id']}", s.rows)

    record()
    while True:
        avail = _available(m, s)
        if not avail:
            break
        if starter_first and m.starter_bookcase in avail:
            choice = m.starter_bookcase
        else:
            choice = _choose(m, avail, policy, rng, opened_at)
        complete_bookcase(m, s, choice)
        out.steps += 1
        record()
        record()
    out.final_rows = s.rows
    if s.rows < m.total_rows:
        out.deadlock = True
        out.stuck_at_rows = s.rows
    return out


def run_many(m: Model, n: int, seed: int, policy: str = "random") -> list[Playout]:
    rng = random.Random(seed)
    return [playout(m, rng, policy) for _ in range(n)]
