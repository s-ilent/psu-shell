# SDF asset/runtime contract — E18

These formats are deliberately distinct; do not relabel a manifest to bypass a version check.

| Producer | Identity | Geometry | Status |
|---|---|---|---|
| tools/font_bake/bake.py, schema 2 | native metric row/key/width | padded bitmap distance field, opacity_u8 | native reference and possible native-only symbols |
| tools/font_bake/bake_outline.py, schema 3 | native row/key, Rodin ProN B outlines | variable padded plane relative to original glyph origin | preferred main text, offline tool |
| graphics/tools/pack_font_sdf.py, schema 1 / PSUSDF1 | complete expanded-alpha SHA-256 inventory | fixed 80x80 tiles for 20x20 native cells | optional integrated runtime |

The pending PSUSDF2 follow-up (#34) adds native mode, width, key, row and packed bitmap fingerprint, but still accepts fixed 80x80 tiles. Identity alone does not establish compatibility with schema 3.

## Acceptance requirements

- Preserve native metric row identity and advance. Never infer identity solely from Unicode or a transient atlas cell.
- Preserve padded plane bounds, glyph origin, baseline and distance range. Prove fixed-cell containment or extend private geometry and UV mapping. Do not squeeze, clip or silently reposition overhangs. Retain centring, clipping, shadow passes, UI scaling and replay parity.
- If bitmap-derived symbols are supported, preserve opacity_u8 for the 23 low-coverage-only glyphs. Do not replace vector main text with bitmap-derived fields.
- Test deterministic conversion, missing/corrupt/unsupported packs, native fallback, overhang, variable plane geometry, small text, device reset and replay. Real GPU shader compilation and gameplay remain separate gates.
- Source fonts and original bitmaps stay local. Derived atlas redistribution needs rights verification. E18 ships no real pack, with SDFFont=0 by default.

See [native font research](../research/aoti-offline/FONT.md), [bakers](../tools/font_bake/README.md), [runtime pack](sdf-runtime-pack.md) and [runtime integration](sdf-runtime-integration.md). E18 independent synthetic tests and original PE checks establish tool/installer readiness, not native typography or actual Rodin atlas quality.

## E19 resolution

PSUSDF2 and PSUSDF3 are integrated. The schema-3 Rodin converter validates the padded plane [-6,22] on both axes at 4x, range +/-2 native pixels, and emits native-keyed 112x112 tiles. It rejects other plane geometry rather than stretching it. Full native mode-0 rectangles may expand to the padded plane; partial rectangles retain native screen positions. Native advance and deferred queue remain unchanged. See [native identity](sdf-native-identity.md) and [Rodin runtime](sdf-rodin-runtime.md). PSUSDF1/2 remain supported. The contributor's actual pack audit is recorded separately; this integration reran synthetic pack, file, cache, identity and geometry tests, not the real pack or native GPU. Parent clip boundaries, the native extra row below size 18, small-text coverage and device/replay runtime behavior remain acceptance requirements. Bitmap schema 2 remains independent. No pack is bundled and SDFFont remains off by default.

## E23 resolution — compressed and calibrated Rodin

PSUSDF4 is integrated, retaining PSUSDF1/2/3 compatibility and native fallback. The calibrated schema-3 baker uses one native-pixel transform and six explicitly verified alternate outlines; native advances, keys and geometry contract are unchanged. The contributor's calibrated 8167-tile PSUSDF4 is 19336117 bytes, SHA256 `3cf66646d933dc1a96e6164e2b13e6d69f1fb2a94a625635584cd7607e62dcd0` (18.44 MiB versus 97.95 MiB PSUSDF3). See [calibration](sdf-rodin-alignment.md), [alternates](sdf-rodin-variants.md), [compression](sdf-compressed-pack.md) and [fast paths](sdf-runtime-fastpath.md). Earlier pack hashes are not the calibrated asset identity.

E22's dormant graphics policy is preserved: prepare the font pack and pinned 94-glyph ASCII cache on final device creation/reset if the SDF feature or live graphics testing is prepared, even if SDF rendering starts disabled. Observed native page locks are retained under the dormant policy. A pack found only on a later live-enable retry uses lazy caching until the next device creation/reset. The user can toggle rendering without changing the INI; pack and native source assets are not bundled. ASCII cache allocation or upload failure uses the existing lazy path; unknown or invalid glyphs keep native rendering.

Track E reran all seven SDF runtime suites, four synthetic font-baker suites, an actual compressor-to-C-decoder round trip of 128 synthetic tiles (both raw and compressed blocks, deterministic bytes and CRC rejection), 340 sampled mixed and 1024 combined HighFPS mapped plans, signature/rollback and E22 UI/graphics command tests, and both x86 DLL builds. Default/all patch manifests match E22. The exhaustive 65536 mixed sweep exceeded the command timeout. Real asset bake/pack checks remain the prior A/C contributor evidence, not a new run; the exact font/pack were not available in this runner. Windows typography, clipping, device behavior, startup and frame timings remain unverified. No game/font/derived asset bytes are committed.
