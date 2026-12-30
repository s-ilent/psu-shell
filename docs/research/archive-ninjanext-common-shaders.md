# Recovered NinjaNext common material shader research

Archive recovery pass 14, 2026-12-16. This consolidates previously uncommitted common-shader research from the separate PSU console/NinjaNext workstream. It does **not** replace the named PC Scene/Shadow/Velocity/Glare library, existing renderer contracts or the separate Xbox 360 screen-effect research.

## Recovered source documents

The five source reports below were retrieved in full through indexed Library text reads. Historical commands and status statements are preserved, not presented as new execution. No original shader microcode, assets or HLSL source extracted from the game is redistributed.

- [Sprint 2 — key encoding and transformations](archive-ninjanext/sprint-02-key-and-transform.md), original Library README(1).md, 30 rendered lines.
- [Sprint 3 — lighting, pixel equations and UnityNN handoff](archive-ninjanext/sprint-03-lighting-handoff.md), UnityNN_NinjaNext_shader_handoff.md, 79 lines.
- [Sprint 4 — UV generation and fog exceptions](archive-ninjanext/sprint-04-uv-fog.md), UnityNN_sprint4_addendum.md, 41 lines.
- [Sprint 5 — generic material reference](archive-ninjanext/sprint-05-material-reference.md), README(2).md, 34 lines.
- [Sprint 6 — PC material selector/console operation bridge](archive-ninjanext/sprint-06-native-combiner.md), README(3).md, 68 lines.
- [53 lighting exception keys and fingerprints](archive-ninjanext/lighting_exceptions.csv), recovered indexed CSV, with 53 distinct keys and well-formed SHA256 strings. Six UV-index alpha, 35 no-emission, three normal, two half-vector, three ambient-only, four unmodulated-direct. The fingerprints have not been recomputed from the console bytecode this pass.
- [Sprint 5 validation receipt](archive-ninjanext/sprint-05-validation.json), original validation(1).json. All 40 pixel keys accounted for, 30,272 total pair cases, candidate histogram covers 1,896 vertex entries and sums to 7,568 pairs when weighted. This is a historical finite-real interpreter test, not independent GPU validation.

The original compiled-cache source identified in the reports is iluminas.csb, SHA256 d866ef8da0ecde0696470d60dfba5e2cc8f6bb92214fa0a444e581b9c967ed5d, 1,896 VS and 40 PS entries, strict byte-identical superset of the earlier cmpsdr.csb catalogue. Read the historical handoff for the distinction between sequential 16-byte descriptors containing sizes and the incorrect offset-based extraction. The original CSB and five sprint ZIP packages could not be rematerialized (five explicit unauthorized raw-export failures); the previous symbolic and numerical experiments were not rerun here. The original Sprint 1 catalogue and scripts are still needed to reproduce those console experiments. No claim that this is the entire historical corpus.

## Substantive recovered semantics

Use the archived reports for exact formulae and evidence rather than these brief navigation points:

- The four vertex transformation modes distinguish rigid world-view/projection, four nonindexed matrices, indexed 32-matrix palette and projection-only. The recovered normal handling is not inverse transpose. The fourth skinning weight is implicit. Console logical matrix rows and WZYX decoded fetch values are not proof of serialized packing or CPU upload order.
- The ordinary console vertex light model distinguishes material-vs-vertex diffuse, material ambient, emission and secondary specular. Directional profiles use zero, one or two lights; the four-dimensional half-vector normalization, lack of an explicit diffuse-facing specular gate and lack of explicit final color saturation distinguish the reference from modern PC shader approximations.
- Compiled vertex fields encode UV operation/count, lighting and fog, not serialized material flags. Four recovered UV operations are direct, affine, view-position XY and view-normal XY affine; the two-source profile uses the floored stage selector in c226. Eleven fog-coordinate exceptions and 53 primary-output exceptions remain exact-key research cases, not default behaviors to reproduce across games.
- The common pixel program combines RGBA through native texture-operation nibbles; type 6 applies diffuse without a texture lookup. Texture stage numbering, fog-before-secondary addition, alpha semantics, intermediate saturation and framebuffer blending cannot be collapsed into a generic RGB blend mode. All 20 non-fog key equations, their fog variants and the source descriptor flag observations are preserved.
- Compatible vertex/pixel interfaces produce candidates, not a recovered CPU pairing selector. Of 75,840 possible pairs, 26,808 satisfy semantic masks, 4,024 also match packed slots, and a distinct hypothesis using semantic compatibility plus matching fog/secondary flags and operation count yields 7,568. Do not combine these filters into a claim of actual usage or select the only candidate as proven native behavior.

## Fresh independent PC combiner verification

The recovered Sprint 6 report described 33 branches over base PSU, AOTI offline and AOTI online. This pass freshly rechecked 22 of those branches in two exact profiles extracted from the previously available original owner archive PHANTASY STAR UNIVERSE Illuminus.zip:

| Profile | SHA256 | Switch | Jump table | Cached texture-stage setter |
|---|---|---|---|---|
| AOTI offline | 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32 | 72E530 | 72EF34 | 71FEE0 |
| AOTI online | 7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd | 72A710 | 72B114 | 71C0C0 |

PsuIlluminus_Clementine.exe has the same SHA256 as PsuIlluminus.exe within this supplied archive. Base PSU comparison remains the historical Sprint 6 receipt, not freshly checked here. The fresh tool imports the existing PE reader and interprets only bounded straight-line push/call/stack-adjust/unconditional-branch instructions in the eleven dispatch cases, rejecting an unexpected opcode, target, argument, out-of-range branch, nontermination or wrong fingerprint. It does not emulate arbitrary x86, invoke native code, or modify a binary.

```sh
python3 research/aoti-offline/verify_material_combiner.py /path/PsuIlluminusOff.exe /path/PsuIlluminus.exe
```

PASS: 22 branch traces, 64 ordered state-write requests per profile, identical sequences. Wrong-profile fingerprint rejection also passed. Local tested script Git blob 0efe9f436320d83cc8438eb05ffaf18174a65cc1 equals committed blob. Script SHA256 775a9a675c27155869689ddef37cccfb6824858773b0c4f3d8bbcba6139f753a.

Exact ordered D3D texture-stage state:value requests (decimal values, operation nibble hexadecimal):

| Type | State writes |
|---|---|
| 1 | 1:4 2:2 3:1 4:4 5:2 6:1 |
| 2 | 1:13 2:2 3:1 4:2 5:1 |
| 3 | 1:2 2:2 4:2 5:2 |
| 4 | 1:11 2:2 3:1 4:4 5:2 6:1 |
| 5 | 1:13 2:2 3:1 4:11 5:2 6:1 |
| 6 | 1:4 2:0 3:1 4:4 5:0 6:1 |
| 7 | 1:25 26:1 2:2 3:4 4:11 5:2 6:1 |
| 8 | 1:25 26:1 2:2 3:4 4:4 5:2 6:1 |
| 9 | 1:7 2:2 3:1 4:7 5:2 6:1 |
| A | 1:10 2:1 3:2 4:2 5:1 |
| B | 1:4 2:2 3:1 4:4 5:2 6:1 |

States 1/2/3 are COLOROP/ARG1/ARG2; 4/5/6 ALPHAOP/ARG1/ARG2; 26 COLORARG0. Value 0 for an argument is DIFFUSE, 1 CURRENT, 2 TEXTURE, 4 SPECULAR. COLOROP 25 is MULTIPLYADD (ARG1*ARG2+ARG0); operation 11 ADDSMOOTH, 13 BLENDTEXTUREALPHA. A missing state write means unchanged. The cached setter at 71FEE0 compares a stage-indexed value/dirty flag, conditionally calls COM slot 67 and updates cache. Requests are not a count of actual driver calls. Type B shares the type-1 target in both jump tables but is absent in the observed console compiled key set; byte-equivalent PC operation does not create a new valid console key.

Fresh inspection of the offline routine confirms the stride branch at 72E4BC: 0x30 only when outer type & 0xF0 == 0x10, otherwise 0x20. The 72E530 dispatch uses (type&0xF)-1 with unsigned comparison to 10. Type 0 and C–F bypass the audited cases; no semantics assigned for those paths. All further native material field/flag details in Sprint 6 are recovered historical findings. Existing research/aoti-offline/MATERIALS.md is complementary material-animation and track-format research, not a substitute for the combiner.

## Cross-repository and existing branch reconciliation

Checked PSU main 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54 and UnityNN c0a9785ed5fafea01a6b21b41f8b7ab2106c4959. The latter tree has README.md and Docs/shader_decomp.md but no corresponding common-shader sprint reports. This shared research entry records the source material and limits without editing UnityNN or implementing importer/runtime changes.

Screen effects are separate: [PR #208](https://github.com/s-ilent/psu-shell-dev/pull/208), head 1e371c3f5ef5df50fda65840394de4f544249ad4, already preserves the six separately recovered Library screen-effect reports in their entirety (exact normalized indexed-text comparison, six matches, zero omitted lines). Also verified the original DoF evidence.json and flare/fog/shadow validation.json as structurally identical JSON. Their existing locations under graphics/research/xbox360-screen-effects/ are authoritative; no duplicate import. This is the original 2006 console executable (SHA256 7734e7b159e4771e827fd6571aafa6c5096ff2ea2841937df53127f256482eb4), not a confirmed AOTI console executable. Preserve the distinction from the compiled common shader cache and the named PC effect library.

No production changes, native game execution, GPU parity or full build in this batch. The PC combiner check is newly reproduced static evidence; the console reports and receipts are historical recovery.
