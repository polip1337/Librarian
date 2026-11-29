# M7b: Atmosphere assets

Branch `feat/m7b-audio-vfx`, stacked on unmerged `feat/m8-achievements` (`533b720`). Pull requests 10 and 11 are still open, so this pull request targets `feat/m8-achievements` (D-M7B-BASE). `origin/main` is the M5 merge.

## What works
`MS_LibraryBed` is a MetaSound graph built by `Tools/create_atmosphere_assets.py`. Its inputs are Completion, Reverb, Music, Ambience, ZonePitch and Chime. Reverb lowers the ambience filter cutoff. Zone pitch scales both tones. When the asset loads, the PCM bed stays silent. `NS_RowGlow`, `NS_Dust`, `NS_FloorReveal` and `NS_ZoneRestore` are our Niagara systems. Each copies the engine Minimal sprite emitter, because a from-scratch emitter crashes (D-M7B-EMITTER). Glow attaches to the nearest valid rows, capped at 8, 24, 64 and 128 by quality preset. Dust, floor reveal and the ten zone systems follow the mix, and `fx.Niagara.QualityLevel` follows the same preset. Rate scales are 0.35, 0.55, 0.8 and 1.0.

## Evidence (29 Nov 2026, owner's PC, NVIDIA GeForce RTX 5060 Ti)
- `Tools/build.ps1` exit 0 (`Saved/Logs/build-20261129-223720.log`).
- `Tools/test.ps1` exit 0. Pytest 59 passed. Automation exit 0 (`Saved/Logs/automation-20261129-223825.log`). `Shelfwright.Atmosphere.Parameters` Success.
- `python -m solver` from `Tools/`: all checks passed, medians 5, 23, 50, 86, 189.
- PIE `-SWSelfTest=M7b` on `L_Library`: `SW_SELFTEST_DONE result=PASS` on `UEDPIE_0_L_Library`. Log: bed=1, zones=10, glows=0 (no row valid yet), completion=0, reverb=0.150, gpu=NVIDIA GeForce RTX 5060 Ti, frame=8.33 ms. Screenshot `docs/evidence/m7b/pie_01_dust.png`.

## Unverified or open
Re-measure the glow caps on a 2060-class GPU (HUMAN_TODO step 5, D-M7B-BUDGET). The Minimal emitter does not yet read `User.SpawnRate`, so the quality scale changes how many glow systems exist and sets `fx.Niagara.QualityLevel`, and the particle spawn rate inside one system stays the template default. Reverb is a filter cutoff, not a convolution send. Independent verification is in `docs/verification/2026-11-29-M7b.md`.
