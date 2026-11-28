import json
from pathlib import Path

NAMES = [ln.strip() for ln in (Path(__file__).parent / "original_names.txt").read_text(encoding="utf-8").splitlines()
         if ln.strip() and not ln.startswith("#")]


def _texts(data_dir):
    for s in json.loads((data_dir / "series.json").read_text(encoding="utf-8")):
        yield "series title " + s["id"], s["title"]
    for s in json.loads((data_dir / "sections.json").read_text(encoding="utf-8")):
        yield "section name " + s["id"], s["name"]
    for b in json.loads((data_dir / "catalogue_blurbs.json").read_text(encoding="utf-8")):
        yield "blurb " + b["series_id"], b["blurb"]
    for z in json.loads((data_dir / "zones.json").read_text(encoding="utf-8")):
        yield "zone " + z["id"], z["name"]
    for r in json.loads((data_dir / "rewards.json").read_text(encoding="utf-8")):
        yield "keystone " + r["id"], r["name"]


def test_no_original_names_in_player_text(data_dir):
    bad = [(where, n) for where, text in _texts(data_dir) for n in NAMES if n.lower() in text.lower()]
    assert not bad, bad[:5]


def test_achievement_ids_are_not_original_names(data_dir):
    for a in json.loads((data_dir / "achievements.json").read_text(encoding="utf-8")):
        assert a["id"].startswith("ach_") and a["name_key"].isupper()
