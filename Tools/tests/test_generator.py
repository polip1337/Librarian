import json
from collections import Counter

from shelfwright import design, generator


def test_counts():
    f = generator.generate(design.SEED_DEFAULT)
    c = f["manifest.json"]["counts"]
    assert (c["sections"], c["series"], c["books"], c["rows"], c["zones"], c["keystones"]) == (31, 400, 3072, 400, 10, 26)
    assert c["bookcases"] == 85


def test_group_sums():
    f = generator.generate(design.SEED_DEFAULT)
    grp = {s["id"]: s["group"] for s in f["sections.json"]}
    vol, n = Counter(), Counter()
    for s in f["series.json"]:
        vol[grp[s["section"]]] += s["volumes"]
        n[grp[s["section"]]] += 1
    assert (n["magic"], vol["magic"]) == (172, 1376)
    assert (n["society"], vol["society"]) == (228, 1696)
    assert sum(1 for g in grp.values() if g == "magic") == 14 and sum(1 for g in grp.values() if g == "society") == 17


def test_deterministic_and_committed(data_dir, tmp_path):
    a = generator.write(tmp_path / "a", design.SEED_DEFAULT)
    b = generator.write(tmp_path / "b", design.SEED_DEFAULT)
    assert a == b
    for name in a:
        assert (data_dir / name).read_bytes() == (tmp_path / "a" / name).read_bytes(), f"Data/{name} is stale: rerun Tools/gen_library_data.py"


def test_different_seed_differs():
    a = generator.generate(1)["series.json"]
    b = generator.generate(2)["series.json"]
    assert [s["title"] for s in a] != [s["title"] for s in b]
    assert sum(s["volumes"] for s in a) == sum(s["volumes"] for s in b) == 3072


def test_titles_unique_and_blurbs_present():
    f = generator.generate(design.SEED_DEFAULT)
    titles = [s["title"] for s in f["series.json"]]
    assert len(set(titles)) == 400
    assert all(20 <= len(b["blurb"]) <= 260 for b in f["catalogue_blurbs.json"])


def test_starter_row():
    f = generator.generate(design.SEED_DEFAULT)
    starter = [s for s in f["series.json"] if s["starter"]]
    assert len(starter) == 1 and starter[0]["volumes"] == 10 and starter[0]["cover_color"] == "white"
    first = f["rows.json"][0]
    assert first["id"] == "Z1-1A-B01-R1" and first["capacity"] == 10


def test_sorting_traps_present():
    f = generator.generate(design.SEED_DEFAULT)
    decoys = [s for s in f["series.json"] if s["decoy_section"]]
    assert len(decoys) == len(design.TRAP_SERIES) >= 12
    white = {s["section"] for s in f["series.json"] if s["cover_color"] == "white"}
    assert {"1K", "1L", "2J"} <= white
    assert {t["id"] for t in f["traps.json"]} >= {"romance_vs_law", "transmutation_is_alchemy", "dragons_are_conjuration"}


def test_stray_policy():
    f = generator.generate(design.SEED_DEFAULT)
    thr = {z["id"]: z["unlock_rows"] for z in f["zones.json"]}
    strays = [b for b in f["books.json"] if b["stray"]]
    assert all(thr[b["start_zone"]] < thr[b["home_zone"]] for b in strays)
    assert sum(1 for b in strays if b["start_zone"] == "Z1") <= design.FOYER_STRAY_CAP
    assert not any(b["stray"] for b in f["books.json"] if b["home_zone"] == "Z1")
    non_foyer = sum(1 for b in f["books.json"] if b["home_zone"] != "Z1")
    assert 0.18 <= len(strays) / non_foyer <= 0.30


def test_json_is_valid_utf8(data_dir):
    for p in data_dir.glob("*.json"):
        json.loads(p.read_text(encoding="utf-8"))
