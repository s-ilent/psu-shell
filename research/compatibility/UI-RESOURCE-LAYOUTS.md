# UI project, font-map and indexed texture resources

Source: owner-supplied PSU Archive Explorer snapshot c01f86528e1ee86e363c612be27eec0e8e55d765, ZIP SHA-256 9edbb0c99614b920f7a37c9d79021233b953a9ee8ba9ca4e67dbee012fe0ff77. This is a direct static source review and index recount, not a native CSD memory-layout claim. The eleven original Track I payloads do not include the matching UI project archives. See [native CSD coordinates](../aoti-offline/CSD-CAST-COORDINATES.md), [project lifetime](../aoti-offline/CSD-PROJECT-LIFETIME.md), [CSD timing](../aoti-offline/CSD-TIMING.md) and [native font](../aoti-offline/FONT.md). Do not substitute disk fields for live owner fields.

## XNCP project/scene hierarchy

Models/XncpFile.cs (SHA-256 aca5892978167f30d4eca3306bf999426e7a528c47cfd6832fcf2a257068c2c6) prepends the supplied NXIF/NYIF header, searches for nCPJ, and uses the first NUL-terminated Root string as a relocation anchor. Stored offset O maps to nCPJ position + O - delta. This is a heuristic recovery of relocation bias, not a complete relocation-table parser. All fields below are little-endian in this reader.

| Record | Offsets and meanings read |
|---|---|
| nCPJ | +10 root-node offset, +14 project name offset, +1C font-list offset. |
| Node (child stride 0x18) | +00 scene count, +04 scene-offset array, +08 scene-name dictionary, +0C child count, +10 contiguous child-node array. Scene dictionary stride 8: name offset and scene index. |
| Scene (reader requires 0x4C bytes) | +04 Z index float, +08 frame-rate float, +1C/+20 subimage count/table, +24/+28 cast-group count/table, +2C/+30 cast-name count/table, +34 animation count, +3C animation-name table, +40 aspect ratio float. |
| Subimage (0x14) | Texture index DWORD followed by four floats (top-left XY and bottom-right XY). |
| Cast group (0x10) | +00 cast count, +04 array of cast offsets. |
| Cast-name dictionary (0x0C) | Name offset, group index, cast index. |
| Animation-name dictionary (8) | Name offset, index. This is **not** a decoder of animation curves, keyframes or their evaluation. |
| Font list | Count, 8-byte descriptor table offset, 8-byte name/index dictionary offset. XNCP reader consumes only the character count from each font descriptor. |

Names are decoded as Shift-JIS. Scene and font IDs are explicit indices rather than necessarily dictionary row order. The reader flattens the recursive node graph into a scene collection; it does not establish how the native project activates or layers all children. Recursion has no visited-node cycle check; count caps are tool heuristics.

## Cast and related blocks

Source describes a 0x50-byte PSU cast, explicitly distinct from a 0x74-byte external template. The following are source observations:

| Offset | Field |
|---|---|
| 00, 08 | Reserved DWORDs, reported constant 1; **not enabled flag**. |
| 04 | Draw-type DWORD: 0 none, 1 sprite, 2 font. |
| 0C–28 | Eight floats in top-left, bottom-left, top-right, bottom-right XY order. |
| 2C | Reported sentinel 0x7FFF. |
| 30 | Cast-info offset. |
| 34 | Unresolved flags/enum. |
| 38 | Reported shared pointer. |
| 3C | Reported constant 0x20. |
| 40 | Material-info offset. |
| 44, 48 | Font character string and font name offsets. |
| 4C | Reported padding. |

Cast-info block (reader requires 0x30 bytes): +00 disabled DWORD (zero means enabled), +04/+08 XY translation, +0C rotation, +10/+14 XY scale, +18 unparsed, +1C color DWORD, +20/+24/+28/+2C four gradient colors (TL, BL, TR, BR). Material-info +00 is read as signed texture index. Do not infer its remaining fields or whether all corner floats use normalized UV, layout or other coordinates without actual asset/native comparison.

Editing in the reference changes selected scalar bytes in the original payload. It does not rebuild a general CSD graph. ToRaw subtracts the member base from words at supplied relocation sites and skips out-of-range locations. This needs verification against the actual container contract, especially optional/null pointers. No source code imported.

## XNCF external font maps

Models/XncfFile.cs SHA-256 f50a9d10af639761d9caa7b966080da23ea711ffd719684dc67f4043c5849939. The nCFL chunk reader uses +10 font count, +14 descriptor table offset, +18 ID table offset, relative to the chunk magic. Descriptor rows are 8 bytes (character count, glyph-map offset), name rows are 8 bytes (name offset, font index), glyph rows 8 bytes (32-bit character code, 32-bit subimage index). Unlike XNCP's scene-name dictionary, this reader labels descriptor i with dictionary row i rather than performing a lookup by explicit ID. Verify order before using it as a general map.

Relocation heuristic first probes zero delta, then seeks a wrapper filename string and tests candidate biases against the first font/glyph table. A successful probe is not proof of every pointer's validity. The reader limits fonts to 256 and per-font characters to 4096. Do not treat those caps as native limits. Actual glyph character encoding, atlas coordinates and fallback must be checked with a matching XNCP, XNT and texture; do not conflate with the sega.bin/segafon.bin engine-font path.

## Specialized UI XNR

Models/XnrFile.cs SHA-256 9f9948cf9b8668a84576c66e14ad9104a97632fea2ca934d3f3b345f86a56ee1. This reader searches for NXR magic in a reconstructed buffer, then treats **everything from magic +8** as LE float32 values grouped into pairs, with an optional trailing odd float. This is an exploratory editor representation, not decoded structures. In particular, the generic NXR root-offset word at +8 can be interpreted as a float by this algorithm. Do not infer semantic point counts, edit all words as coordinates, or apply this parser to unrelated NXR resources. Per-filename dispatch in PsuFiles.cs is deliberately selective; WindowConvert.xnr, window_rel.xnr, ad_icon.xnr and ad_icon_all.xnr are examples. Native consumers must establish individual table semantics.

## RIPC indexed texture

Models/RipcFile.cs SHA-256 794bfd74b5dba6acb04751018411550b559a1325ad3514def9440006de012013. Reader recognizes signature RIPC rather than filename extension. LE header: +08 chunk flags (bit 0 image present), +12 palette count ushort, +18 image-block offset. Palette starts +20 with BGRA byte order (ARGB DWORDs). The source comment identifies +16 palette depth, but parser does not validate it. At image-block offset +0x10: unknown short, width/height/depth signed shorts, length DWORD; reader starts pixels at image-block +0x1C, size length - 16. Note this exact code boundary, not a guessed size based on the comment's header illustration. It selects 4bpp indexed for depth 4 and 8bpp otherwise, copies a contiguous byte range into a bitmap; no explicit row-by-row stride or nibble-order validation. Do not infer original row alignment or general palette semantics from that preview code. No RIPC payload checked; a filename index with zero .ripc suffixes does not exclude RIPC inside .bin.

## Matching acquisition sets

Recounted the supplied gzip index using case-insensitive leaf patterns. Counts are paths, not unique payloads.

| Family | Paths | Outer IDs |
|---|---:|---:|
| .xncp | 157 | 33 |
| .xncf | 6 | 3 |
| WindowConvert.* | 3 | 3 |
| window_rel.* | 6 | 3 |
| ad_icon.* | 9 | 3 |
| ad_icon_all.* | 6 | 3 |
| Option.xnr | 3 | 3 |
| .ripc | 0 | 0 |

Three coherent UI cohorts: 866846b780cb87bcd54430c245e1f5e2, 994eb1f177ecb66d37e721650d7cfe2f, a386cd9f072b74425a1e70f57b74ebc5. Each has interface.xncf and window.xncf, WindowConvert.xnr, window_rel.xnr/xnt, ad_icon.xnr/xnt/xvr, ad_icon_all.xnr/xvr and Option.xnr. The restored [AOTI identity manifest](../../docs/research/archive-aoti-resource-identities.tsv) identifies a386cd9f072b74425a1e70f57b74ebc5 as ga_window.nbl and 994eb1f177ecb66d37e721650d7cfe2f as ga_window_w.nbl. The two named archives have exactly the same 26 indexed filenames: 12 XVR, four XNT, five XNR, two XNCF and three XNCP. The atlas names include ad_actionpallet001/002/004, ad_icon, ad_icon_all, ad_icon_full, ad_mainmenu_icon, ad_cut_in_chat001/002, ad_fukidashitex, ad_kasantex_all and ad_off_only. The three project files are interface.xncp, window.xncp and public_only.xncp. No ad_actionpallet003 in these named cohorts; this does not prove absence in all platforms or builds.

The same manifest resolves ga_window_cm.nbl (81b7ea915fd6d441120156c1b96ada98) and ga_window_cm_w.nbl (64444e24ddf86cdc08c2d3ceac2990a7). Their 17 indexed filenames match exactly: three project/list pairs charamake, charamake_back01 and charamake_back02 (.xncp/.xnt); 11 XVR (back01..04, charamake01..03, cm_scrl_01..04). This identifies coherent creation-screen resources distinct from general UI and model appearance tables. Filename-set equality is not payload equality, nor does it establish the selection logic of _w archives. The third general-UI ID above remains unmatched by the archived manifest. Use original matched assets for cross-reference validation. No need to import historical UI editor implementation or reintroduce superseded coordinate patches.


## Original artwork and font-reference evidence

Source: archived conversation **Q - Upscale UI Graphics.md**, 5314 rendered lines, 2026-12-12 export (conversation 6b1c295f-4dac-83ec-88a6-99251b9f9763). Re-read the entire indexed transcript and compared surviving atlas research on the topic branch, pinned to [05eb070](https://github.com/s-ilent/psu-shell-dev/tree/05eb070fe6fab76e4b5bbf4c84df2aa546c29417/tools/ui-atlas). This section preserves observations about original artwork and reusable asset identity, not the numbered reconstruction history or a certification of replacement textures. The Library contains ga_window.zip and the supplied planetary fonts but did not permit raw-byte materialization in this pass. Original image/font measurements below are explicitly historical reported measurements; the correspondence counts were freshly derived from committed source metadata.

### Atlas geometry and source layers

The initial three source texture exports in the transcript (lines 19–32) are ad_actionpallet001 (256x256), ad_actionpallet004 (256x256), and ad_icon_all (512x512). Earlier analysis reported zero-alpha coverage 50.9%, 53.7%, 48.8% respectively and grayscale visible pixels 99.2%, 100%, 97.0%. The latter two exports exhibit strongly quantized alpha values (multiples of 16). These observations describe supplied WebP exports, not a confirmed native texture pixel format, original compression, or proof of runtime tinting. Later raw Xbox 360 sources provide a separate and stronger comparison basis.

The committed [weapon correspondence metadata](https://github.com/s-ilent/psu-shell-dev/blob/05eb070fe6fab76e4b5bbf4c84df2aa546c29417/tools/ui-atlas/experiment56/weapon-correspondence.json), Git blob 340a521f104f1cc2fce4e478671f8991a1c111ca, contains 25 unique manually identified native Xbox 360 pairs between ad_icon_all and the larger ad_actionpallet002. Ten pairs use 18x18 small / 32x32 large rectangles; fifteen use 36x18 / 64x32. Rectangle coordinates are half-open pixel bounds in those original decoded atlases. Original fit compares area-averaged resampled large alpha with small premultiplied mean RGB, with independent scale, translation and gain; foreground IoU ranges 0.74576–0.98235 (median 0.92632), MAE 5.15377–12.03690 out of 255 (median 8.06632). These are archived cross-source-fit values, not measurements of the latest reconstructed vectors. The finite errors and differing backing treatments show why the two observed atlases cannot simply be treated as exact nearest-neighbour copies. PC equivalence, native format, sprite-index meaning and matching XNR definitions remain unverified. The 25-record source map remains on the topic branch; do not duplicate or overwrite it with the earlier experiment inventories.

The [shared motif map](https://github.com/s-ilent/psu-shell-dev/blob/05eb070fe6fab76e4b5bbf4c84df2aa546c29417/tools/ui-atlas/shared-motifs.json), blob d2bf1c748aae43f6678323f70113e42890c47fef, retains ten inventory symbols at native y=142, x=72 through 234 with pitch 18. Nine have visually corresponding 32x32 regions in ad_actionpallet004 (eight pairs of variants and one single variant); x=234 has no confirmed action match. Labels are visual descriptions, not verified status-effect IDs. The x=216 bent cane has two corresponding action rectangles (64,64)-(96,96) and (160,96)-(192,128). The symbol at x=180 has four crosshair extensions; x=234 is a spoked hexagon, not a circular reticle. The owner corrections and multiple source observations supersede earlier shape approximations. The layered source analysis distinguished translucent black weapon backing plates from framed status symbols with a shared opaque white rim and additional interior luminance layers (transcript lines 5200–5230); not all visible RGB is a single coverage mask. Runtime blend/alpha and atlas-tint behavior still require native evidence.

### Baked Latin text versus native engine font

Owner clarification at transcript lines 1494–1525 separates the 57 identified keyboard-label regions in ad_icon_all from the small HUD lettering. This matters because early Rodin comparisons were made against the wrong glyph set.

| Region | Source text |
|---|---|
| Upper keyboard labels (20) | F1–F12, B S O K DEL ESC EXIT SPACE |
| Lower keyboard labels (37) | Alt, 1–9 and 0, A–Z |
| Separate small HUD lettering | - / 0–9 E H I L; M P R S T X EXP; HP LV LEVEL UP GH; FULL |

The owner identified the keyboard labels as Rodin. Historical fittings favored FOT-Rodin ProN B for the lower block, adjusted B for function keys, and adjusted M for several upper labels; these are fitting results, not a confirmed original rasterization recipe. The small HUD lettering is distinct; the supplied DFP SoGei W7 and related W9 candidate were studied and approximate the geometric source style, but the exact original face/weight is not established. Do not substitute ordinary engine font metrics for baked atlas text or treat a fitted typeface as a proven original. The independently verified [native font pipeline](../aoti-offline/FONT.md) and outline-bake tooling have separate ownership.

### Planetary alphabets and repeated badges

The transcript's original font inspection (lines 3118–3167) reports internal names psu_motwov, psu_neudaiz and psu_parum, each 221 glyphs, 219 mapped characters, 1024 units per em, version 1.00, TrueType quadratic outlines with hinting and SEGA copyright metadata. Upper/lower outlines were reported identical except Neudaiz Q. These are historical metadata observations; original files were not reopened in this pass, and no licence for redistribution or native runtime encoding has been established.

The owner specifically identified Parum A as a source for action-palette symbols. The historical comparison (lines 3181–3204) found two instances in ad_actionpallet004, at (160,32) in the hexagonal badge and (64,160) in the circular badge. Their isolated original alpha masks were reported pixel-identical after a one-texel offset in each axis. A 108-character screening ranked Parum A first; the later eight-orientation screen did not establish any further matches and was ambiguous even on that control. This is a documented original-artwork association with a stronger owner confirmation than the other speculative planet-symbol matches. The topic branch's [ring and planetary-font note](https://github.com/s-ilent/psu-shell-dev/blob/05eb070fe6fab76e4b5bbf4c84df2aa546c29417/tools/ui-atlas/experiment24.md) already preserves the negative result and reconstruction receipt. Do not import commercial font bytes or extracted outlines, nor infer planet, item or gameplay semantics for a symbol from its letterform alone.

### Acquisition and scope

The original transcript ends when ga_window.zip is provided. Its exact Library identity is available but raw materialization was denied; no contents or PC-to-Xbox parity independently verified here. The matched XNCP/XNCF/XNT/XNR cohorts above remain the appropriate original structured-resource acquisition target. The branch's current approved-artwork workflow is not part of the native game-system reference. No earlier fitting code, obsolete textures, intermediate coverage percentages, speculative status IDs, original artwork or font data were restored to main.
