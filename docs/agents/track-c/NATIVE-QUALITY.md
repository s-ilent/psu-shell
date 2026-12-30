> Historical implementation and validation receipts. Current test defaults are in [psu-fix.ini](../../../psu-fix.ini); current combined acceptance is in [E36](../../../evidence/e36-integration.md). Do not interpret early stock-default or pending-integration statements as current main status.

# Experimental native quality extension

Based on the owner's request to extend original quality settings. See native capacity receipts in research/aoti-offline/SETTINGS.md. Restart-only, existing graphics owner, AOTI offline only. Stock INI defaults do not install any of these writes.

| Control | Values | Scope |
|---|---|---|
| DrawDistanceScale | 100/125/150/200 | Scales known scene/object/enemy tier consumers; preserves special overrides and shared constants. Player is not mapped. |
| DepthOfFieldScale | 100/125/150 | Only the High branch of original effect detail; changes pass count, may alter blur and cost. |
| LowDetailLimit | 0 (native)/36/48/64 | Overrides native LOD1 input to 4f32c0, preserving native combined 100 budget, high limit, reserve and allocator. |

No global constants, allocation clamps, new hooks or live mutations. Twelve distance operand writes, one DoF operand and one LOD1 MOV replacement. LOD0 and LODBUF retain stock ranges. Feature bit 27 (extended detail/distance) and bit 28 (extended LOD) are derived independently from their nondefault settings. Both request the existing graphics owner, not additional render hooks. Each calls its own preparation function and checks only its own required signatures. Disabled state does not claim signatures. All INI values validated before publication.

Local validation on exact supplied offline PE: test_native_quality.py (48 combinations, 31 mutated signatures, stale and cross-owner guard, cross-page commit split, stock byte parity), isolated freestanding x86 object compile PASS. Editor contract 58 keys/944 choices/401 resolutions; 132 fields/792 frames/51 segmented fields/42 mouse clicks and 24 controller frames PASS. GUI and console self-test cross-link, PE and exact schema verification PASS. GUI SHA256 3551cef6c44582cd8b53ed6ef8818bb8f420481c2aa332c3b9ff058e7055422b; console SHA256 9508064ea12da510bfebd4fc06a1cd6b97a50dd326a6715109b51e31daa4c939.

Full combined test_framework.py gate and both complete DLL builds NOT run locally (repository source archive retrieval rejected; individual relevant files recovered via connector). Integration additions to that suite are unrun. Do not ship or merge until those gates pass. Windows acceptance: compare stock vs each scale on the same scene, monitor pop-in and GPU cost; check forced-distance contexts, DoF appearance, native map/cutscene transitions and low-detail population under load; keep original defaults and report regressions. Raising high-detail pool capacity is deferred pending complete allocation and special-mode lifecycle tracing.

## Independent tweaks

- Detail and distance: 12 operand writes plus the optional DoF operand, no model-list writes.
- LOD: one low-detail input override, no distance or effect writes.

No additional enable checkbox or INI is required: Original values disable the corresponding tweak. Host regression includes both independent corruption cases: a damaged LOD signature does not prevent detail staging/commit, and damaged detail signatures do not prevent LOD staging/commit. 48 combinations and 31 mutated signature checks still PASS; isolated x86 compilation and updated parser contract (58 keys, 944 choices, 401 resolutions) PASS. Previous GUI binaries predate this split; do not claim a new GUI or full DLL build. Combined test_framework.py now includes both single-tweak and joint cases but still requires execution against a full source checkout.

## Reconciliation with live native distance controls

Main now has stock scene/object tier editing at a verified frame boundary. Its scene writer recognizes only the stock cached thresholds, so the branch explicitly disables that scene control with a nonstock startup multiplier; the object tier remains available and uses the scaled consumers. Do not overwrite extended scene thresholds with stock values even after a native reset. Other live graphics controls remain independent. The new isolated ASan/UBSan test (`clang -std=c11 -O1 -g -fsanitize=address,undefined tests/native_distance_compat.c -o /tmp/psu-distance && /tmp/psu-distance`) passes all nine stock scene/object transitions and all three nonstock-scale isolation checks. Updated full live graphics test and combined DLL/patch-plan test are not run. Reconciled with main 97d5301; no new PR.

## Bounded high-detail expansion

`HighDetailLimit=0/72/80/88` is part of the independent model-capacity tweak. Original (0) leaves the native LOD0 and LODBUF unchanged. An explicit preset reserves the full existing 96-entry pool, overriding the original buffer with 96 minus the chosen high count (24/16/8 respectively). The native 100-record total limit still applies to high plus low; if necessary, the original setter reduces the low limit. Three additional instruction replacements at 0x4770A7 (ESI high input), 0x4770BD (EDX buffer input), 0x4F32CC (local high clamp) preserve the native getter calls, count addition, allocations and special-mode paths. No increase to the 96-entry resource or 100-record list capacities. The GUI tooltip explicitly describes the original buffer override. This is experimental: high counts above 64 require Windows acceptance and may increase memory/work even within the old total pool. The original 100-record bank is a verified structural limit, not merely a quality clamp.

Validation: actual mapped PE staging host ASan/UBSan, 16 high/low combinations and 13 high-specific signature rejections PASS; previous 48 option combinations, 31 signature mutation checks and independence checks PASS. Isolated freestanding Windows x86 feature compile PASS. Updated schema/parser contract 59 keys/948 choices/401 resolutions PASS. The new host test checks exact replacements, retained original caps and no changes to original high/buffer reads when high is 0. Full combined patch-plan, complete DLL builds and Windows game validation remain outstanding; combined harness updated but not run. No new GUI binary or test release claimed. Research: `research/aoti-offline/verify_player_capacity.py` and `research/aoti-offline/PLAYER-CAPACITY.md`.

## Expanded native selection banks

ModelCapacity=100/120 (default 100). At 120, both native heap-embedded banks gain 20 records. The existing single allocation becomes 0x1398, bank stride 0x9A0, list heads +0x964/+0x978/+0x98C. The native ordering/eviction logic and allocator/destructor remain. The 43 operand replacements and seven call guards include the external drawing-resource consumer. The 96 drawing-resource limit stays unchanged: resource ordinal 96 would collide with fixed shared IDs 0x429/0x42A. See research/aoti-offline/PLAYER-CAPACITY.md and verify_lod_namespace.py. The high/low list budget is 120 only when requested; no expanded resource allocation is installed. Startup-only, opt-in, no separate configuration file.

Mapped original PE host ASan/UBSan: 16 expanded high/low combinations and 50 mutation rejections, original 16 bounded and 48 detail/distance combinations PASS; 13 and 31 previous mutation rejections PASS. Contract 60 keys/950 choices/401 resolutions PASS; isolated freestanding Windows x86 compile PASS. The optional i386 execution fixture links but this host rejects i386 ELF execution; use test_native_quality.py ARCHIVE --execute-x86 on a compatible host. Fixture is not a game runtime test. No new GUI package or DLL; full combined framework and Windows acceptance remain pending. Combined test source updated but not executed.
