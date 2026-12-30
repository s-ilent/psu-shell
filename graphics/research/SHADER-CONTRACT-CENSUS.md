# C05a — Shader contract census (architecture-independent)

Baseline E47 `6c3229e100c8dd85bcb939225d913f2219ed03ca`. C02–C04 remain paused pending the parallel architecture/extraction decision; this is independent source research, not runtime integration. Reviewed the preserved master reconstruction, packed assembly export, manager mapping and existing migration/fixed-function receipts. No modifications to the maintainer archive, generated shader code or native hooks.

- [shader-stage-contracts.csv](shader-stage-contracts.csv): 49 assembly stages, declared inputs/samplers, literal DEF and externally read constant register IDs, output write-mask union, sample counts by sampler and opcode, normalized listing-equivalence group, generated HLSL reference path and named manager eligibility.
- [shader-pair-contracts.csv](shader-pair-contracts.csv): 25 named archive families (24 same-name pairs plus standalone VelocityPlayer PS), 19 manager pairs plus conditional slot 12 alternate, unmapped identities, declared PS inputs vs VS output register presence and receiver disposition.

## Source-census receipt

Parsed 49 embedded .msasm sections from pinned ga_shader.xml (Repomix text export), normalized whitespace/line endings and stripped documented trailing control characters. Counted instructions, DEFs, explicit constant references, declarations, destination write masks and texld/texldp per sampler. Checked all 49 original filenames and generated HLSL paths exist in pinned Git tree. Assertions passed: 49 distinct stage filenames, 1123 instructions, 89 DEFs, 20 mapped pairs, zero missing whole output registers in mapped pairs. Executed through repository connector orchestration, not local shader compiler. Individual .msasm bytes and original game bytecode not freshly compared; register presence is not lane/dataflow or GPU validation.

## Listing identity versus native identity

25 PS and 24 VS entries; normalized listing equality gives 16 PS and 19 VS distinct texts. Prior original-asset research (PR #170, bb9d70303, research/compatibility/ORIGINAL-ASSET-CORPUS.md) reports 17 PS and 21 VS distinct full compiled members including CTAB comments; opcode and DEF float bits matched but not all operands. Text equality is not permission to merge runtime identities. The current matcher ignores comment tokens but compares instruction operands; preserve name, slot and material contracts separately. Do not infer the reason for each binary difference without checking actual operands/comments.

Listing-equivalent groups include SceneC1T0/SceneTex0 VS, SceneC1T1/SceneC2T1/SceneC2T1Add VS, and ShadowPlayerBone/ShadowPlayerRigid/VelocityPlayer PS. The standalone VelocityPlayer PS has no same-name VS. Four white-output scene families (SceneTex0/1/2 and SceneNrm) have no named manager slot. Nine stages remain archive-reference-only; do not invent pairings. Slot 12 alternate SceneUserMatCallback_Desert is explicitly named by ns_slot_name.

## Concrete stage contracts

- All 13 scene colour receiver PS except SceneN sample s3 projectively four times; SceneN samples s3 once and s2 three times. Preserve the binding difference.
- SceneN and SceneT1N VS read c48 (explicit ambient). Other 11 scene receivers use approved partial baked diffuse approximation, additive separate. White/shadow/velocity/glare are not scene AO receivers by name.
- SceneUserMatCallback reads s0 twice at distinct UVs; desert callback adds one s1 sample. Sample count is not texture count.
- GlareFirstStage samples s0 eight times, reads external PS c0–c7. All other archived PS have only literal DEF constants or none. GlareSecondStage samples s0 once and s1 four times. VelocityMap samples s1 once and s0 five times. Preserve native glare and velocity passes separately.
- Every named manager pair has each declared PS input register represented by a VS output write. Read lanes, interpolation, vertex declarations/stride, constant producers, render states, actual live identities and GPU parity remain outstanding.

## Fixed-function scope

Existing fixed-function ownership evidence identifies lit FVF 0x112/0x11a/0x212/0x21a and unlit 0x142/0x42/0x1c2. FVF is not material identity: record texture combiners, lighting, fog, alpha, depth/blend, target/pass and layout. UI XYZRHW and particle/blended/effect contracts remain unclosed. C05b should map semantic constant producers, exact stage linkage lanes and remaining fixed-function contracts. C06–C08 implementation remains coordinated with the architecture decision.

C05a source inventory milestone only, not full C05 acceptance. No runtime edits, new hooks, shader compilation, build, CI or gameplay claim.

See [C05b component, producer and fixed-function details](SHADER-CONTRACT-DETAILS.md) for the next source inventory receipt.
