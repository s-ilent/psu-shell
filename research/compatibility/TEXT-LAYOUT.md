# Native text layout controls and centering

Refs #44/#1/#3/#82. Follow-up to TEXT-CONTROLS.md and TEXT-PRIVATE-GLYPHS.md. Read-only comparison of three pinned game images; earlier online aliases byte-identical. All addresses are preferred-image VAs. No runtime implementation.

| Boundary | Offline | Earlier online | PSUC |
|---|---|---|---|
| Layout-state helper | 4B91D0 | 4B9030 | 4BC480 |
| Centering helper | 4B9260 | 4B90C0 | 4BC510 |
| Maximum measured line width | 4B92D0 | 4B9130 | 4BC580 |
| Individual line measurement | 4B9C60 | 4B9AC0 | 4BCF10 |
| Layout-state helper call | 4B8396 | 4B81F6 | 4BB616 |
| Centering on newline | 4B824D | 4B80AD | 4BB4CD |
| Centering on wrap | 4B853B | 4B839B | 4BB7BB |

## State transitions

Main layout has three separate byte destinations in its local frame: +19h (normal control processing, initialized to 1), +13h (centering, initialized to 0), +2Bh (additional flag, downstream role unresolved). Offline 4B838A..4B8396 passes pointers to them in ECX, EDI, ESI respectively, with EAX the interpreter result. Helper returns positive consumed count or unchanged value outside recognized signed signals; plain RET.

Both six-entry jump tables normalize identically across profiles. The first table applies if *ECX != 0. The second applies if *ECX == 0.

| Control | Interpreter result | Effect while normal processing enabled | Effect while disabled |
|---|---:|---|---|
| F813 | -1 | *ECX=0 | *ECX=0 |
| F814 | -2 | *ECX=1 | *ECX=1 |
| F81C | -3 | *EDI=1 | No state change |
| F81D | -4 | *EDI=0 | No state change |
| F81E | -5 | *ESI=1 | No state change |
| F81F | -6 | *ESI=0 | No state change |

Each of these six signals returns consumed count 1, including no-change cases. When normal processing is disabled, main layout calls the interpreter with style pointer zero, substitution-output pointer zero. Do not generalize this to all controls being rendered literally, or to every interpreter branch having identical behavior. Do not conflate these binary-stream states with the textual formatter's nt/ut suppression, which is local to alias substitution.

## Centering arithmetic

Main layout recognizes explicit LF (000Ah) and increments its vertical offset by the current glyph-height argument plus 2. CR (000Dh) is skipped without that vertical increment. Immediately following F81D clears the centering byte before the newline-positioning helper. The helper at 4B9260 accepts current-line text ESI, reference text ECX (falls back to ESI if null), enable flag AL, two stack arguments, RET 8 and x87 return. It returns 1.0 when disabled or line pointer is absent. Otherwise calls 4B92D0 for the maximum measured line width and 4B9C60 to measure the current line with the converted supplied width. If the supplied width is >640 it subtracts the current line width from that maximum; otherwise subtracts it from the supplied width. Both branches multiply the difference by 0.5. No clamp of a negative result established. Max-width helper iterates successive line indices until returned width is <=0. It is a measurement routine, not a draw operation.

F81C can trigger immediate recalculation in the main interpreter branch when the current horizontal offset equals 1.0 (finite equality checked via x87 condition codes). The state helper then sets the centering flag. At wrap, main layout tests horizontal offset + scaled glyph width +1 against available width before advancing; it calls the same centering helper and increments vertical offset by glyph-height +2 on the wrap branch. These are native logical coordinates, not the physical screen size or a DPI policy. All three verified snippets and 1.0, 2.0, 0.5, 640.0 constants agree; max-width measurement uses a zero termination threshold. Avoid introducing physical display widths into this decision as part of UI scaling. Preserve original measurements and original state flags in replacement glyph rendering.

Individual line measurement also recognizes LF, BOM-like FEFF/FFFE values, F600..F8FF interpreter/length paths, and literal 544Dh as a stop sentinel. Its ordinary glyph accumulation adds 2 to native width; dynamic substitutions include width and two units per counted replacement glyph. It is not equivalent to the TTextInput truncation helper, and not simply a count of UTF-16 code units. Meaning of the 544Dh sentinel and precise semantics of F81E/F81F are not established. Main layout additionally stops on F817, F812, F705, F702, F818 in its observed normal pre-control branch; no assertion of their general meaning across all other consumers.

## Font archive

Maintainer referenced de_font.nbl again. Library listing locates a 417792-byte file of that name under Phantasy Star Universe. Raw-byte materialization was denied, so no new asset extraction, hash confirmation, individual private-use artwork or glyph-presence counts are claimed. The earlier actual archive audit in ../aoti-offline/FONT.md remains independent evidence. Do not infer controller icon identity from the private-use ranges alone.

## Verification

Run python3 research/compatibility/verify_text_layout.py /path/to/reference.zip /path/to/PSUC.exe.

Local PASS all three distinct profiles and online alias equality: 21 SHA-256 instruction/data spans, 36 normalized dispatch-table entries, 27 direct call edges, 18 relocated floating-point constants. Exact executed script Git blob a702c76c183d5752a8f2091bdfa88b2be652fb07 matches committed verifier. The wider instruction-level interpretation is static; no game execution, graphical acceptance, font asset redistribution, new hooks, INI changes or runtime patches. PSUC uses separate layout and helper relocations (3280h/32B0h in this narrow family); do not infer a global relocation delta.
