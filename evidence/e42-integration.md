# E42 — Reconciled mechanical formatting

Base E41 `b41497ac0931a19f378a5e6145f2777dc27f5ea8`. Combined exact refreshed branch tree `6987d8375299955ce6dd90ad0b6904c31ab09dac`, commit `6b0bc2742aa058fbcf68fb608eab7e53a4ef6313`. Final tested source `13063d7dc83b52decff27933512f697f782c4d80`, tree `3fd0cc639918e415b905468dc52c0bce52008d6e`. Receipt commit changes documentation only.

## Scope

Integrate all sixteen refreshed PRs: #96, #97, #98, #99, #100, #102, #103, #104, #105, #107, #108, #109, #111, #112, #113, #114. Their merge base is exact E41; the 318 distinct refreshed paths (307 C/C++ files plus 11 Python test corrections) are the exact topic blobs. Preserve later E38–E41 changes; no deleted duplicate speaker header resurrected. No new native profiles, generated shader source, vendor edits, INI changes or new runtime features. Directory relocation, history moves and strict hygiene (#128/#134/#135/#136/#137) are deliberately separate; 57 newly eligible source paths identified by G require a future coverage batch.

G refresh run [48920512194](https://github.com/s-ilent/psu-shell-dev/actions/runs/48920512194) pinned clang-format 19.1.7, idempotence and diff checks. All sixteen individual lean COFF comparisons passed. Five verification jobs succeeded; one found a formatting-only regression in graphics/test_environment_depth.py (exact whitespace substring failed). E42 fixes that harness to match exactly one function definition rather than its forward declaration, preserving original test assertions. Local corrected fixture passes strict declarations, alpha guards, 2,000 reconstruction cases and 132,000 fog/material checks. Some hosted tests failed both baseline and formatted versions (missing reference arguments/dependencies or pre-existing fixture failures); do not treat the entire hosted run as green.

## Local combined validation

Retrieved exact candidate source through private workflow 48920895520; SHA256 of outer artifact and inner archive/patch checked. Local staged Git tree equals GitHub tree after the test-only correction. Actual local AOTI offline PE used; no executable upload. Existing supplied Zig 0.15.2 and clang-cl/lld-link.

- All three entire i686 C COFF objects are byte-identical to E41 after removing only bytes 4–7 (timestamp): lean SHA256 `55588d78787ccb12be1dfa0bd9d389a2f8cd25cc4d38acdd34732c739742819f`, normal `6d2dda494f1bce005bdec5b448607fc32ad160dc13640e1c75f444d9f1b99fc8`, developer `550bab87d1c71af34f2c51eb2a6b12cbff0c1aa7c8cd5024c6d9f34a2a425b84`.
- Five standard x86 targets linked and PE checks passed (lean/normal/developer proxies, GUI Settings and console self-test). Normal proxy and GUI Settings every PE section including code, data, relocation and resource contents and section layout identical to E41 except .buildid. GUI and console schema resource 46,980 bytes exact. Existing Microsoft include search warning unchanged.
- Full mapped framework exit 0: 65,536 mixed configurations, 1,152 HighFPS, 64 camera combinations, rollback and late signature failure. Default/all native claim manifests byte-identical to E41, SHA256 `80c66b74ac0d77d3b1bc67e1e13b7e94a6c3bfbe99ad0847512bbebb572a992b` / `37a469ea73ee83d11ec62d3f0fa7c4d850f6be2152fe5402dca57e6762152651`.
- Actual graphics native plan: 4,096 combinations, 2,854 guard-byte mutations, 40 material probe signatures, 143 unique write claims. Full actual native pipeline and LOD tests pass, 348,160 differential LOD records/16,660 exact accepted output cases; 40 x86 trampoline checks and 36 component checks pass.
- Five previously whitespace-sensitive UI harnesses: 198,312 large-map icon checks, 111 level-up checks, 8,400 map-prompt checks/11 native signatures, 114 name-input checks, status-icon 61 spans/two staged pointers/999 mutations each of two compiler modes. All exit 0.
- Theme and field host ASan/UBSan: 146 theme frames, 132 fields/792 frames, 24 controller editor frames, 42 actual segmented clicks, row activation, 58-key/1,120-choice contract, 6,401 raster pairs. First host test invocation lacked -Isettings/imgui and imgui_stdlib.o; corrected invocation passed all. This was an invocation error, not a runtime defect.
- No actual Windows execution, performance measurement or expanded profile admission.

## Package

`psu-shell-e42-combined.zip`, 3,082,874 bytes, SHA256 `6fed6e42288a975a9311fddcc52c073d212fb6955882777ab28bda314e6d94c2`.
- Normal proxy `3f880fd3d3c0e4a73eb617f4f93ff02215f75e259a837bf8019c2e726b767003`.
- GUI Settings `4f37cc2d370ce66d173acbfec382a0d055825852723e6c37fb00fdd2241b2bf7`.
- Developer proxy (not packaged) `3beb5c717df452ef9177e3318cba3005e7b60c82a60980731fce980dc3de7400`.
- E41 pinned SDL3 3.4.22 x86 SHA256 `2aee8bc9b9dc4fdb00890013ab872dbdd4f04c2c474f9d6f96c116835d0d6ef8` and notices retained; INI byte-identical. Exact rebuilt binaries, one proxy, one INI, Settings and SDL3; ZIP member/CRC/PE checks passed.

Next: separate structural cleanup, preserving latest formatted source and current tests, then current feature work. No gameplay retest specific to formatting is required by the object-equivalence check; outstanding E39–E41 native acceptance remains open.

Follow-up: #111 advanced during integration to `434d7ac5`, using the shared `source_slice.declaration_range` helper for the same test-extraction fix. Adopted the exact refreshed blob `4235e59f` and locally reran the fixture (132,000 fog/material and 2,000 reconstruction cases passed). No production or package change; the previously identified tested binary source remains valid.
