# F16 — Evidence integration on current main

Scope: #82, #1, #5. Retain the static UI research from #129 without importing any older runtime adapters or overwriting the current integrated implementation. #162 is broadened from scene-camera evidence to the independent UI evidence gate. #129 remains open and unchanged in runtime scope.

## Source reconciliation

Compared main 694db58a0f04ea9fbcfdb02ba7961978e0e7f609 to #129 c3d5bf46fb574ceb14aa211fd2add7d6320bf397. The original UI patch manifests (384 normal and one optional large-map write) retain identical UI rows. The current source classifier arrays were extracted independently from the actual current files: 323 role memberships, 299 distinct return addresses, exact ordered equality with the existing TSV, zero added or removed roles. Current source blobs: font_queue.inc 553976c53557a36e04b62262422dbc599b67dfb9; geometry_policy.inc ccbf1bfa19a64952da1a6a7097593a00f5fc04a7; aoti_offline.h f4fa0301acd6f9957eb790ea216044d6d3d6f461. The older documentation records historical results, not new runtime approval.

Ported 11 exact research blobs and six corresponding historical documents (F09–F14); the consolidated runner now validates the live source classifier inventory before reading the binaries, and separately checks the three newer scene-camera patch claims and publication boundaries. No code or feature-capability modifications.

    python research/compatibility/check_ui_inventory.py
    python research/compatibility/test_ui_evidence.py --offline /local/PsuIlluminusOff.exe --psuc /local/PSUC.exe --online /local/PsuIlluminus.exe --mutations

The second command is a static evidence gate, not native runtime acceptance. It retains the original 385-site/299-return census and checks the separate 3-write manifest without changing those denominators. The historical online file is optional for the combined gate; omitting it reports that profile skipped. The standalone FOV verifier remains the mutation gate for scene-camera bodies.

## Executed this pass

- Exact ordered source inventory comparison through the GitHub connector.
- Local checker synthetic test: one valid fixture, six invalid source cases (changed/duplicate/missing/reordered/undefined/expression entries) rejected and clean retry accepted. The Python checker uses the existing narrow source_slice helper. The full checker against the current checkout was not run; the independently extracted source inventory comparison above covered the actual files.
- Actual supplied binary reruns of the unchanged character-entry, owner, radar/world and radar-update receipt modules: 6 routes, 6197 owner bytes, 774 paired radar instructions, 427 paired update instructions; 6074 radar-update mutation cases rejected.
- Actual three-build FOV verifier rerun: 1806 mutation cases rejected; clean retry passed.

The combined runner itself, the full decoded call/RTTI census, the complete current installer suite and Windows build remain unexecuted in this pass. The original PSU offline reference is still missing. No executable or native hook executed or modified. This intentionally separates mergeable research from the 21 overlapping runtime paths in #129; runtime reconciliation still requires working with the owners of current main's implementations.
