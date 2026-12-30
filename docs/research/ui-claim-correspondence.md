# F09 — UI claim inventory, virtual slots and reviewed blocks

Part of #82 / #129. Uses pinned AOTI Offline and supplied PSUC revision files. Reference-only historical online clients retain prior correspondence evidence. Original PSU Offline still needs a binary. No new runtime hooks or feature-admission change.

Run from repository root:

    python research/compatibility/audit_psuc_ui_claims.py --offline /local/PsuIlluminusOff.exe --psuc /local/PSUC.exe --output /local/ui-claims.json

The audit joins the actual 384 offline UI patch claims and one optional large-map claim to the decoded caller census. Both checked-in manifest files matched the supplied reference bytes; local source copies verified by Git blob IDs. All 385 originals were checked with no overlap. Eleven of the 17 previously uncensused target families have additional unique-body-window candidates. The audit validates candidate direct targets and rejects duplicate candidate addresses. The earlier census included many non-patch callers; this is not a count of all UI dependencies. In particular the 276 wrapper return classifiers, extra owner checks and layout-specific signatures still need their own inventory.

| Status | Count |
|---|---:|
| Strong context candidate (direct call) | 233 |
| Reviewed paired block candidate | 15 |
| Ambiguous direct call context | 94 |
| Direct call without established target family | 8 |
| Special non-direct instruction claim unresolved | 4 |
| RTTI slot candidate | 26 |
| Shifted status dispatch slot | 4 |
| Changed owner hierarchy | 1 |
| Total | 385 |

## Reviewed paired blocks

- All 13 bubble geometry calls form the same ordered draw sequence. The alternate block has three additional flag conditions and changes stack-local offsets, while preserving the depth field +34h, flags +124h, and each corresponding draw-call argument suffix. Do not transfer the caller's original local offsets. Exact block receipts: offline 584003..5841D8 (469 bytes); PSUC 5943D6..5945C3 (493 bytes).
- The 29-byte CSD vertex wrapper has identical instruction shape after checking the depth global and the rel32 target. Offline 785650 / call 785662 -> 71D160, PSUC 793C40 / call 793C52 -> 746E20. Both return with RET 16.
- The 34-byte CProject deleting wrapper matches completely after checking both rel32 calls. Offline 4933D0 / call 4933D3, PSUC 496350 / call 496353. Original allocator and RET 4 preserved.

Executed the actual read-only audit and injected one byte mutation at a time across all six reviewed body spans: 1,088/1,088 rejected. This verifies receipts and caller correspondence, not runtime hook safety, transitive native semantics, or owner-specific coordinate policy.

## Virtual owner findings

All 31 pointer claims have a unique RTTI-backed owner candidate and contiguous code slot evidence. 26 retain the same slot and recorded hierarchy. Four status-window roles move from +154/+158 to +160/+164, verified through the dispatchers and original-slot RET 4 stub. The character-editor owner changes hierarchy; the +8 candidate is recorded but must not be admitted by layout similarity. The seven message-window owners still share their common text/draw targets. The lobby list text is no longer the same native target as the generic list window; a shared callback must preserve its owner-specific behavior. Vtable identity alone is not proof of method ABI or field layout.

## Remaining gate

94 ambiguous call contexts, 8 uncensused calls, 4 non-direct instruction claims and one changed hierarchy remain explicitly unresolved. All other rows are candidates, not a complete runtime map. UI runtime remains disabled for PSUC. Do not confuse this inventory with the full dependency closure, and do not enable a partly transformed UI. The full checked-in mapped-image installer suite and Windows build remain outstanding. No game binaries or generated native code committed.
