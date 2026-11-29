"""Design source of truth for the Shelfwright library.

Everything here is a tunable default (see docs/ASSUMPTIONS.md and docs/DECISIONS.md).
The generator turns it into Data/*.json; nothing else should hard-code these numbers.
"""
from __future__ import annotations

from typing import Any

SEED_DEFAULT = 20261128

TOTAL_ROWS = 400
TOTAL_BOOKS = 3072
MAGIC_ROWS, MAGIC_BOOKS = 172, 1376
SOCIETY_ROWS, SOCIETY_BOOKS = 228, 1696
MIN_VOLUMES, MAX_VOLUMES = 3, 10
KEYSTONE_COUNT = 26
SPELL_MAX_LEVEL_EXPANDED = 4
SPELL_MAX_LEVEL_CLASSIC = 5
STRAY_FRACTION = 0.25
FOYER_STRAY_CAP = 150
STARTER_SERIES_VOLUMES = 10

# (section id, display name, group, zone, rows, size weights, cover palette)
# Names are original Shelfwright wording; the brief's names live only in tests/original_names.txt.
_P_MAGIC = {10: 0.62, 8: 0.1, 5: 0.18, 3: 0.1}
_P_FIVE = {5: 0.7, 10: 0.2, 3: 0.1}
_P_SMALL = {3: 0.75, 5: 0.1, 10: 0.15}
_P_OUTWORLD = {5: 0.6, 10: 0.4}
_P_BIG = {10: 0.85, 8: 0.1, 5: 0.05}

SECTIONS: list[dict[str, Any]] = [
    {"id": "1A", "name": "Creature Lore", "group": "magic", "zone": "Z1", "rows": 12, "w": _P_MAGIC, "palette": ["green", "brown", "white", "grey"]},
    {"id": "1K", "name": "Restorative Magic", "group": "magic", "zone": "Z1", "rows": 12, "w": _P_MAGIC, "palette": ["white", "gold", "teal"]},
    {"id": "1L", "name": "Sacred Magic", "group": "magic", "zone": "Z1", "rows": 12, "w": _P_MAGIC, "palette": ["white", "gold", "blue"]},
    {"id": "1M", "name": "Elemental Magic", "group": "magic", "zone": "Z2", "rows": 14, "w": _P_FIVE, "palette": ["red", "orange", "blue", "teal"]},
    {"id": "1N", "name": "Alchemy", "group": "magic", "zone": "Z2", "rows": 14, "w": _P_FIVE, "palette": ["green", "teal", "orange", "gold"]},
    {"id": "1G", "name": "Artifice and Enchantment", "group": "magic", "zone": "Z2", "rows": 12, "w": _P_MAGIC, "palette": ["gold", "grey", "blue"]},
    {"id": "1I", "name": "Illusion Craft", "group": "magic", "zone": "Z3", "rows": 12, "w": _P_MAGIC, "palette": ["purple", "blue", "teal"]},
    {"id": "1H", "name": "Shadow Craft", "group": "magic", "zone": "Z3", "rows": 12, "w": _P_MAGIC, "palette": ["black", "grey", "purple"]},
    {"id": "1F", "name": "Shapeshifting", "group": "magic", "zone": "Z3", "rows": 12, "w": _P_MAGIC, "palette": ["green", "brown", "orange"]},
    {"id": "1C", "name": "Hexes and Wards", "group": "magic", "zone": "Z4", "rows": 14, "w": _P_MAGIC, "palette": ["black", "red", "grey"]},
    {"id": "1E", "name": "Death Arts", "group": "magic", "zone": "Z4", "rows": 12, "w": _P_MAGIC, "palette": ["black", "red", "grey"]},
    {"id": "1B", "name": "Stars and Omens", "group": "magic", "zone": "Z5", "rows": 12, "w": _P_MAGIC, "palette": ["blue", "gold", "purple"]},
    {"id": "1D", "name": "Verse and Melody Magic", "group": "magic", "zone": "Z5", "rows": 12, "w": _P_MAGIC, "palette": ["gold", "red", "teal"]},
    {"id": "1J", "name": "Conjuration", "group": "magic", "zone": "Z5", "rows": 10, "w": _P_MAGIC, "palette": ["purple", "red", "gold"]},
    {"id": "2C", "name": "Household Magic", "group": "society", "zone": "Z6", "rows": 14, "w": _P_SMALL, "palette": ["teal", "orange", "grey"]},
    {"id": "2D", "name": "Numerics", "group": "society", "zone": "Z6", "rows": 14, "w": _P_SMALL, "palette": ["blue", "grey", "gold"]},
    {"id": "2E", "name": "Fine Arts", "group": "society", "zone": "Z6", "rows": 12, "w": _P_BIG, "palette": ["orange", "purple", "teal"]},
    {"id": "2F", "name": "Stewardship", "group": "society", "zone": "Z7", "rows": 12, "w": _P_BIG, "palette": ["grey", "brown", "blue"]},
    {"id": "2G", "name": "Commerce", "group": "society", "zone": "Z7", "rows": 12, "w": _P_SMALL, "palette": ["gold", "green", "grey"]},
    {"id": "2H", "name": "Society Studies", "group": "society", "zone": "Z7", "rows": 12, "w": _P_SMALL, "palette": ["brown", "orange", "grey"]},
    {"id": "2K", "name": "Statute and Law", "group": "society", "zone": "Z7", "rows": 12, "w": _P_SMALL, "palette": ["red", "grey", "brown"]},
    {"id": "2I", "name": "Mind Studies", "group": "society", "zone": "Z8", "rows": 12, "w": _P_BIG, "palette": ["teal", "blue", "grey"]},
    {"id": "2J", "name": "Philosophy", "group": "society", "zone": "Z8", "rows": 12, "w": _P_BIG, "palette": ["white", "grey", "gold"]},
    {"id": "2L", "name": "Romance Fiction", "group": "society", "zone": "Z8", "rows": 12, "w": _P_SMALL, "palette": ["red", "purple", "orange"]},
    {"id": "2M", "name": "Mystery Fiction", "group": "society", "zone": "Z8", "rows": 12, "w": _P_BIG, "palette": ["black", "green", "grey"]},
    {"id": "2A", "name": "Arms and Tactics", "group": "society", "zone": "Z9", "rows": 12, "w": _P_BIG, "palette": ["red", "grey", "brown"]},
    {"id": "2B", "name": "Bowcraft", "group": "society", "zone": "Z9", "rows": 12, "w": _P_BIG, "palette": ["green", "brown", "orange"]},
    {"id": "2N", "name": "Chronicles", "group": "society", "zone": "Z10", "rows": 17, "w": _P_BIG, "palette": ["brown", "green", "orange"]},
    {"id": "2O", "name": "Outworld Notes", "group": "society", "zone": "Z10", "rows": 17, "w": _P_OUTWORLD, "palette": ["brown", "green", "grey"]},
    {"id": "2P", "name": "Delving", "group": "society", "zone": "Z10", "rows": 17, "w": _P_BIG, "palette": ["brown", "grey", "black"]},
    {"id": "2Q", "name": "Tongues", "group": "society", "zone": "Z10", "rows": 17, "w": _P_BIG, "palette": ["purple", "teal", "gold"]},
]

# Bookcases per section (rows split as evenly as possible, each in [3, 6]); 85 in total.
BOOKCASES_PER_SECTION = {
    "1A": 3, "1K": 3, "1L": 2, "1M": 3, "1N": 3, "1G": 2, "1I": 3, "1H": 3, "1F": 2,
    "1C": 3, "1E": 3, "1B": 2, "1D": 3, "1J": 2,
    "2C": 3, "2D": 3, "2E": 3, "2F": 3, "2G": 3, "2H": 2, "2K": 2,
    "2I": 3, "2J": 3, "2L": 2, "2M": 2, "2A": 3, "2B": 2,
    "2N": 4, "2O": 4, "2P": 3, "2Q": 3,
}
# Section 1A splits 5/4/3 so the starter bookcase (first seeded playout step) has 5 rows.
BOOKCASE_SPLIT_OVERRIDES = {"1A": [5, 4, 3]}
STARTER_BOOKCASE = "Z1-1A-B01"

ZONES: list[dict[str, Any]] = [
    {"id": "Z1", "name": "Foyer and Reading Room", "levels": [0], "start": True},
    {"id": "Z2", "name": "East Elemental Wing", "levels": [0, 1]},
    {"id": "Z3", "name": "West Mind and Shadow Wing", "levels": [0, 1]},
    {"id": "Z4", "name": "Undercroft", "levels": [-1]},
    {"id": "Z5", "name": "North Tower", "levels": [1, 2, 3]},
    {"id": "Z6", "name": "Mezzanine Gallery", "levels": [1]},
    {"id": "Z7", "name": "Scholars' Hall", "levels": [2]},
    {"id": "Z8", "name": "Humanities Gallery", "levels": [2]},
    {"id": "Z9", "name": "Martial Annex", "levels": [0]},
    {"id": "Z10", "name": "Deep Archive and Observatory", "levels": [2, 3]},
]

# Gate thresholds are levers for the pacing solver (see Tools/solver/pacing.py).
GATE_ROWS = {"Z2": 55, "Z3": 20, "Z4": 120, "Z5": 135, "Z6": 110, "Z7": 130, "Z8": 150, "Z9": 100, "Z10": 250}
Z10_KEYSTONES_REQUIRED = 10


def _rows(n: int) -> dict[str, Any]:
    return {"type": "RowsCompletedTotal", "n": n}


def gate_conditions() -> dict[str, dict[str, Any] | None]:
    g = GATE_ROWS
    return {
        "Z1": None,
        "Z2": _rows(g["Z2"]),
        "Z3": _rows(g["Z3"]),
        "Z4": {"type": "And", "args": [{"type": "BookcaseComplete", "bookcase": "Z1-1L-B01"}, _rows(g["Z4"])]},
        "Z5": {"type": "And", "args": [{"type": "AbilityOwned", "ability": "high_jump"}, _rows(g["Z5"])]},
        "Z6": _rows(g["Z6"]),
        "Z7": _rows(g["Z7"]),
        "Z8": _rows(g["Z8"]),
        "Z9": {"type": "And", "args": [{"type": "AbilityOwned", "ability": "sprint"}, _rows(g["Z9"])]},
        "Z10": {"type": "And", "args": [_rows(g["Z10"]), {"type": "KeystoneBookcasesCompleted", "n": Z10_KEYSTONES_REQUIRED}]},
    }


# Keystone seed: (bookcase id, display name, reward). Reward kinds:
#   minor:<ability>  spell_unlock:<spell>  spell_rank:<spell>:<rank>  utility:<ability>
KEYSTONES: list[tuple[str, str, str]] = [
    ("Z1-1A-B01", "Primer Case", "spell_unlock:sort"),
    ("Z1-1K-B01", "Apothecary Case", "spell_unlock:shelf_guide"),
    ("Z1-1L-B01", "Sanctum Case", "minor:high_jump"),
    ("Z2-1N-B01", "Alchemist's Bench Case", "minor:sprint"),
    ("Z2-1G-B01", "Artificer's Case", "minor:carry_plus_3"),
    ("Z2-1M-B01", "Elemental Tome Case", "spell_unlock:assemble"),
    ("Z3-1I-B01", "Mirror Case", "spell_unlock:insight"),
    ("Z3-1H-B01", "Shadow Case", "utility:waystone_network"),
    ("Z4-1C-B01", "Ledger of Wards Case", "spell_rank:shelf_guide:2"),
    ("Z4-1E-B01", "Ossuary Case", "spell_rank:insight:2"),
    ("Z5-1B-B01", "Constellation Case", "minor:carry_plus_2"),
    ("Z5-1J-B01", "Conjurer's Case", "spell_rank:sort:3"),
    ("Z6-2D-B01", "Numerals Case", "utility:book_trolley"),
    ("Z6-2C-B01", "Household Hex Case", "spell_unlock:auto_shelving"),
    ("Z7-2G-B01", "Ledger Case", "spell_rank:sort:2"),
    ("Z7-2K-B01", "Tribunal Case", "spell_rank:insight:3"),
    ("Z7-2H-B01", "Survey Case", "spell_rank:sort:4"),
    ("Z8-2J-B01", "Lyceum Case", "spell_rank:shelf_guide:3"),
    ("Z8-2I-B01", "Reflection Case", "spell_rank:assemble:2"),
    ("Z8-2L-B01", "Courtship Case", "spell_rank:shelf_guide:4"),
    ("Z9-2A-B01", "Armoury Case", "spell_rank:assemble:3"),
    ("Z9-2B-B01", "Quiver Case", "spell_rank:auto_shelving:2"),
    ("Z10-2N-B01", "Annals Case", "spell_rank:insight:4"),
    ("Z10-2O-B01", "Outworld Case", "spell_rank:assemble:4"),
    ("Z10-2P-B01", "Delver's Case", "spell_rank:auto_shelving:3"),
    ("Z10-2Q-B01", "Polyglot Case", "spell_rank:auto_shelving:4"),
]

SECRET_DOOR_BOOKCASE = "Z4-1E-B02"

# kind, from, to, one_way, requires ability, opens_when (condition), books_only, shortcut
CONNECTORS: list[dict[str, Any]] = [
    {"id": "C01", "name": "East arch", "kind": "arch", "from": "Z1", "to": "Z2"},
    {"id": "C02", "name": "Balcony door", "kind": "door", "from": "Z2", "to": "Z1", "one_way": True, "shortcut": True},
    {"id": "C03", "name": "West arch", "kind": "arch", "from": "Z1", "to": "Z3"},
    {"id": "C04", "name": "Crypt stairs", "kind": "stairs", "from": "Z1", "to": "Z4"},
    {"id": "C05", "name": "Dumbwaiter", "kind": "lift", "from": "Z1", "to": "Z4", "carry_limited": True},
    {"id": "C06", "name": "Secret passage", "kind": "secret_door", "from": "Z4", "to": "Z3",
     "opens_when": {"type": "BookcaseComplete", "bookcase": SECRET_DOOR_BOOKCASE}},
    {"id": "C07", "name": "Grand stairs", "kind": "stairs", "from": "Z1", "to": "Z6"},
    {"id": "C08", "name": "East ladder", "kind": "ladder", "from": "Z2", "to": "Z6"},
    {"id": "C09", "name": "Upper west door", "kind": "door", "from": "Z3", "to": "Z6"},
    {"id": "C10", "name": "Tower door", "kind": "door", "from": "Z6", "to": "Z5"},
    {"id": "C11", "name": "Tower ledge", "kind": "ledge", "from": "Z2", "to": "Z5", "requires": "high_jump"},
    {"id": "C12", "name": "Tower spiral", "kind": "spiral", "from": "Z5", "to": "Z5", "internal": True},
    {"id": "C13", "name": "Upper gallery stairs", "kind": "stairs", "from": "Z6", "to": "Z7"},
    {"id": "C14", "name": "Humanities stairs", "kind": "stairs", "from": "Z6", "to": "Z8"},
    {"id": "C15", "name": "Gallery bridge", "kind": "bridge", "from": "Z7", "to": "Z8"},
    {"id": "C16", "name": "Courtyard door", "kind": "door", "from": "Z1", "to": "Z9"},
    {"id": "C17", "name": "East courtyard gate", "kind": "door", "from": "Z2", "to": "Z9"},
    {"id": "C18", "name": "Annex side door", "kind": "door", "from": "Z9", "to": "Z3", "one_way": True, "shortcut": True},
    {"id": "C19", "name": "Archive door", "kind": "door", "from": "Z8", "to": "Z10"},
    {"id": "C20", "name": "Observatory bridge", "kind": "bridge", "from": "Z5", "to": "Z10"},
    {"id": "C21", "name": "Observatory stair", "kind": "stairs", "from": "Z10", "to": "Z6", "one_way": True, "shortcut": True},
    {"id": "C22", "name": "Tower chute", "kind": "chute", "from": "Z5", "to": "Z1", "one_way": True, "books_only": True},
    {"id": "C23", "name": "Hall chute", "kind": "chute", "from": "Z7", "to": "Z1", "one_way": True, "books_only": True},
    {"id": "C24", "name": "Archive chute", "kind": "chute", "from": "Z10", "to": "Z1", "one_way": True, "books_only": True},
    {"id": "C25", "name": "Waystone network", "kind": "waystone", "from": "*", "to": "*", "requires": "waystone_network", "fast_travel": True},
]

# major: casting sets the anti-magic flag. loose_books_per_level 0 means "every loose book that fits the spell".
# radius_cm 0 means the spell does not care about distance.
SPELLS: list[dict[str, Any]] = [
    {"id": "sort", "cooldown_s": 5.0, "hotkey": 1, "target": [5, 15], "classic_unlock_rows": 3,
     "major": False, "loose_books_per_level": 8, "radius_cm": 0},
    {"id": "shelf_guide", "cooldown_s": 5.0, "hotkey": 2, "target": [20, 45], "classic_unlock_rows": 25,
     "major": False, "loose_books_per_level": 1, "radius_cm": 0},
    {"id": "insight", "cooldown_s": 20.0, "hotkey": 3, "target": [37, 62], "classic_unlock_rows": 50,
     "major": True, "loose_books_per_level": 0, "radius_cm": 1200},
    {"id": "assemble", "cooldown_s": 10.0, "hotkey": 4, "target": [75, 125], "classic_unlock_rows": 100,
     "major": True, "loose_books_per_level": 6, "radius_cm": 1500},
    {"id": "auto_shelving", "cooldown_s": 10.0, "hotkey": 5, "target": [150, 250], "classic_unlock_rows": 200,
     "major": True, "loose_books_per_level": 0, "radius_cm": 800},
]

# Numbers the runtime must not hard-code. Speeds are centimetres per second. Jump values are JumpZVelocity.
PROGRESSION: dict[str, Any] = {
    "base_carry": 3,
    "carry_plus_3": 3,
    "carry_plus_2": 2,
    "recall_limit": 20,
    "trolley_capacity": 8,
    "ceremony_seconds": 2.0,
    "insight_highlight_seconds": 8.0,
    "skill_points_per_row": 1,
    "foyer_zone": "Z1",
    "walk_speed": 450,
    "sprint_speed": 700,
    "jump_z": 450,
    "high_jump_z": 700,
    "catalogue_levels": ["off", "section", "section_and_bookcase"],
}

MINOR_ABILITIES = ["high_jump", "sprint", "carry_plus_3", "carry_plus_2"]
UTILITY_ABILITIES = ["waystone_network", "book_trolley"]

# Cover colours that are deliberately shared across sections (sorting traps).
TRAPS: list[dict[str, Any]] = [
    {"id": "white_covers", "sections": ["1K", "1L", "2J"], "note": "White covers span three unrelated categories."},
    {"id": "purple_covers", "sections": ["1I", "1J"], "note": "Purple spans illusion and conjuration."},
    {"id": "black_red_covers", "sections": ["1C", "1E"], "note": "Black and red span hexes and death arts."},
    {"id": "earth_covers", "sections": ["2N", "2O", "2P"], "note": "Earth tones span chronicles, outworld notes and delving."},
    {"id": "outworld_vs_tongues", "sections": ["2O", "2Q"], "note": "Outworld notes versus language primers."},
    {"id": "delving_vs_creatures", "sections": ["2P", "1A"], "note": "Dungeon surveys versus creature lore."},
    {"id": "romance_vs_law", "sections": ["2L", "2K"], "note": "Contract-themed romances versus statute books."},
    {"id": "dragons_are_conjuration", "sections": ["1J", "1A"], "note": "Dragon summoning is conjuration, not creature lore."},
    {"id": "transmutation_is_alchemy", "sections": ["1N", "1F"], "note": "Transmutation is alchemy, not shapeshifting."},
    {"id": "chanting_is_verse", "sections": ["1D", "1C"], "note": "Spell-chanting is verse magic, not hexes."},
]

# Hand-written trap series: (section, title, decoy section, topic hint for the blurb)
TRAP_SERIES: list[tuple[str, str, str, str]] = [
    ("1J", "The Wyrm-Binding Codex", "1A", "calling a dragon by its true name"),
    ("1J", "Drakes Called by Name", "1A", "summoning drakes to a circle"),
    ("1N", "Lead into Gold: Notes on Transmutation", "1F", "turning one substance into another"),
    ("1N", "Transmuting the Common Stone", "1F", "changing stone by recipe and flame"),
    ("1D", "Chants for the Open Road", "1C", "chanting spells on long journeys"),
    ("1D", "The Cadence of Incantation", "1C", "the metre and breath of spoken spells"),
    ("2O", "Handbook of the Humming Boxes", "2Q", "machines from a world without magic"),
    ("2O", "Glass Rectangles and Distant Voices", "2Q", "outworld devices and their strange customs"),
    ("2Q", "Verbs of the Draconic Tongue", "2O", "conjugating the old dragon language"),
    ("2Q", "Elvish for Wanderers", "2O", "phrases for travellers in the forest realms"),
    ("2P", "Atlas of Trapped Corridors", "1A", "surveying dungeon halls and their snares"),
    ("1A", "Habits of the Cave Goblin", "2P", "how goblins live and hunt"),
    ("2L", "The Marquess's Contract of Hearts", "2K", "a romance told through a signed contract"),
    ("2K", "Terms of a Binding Marriage Settlement", "2L", "the legal wording of marriage settlements"),
]
