# Assumptions

Each is data-driven where possible. "Spec" refers to the project brief. Changes since the first plan are marked (v2).

| # | Topic | Default |
|---|---|---|
| 1 | Row to series | One series per row; capacity equals the series' volume count. |
| 2 | Volumes per series | In [3, 10], summing to 1,376 over 172 series and 1,696 over 228 (generator asserts). |
| 3 | Spell levels, Classic | 5 levels, cost equals level, 1 point per row, hotkeys 1 to 5. |
| 4 | Spell ranks, Expanded | 4 ranks, each from a keystone, order-independent; rank above 1 is sealed until the previous rank is owned (v2). |
| 5 | Principal's grade | S, A, B, C, D from weighted valid-row percentage, wrong placements and time. |
| 6 | Special Stage | Small scene with loose books and one ultimate button; unlocked by exiting with 400 valid rows (v2, D6). |
| 7 | Placement hints | Gold when correct, faint red otherwise; on by default. |
| 8 | Movement and carrying | Base carry 3; other values tuned in M2. |
| 9 | Exit door (v2, D6) | Opens when all 3,072 books are shelved, valid or not; confirmation if any row is invalid; endings perfect, passing, fired. |
| 10 | Classic unlock thresholds | Sort at 3 rows, Shelf Guide at 25 rows. |
| 11 | Stray hosting | 25% of series get a stray; host zone threshold lower than home; Foyer cap 150. Generated result: 731 strays. |
| 12 | Keystone count (v2, D7) | 26 = 4 minor + 5 spell unlocks + 15 spell ranks + 2 utilities, about 31% of 85 bookcases. |
| 13 | Pacing metric (v2, D7) | Median rows completed at grant over 1,000 randomised playouts; windows in `docs/DECISIONS.md`. |
| 14 | Playout policy (v2) | Starter bookcase first, then random bookcase order, greedy-completionist within a bookcase. |
| 15 | Row re-validation | Rewards, opened zones and paid points are permanent; counters show current valid rows. |
| 16 | Sort's effect | Sorts the held stack by series. Fan sources differ. |
| 17 | Recall Stone | Re-piles up to 20 unshelved, stuck or out-of-bounds books; never moves shelved books. |
| 18 | Input | Full key rebinding and gamepad support. |
| 19 | Connectors (v2) | 25 connectors C01 to C25. Five extra two-way links (C17, C20 among them) were added so no single connector disconnects the graph; 3 one-way shortcuts; 3 books-only chutes; the waystone network is not counted for reachability. |
| 20 | Gates (v2) | Row thresholds Z2 55, Z3 20, Z4 120, Z5 135, Z6 110, Z7 130, Z8 150, Z9 100, Z10 250; Z4 also needs the Sanctum Case, Z5 needs high jump, Z9 needs sprint, Z10 needs 10 keystone bookcases. |
| 21 | Names | Original wording for all player-facing text; the denylist `Tools/tests/original_names.txt` is checked by a test. |
