# F23 — Original PSU / PSUC graphics dependency audit

Part of [#82](https://github.com/s-ilent/psu-shell-dev/issues/82), [#3](https://github.com/s-ilent/psu-shell-dev/issues/3) and [#171](https://github.com/s-ilent/psu-shell-dev/pull/171). Inputs are the three pinned readable game images in the [original PSU correspondence record](original-psu-correspondence.md). Do not infer compatibility for the transformed original online image. No new graphics capability is admitted by this batch.

## Current graphics manifest census

Read all 93 rows of `graphics/profiles/aoti_graphics_sites.inc` at exact blob e497bf73463c1f8eb86e6fc8e85677c5c4e8ac71. All 18-byte signatures verified against actual AOTI offline. Two passes use exact 18-byte matching over explicit pinned code ranges. The first changes only the independently identified graphics-device global. The second also substitutes scene allocation-index addresses and saved-target pointer, but allocation-index equality alone is not proof of equal semantic roles.

| Profile | Pass | Unique candidate | Multiple candidates | Missing |
|---|---|---:|---:|---:|
| Original offline | Device global only | 27 | 12 | 54 |
| PSUC | Device global only | 39 | 13 | 41 |
| Original offline | Plus allocation-index globals | 32 | 17 | 44 |
| PSUC | Plus allocation-index globals | 43 | 20 | 30 |

These are **source rows**, not distinct admitted target sites. A unique 18-byte match can still correspond to the wrong semantic owner; multiple source rows can share candidate addresses. No arbitrary wildcard masking. The additional tables for native quality, upload mirrors, SDF, material and LOD hooks are outside this 93-row manifest.

Run:

```sh
python research/compatibility/graphics_profile_census.py \
  --aoti /local/PsuIlluminusOff.exe --original /local/PsuOff.exe \
  --psuc /local/PSUC.exe --output /local/graphics-profile-census.json
```

The JSON stays local. Actual run verified all 93 source guards and 19 body/publication/allocation receipts. SHA-256 digest sensitivity exercise flipped each of 3,445 receipt bytes independently (original 2,451; AOTI 497; PSUC 497). This is a static evidence check, not an executable hook test. Script blob c3b345fae1b422fde914e2860110e54d8461d4f9 matches local run; reconstructed manifest matches the exact repository blob.

## Indexed mesh boundary

Preferred-image VAs; original / AOTI / PSUC respectively:

| Role | Original | AOTI | PSUC |
|---|---|---|---|
| Native mesh body A | 6BFF90 | 724830 | 74E3E0 |
| Indexed triangle strip call A | 6C0013 | 7248B3 | 74E463 |
| Native mesh body B | 6C0030 | 7248E0 | 74E490 |
| Indexed triangle strip call B | 6C0097 | 724947 | 74E4F7 |
| Graphics device pointer | AD4C40 | D6D9E0 | BA8C40 |
| Device publication function | 6BCB30 | 7213D0 | 74AF80 |
| Publication caller | 6E6969 | 75E24F | 774C39 |

The local 18-byte guards for each indexed call are identical in all three builds. Complete original functions differ in register allocation, stack frame and absence of the later vertex-statistics counter; both retain seven pushed arguments (including device), COM slot +148h (DrawIndexedPrimitive), triangle strip type 5, and unsigned index-count loop. Original path A binds stream source (+190h) and indices (+1A0h). Path B shares the material setup helper (6CA780 in original), reads mesh offsets and accumulates per-strip index start. Original third body 6C00B0..6C0143 invokes DrawIndexedPrimitiveUP (+150h) at 6C0126 with a different argument list; do not confuse with either indexed-buffer call. Existing AF scope covers the two indexed-buffer paths only; coverage of UP and other renderers is not established.

Device publication callers pass the lifecycle device pointer and the presentation parameters pointer to the graphics initialization function. The prefix stores the first argument into the secondary graphics global and copies 14 DWORDs of parameters. This closes the direct device identity relationship, not the full initialization or material helper closure.

Added `profiles/alternate_mesh.inc` with full guard coverage of the two complete mesh bodies and device publication prefix/caller per profile. Both profiles stage through the existing checked COM helper, moved verbatim to `features/render_call_stage.inc` to allow reuse by the host test. Two six-byte call replacements (CALL rel32 and NOP), no competing draw owner; callback target remains supplied by the eventual shared graphics dispatcher. No feature bit or runtime dispatcher change. Track C/E should reconcile the current AF eligibility mismatch (#168, native min=3/max=1 is currently rejected by main) and ensure shared callback code has no unverified AOTI-specific data reads before admission.

## Scene family is structurally different

| Native field / role | Original | AOTI | PSUC |
|---|---|---|---|
| First texture pointer | ABB5B4 | D51034 | B8EBE4 |
| First surface pointer | ABB5B8 | D51038 | B8EBE8 |
| Native allocation loop | 485540 | 49B214 | 49E1A4 |
| Native pair count | 4 | 5 | 5 |
| Full-resolution pairs | 4 | 4 | 4 |
| Half-resolution pair | absent | D51054/D51058 | B8EC04/B8EC08 |
| Saved render-target pointer | AC5E44 | D5CFDC | B9CBAC |
| Bind scene A | 485737 | 49B497 | 49E427 |
| Clear scene A | 485753 | 49B4B3 | 49E443 |

Original allocation loop runs from ABB5B4, increments by eight, stops at ABB5D4 (exclusive), creates all four at native width/height and calls GetSurfaceLevel. Native destruction loop 4856A0..4856D0 releases and clears both pointers, advances by eight, terminates when the surface pointer cursor reaches ABB5D8. **ABB5D8 is the D3DCAPS9 output address** of GetDeviceCaps at 4852DB. A guessed fifth pair at ABB5D4/ABB5D8 would treat device capability data as a surface pointer; do not read or overwrite it. Later builds explicitly branch for slot 4 and halve each dimension before allocation; no such branch exists in original. Original scene initialization 4852A0..48567D also uses different stack offsets, depth/format checks and resource initialization. Return to saved render target occurs at 4857E0, guarded by original state tests; original 485770..485A73 contains further native post-processing and fallback logic.

AOTI scene precision explicitly requires five pairs (`SCENE_SLOTS 5`), and the shared MSAA/postprocessing pipeline has AOTI-native scene identity/ownership dependencies. Refactor to an explicit executable scene-family descriptor (verified count and per-slot semantics, not address arithmetic beyond count) before original precision/MSAA/bloom admission. Do not synthesize a fifth native pair or place additional resources in game globals. Distinguish API-only policies from those tied to scene surfaces, shader/material metadata and native pass order. AOTI and PSUC retain five-pair correspondence but still need separate dependency receipts before general admission.

## Mapped-image validation

Run existing branch host harness:

```sh
clang -O2 -Wall -Wextra -Wno-unused-function -Wno-int-to-pointer-cast \
  -fsanitize=address,undefined tests/render_profiles_host.c -o /tmp/render-profiles
/tmp/render-profiles /local/PsuOff.exe /local/PSUC.exe
```

Actual outputs:
- Original mesh: 328 pre-stage + 328 stale-byte rejections, six committed combined plans, 28 rollback faults.
- PSUC mesh: 356 pre-stage + 356 stale-byte rejections, six committed combined plans, 28 rollback faults.
- Full-image comparisons and rel32/NOP encoding verified; missing callback refused; staging orders reversed; mesh requested only with renderer lifecycle in combined plans. Existing renderer and resolution cases reran and passed (629+629 renderer byte rejections, 135+135 resolution byte rejections, 32 combined renderer/resolution plans, 124 existing rollback cases).
- Exact source blob checks: shared call staging 2678285c09051e6c1d042625d88d3ce7a97d9e21; mesh binding ba2ff1b619bbfae3500e8f8fab8eca3c33f58d0d; mesh cases ee5fd0c0b330624e95b76e99cd3364f01ed29dcc; host harness bc571d71ff250a0d584b9705bbe7a2214ec131b4.

These are actual mapped-file host tests with synthetic callback addresses and mocked Win32 protection/flush calls. No complete dispatcher test, x86 proxy build/link, native shader behavior, AF application or Windows game acceptance. Original renderer remains integration-flag-only, original resolution still requires reconciliation with #167. No game binaries or raw generated census committed.


## F26 — Bounded scene-family ownership

The scene resource algorithm no longer assumes five entries. `core/scene_family.h` defines a borrowed native table view with an explicit count and half-resolution mask. Accepted shapes are four full-resolution pairs or four full-resolution pairs plus a fifth half-resolution pair. No access beyond the declared table, no synthetic native resource slots. The MSAA full-resolution accessor refuses slot 4 even for five-pair tables. Unknown, unbound and invalid views cannot yield pointers.

`modules/scene_family_promote.inc` stages the exact number of high-precision candidates, validates dimensions, device ownership, surface identity and resource descriptors, refuses aliased old pairs, and publishes only a complete successful family. Failure releases only acquired candidates and preserves the original table. Existing AOTI diagnostic label `family_allocated_5` remains unchanged. A four-pair promotion reports `family_allocated_4`.

Native startup binds the existing AOTI table only after a successful installer transaction and before graphics observers register. Original and PSUC remain unbound for graphics: this is layout/ownership generalization, not admission of new features. Native x86 pair ABI is asserted as eight bytes. Both shared MSAA native accessors now use the bounded view instead of hardcoded AOTI addresses; MSAA continues to allocate at most four full-resolution pairs. Bloom, grading, AO, soft particles, and lighting consume these scene-A identities directly or via the existing native-slot lookup. No shader or pass scheduling changes. No alternate profile addresses dereferenced in production.

Remaining native pass-role closure: `graphics_scene_msaa.inc` still distinguishes scene entry (49B497), scene exit (49B540) and the special no-resolve bind (5D09A2); `graphics_native_detail.inc` still uses 49DC1A as the bloom boundary and 49B497/49B540 for precision reports. These absolute call-site tests must be replaced by independently verified per-profile pass roles before alternate scene graphics are admitted. The four-pair shape alone does not prove matching pass order or shader semantics. Other AOTI-specific native material, shader, geometry and SDF dependencies remain separate.

### Verification performed

- Re-ran the actual-file F23 three-executable census and mapped renderer/resolution/mesh host executable. All previously recorded counts and transactions reproduced, including 629+629 renderer rejections, 135+135 resolution rejections, 684+684 mesh rejections and 180 total injected transaction rollback failures.
- Extended the existing `tests/test_scene_precision.py` COM-vtable mock suite to both shapes, using the same production transaction and descriptor checks. Four-pair: 23 refusals + one commit; five-pair: 27 refusals + one commit. Native bind/exit, reference balances, and unused fifth mock slot checked. Both pass ASan/UBSan. Run from repository root with `python tests/test_scene_precision.py`; the optional executable-signature argument was not exercised in this run.
- Added `tests/scene_family_bounds_host.c` with the last valid entry directly before a protected memory page. Four pairs: 25 refusals + one commit; five pairs: 29 refusals + one commit. Covers invalid/unbound layouts, out-of-range indices, odd dimensions, wrong device, closed readiness/open scene, currently bound native target, aliased native slots, allocation failure before/after output publication, failed level retrieval and malformed candidate. Entire valid table preserved on rejection; guard page never accessed. Combined with the COM mock suite: 108 transaction cases (104 refusals, four commits).
- Compiled the real scene-precision module including the bounded transaction for i686 Windows with stub surrounding shell functions. COFF object produced and ABI assertions passed. This is module-level compilation, not a complete DLL build.
- Exact local/repository blob comparison: layout ed6558f0a7e18384d7352a8ae2f457602281933a; transaction 899f756a2d079664eec10e04add81788dd0c7273; scene precision wrapper fef215e3e84ae8533e5bfa4d9816f1845c965b86; COM mock script 45284fb9a53edbfe02a6b3f97c57e70a940c394b; guard-page test fb66bc66740b917a6295421d0eb0988b1bc55c8a.

```sh
clang -O1 -g -Wall -Wextra -fsanitize=address,undefined \
  tests/scene_family_bounds_host.c -o /tmp/scene-family-bounds
/tmp/scene-family-bounds
python tests/test_scene_precision.py
```

Full graphics regression suite, production link, performance measurement, per-profile pass-role verification and Windows acceptance remain outstanding. No CI workflow manually invoked. Keep admission with E.


## F27 — Scene pass-role correspondence and dispatch

Read the actual three supplied PE files again, independently checked their pinned SHA-256 identities, and disassembled the native calls with GNU objdump (use `-D` for the unnamed code section in original PSU and PSUC). All addresses below are preferred-image VAs of call instructions, not return addresses.

| Role | AOTI offline | Original offline | PSUC |
|---|---|---|---|
| Bind scene A | 49B497 | 485737 | 49E427 |
| Clear scene A | 49B4B3 | 485753 | 49E443 |
| Restore saved scene target | 49B540 | 4857E0 | 49E596 |
| Shadow target switch (no resolve) | 5D09A2 | unresolved | 5E3722 |
| Candidate bloom insertion before native scene-C switch | 49DC1A | unresolved | 4A0C3A |

All three entry functions save target 0 through GetRenderTarget (+98h), bind scene A through SetRenderTarget (+94h), and issue the native color-only Clear (+ACh, flags 1). Their entry sequences have the same structure and HRESULT branches. Original and AOTI restore calls consume their saved target global; PSUC consumes its corresponding global but uses EDI for the zero slot and has a different enclosing mode/state dispatch. PSUC shadow sequence retains SetDepthStencilSurface before saving/binding the color target and the 1024x1024 viewport setup. PSUC bloom candidate retains the GetRenderTarget stack-local save, scene-C bind and subsequent vertex construction instructions. These two PSUC correspondences do not establish all enclosing pass orders or guarantee runtime suitability. Original PSU has several locally matching scene-C switches, including 4870BB, 4884A8 and 48BB23, each followed by Clear rather than the later bloom candidate's vertex setup. Do not infer the original bloom insertion point from these signatures; no-resolve shadow correspondence also remains unresolved.

The shared role table `core/scene_pass_roles.h` explicitly encodes these differences. A zero address never identifies a special role. Clear is recorded separately because it has its own callback, not the SetRenderTarget classifier. MSAA receives a role instead of a raw VA; native target callback classifies once and shares that role with bloom and precision reporting. Graphics installer uses the same AOTI table for target-hook selection. The successful AOTI installation publishes the AOTI role table alongside the scene-family view before graphics observer registration. Alternate tables are evidence only; no capability mask or alternate graphics hook installation changes. The existing native return-address calculation remains unchanged. Other absolute native pass/material addresses are outside this change.

Reproducible read-only evidence:

```sh
python research/compatibility/verify_scene_pass_roles.py \
  --aoti /local/PsuIlluminusOff.exe --original /local/PsuOff.exe --psuc /local/PSUC.exe
clang -std=c99 -O1 -g -Wall -Wextra -fsanitize=address,undefined \
  tests/scene_pass_roles_host.c -o /tmp/scene-pass-roles
/tmp/scene-pass-roles
```

Actually executed in the local Linux container: all three file hashes, 13 call signatures and 10 enclosing spans (910 bytes) verified by the new script; 500 role classification assertions passed under ASan/UBSan. The local source hashes exactly match repository blobs: role header 5fac80aa9bebe5bc4b7c5f1cade725f55a5f2d09; host test a77572333dd2740d0f71bf05a755708072fb5a3a; verifier 32a385de980f361290e8c78a3636143f7c0668fe.

Connector-side source comparison against base 694db58a0f04ea9fbcfdb02ba7961978e0e7f609 confirms that reversing the role substitutions recovers the exact old ms_switch and gd_target bodies and graphics installer source. Independently enumerated all 32 Boolean combinations of MSAA, bloom, grading, geometry and precision selection across the 28 native target sites (896 selections); old and new predicates agree. The existing MSAA regression script now supplies roles directly; fixed the graphics mapped-plan harness to read the extracted shared render-call staging helper rather than slicing render_install.inc. These two full regression scripts have not been executed in this batch, nor has the full DLL been built/linked. No Windows execution or CI invocation. Prior F23–F26 reported test results are not a substitute for the current validation.

Next admission dependency: complete scene bind/clear/exit and all intervening target ownership/resolve coverage per executable, particularly PSUC's conditional exit dispatch. Keep original shadow and bloom disabled until independently traced; a role map is not an install guard.


## F28 — Outer scene finalization and capture ordering

Actual pinned binaries re-extracted from supplied archives, SHA-256 verified, and native instruction bodies independently disassembled.

| Role | Original offline | AOTI offline | PSUC |
|---|---|---|---|
| Native finalization | 485770 | 49B4D0 | 49E460 |
| First direct caller | 462AF7 | 4774E7 | 479F97 |
| Second direct caller | 462B83 | 47755D | 47A00D |
| Restore-bypass predicate | 480E80 | 753C10 | 76E210 |
| Screenshot helper | 52AEA0 | 550C90 | 55D9E0 |
| Screenshot import thunk | 6DA718 | 73F0E8 | 768D08 |

Each finalizer has two direct E8 callers in the file-backed code section. Both surrounding callers place the finalizer after the scene rendering work and before further frame work. The restore-bypass predicate is an unconditional AL=false stub in all three pinned images (three bytes in original and PSUC, seven including the frame prologue/epilogue in AOTI). The PSUC finalizer has extra state dispatch at B9CB8C/B9CB90, with mode 2 invoking the screenshot helper. Original/AOTI have a simpler flag-69 decision; both also pass scene A to their screenshot helper before restoration. The three helper bodies pass the surface to the import thunk of D3DXSaveSurfaceToFileA. Actual import-table verification finds d3dx9_27.dll in original and d3dx9_33.dll in AOTI/PSUC. Thus the resolve must precede the outer native finalizer, not wait until the inner restore bind. This conclusion covers the pinned files, not modified predicates or indirect/unresolved caller possibilities.

Added core/scene_end_binding.h and graphics/features/scene_end_install.inc: shared two-caller staging validates both original CALL rel32 targets before staging either, uses the existing patch planner API, and rejects zero/duplicate caller addresses and missing hooks. AOTI uses the same two native calls and same wrapper as before, with a common finalization function parameterized by native destination. It still flushes pending geometry and runs ms_finish before invoking the native finalizer once. Alternate bindings remain evidence/staging only; no alternate native callback, feature admission, or runtime address publication.

### Target-transition candidate census

Raw first-code-section scan for FF 90..97 94 00 00 00 (memory-indirect CALL with displacement +94h) yields original 109, AOTI 189, PSUC 219 candidates. These are not verified instruction starts or necessarily D3D9 calls. They must not be interpreted as a count of missing patches. Rechecked the 28 current AOTI target-hook sites against alternate files, replacing only the known scene-pair and saved-target absolute addresses in their 18-byte local windows: original 9 unique / 5 ambiguous / 14 absent; PSUC 9 unique / 7 ambiguous / 12 absent. This limited signature pass does not include other globals or prove ownership. Example: the AOTI bloom signature at 49DC1A matches five original sites (4870BB, 4884A8, 48BB23, 5A59C0, 5A648B). Original 5A6460..5A64B7 is demonstrably a different auxiliary pass: GetRenderTarget at 5A647A saves into object +3Ch, binds scene C at 5A648B, issues color-only Clear at 5A64A0 and calls the render-state helper. 5A6A06 restores object +3Ch and releases it. Unlike later 5D09A2 / 5E3722 there is no preceding SetDepthStencilSurface in that entry function. Do not assign the later shadow no-resolve role or bloom role to it. Original shadow and bloom remain unresolved. The raw census and limited candidate comparison are a starting point, not complete transition coverage.

### Validation actually executed

```sh
python research/compatibility/verify_scene_end.py \
  --aoti /local/PsuIlluminusOff.exe --original /local/PsuOff.exe \
  --psuc /local/PSUC.exe --call-bytes /tmp/scene-end-calls.bin
clang -std=c99 -Wall -Wextra -O1 -g -fsanitize=address,undefined \
  tests/scene_end_binding_host.c -o /tmp/scene-end-test
/tmp/scene-end-test /tmp/scene-end-calls.bin
```

Verifier PASS: 3 image SHA-256 identities, 6 direct native callers, 12 evidence spans totaling 1,246 bytes, 3 false predicates, 3 screenshot import bindings, 517 raw target-call candidates. Host stage-only ASan/UBSan PASS: three successful two-caller stages; all 30 single-byte caller mutations and 15 malformed binding cases rejected without staging; actual caller bytes read from verified private files. Mock planner API, no real commit/rollback, no native execution. Exact tested source blob matches: scene_end_binding.h f1deaf07c2ee99ec87b4845c97ec8ccc3b7caeed; scene_end_install.inc 396c29788499bf2ddeb60a906f47db0c783985b5; scene_end_binding_host.c 106b8f1e9785ffdb7ce828d5b3b6e484565ba3c0; verify_scene_end.py 4dfbd7dca8455ccd455509a8637fcde2e29a6fb2. Private generated call-byte file is not committed. Full MSAA, graphics mapped-plan and DLL regression/build not run in this batch. No CI workflow invoked. No alternate graphics admission.
