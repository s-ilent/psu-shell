# Private-use glyph ranges and PSUC glyph-cache ABI

Refs #44/#1/#3/#82. Complements TEXT-CONTROLS.md, ../aoti-offline/FONT.md and FONT-PROFILES.md. The three supplied executable identities are pinned. The online-named aliases are byte-identical. Preferred-image VAs, read-only static evidence. No new hook or font data.

## The same code may be a stream token and a glyph

The previously verified control-length classifier returns one for F480..F4FF (128 potential keys) and F500..F5FF (256 potential keys). The binary control interpreter also recognizes both ranges and returns one without changing the supplied style or substitution output. However, the main layout does not call that interpreter for these ranges. At the following sites it checks F600..F8FF; outside that range it branches into the ordinary glyph path. The 23-byte comparison/branch block is identical in all three images.

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Main layout control gate | 4B82A0 | 4B8100 | 4BB520 |
| Main glyph metric call | 4B84D6 | 4B8336 | 4BB756 |
| Main glyph cache call | 4B86B6 | 4B8516 | 4BB935 |
| Main glyph enqueue call | 4B874E | 4B85AE | 4BB9CD |
| Metric lookup | 4BA410 | 4BA270 | 4BD6C0 |
| Bitmap-row lookup | 4B8DC0 | 4B8C20 | 4BC040 |
| TTextInput line-fit metric call | 4BFFE8 | 4BFEA8 | 4C42A8 |

The main glyph path reads the full WORD into BX, calls metric lookup, uses unsigned DL width in its scaled width calculation, and if its drawing gates permit, obtains the native cache slot and enqueues the glyph. TTextInput line fitting independently excludes F600..F8FF from ordinary measurement, but NOT F480..F5FF, and calls the same metric lookup. Its original width+2 accumulation remains unchanged. These ranges can therefore contribute actual measured/visible width. The control-length helper's result is a consumed-WORD count, not a statement of zero width. This is not a complete census of alternate text renderers, filters, or protocol consumers.

## Resource-defined glyph identity

The two native font lookup routines binary-search the same three-byte metric record structure: big-endian 16-bit native key and one-byte width. Both return row index EAX and width DL. The bitmap-row search and layout metric search have identical search/fallback/return instruction bodies (75 bytes) across the three executables. Layout lookup additionally checks for keys below 20h and returns -1/width zero for that case. A missing key falls back to row 276h. Prior actual offline archive audit in FONT.md established that this row is 25A0, and that de_font.nbl contained 8312 metric/bitmap rows. The fallback does not prove a requested key exists; do not substitute an outline based on the fallback identity.

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Resource binding | 4B9130 | 4B8F90 | 4BC3E0 |
| Separate layout binding | 4BA4A0 | 4BA300 | 4BD750 |
| Member resolver | 755F60 | 742FE0 | 770B10 |
| Name pointer sega.bin | 9A0994 | 98FE2C | 9C774C |
| Name pointer segafon.bin | 9A0998 | 98FE30 | 9C7750 |

Both binding paths resolve segafon.bin then sega.bin, and derive metric count by dividing the latter member byte count by three. The member names and four resolver call edges per build are independently verified. Names alone do not establish identical asset contents. The earlier real archive audit remains offline evidence only. No de_font.nbl or member payloads mounted for this turn; exact-title and broader Library searches found no usable source. Consequently no individual F480/F500-range glyph image, presence count, controller-button semantics or PSUC asset equivalence is asserted. The previous font research identified native private-use fallback glyphs for the Rodin bake; this study does not equate all of those glyphs with these two ranges.

For future SDF/font changes, preserve native key, row, mode, width and bitmap fingerprint. Current offline SDF native-key resolver already enforces exact key/width and does not silently admit row 276h as an unknown key (graphics/modules/font_sdf_native_key.inc). Preserve that contract. No suggestion to make all private-use glyphs blank or to interpret them as ordinary Unicode letters. If replacing symbols, verify the actual resource artwork rather than deriving an icon from the codepoint range. Controller prompts might use other CSD resource paths; no positive binding-dependent prompt route established in this pass.

## New PSUC ABI delta

| Function | Offline | Online-named | PSUC |
|---|---|---|---|
| Glyph cache lookup | 4B8E50 | 4B8CB0 | 4BC0D0 |
| Cache population | 4B8FD0 | 4B8E30 | 4BC270 |

Earlier cache lookup passes manager in EAX, stack character key and mode, RET 8. PSUC main caller at 4BB931 pushes mode zero, key EBX, manager EBP before CALL 4BB935. PSUC entry reads key from stack, manager from stack into EBP, and returns with RET 0Ch. All four return instructions checked per build. The prior two complete lookup bodies (368 bytes) are identical; PSUC has independently pinned 400-byte body. All three retain the low-seven-bit key grouping, 12-byte cache records and generation-age checks at this boundary. This does not admit a runtime cache hook.

Population helper receives manager ESI and three stack parameters in earlier builds. PSUC cache-miss calls at 4BC241/4BC258 additionally set EAX=manager; its population entry moves EAX to ESI. The existing population lookup calls to the native bitmap search are verified twice per build. No proposal to transpose the existing offline hook ABI into PSUC. Share with A/C/F.

## Reproduction

    python3 research/compatibility/verify_private_glyphs.py /path/to/reference.zip /path/to/PSUC.exe

Local PASS on three pinned game identities plus alias equality: three identical main control gates, three line-fit gates, six 75-byte lookup-body receipts, three cache-body hashes, three entry signatures, twelve return instructions, twelve resource-name checks and 36 direct edges (width, line-fit, cache, enqueue, two populate, two bitmap lookup, four member resolver per profile). Exact executed script Git blob 45a9e349d657b5e626321ba0302be415afe5a3d5 matches committed file. Static control-flow interpretation, not runtime glyph rendering. No game binaries, font assets, INIs, DLLs or new runtime changes.


## Supplied archive follow-up — actual glyph inventory

The maintainer supplied de_font.nbl again, now directly readable. Its 417792 bytes have SHA-256 8e008968429f37a7047bf666fcb5ae6864377add8cfd97601791b7b4ec6d1f4b, matching the earlier offline audit. Locally extracted with the same NMLL little-endian Blowfish/PRS algorithm; all three member SHA-256 values exactly match FONT.md. This supersedes the missing-asset limitation above, for this specific archive only.

**Neither F480..F4FF nor F500..F5FF is present in the 8312-row metric table.** Nor do those ranges occur in either column of the 7037-entry conversion table. The earlier executable-side observation remains valid: main layout passes these identifiers to its ordinary glyph lookup path, but this resource has no corresponding bitmap. An unmodified direct lookup would return row 276h, key 25A0, width 16. This is not evidence these ranges have a useful visible glyph or represent controller prompts. Other consumers, resources or upstream translation may give the ranges a different purpose; unresolved.

Every Unicode private-use-range metric key (E000..F8FF) is instead in E000..E07F except E07D, 127 consecutive metric rows 7965..8091, width 16 for each. Local nearest-neighbor contact sheet rendered all original 16x16 2bpp bitmaps for visual inspection. Observational groups, not claimed recovered names or transliteration:

| Key range | Count | Visual appearance |
|---|---:|---|
| E000..E023 | 36 | Angular calligraphic fictional script |
| E024..E047 | 36 | Geometric fictional script |
| E048..E06B | 36 | Curved ornamental fictional script |
| E06C..E075 | 10 | Emblem-like symbols |
| E076..E07B | 6 | Dice faces one through six |
| E07C | 1 | Vertical bar |
| E07E..E07F | 2 | Hexagonal symbols |

No claim about alphabet order, planet assignment or individual semantic identities beyond visually apparent dice counts. All private-use bitmaps have maximum 2bpp coverage 3 (255) except E07C with maximum 2 (170). No private-use key in the conversion table's destination column; some first-column numeric values overlap E0xx but those are encoded source keys (Shift-JIS), not private-use glyph identities. Preserve these native rows and original opacity; do not replace with ordinary font shapes. No actual controller button prompts established in this asset. Separate CSD or other resource paths remain candidates.

Reproduce using the existing font extractor on the pinned original archive, then run:

    python3 research/compatibility/verify_private_glyph_assets.py /local/extracted-font-directory

Local PASS: three exact member hashes, 8312 sorted unique metric rows and bitmap cardinality, exact 127 private-use identifiers/rows/widths/peak coverage, 7037 conversion pairs and absence of the previously investigated F480/F500 ranges, fallback row. Exact tested Git blob a02a8bddf35be2acbc692e15c714b3f38bc27049. No original assets or derived glyph sheets committed. This is asset verification, not Windows/gameplay testing or proof of PSUC resource equality.
