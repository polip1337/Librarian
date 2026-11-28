import sys
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
ROOT = TOOLS.parent
sys.path.insert(0, str(TOOLS))

import pytest  # noqa: E402


@pytest.fixture(scope="session")
def data_dir() -> Path:
    return ROOT / "Data"


@pytest.fixture()
def model(data_dir):
    from solver.model import Model

    return Model.load(data_dir)
