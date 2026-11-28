import csv

from solver import pacing
from solver.checks import run_all
from solver.model import Model, closure
from solver.sim import POLICIES, run_many


def test_closure_reaches_every_row(model):
    c = closure(model)
    assert c.rows == 400 and c.open_zones == set(model.zones)


def test_all_checks_pass(model):
    rep = run_all(model)
    assert rep.ok, rep.failures


def test_pacing_windows(model):
    rows = pacing.measure(model, 1000, 1)
    assert not pacing.failures(rows), pacing.failures(rows)
    med = {r["id"]: r["median"] for r in rows if r["kind"] == "spell_unlock"}
    assert 5 <= med["sort_L1"] <= 15 and 37 <= med["insight_L1"] <= 62 and 75 <= med["assemble_L1"] <= 125
    assert 150 <= med["auto_shelving_L1"] <= 250 and 20 <= med["shelf_guide_L1"] <= 45


def test_committed_pacing_csv_is_current(model, data_dir):
    committed = (data_dir.parent / "docs" / "solver" / "pacing.csv").read_text(encoding="utf-8")
    rows = pacing.measure(model, 1000, 1)
    import io

    buf = io.StringIO()
    tmp = data_dir.parent / "docs" / "solver" / ".tmp_pacing.csv"
    pacing.write_csv(rows, tmp)
    try:
        assert tmp.read_text(encoding="utf-8") == committed, "docs/solver/pacing.csv is stale: run python -m solver from Tools/"
    finally:
        tmp.unlink()
    assert list(csv.DictReader(io.StringIO(committed)))


def test_every_policy_finishes(model):
    for pol in POLICIES:
        assert all(r.final_rows == 400 for r in run_many(model, 20, 3, pol)), pol


def test_every_book_has_a_route(model):
    from solver.checks import Report, check4_books_reachable

    rep = Report()
    check4_books_reachable(model, rep)
    assert rep.ok, rep.failures
