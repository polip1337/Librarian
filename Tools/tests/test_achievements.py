import json

import pytest

from shelfwright import achievements as A


@pytest.fixture()
def ach(data_dir):
    return json.loads((data_dir / "achievements.json").read_text(encoding="utf-8"))


def test_door_closed_while_book_loose():
    assert not A.can_exit(3071) and A.can_exit(3072)
    with pytest.raises(ValueError):
        A.on_exit([], A.Progress(), A.ExitRecord(400, 3071, 100, False))


def test_confirmation_and_endings():
    assert A.needs_confirmation(399) and not A.needs_confirmation(400)
    assert [A.ending(v) for v in (0, 399, 400)] == ["fired", "passing", "perfect"]


def test_all_shelved_zero_valid_is_fired(ach):
    p = A.Progress()
    got = A.on_exit(ach, p, A.ExitRecord(0, 3072, 5000, False))
    assert got == ["ach_fired"] and not p.special_stage_unlocked


def test_all_shelved_399_valid_awards_nothing(ach):
    p = A.Progress()
    A.on_valid_rows_changed(ach, p, 399)
    assert A.on_exit(ach, p, A.ExitRecord(399, 3072, 5000, False)) == []
    assert "ach_grand" not in p.awarded and not p.special_stage_unlocked


def test_400_valid_under_time_without_magic(ach):
    p = A.Progress()
    reached = A.on_valid_rows_changed(ach, p, 400)
    assert {"ach_first_row", "ach_intermediate", "ach_veteran", "ach_grand"} <= set(reached)
    got = A.on_exit(ach, p, A.ExitRecord(400, 3072, 3 * 3600 - 1, False))
    assert set(got) == {"ach_efficiency", "ach_antimagic"} and p.special_stage_unlocked
    assert A.on_ultimate_used(ach, p) == ["ach_overtime"]


def test_400_valid_with_magic_over_time(ach):
    p = A.Progress()
    A.on_valid_rows_changed(ach, p, 400)
    assert A.on_exit(ach, p, A.ExitRecord(400, 3072, 3 * 3600, True)) == []


def test_no_double_awards(ach):
    p = A.Progress()
    first = A.on_exit(ach, p, A.ExitRecord(0, 3072, 1, False))
    second = A.on_exit(ach, p, A.ExitRecord(0, 3072, 1, False))
    assert first == ["ach_fired"] and second == []
    assert A.on_valid_rows_changed(ach, p, 50) and A.on_valid_rows_changed(ach, p, 50) == []


def test_ultimate_locked_before_a_perfect_exit(ach):
    with pytest.raises(ValueError):
        A.on_ultimate_used(ach, A.Progress())
