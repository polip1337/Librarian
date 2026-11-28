# M0c: lighting and hardware spike (measurement plan)

Status: **plan only, nothing measured.** Written 28 Nov 2026 on a Linux cloud VM with no Unreal Engine or GPU. All frame-rate figures are targets. Run on the Windows PC. Parent model for the decision: Claude Fable 5.2 (high); for the test map: Claude Sonnet 5.5 (high).

## Tiers under test (D2)

| Tier | Hardware | Features |
|---|---|---|
| Standard | RTX 2060 / RX 6600 class | Nanite, Lumen Lite, Virtual Shadow Maps; no MegaLights; no global hardware ray tracing |
| High (optional) | Stronger | Standard plus MegaLights |
| Compat | GTX 1080 class | Decided here: Lumen Lite if it holds, else baked-look lighting with fewer real lights |

Facts from Epic's 5.8 pages (read, not run): Lumen Lite is Beta, medium quality, about 2x faster than high-quality Lumen, supported on PC, view-dependent indoors; Lumen GI, reflections and MegaLights need RTX 2000 / Arc A or newer. See `docs/ENGINE_NOTES.md`.

## Test map

One representative library room: Nanite shelves and books (generated meshes only, free-only policy D3), a high ceiling, two windows, a floor, about 40 candles, 4 chandeliers, one hero lamp, dust Niagara. All materials procedural or CC0. Walk path scripted.

## Matrix

| Axis | Values |
|---|---|
| GI | Lumen Lite; Lumen (high); none with baked-look ambient |
| Real shadow-casting local lights in view | 0, 4, 8, 16, 32 (rest emissive plus Niagara flame: the candle rule) |
| Substrate | on, off |
| Virtual Shadow Maps | on, off |
| MegaLights | off (Standard), on (High card only) |
| Resolution | 1080p native; 1080p at 75% screen percentage |

Console variable names must be read from the 5.8 console before use; they are UNVERIFIED here. Hardware ray tracing is already `False` in `Config/DefaultEngine.ini` (needs an editor restart to take effect).

## Measurements

For each cell: average and 1% low frame time (`stat unit`), GPU time and top passes (`stat gpu`), VRAM, one Unreal Insights trace for the worst cell. Run in a packaged Development build.

## Decisions to record in `docs/ENGINE_NOTES.md`

1. The real-light budget per view (a number, stored in a scalability setting).
2. Whether Substrate stays on (default D-SUBST).
3. Whether Lumen Lite holds 60 fps at 1080p on Standard.
4. The Compat approach, or a statement that Compat is dropped.
5. A single check of High (MegaLights) on a capable card.

Missing hardware: if no GTX 1080 class card is available, Compat stays undecided and is stated as such. Nothing here requires buying hardware.
