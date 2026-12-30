# Native text resources, language dispatch and indexed strings

Refs #44/#1/#82. Follow-up to TEXT-CONTROLS.md and TEXT-DIALOGUE-PLAYBACK.md. Read-only static examination of the three supplied executable identities; online-named aliases byte-identical. Addresses preferred-image VAs. No text archive payload or game execution in the original native increment. Actual supplied AE/J core text payloads have subsequently been structurally verified; see the resource evidence below.

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Ten archive-name pointers | 96AA80 | 959F08 | 991F68 |
| Core member-name pointers | 9A09A0 | 98FE38 | 9C7758 |
| Core archive select/load | 5564D0 | 556FB0 | 562F40 |
| Bind/fix up core members | 556470 | 556F50 | 562EE0 |
| Core member lookup | 556590 | 557070 | 563000 |
| Archive member resolver | 755F30 | 742FC0 | 770AF0 |
| Indexed string lookup | 7154A0 | 711820 | 73F150 |
| In-place offset relocation | 715610 | 711990 | 73F2C0 |
| Sparse replacement lookup | 5563B0 | 556E90 | 562E80 |

## Archive versus member support

The ten archive names are ga_Text_<suffix>.nbl in index order J, AE, BE, F, G, S, I, K, CS, CT. PSUC alone uses ga_Text_J_up3.nbl at index zero. Core archive loader accepts 0..9 and maps to archive resource IDs 24h..2Dh; member dispatch is narrower. Binding callback publishes the archive object, then loops over member indices 0..15, resolving names and relocating nonnull payloads in place. The language member switch handles indices 0,1,3,4,9. The other five return null. For J/AE/F/G it bounds member index <16, CT <15. Do not infer language availability from archive filenames, or generalize this specific dispatcher to every localization resource.

The 79 member names per executable are identical in ordered categories (16 each J/AE/F/G, 15 CT). Full ordered list is in verifier. CT lacks DungeonLobbyText (index 1 in other tables); subsequent names shift by one. This is not evidence of actual installed archive content.

Offline/online startup helper at 556410/556EF0 derives a resource language from prior resource state (uses 3 if already 3; otherwise separate getter yields 4 ->4, else 1). PSUC initializer 562D30 explicitly calls archive selection with EDI=0, then passes callback 562DD0 to 4FC040; callback accepts 0..9 and dispatches corresponding EDI value. These are manually inspected specific initialization paths, not a complete language selection census; no assertion that default or user selection always follows these branches.

## Indexed resource structure

The contiguous 410-byte lookup/helper/fixup block is byte-identical across all three profiles, not just normalized. Indexed lookup receives ESI=resource base, EAX=group, one stack DWORD entry, caller cleanup, returns pointer EAX or null. The six-DWORD descriptor helper takes EAX=base and output pointer on stack. For a relocated resource it reads:
- B = base; H = DWORD at B.
- G = DWORD at B+4 (group-table pointer); S = DWORD at G (first group's entry-table pointer); T = DWORD at S (first entry's string pointer).
- Descriptor fields are H, B, B+4, G, S, T.

Group count helper computes (S-G)/4, i.e. the difference between the first entry-table pointer and the group-table base. Entry count for requested group g computes (DWORD[G+4*(g+1)] - DWORD[G+4*g])/4. The main lookup tests H for nonzero, checks both requested indices unsigned against these derived counts, then returns DWORD at DWORD[G+group*4]+entry*4. The [original core corpus](ORIGINAL-ASSET-CORPUS.md#text-payload-validation) subsequently confirms the raw header is total member length, one outer pointer at +4, contiguous group and entry tables, and 16-bit terminated entries in all 32 supplied core members. Multi-outer-group mission resources and arbitrary terminal-boundary conventions remain unverified; the static native interpretation is not a general writer specification. Do not build a writer on a speculative header interpretation.

Before lookup, relocation takes ECX=B, reads raw offsets through B+4, B+first-offset, B+second-offset to derive the end of the contiguous offset region, rounds the final value down to a DWORD boundary, and adds B to each DWORD from B+4 up to (exclusive) that boundary. This is an in-place, one-time transform; not safe to reapply to already relocated buffers. There is no file size argument or full validation of offset ordering, nested references or string terminators at this boundary. Seven direct E8 candidates to the single-resource fixup per profile, plus the separate core-member bulk fixup. In offline, mission text.bin path at 5F80AA obtains member then calls fixup at 5F80BB; other direct edges include 4AD368 and 4ECC0B. No malformed resource execution. Actual AE/J core members now validate this contiguous-offset structure; the later pinned verifier rebuilds all tables exactly. Other variants and control-bearing mission resources remain open.

## Serialized text formats and editor limitations

Source: supplied PSU Archive Explorer snapshot c01f86528e1ee86e363c612be27eec0e8e55d765. Direct read-only review of PSULib/FileClasses/General/TextFile.cs (SHA-256 d2b40fded2ec216891c0cfc0f76708edb50bb4c56fcb585a4720556262f1f8e6) and Psp2TextFile.cs (SHA-256 0d96040d0a1a803faf83c284b7f66790ba6b8ef23e57fdfbb30684dfc48305d4), distinct from the native ABI above.

### PC core/quest string tables

TextFile.cs treats the first DWORD as length and discovers the end of each of the three contiguous pointer levels from the earliest target and the next sibling pointer. All pointers are absolute offsets from the member start, not NBL group-relative relocations. It reads strings as individual LE 16-bit units through the first zero terminator; CR and LF each normalize to CRLF in the editor projection. The original [core text corpus](ORIGINAL-ASSET-CORPUS.md#text-payload-validation) confirms all 32 actual members have one outer group, a total of 11,024 distinct string pointers, no extra terminator padding, 3,812 empty entries and only LF as a nonzero sub-0x20 control. Independent reconstruction of all tables and raw string spans is byte-identical for all 32. Preserve empty slots, empty groups and locale-specific cardinality; neither identical group length nor absence of a nonempty string establishes translation correspondence or an unused ID.

The external reader represents units below 0x20 (apart from newline/NUL handling) and units strictly between 0x9FA5 and 0xFF00 as angle-bracketed hexadecimal **bytes in LE order**. It consumes one extra word for F890/F701, two extra words for F703/F700, and no extra words for other such tokens. That heuristic does not implement the native control length classifier: for example native F702 and F705 consume two WORDs, not one. The native [control interpretation](TEXT-CONTROLS.md) and [command matrix](TEXT-COMMAND-MATRIX.md) take precedence. Do not confuse these editor escapes with native markup, treat every non-ASCII word as a command, or drop parameters. No actual control-bearing mission string has been decoded in this corpus.

The editor writer flattens and rebuilds the tables, converts CRLF to LF and recognizes any angle-bracket sequence of hex byte pairs as raw bytes. Its first-level pointer loop advances by **4** for each outer group regardless of that group's number of second-level pointers; the required advance for contiguous second-level tables is 4 times the group count. Illustrative arithmetic for two outer groups with respectively two and one second-level entries: expected first-level offsets 12 and 20, writer emits 12 and 16. Thus multi-outer-group byte roundtrip is not established even if single-outer-group core files match. This is a direct source arithmetic finding, not a C# execution test or native game defect. No literal hex-escape-like strings were found in the supplied core members, and all newline units were LF. The independent original corpus checker reconstructs raw pointers/strings; it does not execute this external writer or claim its general correctness.

### Portable text (Psp2TextFile)

The reader implements a different compact structure: signed LE DWORD category count, that many signed 16-bit cumulative category boundaries, then max(boundaries) signed 16-bit string-offset entries, then a signed 16-bit character-mapping offset. Relative string base is the position immediately after that last short. Character mapping begins at base + mappingOffset + mappingOffset % 2. Up to 256 UTF-16 code units are read, subject to the reader's strict position < length-2 test. For each adjacent offset pair (highest boundary minus one pairs), the reader takes bytes from the string region and maps each byte through the mapping table. Category advances at cumulative boundaries; categories with no decoded entries may remain null in the editor representation. This is not a UTF-16 string-pointer table and cannot use the PC text fixup. The source returns the original backup bytes from ToRaw rather than serializing edits; no portable roundtrip writer. No direct new Psp2TextFile dispatch found in PsuFiles.cs in the supplied snapshot; no actual portable text sample or native decoder verified. Do not use this source as proof of game limits, category validation, or support for edited output.

## Sparse text replacement

A second lookup at 5563B0/556E90/562E80 is distinct from the indexed resource. It reads a global pointer, if nonnull reads a u16 count, then scans count six-byte records following the count. Record +0/+1 are u8 keys, +2 u16 key, +4 u16 offset in WORDs from the end of the record table. Returns the first matching string pointer or null. It accepts two stack DWORD keys and EDI third key. This is a positive sparse three-key replacement route, not the main string table format. Offline publisher 507220 copies bytes following a 2Ch-byte header to owned memory when the global is empty; source origin not investigated. No network or other external input tests. PSUC wrapper 562DA0 calls replacement lookup first and on miss selects core member and calls indexed lookup. The earlier party text providers similarly try replacement before core lookup. Replacement payloads not supplied; no claim of content or supported editing mechanism.

## Traditional Chinese resource mismatch

Both F830/F840 providers (previous TEXT-CONTROLS.md) use core PlayerText for J, AE, F, G after replacement miss, but for CT load QuestText_CT.bin rather than PlayerText_CT.bin. The CT table has PlayerText at index 11, QuestText at index 12. The observed CT path loads index 12 (0x30-byte displacement), as do the analogous other-language PlayerText branches. Verified pointer operands at 55670F/5567EF, 5571EF/5572CF, 56317F/56325F, and resource/lookup edges. Likely shifted-index selection defect; no actual visible string or runtime reachability demonstrated. Do not silently fix or change language configuration. Coordinate with A/F if a localization correctness pass is desired.

## Verification

python3 research/compatibility/verify_text_resources.py /path/to/reference.zip /path/to/PSUC.exe

Local PASS all three pinned executable SHA-256s and alias equality: 30 archive-name records, 237 member-name records, 21 code-span digests (including three identical 410-byte lookup blocks), 90 normalized dispatch entries, six CT resource pointers, twelve explicit calls, seven fixup E8 candidates/profile and 768/771/816 indexed lookup E8 candidates. Exact executed verifier blob 8b1ab0a9cb49d28342cb20536170c72936f69fe9. Raw direct-call census is not exhaustive decoded reachability. The original native pass inspected no resource payload. The later core-text and relocation verifier provides the actual serialized evidence linked above. Remaining targets are control-bearing mission text, portable samples, sparse replacement data and native runtime validation. No game/Windows test, new patch, settings or DLL changes.
