# M0b and M0c results

Run on the owner's PC on 29 Nov 2026. Raw CSVs: `docs/spikes/data/M0b_A.csv`, `M0b_B.csv`, `M0c.csv`. Runner: `Tools/run_bench.ps1`. Scene code: `Source/Shelfwright/Private/Bench/ShelfwrightBench.cpp`. Setup: packaged **Development** build, 1920x1080 windowed, engine 5.8.4, RTX 5060 Ti, one run per scenario (no repeats).

## Read this first: limits of these numbers

- The 5060 Ti is much faster than the Standard-tier target (RTX 2060 / RX 6600). Verdicts for Standard are therefore **provisional extrapolations**, not measurements. A real 2060-class run is a HUMAN_TODO item.
- One run per cell, no repeats. Differences under about 0.5 ms are noise.
- The owner's editor was open (baseline VRAM about 6.3 GB), so VRAM figures are deltas.
- Not measured: Substrate on/off, Nanite and custom-depth outlines (Q3), MegaLights (needs hardware ray tracing in 5.8, which D2 excludes), candle Niagara and dust, the Compat tier (no GTX 1080 class card), a real pickup hitch (there is no pickup action in the bench; `stack_pull_bottom` is the closest stand-in).
- The bench scene uses engine basic shapes and one emissive material, not final art.

## M0b: book store (3,072 books)

A = 3,072 naive simulating actors. B = pooled swap (instanced static meshes far away, a 320-body physics pool near the camera, group wake with hysteresis).

| Phase | Variant | p50 ms | p99 ms | max ms | awake avg / max |
|---|---|---|---|---|---|
| walk | A | 6.07 | 8.03 | 9.3 | 0 / 0 |
| walk | B (16 groups per frame) | 6.33 | 8.92 | **30.5** | 8.6 / 40 |
| walk | B (2 groups per frame, final) | 6.34 | 7.97 | 8.9 | 8.1 / 33 |
| throw 20 | A | 6.15 | 7.95 | 11.6 | 14.7 / 44 |
| throw 20 | B (16 groups per frame) | 5.80 | 8.55 | 12.4 | 4.5 / 147 |
| throw 20 | B (2 groups per frame, final) | 5.92 | 12.97 | 15.5 | 5.2 / 134 |
| stack, pull bottom | A | 6.13 | 7.69 | 7.8 | 2.4 / 10 |
| stack, pull bottom | B (final) | 5.88 | 6.86 | 7.5 | 1.1 / 9 |
| wake all (nudge) | A | 6.12 | **23.26** | **39.17** | 111 / **3,072** |
| wake all (nudge) | B (final) | 5.88 | 7.22 | 9.1 | 4.3 / 153 |

VRAM delta over baseline: A 1,722 MB, B 1,734 MB (same assets).

Answers to the plan's questions, with the evidence limits above:

- **Q1 Can naive actors work?** Only while they sleep. Asleep, A costs about the same as B. When everything is woken, A breaks the 60 fps budget (p99 23.3 ms, max 39.2 ms, 3,072 awake bodies). Naive actors are not safe in the real game, where the player can disturb many books.
- **Q2 Does the pooled swap hold 60 fps?** Yes on this GPU: B's p99 is at most 8.9 ms in every phase and awake bodies never exceed 153 (target: under about 300). Frame time is CPU or present bound near 6 ms, GPU 4.3 to 4.6 ms.
- **Q3 Outlines with Nanite:** not measured. Stays open (PLAN E21).
- **Hitch:** the 30.5 ms walk frame came from converting up to 16 groups (about 160 bodies) in one frame. Capping at 2 groups per frame brought the walk worst frame to 8.9 ms (same 775 swaps). Single run each; `docs/spikes/data/M0b_B_16groups.csv` keeps the old run. Throw-phase p99 rose to 13.0 ms (max 15.5 ms, still under 16.7); one run, cause not isolated.

**Decision (⚠ provisional, reversible):** adopt the pooled swap (B), with at most 2 groups converted per frame, as the book store design. The decision text with the four questions is in `docs/ENGINE_NOTES.md`.

## M0c: lighting matrix (1080p, same scene, p99 frame ms)

GI: none / Lumen Lite (`r.Lumen.FinalGatherMethod=0`) / Lumen (`=1`). Virtual shadow maps on, screen percentage 100, unless stated. Budget: 16.7 ms.

| Real lights | GI none | Lumen Lite | Lumen |
|---|---|---|---|
| 0 | 7.1 | 10.4 | 11.9 |
| 4 | 8.4 | 11.7 | 13.6 |
| 8 | 9.7 | 13.2 | 15.0 |
| 16 | 12.1 | 16.3 | 17.2 (fail) |
| 32 | 16.9 (fail) | 19.7 (fail) | 21.9 (fail) |

Other cells at 8 lights (p99 ms): virtual shadow maps off: none 8.0, Lumen Lite 10.1, Lumen 11.6 (saves 1.7 to 3.5 ms against VSM on). Screen percentage 75 with VSM on: none 8.0, Lumen Lite 11.3, Lumen 12.7 (saves 1.6 to 2.4 ms).

Reading it:

- Each extra shadowed light costs about 0.3 ms average on this GPU. Over no GI (average frame time, 0 lights), Lumen Lite adds about 1.8 ms and full Lumen about 3.4 ms, so Lumen Lite is roughly twice as cheap, which matches Epic's claim in this scene.
- VRAM delta peaked at 2,415 MB over baseline during the M0c run.
- **Provisional budget (⚠):** on this GPU, Lumen Lite plus up to about 8 real shadowed lights holds 60 fps at p99. A 2060-class card is roughly 2 to 2.5 times slower on GPU time, so for **Standard** plan about **4 real lights per view** with Lumen Lite, VSM on, and screen percentage 75 as the first fallback. This extrapolation is UNVERIFIED.
- The candle rule (PLAN 5.5) stands: flames are emissive plus Niagara; only the few nearest the player are real lights.
- MegaLights: `r.MegaLights.EnableForProject` description says hardware ray tracing is required. D2 keeps ray tracing off for Standard, so MegaLights is High-tier only and was not run. This is a tension with the brief and is recorded in `docs/DECISIONS.md`.
- Compat: undecided. Needs a GTX 1080 class card (HUMAN_TODO).
- Substrate: not measured, left as the project has it.

