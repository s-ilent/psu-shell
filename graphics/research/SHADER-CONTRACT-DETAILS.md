# C05b — Component linkage, constant uploads and fixed-function contracts

E47 source 6c3229e100c8dd85bcb939225d913f2219ed03ca; C05a PR #193. C02–C04 remain paused pending architecture coordination. Source-only audit and local read-only OFF disassembly; no runtime edits, new claims, CI or GPU tests. Library search for separate ga_shader.nbl/decompiled.zip returned no results; archived source in Git is authoritative for this census. Original game asset bytecode not freshly recovered in this batch.

## Component linkage

[shader-component-linkage.csv](shader-component-linkage.csv) records all 25 archive families. From the same pinned 49 packed assembly entries as C05a, parsed 1123 executable instructions, used destination masks and source swizzles for lane reads; dot products read xyz/xyzw, scalar reciprocal/rsq first swizzled component, 2D texture samples xy and projected samples xyw; arithmetic reads each selected destination lane. Four helper assertions cover replicated swizzle, component selection, dot3 and projected sample. All 24 complete same-name pairs provide every syntactically read PS input lane. Zero reads of not-yet-written temporary components. Standalone VelocityPlayer still requires t1.zw and has no archived same-name VS. Conservative all-instruction operand analysis, not backwards dead-code elimination, interpolation precision, runtime pair identity or GPU execution.

## Constant contracts

[shader-constant-contracts.csv](shader-constant-contracts.csv): 326 externally read stage/program/register records across 69 distinct stage/register keys. Register roles are scoped to the archive family, not globally assigned. 41 of 69 distinct keys intersect a verified native upload range; this is range intersection only, not proof of reaching definitions or correct values at a live draw. Remaining keys require producer investigation, as do upstream values and ordering of intersecting ranges.

Critical reuse: c4–c6 are projective shadow rows in scene shaders but normal-transform rows in velocity shaders; c16–c18 are normal rows in SceneN/T1N but previous world transform rows in VelocityPlayerRigid; c39–c54 include lighting inputs in normal scene variants but previous bone palette in VelocityPlayerBone. c33 contains animated UV offset components for scene variants. c28 modulates vertex colour in applicable variants, c29 supplies secondary colour. In normal scene variants c48 explicitly adds ambient, c41 is a separate colour contribution, and -c43/-c50 are directional light vectors. SceneNrm uses c152/c153 in its normal projection despite white-output PS. Do not infer unused inputs from identical PS code.

[shader-native-uploads.csv](shader-native-uploads.csv) contains ten direct COM-shaped uploads from the pinned original executable. Local objdump on supplied OFF SHA256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32: 75E249..75E24F passes final device global A6C760 into 7213D0; 7213D9 reads first argument and 7213EB publishes D6D9E0. Verified actual device alias initialization and upload slots 94/109 with exact counts. See research/aoti-offline/verify_shader_constant_uploads.py, tested local Git blob a608ef4f980f40eebf80c9b94736f16efbb7965d. Its PASS is selected upload argument-shape verification, not complete call provenance, lifetime, or all writer census.

### Glare contract discrepancy

At 49E80E the original routine uploads four PS constant vectors from a stack array; nearby loop writes up to eight consecutive XY pairs, followed by selecting manager slot 17 (members +15C/+160). The individual archived GlareFirstStage PS and packed listing agree: eight add operations read c0.xy through c7.xy separately. Do not normalize to a packed layout or invent missing values based solely on this routine. Other writes, actual loaded bytecode, historical shader versions, and runtime constant snapshots have not been ruled out. Capture actual bound original bytecode and all c0–c7 immediately at this pass before consolidating glare or changing its parameters. This is a static discrepancy, not an observed game visual defect.

## Fixed-function scope

[fixed-function-contracts.csv](fixed-function-contracts.csv) records current source admission for lit rigid/weighted one/two UV, unlit colour/texture/two-stage, lit and unlit soft particles, SDF and ordinary late UI. Read graphics_perpixel.inc (pl_decl/pl_combiner_state/pl_third/pl_begin), graphics_world_base.inc, graphics_environment_depth.inc, graphics_soft_particles.inc and graphics_font_sdf.inc, existing fixed-function evidence and runtime-render-buckets-0812.json. This is source gate inventory, not an exhaustive observed native material census.

Notable: 0x1C2 carries secondary colour and ONE UV, not two UVs. The world two-stage material uses transformed UV0 for first stage, original UV0 for additive stage. 0x212/0x21A actually carry two UV sets. Soft particle handling is a distinct contract even for matching FVF. UI XYZRHW is not world XYZ; the existing SDF replacement only owns a narrowly identified native font draw. No blanket UI/effect shader conversion justified.

Next C05 task: enumerate remaining native constant writer candidates and their actual per-pass reaching values; extend material observation coverage without a new interception policy; distinguish live bytecode/actual declarations from archived references. All known programmable names and current fixed-function gates are documented; C05 remains partial until actual native producer/identity and unobserved material contracts are closed. No claim of compilation, shader equivalence, or new runtime acceptance.

See [C05c native upload topology](SHADER-UPLOAD-TOPOLOGY.md) for the bounded direct-call census, callback defaults, stock loader branch correction and remaining evidence gates.

## Historical captured bytecode cross-check

[Archive pass 31](../../docs/research/archive-runtime-shader-ctab.md) independently parsed the original graphics0826.zip runtime-created bytecode. All 38 captured named stages agree on manager slot, instruction count, DEF IDs, explicit external register IDs and sampler/control counts. GlareFirstStage actual PS confirms CTAB u_UVOffset c0–7 and eight separate external register reads. The live upload discrepancy remains open; no reaching values or actual draw at this pass recovered.
