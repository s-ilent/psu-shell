# F14 — Radar camera update and projection publication

Part of #82 / #129. Static read-only receipts against pinned AOTI Offline and supplied PSUC revision images; no native hook admission.

## Native update differences

The F13 observation of additional native helper calls needs a correction: both camera update bodies contain 24 input-query call edges, three per each of eight native actions. The optimized client changes those queries and remaps action identifiers by +3. The actual query calls retain native input ownership and must not be replaced by the old inline input logic. Offline body 5D4B80..5D51B0, 1584 bytes; optimized 5E78A0..5E7D73, 1235 bytes. Local allocation 14h -> 10h, both exits RET 4. Three optimized query functions separately pinned (4BE7F0, 4BEA20, 4BEC40), but no claim that action-table contents or input semantics are globally equivalent.

The post-input path retains state+40h small/large mode, same native camera setter calls and view-vector publication helpers. Both clamp/step scalar sets match exactly. The native update must be called first; do not infer that the mode has been changed from a successful return, since null globals and other early-outs remain.

| Native role | Offline | PSUC |
|---|---|---|
| Caller update edge | 5D45C7 | 5E72C7 |
| Native update | 5D4B80 | 5E78A0 |
| Marker consumer tail JMP | 5D45CF | 5E72CF |
| Marker consumer | 5D5450 | 5E8020 |
| Camera slot lookup | 489040 | 48C0F0 |
| Camera cache rebuild | 489AE0 | 48CB90 |
| View rebuild helper | 4896D0 | 48C780 |
| Projection rebuild helper | 489720 | 48C7D0 |
| Point projection | 489350 | 48C400 |
| View vector setters | 4888F0 / 488940 | 48B9A0 / 48B9F0 |

The complete marker consumer, both view setters, slot lookup, view angle, cache rebuild, its two helpers, point projection and wrapper tail retain instruction boundaries, checked control transfer destinations and explicitly relocated absolute operands. The caller passes state from +28h, checks it for null, then calls native update, restores ESI, and tail-dispatches marker projection. Cache rebuild still uses EBX receiver and dirty bits at +130h; reads projection at +120h and publishes derived matrix at +90h before consumer reads that matrix through registered camera slot 7. The existing post-update projection policy is therefore structurally reusable. Native transitive matrix arithmetic, ownership, viewport synchronization and live visual correctness remain separate validation boundaries.

## Verification

    python research/compatibility/verify_radar_update.py --offline /local/PsuIlluminusOff.exe --psuc /local/PSUC.exe --mutations

Actual pinned binaries, exact receipt module called locally via an independent minimal PE reader: 427 paired instructions, 27 external control-transfer edge pairs (including tail JMP), 24 relocated operand occurrences, 7 independently checked update-tail call pairs, 11 scalar constant pairs, 24 input query edges per build, two cleanup exits per build. All 6074 individual code/constant receipt-byte mutation cases rejected in the read-only mutated-view test. Clean rerun passed. Counts overlap F13's cache rebuild receipt and are not additive. No game process, executable modifications, DLL or runtime UI test.

## Consolidated evidence gate

    python research/compatibility/test_ui_evidence.py --offline /local/PsuIlluminusOff.exe --psuc /local/PSUC.exe --mutations

The runner executes six reviewed receipt modules, plus the original claim census, ordered-block pass and font-classifier census. It verifies report identities, expected inventory cardinality, unique source/destination calls, status totals, classifier return-address arithmetic and role membership. Use --receipts-only for a short receipt-only gate, --output-dir for retained reports. This is not a gate for enabling UI hooks; unresolved candidate rows can remain and must not be silently promoted.

Local test of the runner's report validator: two accepted synthetic reports and eight malformed reports rejected; command-line help passed. Complete combined gate not run in this turn (no full local repository checkout). The new radar verifier itself was run against both supplied actual binaries and passed as reported above. Do not treat the new runner as a green end-to-end build.
