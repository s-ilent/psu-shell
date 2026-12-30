# BL01e: optical path as the only setting, glow composite and tuning

2026-12-16, Track C. Follows BL01 to BL01d.

## Candidate gate removed

`PSU_OPTICAL_BLOOM_CANDIDATE` is gone from the source, all four build scripts and the environment. There is no default value to override and no build-script option that can disable optics.

`PSU_BLOOM_TEST_LEGACY` (default 0) remains only so host fixtures can exercise the retired legacy graph. `graphics/test_bloom_live.py` defines it in its own source and `tests/test_graphics_live.py` compiles once with 0 and once with 1. No build script or environment variable sets it. The legacy code paths are retained for those pins.

Verified with no optics-related flag set: the lean and ImGui x86 builds succeed, a compile probe with `#if !PSU_BLOOM_OPTICAL` and `#error` compiles clean, and the built DLL contains `OpticalExtract`, `GlowAdd`, the optical bloom log text and `graphics.effects.glow_captures`.

## Captured glow reaches the scene

The native TGlare post callback restores the scene directly on bypass departures, discarding the authored glare. A confirming session recorded 12532 bypass exits of 12881 departures.

A `GlowAdd` pass now runs at the end of the optical plan. It draws the captured half-size glow snapshot through s0, the sampler path the Raw glow view proves works, with ONE/ONE additive blending, an RGB write mask and the existing authored glow gain. It is admitted only on frames where the native bypass was taken and only in Composite view, so the glare is not double-composited when the native filter runs.

## Tuning controls wired

- Peak retention applies the legacy average-to-max blend to the four-tap optical extraction.
- Spread scales the coarse tent radius in the reconstruction mix.
- Coarse weight scales the per-pass reconstruction weight. The default of 80 now means 80 percent. Set 100 for the previous contribution.

All eleven bloom shader entries compile with the system D3D compiler.

## Debug UI

The Graphics window has six tabs: Render, Light, AO, Bloom, Colour and Tune. Every bloom and glow control is in Bloom and every AO control is in AO. Stage selectors are dropdowns, previews open in resizable floating windows that fill their window, and open ImGui popups are recorded in the pointer-capture hit map so their list items are clickable.

## Runtime acceptance (owner-verified)

- Glow composite: confirmed in game by the owner, described as subtle.
- Peak, spread and coarse-weight sliders: confirmed in game by the owner on 2026-12-16.
- Preview stage dropdown and popup hit fix: confirmed in game by the owner on 2026-12-16.

## Host suite and patch gates

The repository has no CI workflow or single test runner, so the full host suite was assembled from every Python host test under `tests/` and `graphics/` (151 files) and run on both available platforms on 2026-12-16: Windows with the LLVM C/C++ toolchain and ASan runtime, and WSL with the POSIX C toolchain.

- 122 tests pass on at least one platform (64 Windows only, 58 WSL only).
- 26 tests fail identically on a clean main checkout (`04e865d`) and are not regressions. They require privately held reference executables or archives (`--exe` suites, shader-manager PE inputs) or host tooling that is not present here.
- Three deltas against main were found and fixed: the catalog counts in `tests/test_debug_workspace.py`, missing renderer-owner mocks in `tests/test_debug_controls.py`, and a missing include of the optical policy header in `graphics/features/graphics_install.inc`. All three pass after the fix.

Patch gates on the final tree:

- `tools/check_patch_claims.py evidence/patch-claims-aoti-offline.csv`: 294 claims, 0 overlaps.
- `tools/check_patch_claims.py evidence/patch-claims-aoti-offline-all.csv`: 311 claims, 0 overlaps.
- `tools/verify_sites.py` against the pinned `PsuIlluminusOff.exe`: 321 mapped call sites plus every ABI, wrapper, menu, radar, text and owner-scope signature PASS.

No new native hook sites were added. Both x86 proxy builds, lean and ImGui, succeed with no optics-related flag.

## Limits

- The glow buffer receives only the game's authored glare emitters, not general particle effects.
- Visual parity and GPU cost were not measured numerically.
- Host tests do not establish Windows rendering acceptance.
