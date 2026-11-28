"""Deterministic generation of original series titles and blurbs.

All vocabulary is original to this project. Quality is placeholder-grade by design:
the output lives in Data/ and can be hand-edited without touching code.
"""
from __future__ import annotations

from typing import Callable

NOUNS: dict[str, str] = {
    "1A": "Griffin|Basilisk|Marsh Troll|Moss Wolf|Ember Fox|Glass Eel|Hollow Stag|Night Heron|Stone Boar|Thornback|Cave Moth|River Drake",
    "1B": "Comet|Eclipse|Zodiac|Meridian|Horoscope|Constellation|Orbit|Omen|Star Chart|Lodestar|Solstice|Nebula",
    "1C": "Curse|Ward|Hex|Seal|Banishing|Jinx|Sigil|Talisman|Binding|Counterspell|Malediction|Charm-Breaker",
    "1D": "Lullaby|Ballad|Refrain|Hymn|Overture|Lyre|Chorus|Serenade|Cadence|Round|Anthem|Dirge",
    "1E": "Ossuary|Wraith|Shade|Grave-Lantern|Ghoul|Requiem|Crypt-Key|Pale Rite|Marrow|Revenant|Bone-Cart|Wake",
    "1F": "Hawk-Skin|Willow Form|Fur Change|Lizard Shift|Mist Shape|Bear Mantle|Otter Turn|Heron Guise|Stone Skin|Moth Wing|Fox Step|Gill Gift",
    "1G": "Rune-Lathe|Amulet|Gauntlet|Lantern|Signet|Crown-Frame|Enchanted Loom|Warding Ring|Spell-Anvil|Charm Chain|Glyph Plate|Mirror-Frame",
    "1H": "Veil|Whisper|Gloom|Footfall|Cloak|Dusk Path|Silent Door|Hush|Lamp-Snuffer|Umbra|Pickpocket's Rule|Moonless Night",
    "1I": "Mirage|Reflection|Phantom Hall|Glamour|Looking-Glass|Dream Door|False Light|Echo Room|Mirror Maze|Afterimage|Masque|Vanishing Stair",
    "1J": "Familiar|Circle|Calling|Pact|Gate-Keeper|Summoner's Chalk|Spirit Door|Herald|Binding Name|Invocation|Conduit|Guest From Beyond",
    "1K": "Salve|Poultice|Mending|Fever-Cure|Bedside Spell|Bone-Setting|Healer's Hand|Tonic|Sickroom|Bandage|Recovery|Clear Breath",
    "1L": "Blessing|Vigil|Chapel Light|Pilgrim|Benediction|Sanctuary|Dawn Prayer|Consecration|Shrine|Halo|Relic|Absolution",
    "1M": "Flame|Tempest|Frostbite|Quake|Lightning|Ember|Torrent|Avalanche|Whirlwind|Scorch|Hailstorm|Magma",
    "1N": "Elixir|Crucible|Alembic|Philtre|Retort|Tincture|Reagent|Distillation|Cauldron|Brew|Essence|Vial",
    "2A": "Shield-Wall|Spear Drill|Banner|Vanguard|Sword Form|Siege Camp|Garrison|Battle Line|Pike Square|Sentry|Skirmish|Standard",
    "2B": "Longbow|Fletching|Quiver|Wind Reading|Crossbow|Target Field|Arrow-Wright|Hunter's Stance|Bowstring|Range|Sling Shot|Hawk-Eye",
    "2C": "Pantry|Hearth|Laundry|Broom|Window-Sill|Kettle|Candle-Wick|Doorstep|Larder|Garden Gate|Washday|Mending Basket",
    "2D": "Fraction|Theorem|Ledger Sum|Geometry|Algebra|Prime|Proof|Compass Work|Ratio|Abacus|Sequence|Equation",
    "2E": "Pigment|Charcoal|Fresco|Sculpture|Easel|Glaze|Lithograph|Loom Pattern|Mosaic|Palette|Sketchbook|Gilding",
    "2F": "Roster|Steward's Book|Timetable|Inventory|Delegation|Audit Trail|Workshop|Guild Hall|Supply Chain|Memo|Chair's Gavel|Schedule",
    "2G": "Market|Tariff|Coinage|Trade Route|Ledger|Bazaar|Credit|Harbour Toll|Merchant|Barter|Treasury|Price",
    "2H": "Village|Custom|Festival|Guild|Clan|Census|Neighbour|Council Hall|Tradition|Caravan Camp|Crowd|Kinship",
    "2I": "Memory|Habit|Dream Study|Temper|Attention|Fear|Impulse|Sleep|Thought|Instinct|Mood|Perception",
    "2J": "Virtue|Paradox|Good Life|Reason|Doubt|First Principle|Wisdom|Dialogue|Duty|Truth|Free Will|Meaning",
    "2K": "Statute|Writ|Verdict|Charter|Deed|Tribunal|Oath|Precedent|Clause|Bailiff|Appeal|Decree",
    "2L": "Courtship|Masked Ball|Love Letter|Garden Tryst|Rival Suitor|Promise|Serenade Night|Ballroom|Elopement|Heartbreak|Wedding Eve|Reunion",
    "2M": "Locked Study|Missing Heir|Poisoned Cup|Forged Will|Night Train|Cipher|Alibi|Lantern Murder|Vanished Ledger|False Witness|Secret Stair|Last Clue",
    "2N": "Dynasty|Siege|Treaty|Migration|Founding|Plague Year|Coronation|Conquest|Harvest War|Exile|Archive Fire|Border",
    "2O": "Wire|Engine|Lamp Without Flame|Timetable of Trains|Pocket Mirror|Hum|Signal|Paper Currency|Glass Pane|Tower of Steel|Cable|Lever",
    "2P": "Trap Hall|Lower Gallery|Torch Route|Stair Pit|Mapmaker|Delve Log|Sump|Collapsed Tunnel|Bone Cellar|Vault Door|Lantern Descent|Echo Cavern",
    "2Q": "Verb|Declension|Rune Script|Idiom|Syllable|Glossary|Accent|Alphabet|Proverb|Dialect|Cipher Tongue|Grammar",
}

ADJ = (
    "Ancient|Forgotten|Silver|Crimson|Quiet|Hidden|Gilded|Winter|Restless|Gentle|Hollow|Bright|Wandering|Final|Northern|"
    "Patient|Painted|Salted|Little|Grand|Second|Wild|Hallowed|Amber|Faithful|Borrowed|Midnight|Sunlit|Crooked|Ninth"
).split("|")
PLACES = "Valley|Harbour|Marches|Orchard|Citadel|Moor|Archipelago|Hollow|Plateau|Estuary|Spire|Cloister".split("|")

PATTERNS: list[Callable[[str, str, str], str]] = [
    lambda n, a, p: f"The {a} {n}",
    lambda n, a, p: f"{n} of the {a} {p}",
    lambda n, a, p: f"A Primer of {n}",
    lambda n, a, p: f"Principles of {n}",
    lambda n, a, p: f"The {n} Compendium",
    lambda n, a, p: f"{a} {n}: A Practical Guide",
    lambda n, a, p: f"Tales of the {a} {n}",
    lambda n, a, p: f"{n} and the {a} {p}",
]

BLURBS = [
    "A patient survey of {t}, written for readers who prefer examples to theory. Each volume picks up where the last one stops.",
    "Follows {t} from first principles to daily practice. The later volumes assume you have read the earlier ones.",
    "An illustrated guide to {t}, with margin notes from several generations of readers.",
    "Collects the best-known lessons on {t} in one long, slightly opinionated series.",
    "A working scholar's notes on {t}. Dry in places, delightful in others.",
    "Explains {t} with maps, diagrams and a great many cautionary stories.",
    "A gentle introduction to {t} that grows steadily more demanding with every volume.",
    "Gathers accounts of {t} from travellers, apprentices and the occasional sceptic.",
]


def _rnd(r, n: int) -> int:
    return int(r.random() * n)


def make_title(section_id: str, r, used: set[str]) -> str:
    nouns = NOUNS[section_id].split("|")
    for _ in range(2000):
        n = nouns[_rnd(r, len(nouns))]
        a = ADJ[_rnd(r, len(ADJ))]
        p = PLACES[_rnd(r, len(PLACES))]
        t = PATTERNS[_rnd(r, len(PATTERNS))](n, a, p)
        if t not in used:
            used.add(t)
            return t
    raise RuntimeError(f"could not find a unique title for section {section_id}")


def make_blurb(topic: str, r, used: set[str]) -> str:
    for _ in range(200):
        text = BLURBS[_rnd(r, len(BLURBS))].format(t=topic)
        if text not in used:
            used.add(text)
            return text
    return BLURBS[0].format(t=topic)
