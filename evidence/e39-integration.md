# E39 — Graphics hot paths, state recovery and measurement

Base E38: `e2e0ba01b9f688af4092cf77fb5189bc396d3bcd`. Tested code: `b58ae4013d01db725af91297f64fbdf8f847be05`, exact tree `2701f1c6c3daaf026a287d9122532ae9ba6c19fe` (51 changed files, 38 topic blobs retained exactly and 13 reconciled). Final receipt commit changes documentation only.

## Integrated pinned heads

- #126 `f80c1857122f33abc0f1fd0fc168790f94060c38`: anisotropic filtering eligibility for ordinary single-level/no-mip textures, native mip policy preserved, draw and restoration counters.
- #131 `9d1d08909a6654daa1cdff54ac53309fcef21229`: stack-owned particle state transactions; redundant state changes/captures removed; preserve E37 fog, depth and bounded restoration.
- #139 `904d194d20e8df90afab9fa3c9335b1a14b1a2dc`: packed half-resolution AO receiver, one instead of two fetches per bilateral tap, approximately 7.91 MiB extra at 4K; diagnostic path unchanged.
- #141 `cdb3aa930aa94814f395ec2bf53b5d34bcb9d9ca`: immutable upload mirrors created on demand, 64 MiB pending CPU budget, eager fallback and exact covered-byte/COM lifetime preservation.
- #143 `9c8a022882d1ace97683495c3f7c984df297aba5`: bounded MSAA resolve recovery, native destination preservation, stop additional work on scene loss.
- #146 `4e5d92e3d7109da0cb822426f9207c24b259db5b`: ordered retained geometry batching with explicit flush barriers, lit/native/environment families, alpha-disabled and vertex-alpha-only cutout gates, lazy texture-free geometry shader. Native color draw remains; not a completed two-pass renderer.
- #147 `e890d725c994f563c261783829a7430891318515`: asynchronous GPU query ring (three slots) and CPU QPC stage timings every 240 successful frames in live test mode, no wait or forced flush. Stage windows overlap and are not additive.

Reconcile shared draw hooks rather than overwriting earlier fixes. Separate large preparation functions with no-inline attributes to avoid a freestanding x86 stack-probe link failure. Correct test mock COM signature and retain portable test compilation. #76 remains separate: its later unique group/LOD/log/research work needs independent reconciliation rather than assuming its original material optimization description still matches the delta.

## Validation

Reference AOTI offline SHA256 `97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32`. Local supplied Zig 0.15.2. No game assets or raw logs committed. Source snapshot retrieved through temporary private workflow 48909295214; validation workflow is not in main.

Focused regressions pass, including ASan/UBSan on the new state, resolve, upload-ticket, geometry-batch and timing fixtures:
- AF 25 original draws, two native signatures and indexed stdcall adapter.
- Soft particles eight modes, 100 read failures, 68 bind failures, 68 restore failures.
- 10,000 unused upload versions with zero GPU allocations in the mock fixture.
- MSAA 21 failure combinations; geometry batch policy 6,758 checks, ordered draw and restoration failures.
- Packed AO 4,922,048 texels, 70,000 four-tap checks, finite FP16 and all 256 visibility codes.
- Prior AO capture, material replay, bloom, fog, depth, transparency boundary, world material/normal, shader assembly differential, SDF cache/key, native scene, upload coverage, and runtime controls regressions pass.
- Baked AO assembly differential: 45,056 vertex, 45,056 pixel and 225,280 visibility comparisons.
- Graphics native plan: 4,096 configurations, 2,854 unique guard byte mutations, 40 material probe signatures, 143 unique write claims.
- Sampled combined mapped gate: 340 mixed configurations, 1,152 HighFPS, 64 camera configurations, rollback and all-active plan counts. Default/all-feature claim manifests byte-identical to E38.

Fresh exhaustive 65,536 mixed matrix rerun timed out, not a pass. E38 exhaustive receipt remains prior evidence only. No startup patch sites, profile, schema, settings application source or INI changes in this batch. Integration decision: use exhaustive graphics-specific native checks, sampled combined gate and normal proxy build for the normal test baseline. Lean and normal ImGui x86 links and PE checks passed. Developer proxy rebuild timed out in the combined build; no fresh developer proxy or Settings App build pass claimed. Reuse and reverify unchanged E38 Settings App binary.

## Package

Normal combined ZIP: `psu-shell-e39-combined.zip`, 3,078,978 bytes, SHA256 `341197a48fc45602e350e500b55a293f02615d3954f0b5709e2b65a1c4000704`.
- dinput8.dll SHA256 `fb229af6cea482dc570710730af23c76d94493067e9db19bd990398bad9f4148`.
- PSUSettings.exe unchanged from E38 SHA256 `764dbff3930d0fde4547a03b88438b96f7e702e85e0c8852d4f9889168f93820`, exact 46,980-byte schema resource reverified.
- Pinned SDL3 3.4.22 x86 SHA256 `2aee8bc9b9dc4fdb00890013ab872dbdd4f04c2c474f9d6f96c116835d0d6ef8`.
- One proxy, one unchanged INI, Settings App, SDL3 runtime, notices, test README; package/PE/ZIP checks passed.

## Windows acceptance outstanding

No Windows gameplay, driver, native HLSL compilation or measured frame-rate benefit established. Check same field scene AO on/off; compare stage timings (overlapping intervals), AF draw coverage, transparency ordering, fog and world/character AO, MSAA transitions and HUD. Native color submission remains enabled. Do not infer GPU savings from host mock counts. Next integration should prioritize reconciled audio/compatibility work and retain remaining graphics/HighFPS acceptance in owning issues.
