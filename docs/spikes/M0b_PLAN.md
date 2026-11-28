# M0b: physics and book-store spike (measurement plan)

Status: **plan only, nothing measured.** Written 28 Nov 2026 on a Linux cloud VM with no Unreal Engine, so there is no prototype source and no result. Every number below is a target or a calculation, not a measurement. Run it on the Windows PC with Unreal Engine 5.8 (see `docs/HUMAN_TODO.md`). Parent model for the decision: Claude Fable 5.2 (high); for the prototype: Claude Sonnet 5.5 (high).

## Questions (from `docs/PLAN.md` 5.4)

1. Does a representation swap hold 60 fps at 1080p on the Standard tier (RTX 2060 / RX 6600 class) with all 3,072 books scattered, while walking, picking up and throwing?
2. How do stacked far books behave when the book under them is picked up?
3. Do custom-depth outlines work on instanced and Nanite book meshes?
4. How many shadow-casting lights does a zone afford in the Standard tier (shared with M0c)?

## Arithmetic that frames the test (calculated here, 3,072 books)

| Quantity | Value |
|---|---|
| Books | 3,072 (1,376 + 1,696) |
| Awake physics bodies budget | fewer than about 300, which is 9.8% of all books |
| Books that must be non-physical at any time | at least 2,772 |
| Carried at once (base 3, up to 8) | 3 to 8 |
| Spine-label atlas at 256 x 64 per book | 3,072 x 16,384 px = 50.3 million px, one 8192 x 8192 atlas (67.1 million px) |

## Variants to build and compare

| Variant | Far books | Near books | Notes |
|---|---|---|---|
| A. Naive | 3,072 simulating actors | same | Baseline; expected to fail the budget, proves the problem |
| B. Pooled swap | Instanced static mesh instances at fixed transforms, no physics | Pooled actors with physics inside an activation radius, with hysteresis | The hypothesis in 5.4 |
| C. Kinematic far | Far books are non-simulating components with collision only | As B | Fallback if B has a hitch on swap |

## Scenario and metrics

- Test map: a greybox hall, 85 bookcases in a grid, all 3,072 books loose and scattered across floors and shelves.
- Scripted passes: walk the hall; pick up and stack 3 and 8 books; throw 20 books at a pile; pick up a book from the bottom of a stack of 10; walk through a zone boundary.
- Record per variant: average and 1% low frame time from `stat unit`; GPU time from `stat gpu`; awake body count from the physics stats (command names UNVERIFIED for 5.8; read them from the console); memory; the longest single frame during pickup (hitch). Capture an Unreal Insights trace for the worst pass.
- Settings: 1920 x 1080, Standard tier from `docs/spikes/M0c_PLAN.md`, packaged Development build (not PIE), warm shader cache.

## Acceptance (from `docs/PLAN.md` M0b)

At least 60 fps at 1080p on the Standard tier with all books scattered while walking, picking up and throwing; fewer than about 300 awake bodies; no hitch on pickup. The decision is written to `docs/ENGINE_NOTES.md` covering the four questions.

## What a Cloud agent can prepare once the PC confirms the build works

A pure C++ book-record array and swap logic with automation tests; no gameplay claims until built.
