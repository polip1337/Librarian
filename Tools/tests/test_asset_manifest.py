"""Licence guard: the manifest, docs/ASSETS.md and tracked files must agree."""
from __future__ import annotations

import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MANIFEST = ROOT / "Tools" / "asset_manifest.json"
FORBIDDEN_PREFIXES = (
    "Content/ThirdParty/Fab/",
    "Content/ThirdParty/Megascans/",
    "Content/ThirdParty/Quixel/",
    "Content/ThirdParty/Local/",
)


def _manifest() -> dict:
    return json.loads(MANIFEST.read_text(encoding="utf-8"))


def _tracked() -> list[str]:
    out = subprocess.run(
        ["git", "ls-files"], cwd=ROOT, capture_output=True, text=True, check=True
    ).stdout
    return out.splitlines()


def test_manifest_shape() -> None:
    m = _manifest()
    ids = [a["id"] for a in m["assets"]]
    assert len(ids) == len(set(ids))
    for a in m["assets"]:
        for key in ("id", "name", "source", "licence", "redistribution", "localPaths", "committed"):
            assert key in a, (a.get("id"), key)
        assert a["redistribution"] in {"ok", "unverified", "forbidden"}


def test_forbidden_assets_are_not_committed() -> None:
    for a in _manifest()["assets"]:
        if a["redistribution"] == "forbidden":
            assert a["committed"] is False, a["id"]


def test_no_tracked_file_under_forbidden_paths() -> None:
    bad = [f for f in _tracked() if f.startswith(FORBIDDEN_PREFIXES)]
    assert bad == []


def test_every_manifest_asset_is_documented() -> None:
    doc = (ROOT / "docs" / "ASSETS.md").read_text(encoding="utf-8")
    for a in _manifest()["assets"]:
        assert a["id"] in doc, a["id"]
