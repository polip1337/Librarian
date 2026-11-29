"""Licence guard (decision D3): free assets only, and the manifest, docs/ASSETS.md and tracked files agree."""
from __future__ import annotations

import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MANIFEST = ROOT / "Tools" / "asset_manifest.json"
ALLOWED_LICENSES = {"own", "CC0", "OFL", "Fab-Standard-Free"}
COMMITTABLE_LICENSES = {"own", "CC0", "OFL"}
LOCAL_ONLY_PREFIXES = (
    "Content/ThirdParty/Fab/",
    "Content/ThirdParty/Megascans/",
    "Content/ThirdParty/Quixel/",
    "Content/ThirdParty/Local/",
)
STATUSES = {"planned", "candidate", "acquired"}


def _manifest() -> dict:
    return json.loads(MANIFEST.read_text(encoding="utf-8"))


def _tracked() -> list[str]:
    out = subprocess.run(
        ["git", "ls-files"], cwd=ROOT, capture_output=True, text=True, check=True
    ).stdout
    return out.splitlines()


def test_every_entry_is_free_and_has_an_allowed_license() -> None:
    for a in _manifest()["assets"]:
        assert a.get("license") in ALLOWED_LICENSES, (a.get("id"), a.get("license"))
        assert a.get("price") == 0, (a.get("id"), a.get("price"))


def test_manifest_shape() -> None:
    ids = []
    for a in _manifest()["assets"]:
        for key in ("id", "name", "source", "url", "license", "price", "status", "committed", "localPaths"):
            assert key in a, (a.get("id"), key)
        assert a["status"] in STATUSES, a["id"]
        if a["license"] != "own":
            assert a["url"].startswith("https://"), a["id"]
        ids.append(a["id"])
    assert len(ids) == len(set(ids))


def test_only_own_and_cc0_may_be_committed() -> None:
    for a in _manifest()["assets"]:
        if a["license"] not in COMMITTABLE_LICENSES:
            assert a["committed"] is False, a["id"]
            assert all(p.startswith(LOCAL_ONLY_PREFIXES) for p in a["localPaths"]), a["id"]
        if a["license"] == "OFL":
            assert all(p.endswith((".ttf", ".otf", ".txt")) for p in a["localPaths"]), a["id"]


def test_no_tracked_file_under_local_only_paths() -> None:
    bad = [f for f in _tracked() if f.startswith(LOCAL_ONLY_PREFIXES)]
    assert bad == []


def test_engine_template_content_is_free_and_separate() -> None:
    t = _manifest()["engineTemplateContent"]
    assert t["price"] == 0
    assert t["committed"] is True
    assert "UNVERIFIED" in t["license"]


def test_every_manifest_asset_is_documented() -> None:
    doc = (ROOT / "docs" / "ASSETS.md").read_text(encoding="utf-8")
    m = _manifest()
    for a in m["assets"]:
        assert a["id"] in doc, a["id"]
        assert "Free" in doc
    assert m["engineTemplateContent"]["id"] in doc


def test_no_paid_wording_or_prices_in_asset_docs() -> None:
    import re

    for name in ("docs/ASSETS.md", "docs/ASSETS_TODO.md", "docs/HUMAN_TODO.md", "Tools/asset_manifest.json"):
        text = (ROOT / name).read_text(encoding="utf-8")
        assert not re.search(r"\$\s?\d", text), name
        assert not re.search(r"paid kit|needs? (owner )?approval|approve a (kit|purchase)", text, re.I), name
