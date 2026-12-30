# Track C — Established renderer architecture and shader migration

**Decision record, 2026-12-12.** Preserves the agreed direction from the prior *Scope PSU Graphics Overhaul* conversation and the subsequent Track C correction. This document supersedes proposals to rediscover the shader suite or make a scene-colour attenuation pass the permanent GTAO solution. It records the maintainer's established requirements, not a claim that all implementation milestones are already complete.

## Authoritative inputs and ownership

The maintainer's original [decompiled shader suite](native-shaders/README.md) is now checked into this repository. Read `decompiled/decomp2.md` (master reconstruction), `decomp.md`, `ga_shader.xml` and the 49 original assembly files before implementing or modifying native shader replacements. The reconstructed HLSL is the starting point; original assembly and pinned executable behaviour are authoritative when they disagree. Do not repeat reconstruction work or assume a shader contract from its name. Keep the original files immutable and document corrections separately. The runtime shader inventory and prior research are in [renderer-notes.md](renderer-notes.md); distinguish archived variants from shader manager slots and observed runtime variants.

Track C owns graphics policy and shader implementation within the shared D3D9 proxy and render dispatcher; Track E owns combined integration and packaging. Preserve existing character materials, UI layout, FPS, controller and resource-lifetime work. The maintainer's shader work is not an agent-authored implementation.

## Non-negotiable rendering direction

Replace the entire original programmable shader suite and applicable fixed-function materials with a coherent shared SM3 shader library. This is an established objective, not a new proposal. Preserve native material semantics: vertex declarations and skinning, transform and constant-register conventions, textures and UV animation, texture combiners, native shadow calculations and filtering, alpha and blending, fog, authored glare/velocity passes. Reuse shared implementation with explicit variants rather than unrelated per-draw workarounds. Unsupported contracts must fall back without changing original rendering; close coverage gaps in coherent batches. Use the original assembly to verify each translated entry's equations, register/sampler mapping, vertex outputs and stage interface. Track named original and replacement shaders and actual draw coverage.

GTAO applies to the **whole opaque world and characters**, with depth/normal prepass → GTAO evaluation → forward material shading. Visibility belongs in the material's ambient/indirect lighting term, not as a multiplier on completed scene colour:

    L = L_direct + GTAO * L_ambient + L_specular + L_emissive

Preserve direct illumination, specular and emissive/glowing materials. Preserve original fog/combiners and alpha behavior. A blanket screen-space multiply or a scene-colour-copy replay (the transitional path in PR #70) is not the permanent architecture; do not further develop it as a substitute for replacing the native shaders. Existing ambient-only material AO should remain intact as coverage expands.

The renderer must support world geometry lacking vertex normals with derivative geometric normals in the geometry pass, and ordinary normal-bearing geometry with the appropriate transformed normals. Share scene depth/normal and AO resources with soft particles; do not build a separate capture pipeline per feature. Preserve existing character mask provenance, organic/CAST shading, hair and eye treatment; material classification and lighting can be tested together.

## Native traversal and resource facts already established

The ordered native dispatcher at `0x553CB0` separates bucket 2 (shadow maps), bucket 5 (opaque world), buckets 12 and 13 (opaque model geometry), bucket 14 (later non-depth-writing materials), buckets 39–40 (post), and buckets 57–59 (UI). The earlier observed frame had 266 world and 148 model draws in buckets 5/12/13; counts are capture-specific, not universal. Those three opaque buckets are the primary prepass candidates. GTAO has been executed in-frame before bucket 14. Prior diagnostics identified the late depth-writing draws in that capture as pre-transformed UI, not missing world geometry.

The opaque callback wrapper at `0x554190` can perform preparation and clear an owner flag before invoking virtual slot 4; the later callback at `0x5541C0` invokes slot 5. Do not execute stateful game callbacks or the simulation twice to acquire geometry. A true render-only traversal is preferred where proved safe; otherwise retain geometry packets from the original traversal using the already established CPU upload mirrors for write-only vertex/index buffers. Replay was a temporary route to validate same-frame material AO, not an excuse to omit world receivers or leave all shaders native. Preserve generation/ownership, buffer lifetime, state restoration, capability checks and native fallback.

## Execution priorities

1. Use the archived shader suite and current shared framework, audit native/reconstructed contract parity and build a comprehensive shader ownership inventory with concrete coverage, including all scene, shadow, velocity and glare variants.
2. Implement and integrate the shared replacement shaders in coherent material families, including world geometry in bucket 5 as well as characters in 12/13. Make the shared ambient visibility term available directly to replacement materials. Do not discard native shadows, fog or combiners to achieve AO coverage.
3. Complete the same-frame geometry/prepass and forward-lighting sequence using proven render-only traversal or retained packets; eliminate transitional scene-colour attenuation from the final path.
4. Validate original appearance with enhancements off, correct AO on world/characters with enhancements on, preservation of emissive/direct lighting, native shadows, transparent and UI boundaries, material IDs/recolour, reset and MSAA, and coverage/performance. Track remaining unsupported variants explicitly.
5. Deliver through Track E's integrated build. One owned root proxy DLL and one configured INI (plus existing required support files), integrated visual improvements enabled in maintainer test packages, capture/unsafe diagnostic modes off, runtime A/B controls. No intermediate mask-only testing request. Keep archive size small and avoid dumping shaders into the root. Do not claim Windows acceptance from host mocks, compilation or patch signatures alone.

## Status and historical sources

This record does not merge or change code, assert current runtime coverage, or invalidate useful verified regression evidence. Existing `scene_vs.hlsl`, `scene_ps.hlsl`, `legacy_glare.hlsl`, depth/normal, GTAO, upload mirror, per-pixel and character material code are implementation starting points. Prior discussion established the prepass architecture, bucket inventory, stateful-callback limitation, and ambient-only treatment. The maintainer reiterated on 2026-12-12 that world GTAO and full shader replacement are already established work, supplied the original conversation export for continuity, and requested permanent repository preservation of the decisions and their decompiled source. The full chat export is not committed; only the relevant technical decisions and original shader archive are preserved here.

Relevant coordination: [Track C #3](https://github.com/s-ilent/psu-shell-dev/issues/3), [Track E #5](https://github.com/s-ilent/psu-shell-dev/issues/5), [character material PR #41](https://github.com/s-ilent/psu-shell-dev/pull/41), [world receiver PR #70](https://github.com/s-ilent/psu-shell-dev/pull/70).
