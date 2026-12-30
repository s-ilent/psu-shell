# World GTAO receivers and shader migration (Track C)

## Cause and implementation

World bucket 5 was eligible for depth/normal replay, but normal-bearing live material replay was restricted to buckets 12 and 13. The separate environment-depth path did not record any receiver packets. This allows the world to occlude characters without receiving GTAO itself.

The world branch admits bucket 5 normal-bearing draws to the existing material GTAO path. It also records eligible environment-depth draws using the existing indexed draw owner, verified upload mirrors, native equal-depth replay and alpha/blend contracts. State blocks are captured only after mirror validation. Capacity is partitioned: 512 world packets and 256 character packets. This bounds work and preserves the existing character allowance; it is not proof that every world mesh will be covered. No new hook sites or settings.

Three fixed-function vertex-colour material modes now have explicit SM3 base VS/PS replacements: colour-only, texture modulate, and transformed first texture plus additive second texture. Their AO replay recomputes that same colour rather than copying the scene. Direct replacement is restricted to known declarations, projection, colour/alpha operations, no lighting/fog/specular or texture wrapping, and the main opaque target. The original native shaders/constants are restored before leaving the draw. Unknown states retain the native path.

For identified SceneC1T0/SceneC1T1 programmable draws (and eligible fixed-function states outside the direct colour contract), preserve the original opaque scene result and replay a geometry-qualified receiver against a frozen scene source. The source is a cached native-format non-MSAA copy or the existing logical MSAA resolve texture. The receiver does not multiply the current target, so coincident replay packets cannot repeatedly darken the same pixel. Native alpha testing, equal depth, auxiliary depth/normal agreement, and an extra MSAA neighbourhood discontinuity rejection gate coverage. The MSAA resolve cannot reproduce per-sample shading exactly. This is a transitional baked-colour attenuation (strength 0.65), not a physically isolated ambient term. Existing per-pixel ambient-only AO is unchanged. Fogged or shadowed baked colour is preserved before attenuation, not re-derived. Transparent surfaces, unsupported geometry, and UI are not blanket-darkened.

## Shader ownership inventory

The existing executable inventory enumerates 19 shader pairs (manager table 0x895d30, 16-byte records, manager global 0xd610b0, VS/PS object slots +8/+0xc with 20-byte stride). See graphics/research/renderer-notes.md and existing shader inventory. Do not infer complete bytecode semantics from names or vertex layouts.

| Family | Next migration target |
|---|---|
| SceneC1T0, SceneC1T1 | Native colour preserved; recognized depth/receiver contracts; translate original VS/PS including shadow, fog, UV and constant semantics |
| SceneC2T0, SceneC2T1, SceneC1T2, SceneC1T2_Desert, SceneC2T2, SceneC2T1Add | Recover original equations and stage operations; replace with shared material shaders |
| SceneN, SceneT1N, SceneT1, SceneUserMatCallback | Inventory actual variants, lighting inputs and callback state; migrate onto shared pipeline |
| ShadowPlayerRigid, ShadowPlayerBone | Preserve caster coverage, skinning and shadow outputs; own replacement shadow pass |
| VelocityPlayerRigid, VelocityPlayerBone, VelocityMap | Preserve motion-vector representation and transforms; own replacement velocity pass |
| GlareFirstStage, GlareSecondStage | Preserve intended post-process semantics; consolidate only with verified parity |

Fixed-function replacements are additional to these 19 pairs. They are not a claim that the corresponding native programmable pairs have been replaced. Capture evidence for SceneC1T1 at 0x724947 shows a stage-3 render-target texture bound; its exact contribution cannot be inferred from that alone. Exact native bytecode/decompilation is still needed. Previous capture archive could not be materialized from the Library in this sandbox.

## Validation

Locally executed ASan/UBSan C host tests, with tested module/test Git blobs matched before updating branch:
- world_ao_policy_test.c: 7,124,040 admission/partition cases and six world classes.
- world_ao_source_test.c: mock native-format copy reuse, MSAA resolve, scene/copy/allocation failures, independent shader variants and reference cleanup.
- world_base_test.c: 25 read and 9 bind failures, restoration fault, native shader exclusion and capture guards.
Updated graphics/test_environment_depth.py and graphics/test_material_ao_replay.py for direct contracts and mixed receiver replay; these full tests are not executed here. HLSL source and generated embeds updated together. No actual D3DCompile, integrated x86 build, Windows rendering, or real GPU performance test performed in this turn.

Integration acceptance: test world-only scenes, characters standing near walls/ground/props, shadows and fog, textured cutouts, MSAA on/off, reset and toggles, compare native colours at AO off, measure world coverage/reject counters and frame time. World receiver costs include extra draws and, for native-colour receivers, a copy/resolve per frame. Optimize based on actual coverage and frame timing, not increased capacity alone. Preserve existing Track C material changes and shared render lifecycle when merging.
