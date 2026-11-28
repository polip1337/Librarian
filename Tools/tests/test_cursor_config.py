"""Guards for the Cursor configuration (decisions D4 and D5)."""
from __future__ import annotations

import re
import subprocess
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
EXPECTED = {"design-reviewer", "cpp-implementer", "unreal-operator", "verifier", "debugger"}


def _front(path: Path) -> dict:
    text = path.read_text(encoding="utf-8")
    assert text.startswith("---\n"), path
    return yaml.safe_load(text.split("---\n")[1])


def test_five_agents_all_inherit() -> None:
    files = sorted((ROOT / ".cursor" / "agents").glob("*.md"))
    fronts = {f.stem: _front(f) for f in files}
    assert set(fronts) == EXPECTED
    for name, fm in fronts.items():
        assert fm["name"] == name
        assert fm["model"] == "inherit"
        assert fm["description"]


def test_readonly_flags() -> None:
    agents = ROOT / ".cursor" / "agents"
    assert _front(agents / "design-reviewer.md")["readonly"] is True
    verifier = agents / "verifier.md"
    assert _front(verifier)["readonly"] is False
    body = verifier.read_text(encoding="utf-8")
    assert "MUST NOT modify any tracked file" in body
    assert "docs/verification/" in body


def test_rules_parse_and_orchestration_has_nine_rules() -> None:
    rules = ROOT / ".cursor" / "rules"
    for f in rules.glob("*.mdc"):
        assert "description" in _front(f)
    text = (rules / "orchestration.mdc").read_text(encoding="utf-8")
    assert len(re.findall(r"^\d+\. ", text, flags=re.M)) == 9


def test_no_microsoft_cpp_extension_mentions() -> None:
    tracked = subprocess.run(
        ["git", "ls-files", "*.md", "*.mdc", "*.json", "*.ps1", "*.yml"],
        cwd=ROOT, capture_output=True, text=True, check=True,
    ).stdout.splitlines()
    pattern = re.compile(r"microsoft[^\n]{0,20}c/c\+\+|cpptools|vscode-cpptools|intellisense", re.I)
    offenders = [f for f in tracked if pattern.search((ROOT / f).read_text(encoding="utf-8", errors="ignore"))]
    assert offenders == [], offenders


def test_epic_doc_links_pin_version() -> None:
    tracked = subprocess.run(
        ["git", "ls-files", "docs/*.md", "AGENTS.md", ".cursor/*"],
        cwd=ROOT, capture_output=True, text=True, check=True,
    ).stdout.splitlines()
    bad = []
    for f in tracked:
        for text_line in (ROOT / f).read_text(encoding="utf-8").splitlines():
            if "5.9 version" in text_line:
                continue
            for m in re.finditer(r"https://dev\.epicgames\.com/documentation/[^\s)>\]`]+", text_line):
                if "application_version=5.8" not in m.group(0):
                    bad.append((f, m.group(0)))
    assert bad == [], bad
