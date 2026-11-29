# M4a: Greybox zone graph

Branch `m4a-greybox-zones` (stacked on `m3-books-at-scale`).

## What works
Coordinates come from `Tools/shelfwright/layout.py` and are stored on `layout_graph.json` as `placement`. `ALibraryLayout` on `L_Library` spawns 10 zones on levels -1 through 3, 85 bookcases, 400 empty rows, every connector kind, a gate sign per locked zone, and a foyer board of ten plaques. Gates open from a progress snapshot and stay open across save and load. `-run=ExportPlacedLayout` writes `Saved/Layout/placed_graph.json`.

## Evidence (29 Nov 2026, owner's PC)
- `python -m solver` all checks passed. `python -m solver.placed` OK on `Data/layout_graph.json`, on the self-test export, and on the commandlet export (10 zones, 400 rows, 25 connectors, 11 kinds). `python -m pytest`: 52 passed.
- Editor build exit 0. Automation exit 0, including `Shelfwright.Zones.GateEval` and `Shelfwright.Zones.OpenStaysOpen` (15 tests).
- Standalone and real PIE self tests: `SW_SELFTEST_DONE result=PASS`. Log: 10 zones, 400 rows, 11 kinds, nearest row under 800 cm in Z1, Z4, Z5, Z10 and Z3, `gates_persist=PASS`. PIE armed on `UEDPIE_0_L_Library`.
- Screenshots in `docs/evidence/m4a/`. The foyer board reads Z1 open and the other zones locked with their row counts (Z5 jump, Z9 sprint, Z10 stones). The Z3 sign reads `Locked: 0/20 rows`.

## Unverified or open
2060-class GPU. Walking a character through all 400 rows was not done; reachability is the solver graph plus the five teleports. Abilities are test grants until M5 (D-GATE-PROGRESS). Plaque text is a short form of the gate line so it fits the greybox board.
Compare: https://github.com/polip1337/Librarian/compare/m3-books-at-scale...m4a-greybox-zones
