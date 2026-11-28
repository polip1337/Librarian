import json
import shutil

import validate_data


def test_data_validates(data_dir):
    assert validate_data.validate(data_dir) == []


def _copy(data_dir, tmp_path):
    dst = tmp_path / "Data"
    shutil.copytree(data_dir, dst)
    return dst


def test_detects_wrong_volume_sum(data_dir, tmp_path):
    dst = _copy(data_dir, tmp_path)
    p = dst / "series.json"
    series = json.loads(p.read_text())
    victim = next(s for s in series if s["volumes"] > 3 and not s["starter"])
    victim["volumes"] -= 1
    p.write_text(json.dumps(series))
    errs = validate_data.validate(dst)
    assert any("volumes" in e for e in errs)


def test_detects_duplicate_title(data_dir, tmp_path):
    dst = _copy(data_dir, tmp_path)
    p = dst / "series.json"
    series = json.loads(p.read_text())
    series[5]["title"] = series[6]["title"]
    p.write_text(json.dumps(series))
    assert any("duplicate series titles" in e for e in validate_data.validate(dst))


def test_detects_second_keystone_on_bookcase(data_dir, tmp_path):
    dst = _copy(data_dir, tmp_path)
    p = dst / "rewards.json"
    rw = json.loads(p.read_text())
    rw[1]["bookcase"] = rw[0]["bookcase"]
    p.write_text(json.dumps(rw))
    assert any("share a bookcase" in e for e in validate_data.validate(dst))


def test_detects_schema_violation(data_dir, tmp_path):
    dst = _copy(data_dir, tmp_path)
    p = dst / "spells.json"
    sp = json.loads(p.read_text())
    sp[0]["expanded_max_level"] = 5
    p.write_text(json.dumps(sp))
    assert any("spells.json" in e for e in validate_data.validate(dst))
