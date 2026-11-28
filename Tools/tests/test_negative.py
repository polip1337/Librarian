"""The solver must reject deliberately broken data."""
from solver.checks import Report, check1_all_rows_reachable, check2_no_deadlock, check3_gates, check5_anti_magic, check_structure, run_all


def _gate_and(model, zone, extra):
    old = model.gates[zone]
    model.gates[zone] = {"type": "And", "args": [old, extra]}


def test_gate_cycle_fails(model):
    # Z2 now needs Sprint, but Sprint's keystone lives inside Z2.
    _gate_and(model, "Z2", {"type": "AbilityOwned", "ability": "sprint"})
    rep = run_all(model, playouts_per_policy=5)
    assert not rep.ok
    text = "\n".join(rep.failures)
    assert "[1 reachability]" in text and "[2 deadlock]" in text


def test_unreachable_keystone_fails(model):
    # The Z8 keystone zone can never open.
    model.gates["Z8"] = {"type": "RowsCompletedTotal", "n": 9999}
    rep = Report()
    check2_no_deadlock(model, rep, playouts_per_policy=3)
    assert any("never granted" in f for f in rep.failures)
    rep1 = Report()
    check1_all_rows_reachable(model, rep1, playouts_per_policy=2)
    assert not rep1.ok


def test_spell_required_row_fails(model):
    # Every way into the North Tower now needs Insight.
    for c in model.connectors:
        if c["to"] == "Z5":
            c["requires"] = "spell_insight"
    rep = Report()
    check5_anti_magic(model, rep)
    assert rep.failures and all("5 anti-magic" in f for f in rep.failures)
    rep_all = Report()
    check1_all_rows_reachable(model, rep_all, playouts_per_policy=3)
    assert rep_all.ok  # reachable with spells, which is exactly why check 5 exists


def test_unsatisfiable_gate_fails_check3(model):
    model.gates["Z10"] = {"type": "RowsCompletedTotal", "n": 395}
    rep = Report()
    check3_gates(model, rep)
    assert any("3 gates" in f for f in rep.failures)


def test_duplicate_source_fails_structure(model):
    model.rewards[1]["bookcase"] = model.rewards[0]["bookcase"]
    model.refresh()
    rep = Report()
    check_structure(model, rep)
    assert any("more than one keystone" in f for f in rep.failures)


def test_bridge_connector_fails_structure(model):
    model.connectors = [c for c in model.connectors if c["id"] not in ("C17",)]
    rep = Report()
    check_structure(model, rep)
    assert any("2-edge-connected" in f for f in rep.failures)
