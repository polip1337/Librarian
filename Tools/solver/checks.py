"""The six progression checks from the design (3.4) plus structural graph checks."""
from __future__ import annotations

import random
from dataclasses import dataclass, field
from typing import Any

from .model import Model, State, closure, eval_cond, is_spell_ability, reachable_zones, reward_abilities
from .sim import POLICIES, playout

MIN_SLACK_ROWS = 8


@dataclass
class Report:
    failures: list[str] = field(default_factory=list)
    info: list[str] = field(default_factory=list)

    def fail(self, check: str, msg: str) -> None:
        self.failures.append(f"[{check}] {msg}")

    @property
    def ok(self) -> bool:
        return not self.failures


def check1_all_rows_reachable(m: Model, rep: Report, playouts_per_policy: int = 40, seed: int = 7) -> None:
    c = closure(m)
    if c.rows != m.total_rows:
        missing = sorted(set(m.bookcases) - c.done)
        rep.fail("1 reachability", f"closure completes {c.rows}/{m.total_rows} rows; unreachable bookcases: {', '.join(missing[:8])}"
                 f"{' ...' if len(missing) > 8 else ''}")
    rng = random.Random(seed)
    for pol in POLICIES:
        for _ in range(playouts_per_policy):
            out = playout(m, rng, pol)
            if out.final_rows != m.total_rows:
                rep.fail("1 reachability", f"policy {pol} stalls at {out.final_rows}/{m.total_rows} rows")
                break


def check2_no_deadlock(m: Model, rep: Report, playouts_per_policy: int = 40, seed: int = 11) -> None:
    """No playout stalls, and no keystone depends on an ability only obtainable from itself or later."""
    c = closure(m)
    for rw in m.rewards:
        if not all(a in c.abilities for a in reward_abilities(rw)):
            rep.fail("2 deadlock", f"reward {rw['id']} ({rw['bookcase']}) is never granted: it depends on an ability only obtainable "
                                   f"from itself or later (or its zone is unreachable)")
    rng = random.Random(seed)
    for pol in POLICIES:
        for _ in range(playouts_per_policy):
            out = playout(m, rng, pol)
            if out.deadlock:
                rep.fail("2 deadlock", f"policy {pol} reaches a state with no available bookcase at {out.stuck_at_rows} rows")
                return


def check3_gates(m: Model, rep: Report) -> None:
    """Each gate holds using only rows in zones that are already open, with slack before it."""
    for zid in m.zones:
        gate = m.gates.get(zid)
        if gate is None:
            continue
        s = closure(m, forced_closed=frozenset({zid}))
        if zid in s.open_zones:
            continue
        probe = s.copy()
        if not eval_cond(gate, probe):
            rep.fail("3 gates", f"gate of {zid} cannot be met using only rows of other zones (max {s.rows} rows reachable)")
            continue
        thr = _row_threshold(gate)
        if thr is not None and s.rows - thr < MIN_SLACK_ROWS:
            rep.fail("3 gates", f"only {s.rows - thr} unfinished available rows remain before gate {zid} (need {MIN_SLACK_ROWS})")


def _row_threshold(c: dict[str, Any] | None) -> int | None:
    if c is None:
        return None
    if c["type"] == "RowsCompletedTotal":
        return c["n"]
    vals = [v for v in (_row_threshold(x) for x in c.get("args", [])) if v is not None]
    return max(vals) if vals else None


def check4_books_reachable(m: Model, rep: Report) -> None:
    """Every book can physically reach its home zone using abilities available by then; no player trap regions."""
    cache: dict[str, State] = {}
    for zid in m.zones:
        s = closure(m, forced_closed=frozenset({zid}))
        # Entering zid itself is allowed here: only the zone's own rows and keystones are withheld.
        s2 = s.copy()
        s2.open_zones.add(zid)
        cache[zid] = s2
    edges = [c for c in m.connectors if not c.get("internal") and not c.get("fast_travel")]

    def can_move(state: State, src: str, dst: str, player: bool) -> bool:
        seen, stack = {src}, [src]
        while stack:
            z = stack.pop()
            for c in edges:
                if player and c.get("books_only"):
                    continue
                dirs = [(c["from"], c["to"])] + ([] if c.get("one_way") else [(c["to"], c["from"])])
                for a, b in dirs:
                    if a != z or b in seen or b not in state.open_zones:
                        continue
                    if c.get("requires") and c["requires"] not in state.abilities:
                        continue
                    seen.add(b)
                    stack.append(b)
        return dst in seen

    pairs: set[tuple[str, str]] = {(b["start_zone"], b["home_zone"]) for b in m.books if b["start_zone"] != b["home_zone"]}
    for src, dst in sorted(pairs):
        if not can_move(cache[dst], src, dst, player=False):
            rep.fail("4 books", f"books starting in {src} cannot reach home zone {dst} with abilities available before {dst} opens")
    full = closure(m)
    for zid in m.zones:
        if not can_move(full, zid, m.start_zone, player=True):
            rep.fail("4 books", f"player cannot return from {zid} to the start zone (trap region)")


def check5_anti_magic(m: Model, rep: Report) -> None:
    for c in m.connectors:
        if c.get("requires") and is_spell_ability(c["requires"]):
            rep.fail("5 anti-magic", f"connector {c['id']} requires spell ability {c['requires']}")
    s = closure(m, block_spells=True)
    if s.rows != m.total_rows:
        missing = sorted(set(m.bookcases) - s.done)
        rep.fail("5 anti-magic", f"a full clear without any spell reaches only {s.rows}/{m.total_rows} rows; blocked: {', '.join(missing[:8])}")


def check_structure(m: Model, rep: Report) -> None:
    by_zone: dict[str, int] = {}
    for b in m.bookcases.values():
        by_zone[b["zone"]] = by_zone.get(b["zone"], 0) + b["row_count"]
    if sum(by_zone.values()) != 400:
        rep.fail("6 structure", f"zone rows sum to {sum(by_zone.values())}, expected 400")
    for z in m.zones.values():
        if by_zone.get(z["id"], 0) != z["rows"]:
            rep.fail("6 structure", f"zone {z['id']} declares {z['rows']} rows but its bookcases hold {by_zone.get(z['id'], 0)}")
    seen_src: dict[str, str] = {}
    for rw in m.rewards:
        if rw["bookcase"] not in m.bookcases:
            rep.fail("6 structure", f"reward {rw['id']} names missing bookcase {rw['bookcase']}")
        for a in reward_abilities(rw):
            if a in seen_src:
                rep.fail("6 structure", f"upgrade {a} has two sources: {seen_src[a]} and {rw['id']}")
            seen_src[a] = rw["id"]
    if len({rw["bookcase"] for rw in m.rewards}) != len(m.rewards):
        rep.fail("6 structure", "a bookcase carries more than one keystone reward")
    for sp in m.spells:
        ranks = sorted(rw["rank"] for rw in m.rewards if rw.get("spell") == sp)
        if ranks != [1, 2, 3, 4]:
            rep.fail("6 structure", f"spell {sp} has keystone ranks {ranks}, expected [1, 2, 3, 4] (max level 4)")
    _check_graph(m, rep)


def _bridges(nodes: list[str], edges: list[tuple[str, str, str]]) -> list[str]:
    adj: dict[str, list[tuple[str, str]]] = {n: [] for n in nodes}
    for a, b, eid in edges:
        adj[a].append((b, eid))
        adj[b].append((a, eid))
    disc: dict[str, int] = {}
    low: dict[str, int] = {}
    out: list[str] = []
    t = [0]

    def dfs(u: str, pe: str | None) -> None:
        t[0] += 1
        disc[u] = low[u] = t[0]
        for v, eid in adj[u]:
            if eid == pe:
                continue
            if v in disc:
                low[u] = min(low[u], disc[v])
            else:
                dfs(v, eid)
                low[u] = min(low[u], low[v])
                if low[v] > disc[u]:
                    out.append(eid)

    dfs(nodes[0], None)
    if len(disc) != len(nodes):
        out.append("DISCONNECTED")
    return out


def _check_graph(m: Model, rep: Report) -> None:
    nodes = list(m.zones)
    two_way = [(c["from"], c["to"], c["id"]) for c in m.connectors
               if not c.get("internal") and not c.get("fast_travel") and not c.get("one_way") and not c.get("books_only")]
    bad = _bridges(nodes, two_way)
    if bad:
        rep.fail("6 structure", f"fully unlocked zone graph is not 2-edge-connected; critical connectors: {bad}")
    shortcuts = [c for c in m.connectors if c.get("one_way") and c.get("shortcut") and not c.get("books_only")]
    if len(shortcuts) < 3:
        rep.fail("6 structure", f"only {len(shortcuts)} one-way shortcuts, need at least 3")


def run_all(m: Model, playouts_per_policy: int = 40) -> Report:
    rep = Report()
    check_structure(m, rep)
    check1_all_rows_reachable(m, rep, playouts_per_policy)
    check2_no_deadlock(m, rep, playouts_per_policy)
    check3_gates(m, rep)
    check4_books_reachable(m, rep)
    check5_anti_magic(m, rep)
    return rep
