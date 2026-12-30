# F10 — Anchored caller blocks and font classifier inventory

Part of #82 / #129. Read-only analysis of the same pinned AOTI Offline and supplied PSUC revision reference images. No new runtime hooks or change to feature admission.

## Patch claim follow-up

Run F09 audit first; then:

    python research/compatibility/ordered_ui_candidates.py --offline /local/PsuIlluminusOff.exe --psuc /local/PSUC.exe --report /local/ui-claims.json --output /local/ui-ordered.json

The second pass groups existing one-to-one candidate calls by padding-delimited regions. These are candidate code blocks, not guaranteed function boundaries. It requires the complete decoded known-callee sequence to agree, existing anchors to agree with the ordered sequence, a normalized body similarity of at least 0.80, matching local instruction suffixes and a unique destination. These checks are candidate evidence, not ABI equivalence. Six paired regions yield seven additional claims. Actual pinned-file run: 285/385 claims now have correspondence evidence, 100 unresolved (87 ambiguous direct contexts, 8 uncensused direct targets, 4 non-direct claims, 1 changed hierarchy).

## Return classifier inventory

The checked-in TSV contains 323 role memberships and 299 distinct return addresses extracted from wrapper_returns, menu_outer, menu_direct and creation_input_returns in the shared UI implementation. Source blobs: font_queue.inc f44d68cd8428f674c239f6a693cce66ecc1b047e; geometry_policy.inc 4b6e1ca5575e2d5caf31d51a1808dead193a255e; aoti_offline.h dabce082fbae74fdc2f4c0e6f75744de7639109e. Refresh the inventory when those arrays change.

    python research/compatibility/audit_ui_classifier_returns.py --offline /local/PsuIlluminusOff.exe --psuc /local/PSUC.exe --output /local/ui-classifiers.json

Actual run on the pinned files verified every original call destination. 212 strong context and 9 anchored block candidates; 78 unresolved distinct returns.

| Role | Members | Candidates | Unresolved |
|---|---:|---:|---:|
| wrapper_returns | 276 | 218 | 58 |
| menu_outer | 24 | 17 | 7 |
| menu_direct | 17 | 3 | 14 |
| creation_input_returns | 6 | 0 | 6 |

The 24 menu_outer rows overlap wrapper_returns and must not be counted twice. This inventory is separate from the 385 writes; do not add these coverage counts together. Native helper census: the six character-entry routes target 4B78A0 offline, not the ordinary text wrapper. The alternate helper begins at 4BAB30; a raw-window heuristic suggested 4BAB32, an interior byte. Decoded direct call edges confirm 20 total callers offline and 21 alternate. The alternate prologue changes register use and stack argument offsets; six specific character-entry returns remain unresolved. PSUC has 314 wrapper callers versus 276 offline, including new/unclassified routes. No assumption that new text should automatically receive an existing owner policy.

## Limitations

This pass does not establish the optimized glyph-tag stack layout, all classifier parents, or the specialized radar/character-editor owner ABI. No runtime UI admission. The checked-in mapped installer suite and Windows build are still outstanding; do not describe candidate research as a native gameplay test. No executables committed.

## Verified font frame structure

The preceding unresolved stack-layout concern is now narrowed substantially. The three layout bodies and shared wrapper retain paired instruction order, internal control flow, and stack operations except the explicitly checked glyph lookup ABI change. Verify using:

    python research/compatibility/verify_psuc_font_frames.py --offline /local/PsuIlluminusOff.exe --psuc /local/PSUC.exe

Actual pinned-file results: seven complete body pairs individually checked by exact SHA-256 (including separate lookup/input bodies and identical enqueue), 871 paired instructions in main/B/C layouts and wrapper, 22 paired direct calls, 92 paired internal branches, 34 relocated operands, and three explicitly allowed ABI instruction changes. The glyph lookup at 4B8E50 -> 4BC0D0 now takes its former EAX argument on stack; the three callers replace MOV EAX,reg with PUSH reg, and all four lookup returns change RET 8 to RET 12. Caller stack depth is unchanged. Thus the prior offline/online font-frame receipts extend to these PSUC paths at the static stack-structure level.

| Role | Offline | PSUC | Existing frame offset |
|---|---|---|---|
| Main enqueue edge | 4B874E | 4BB9CD | 13Ch |
| B enqueue edge | 4B8B78 | 4BBDF7 | D4h |
| C enqueue edge | 4B8D82 | 4BC001 | 70h |
| Recursive layout return | 4B8468 | 4BB6E8 | 140h additional frame |
| Shared wrapper inner return | 5672EF | 5742FF | 9Ch wrapper parent |

The input helper's inner layout edges are also checked separately, but its caller ABI changes and no owner-specific parent fields are admitted. The caller whitelist, other native transitive callees and absolute operand semantics, font assets, queue lifetime, and runtime rendering remain outside this proof. No UI hook admission.
