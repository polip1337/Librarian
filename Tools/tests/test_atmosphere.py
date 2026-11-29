import json


def test_atmosphere_totals_match_the_library(data_dir):
    evaluation = json.loads((data_dir / "evaluation.json").read_text(encoding="utf-8"))
    books = json.loads((data_dir / "books.json").read_text(encoding="utf-8"))
    rows = json.loads((data_dir / "rows.json").read_text(encoding="utf-8"))
    air = evaluation["atmosphere"]
    assert air["total_books"] == len(books) == 3072
    assert air["total_rows"] == len(rows) == 400
    assert air["speed_full_seconds"] == 10800
    assert air["reverb_max"] > air["reverb_min"]
    assert air["music_max"] > air["music_min"]
    assert len(air["zone_presets"]) >= 2
