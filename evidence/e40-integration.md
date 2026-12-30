# E40 — Persistent world-space audio and shared profile admission

Base E39 `65b1abdb023fa18422a167297df010107a638794`. Tested source `fd259de5cf54939116e70c71cd939d99d1b13d49`, tree `41d6fe452f2461da3d4723ad653eab885537f410`. Exact local Git tree matched remote (42 changed paths; 34 exact topic blobs and eight reconciled blobs). Final integration commit adds only documentation.

## Integrated

- H13/H14 #132 `05acffef114f3010243a18b197aa7e2bec307cf7` and stacked H15–H18 #144 `da6d0c8faacb8029bd287acc6e6018e471d2cfc5`: continuous listener-space projection preserves the original units and admission, corrects wrapped/quantized native polar angles, keeps the shared persistent voice table with request/generation checks and moves projection math out of the native sound lock. Offline keeps four existing spatial CALLs. New checked online descriptor routes, startup/stop/tick, and named DirectSoundCreate diagnostics use the same owner. Default online capability remains zero; integration-only PSU_ENABLE_ONLINE_SPATIAL enables exactly 0xc00.
- H12 #127 `b9af13f4b61bad99acc4dd4e9f7ea9c9b31f4c28`: optional reversible DSOAL deployment and exact pinned dependency checks, no backend in core package. Synthetic deployment fixture passed; real archive not present and Windows deployment not executed.
- #83 `bdab71c22f08cffd4c135816ba2b0e0150451240`: preserve unique read-only three-build status queue/icon correspondence, including register and high-atlas differences. Script syntax compiled; previous three-build receipt retained but not reproduced here because distinct PSUC.exe unavailable.
- Extract and implement the shared pre-expansion admission correction from #129 `d3d41513d2d27dfc006785bb9560fceb1d2c9f1f` without admitting the expanded PSUC feature set. Filter original request before common dependency expansion and result after expansion. Unsupported HighFPS/debug/graphics requests cannot implicitly activate render lifecycle. Preserve E38 scene camera owner and E39 graphics code. The startup request receipt now records the original unexpanded request.
- Fix freestanding x86 sqrt link failure with local x87 fsqrt helper (validated nonnegative operands), no added CRT dependency. Correct stale profile test harness to include scene-camera stubs.
- #129 full runtime expansion is NOT merged; its prior E37 graphics and audio implementation conflicts with E39/H18 shared owners. #94 remains open. Do not close competing or older PRs without verifying unique work.

## Validation

Exact supplied AOTI offline `97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32`, AOTI online `7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd`. Supplied online and _Clementine alias are identical, not PSUC. Distinct PSUC absent after Library/conversation search; original PSU absent. Source retrieved through private workflow 48915626065; no game executable uploaded/committed. Zig 0.15.2 supplied archive, clang-cl/lld-link local. No game process executed.

- Full current `test_framework.py` with mapped offline executable: 65,536 mixed requests, 1,152 HighFPS, 64 combined camera plans; 12 combined audio/spatial/graphics/replay; late signature failure, rollback and all prior mapped feature checks PASS. 547/588 all-active writes, 1,672/1,774 verified spans (+13 guards, no extra offline writes). Default/all claims byte-identical to repository receipts (SHA256 80c66b74ac0d77d3b1bc67e1e13b7e94a6c3bfbe99ad0847512bbebb572a992b / 37a469ea73ee83d11ec62d3f0fa7c4d850f6be2152fe5402dca57e6762152651). 12,288 feature-pair requests across six identities and two frontend modes pass actual config expansion.
- Actual offline/online audio profile dispatch tests both default and opt-in: offline 4 spatial writes/94 spans/1,553 mutations plus diagnostics 3 writes/10 spans/138 mutations; online default zero writes; opt-in 9 spatial writes/106 spans/2,230 mutations plus diagnostics 3 writes/11 spans/169 mutations. Every combined write rollback exercised (7 and 12).
- 150,000 projection comparisons with pinned native constants, including 12,607 wrapped angles and 65 seam anomalies; same comparisons repeated with x87 helper forced on host. 16 native-shaped submissions, 10,017 ticks, six updates, generation/reuse, lock and lifecycle tests passed ASan/UBSan including forced x87. 60 online scoped descriptor cases; 1,003 mock creates, 1,002 QIs, 2,006 factory forwards; named/ordinal lookup and last-error receipts passed sanitizer. Legacy offline audio installer 202 plans, 78 mutations, 10 rollback faults, 65,536 speaker and 1,010,101 gain cases; diagnostics signature and rollback tests passed.
- Profile identity: five actual files plus explicitly synthetic Clementine header, 42 header mutations, truncation, 32 mask bits in both lean/precision modes. Synthetic existing renderer fixture six writes/six rollbacks, 291 dependency mutations, 621 presentation guard mutations. No real PSUC coverage claimed. DSOAL synthetic two backend variants, 11 rejection cases, install/select/remove/reinstall/partial recovery/collision/rollback pass.
- Fresh five standard x86 targets built: lean, normal ImGui, developer ImGui, GUI Settings and console self-test; additionally lean opt-in online audio proxy linked. Exact 46,980-byte schema resource and export/import checks pass. E39 mixed-matrix and developer build timeout gaps resolved on current source. No native Windows execution, audio playback or GPU measurements.

## Package

`psu-shell-e40-combined.zip` 3,081,302 bytes SHA256 `5b5240d8da7e345d3cbc450473c636527e19eb64912c5e390af5122d1798b8d4`.
- Normal proxy `ef7e790e14acacb21000bc9dcb4c9bae9cce63c6080f4aa852e0bac629d6f9b1`.
- Fresh GUI Settings `1ecff022093690a921111ebb030896d4f47f88664410e1050acec9392353a854`.
- Developer proxy build (not packaged) `9c1b7abb099ec92836f02b191640afc08aed12d16b0729c40cc0bc66b61ede3f`.
- Pinned SDL3 3.4.22 x86 archive and exact runtime/license verified; unchanged integrated test INI. One proxy, one INI, Settings and SDL3 with notices. Exact Settings package identity, ZIP CRC/member and SDL3 gates passed. No optional DSOAL, opt-in proxy or extra test executable.

## Remaining

Windows acceptance: spatial sound above/below, stationary sources while moving/turning, slot reuse, scene transitions, native nonspatial behavior, A/B SpatialElevation after restart. Existing E39 graphics quality/performance tests remain required. Next compatibility integration: reconcile #129 against this shared audio dispatch/persistence and E39 graphics transactions, with the pinned real PSUC binary for expanded mapped gates. Keep original PSU and unsupported UI/HighFPS routes closed until verified. Proceed with independent verified cleanup/HighFPS/Settings changes without waiting on absent reference.
