# SDF runtime zero-draw fix — 2026-12-16

## Observed failure

Target: AOTI offline PsuIlluminusOff.exe, 3840x2160, ImGui proxy, calibrated
PSUSDF4 psu-font.sdf beside the DLL (8167 entries, SHA256
3cf66646d933dc1a96e6164e2b13e6d69f1fb2a94a625635584cd7607e62dcd0).
The ordinary test log `psu-graphics-trace.log` shows in every device
generation: prebaked pack ready, ASCII preloaded, atlas lock/snapshot, then
`SDF candidate submission reached`, `SDF native font page reached`,
`SDF font state admitted`, **`SDF outline geometry rejected`**, and later
`SDF native key not in font pack`. It never prints `prebaked SDF font active`;
the SDF draw counter stayed zero.

The alternating `SDF native key not in font pack` receipt is expected
per-glyph native fallback for the 145 omitted native rows (141 private-use or
otherwise unmatched keys and four blank glyphs); the pack audit already
matched all 8167 emitted keys to native identities. It is not the blocker:
each generation logs the outline rejection first while a glyph with a valid
pack key is already admitted, then a later glyph hits the missing-key receipt.
Valid-key glyphs still fail before tile binding and draw.

## Native geometry receipt

The current local test executable was disassembled at the established AOTI
offline spans (SHA256 e3075cfc203f7701f4cc6f62982749ea036a3d3759ca8b27439d827229956b0c;
the psu-test copy is identical; constants and addresses match the existing
research spans).

- 0x4B72A1..0x4B72CF compares native font size `[esi+0xc]` with 18.0.
  Sizes below 18 set `k = 1/256` and a one-pixel geometric offset; sizes 18
  and above set `k = 0`. The normal UI text size is 16, so normal text takes
  the extra path. Runtime trace glyph bounds confirm it: 17-pixel-high boxes
  and widths `metric_width + 1` (for example 13 for a width-12 glyph).
- Both native passes (main 0x4B72DC..0x4B73DA and shadow
  0x4B7496..0x4B75E5), using x87 constants 1/256 at 0x909AC8, 1/16 at
  0x909AC4, 256.0 at 0x909A14 and 18.0 at 0x909A4C, produce:
  - `U0 = (col*20 + offx)/256`, `V0 = (row*20 + offy)/256`
  - `U1 = U0 + (offx + ex - 1)/256 + k`
  - `V1 = V0 + (offy + ey - 1)/256 + k`
  - `x1 - x0 = ex*s + k*256`, `y1 - y0 = ey*s + k*256`, with `s = size/16`,
    enqueue fields `ex = metric width`, `ey = 16`.
  Thus the size-below-18 path adds one texel to **both** U and V and one
  pixel to **both** geometric extents. At size 16 (`s = 1`): last U is
  `width`, last V is 16, geometry is `(width+1) x 17`.

## Root cause

`fs_outline_quad_to` in `graphics/modules/font_sdf_outline.inc` validated
`u1 <= width - 1 + .001` and recognized a full native rectangle only as
`u1 == width - 1` with `v1 == 15 || v1 == 16`. The earlier receipt recorded
the size-below-18 extra as vertical only, so U was left at `width - 1`. Every
normal 16 px glyph therefore failed the geometry check on its first admitted
submission, after tile identity and shader compilation succeeded, and fell
back to native before binding or draw. That is the actual zero-SDF-draw
cause; fixing only the missing-key diagnostic would not produce any SDF
draws.

## Change

Semantic source change only in `graphics/modules/font_sdf_outline.inc`:
accept the native right edge up to `width` while keeping V at most 16, and
recognize a full rectangle as either normal `(width-1, 15)` or the native
size-below-18 pair `(width, 16)`. Positions remain expanded over the padded
plane with the native rectangle's own scale estimate (at size 16 the
`width+1` by 17 rectangle maps one source texel per pixel). Partial/clipped
rectangles still preserve native positions and remap only UVs. No change to
lookup, identity, cache, shader, state transaction, metrics, colours,
clipping, shadow/pass order, per-glyph native fallback, profile admission or
patch sites.

`graphics/tests/font_sdf_outline_test.c` now models the real native
geometry: normal `(width-1, 15)` with `width*s` by `16*s` extents, and the
size-below-18 pair `(width, 16)` with `width*s+1` by `16*s+1` extents,
across all 144 cells, widths 4..16, seven scales and five crop states.

## Validation

All eight SDF host suites were run on the branch tip with Windows Python
3.15.2 (Pillow installed; `lz4` 4.4.5 installed for the converter) and the
clang ASan/UBSan runtime DLL on PATH; every suite exited 0:

- `graphics/test_font_sdf_converter.py`: PASS. Round-trips 128 synthetic
  PSUSDF3 tiles through the real offline compressor to PSUSDF4, checks
  deterministic repeat output, raw and compressed blocks, and invokes the C
  decoder/loader suite on the generated pack (exact tile bytes, CRC/offset/
  truncation/rejection cases).
- `graphics/test_font_sdf_outline.py`: PASS, 2,253,900 padded vector glyph,
  clipping, UV and malformed-input guard checks, plus deterministic PSUSDF3
  pack generation, native identities and ten malformed-pack guards.
- `graphics/test_font_sdf_cache.py`: PASS, A8 filtering capability, RGBA
  fallback, descriptor rejection, padded pitch, tile isolation and lock/unlock
  failures.
- `graphics/test_font_sdf_compressed.py`: PASS, file-backed pack Unicode
  sibling path, short reads, reopen/close, malformed header/index/length, six
  injected API failures, tile bounds; PSUSDF4 offsets/truncation/CRC and
  20,000 malformed blocks; 94 ASCII preloads, 27,072 source/destination
  remaps, all read/upload failure positions, reset and duplicate guards.
- Real-tile corpus, run as
  `python graphics/test_font_sdf_compressed.py <v3> <calibrated-v4>` with the
  local historical PSUSDF3 and calibrated PSUSDF4 packs: **8,167 real tiles
  bit-exact, checksum rejection PASS** (all 8,167 keys byte-identical, every
  decoded PSUSDF4 tile compared byte-for-byte with its PSUSDF3 tile, every
  tile's modified CRC rejected, both files consumed to EOF).
  - Fixture provenance: no standalone historical v3 `.sdf` was present on
    disk. The historical calibrated PSUSDF3 artifact was located inside
    `/local/Downloads\PSU-Rodin-calibrated-font.zip` (entry
    `psu-font.sdf`, 102,708,208 bytes, SHA256
    `31bab6b31f1c3920aa43f83aee2897168589fc426ebe2e3c5b69ea2deccceaa2`,
    matching the published calibrated PSUSDF3 receipt in
    `evidence/sdf-rodin-variants.md`; README identifies it as "PSU Rodin
    calibrated font asset (PSUSDF3)" with 8,167 baked tiles, four blank and
    141 native fallbacks). It is an independent historical release artifact,
    not a reconstructed fixture. It was extracted only to the local
    uncommitted path `/local/.tools\tmp\psu-font-v3-calibrated.sdf`.
    The v4 argument was the local calibrated `psu-font.sdf` (19,336,117 bytes,
    SHA256 `3cf66646d933dc1a96e6164e2b13e6d69f1fb2a94a625635584cd7607e62dcd0`,
    header `PSUSDF4`, 8,167 entries).
- `graphics/test_font_sdf_file.py`: PASS, file-backed pack loading and tile
  bounds with injected API failures.
- `graphics/test_font_sdf_lookup_cache.py`: PASS, signed/negative cached
  lookup, all 64 in-place edits, identity/row changes, replacement/reset;
  11 complete state transactions with sampler elision, seven partial binding
  failures and restore retry; 1,000 unrelated draws, legacy/live-key page
  admission, lock/snapshot gates, state query ordering and balanced refs.
- `graphics/test_font_sdf_native_key.py`: PASS, same-bitmap distinct
  identities/tiles, native key mock, malformed identity rejection.
- `graphics/test_font_sdf_pack.py`: PASS, synthetic pack and 1,024 native-cell
  SHA256 cases.
- `tests/test_components.py`, `tests/test_profile_reader.py`,
  `tests/test_graphics_live.py`, `tests/test_framework.py` and
  `tests/test_font.py` pass.
- Full x86 ImGui proxy built with clang-cl targeting
  i686-pc-windows-msvc and Zig 0.15.2: 2,240,000 bytes, SHA256
  fe75bec9afbd4b10b89917073b104a4de45e99c35657c749ac80df4b62f2eef6.
  `tools/verify_imgui_binary.py` passes PE32/x86, single export, system
  imports, DX9 backend and panel markers.

## Remaining runtime acceptance

Host fixtures cannot establish in-game glyph appearance. A Windows gameplay
run is required on the built proxy: install the DLL, `psu-fix.ini` with
`SDFFont=1` and the local `psu-font.sdf`, launch AOTI offline at 3840x2160,
and open text screens. Check `psu-graphics-trace.log` for
`prebaked SDF font active` and a nonzero SDF draw counter, then visually
compare SDF glyphs with the native bitmap baseline at normal and scaled UI
sizes: baseline/placement, padded overhang near clipping boundaries, shadow
and colour passes, missing/private-use symbol native fallback, and reset /
SDF-off behavior.
