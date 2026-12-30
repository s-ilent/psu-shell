# Track C — Velocity shaders, depth of field and particle lighting

2026-12-15. Consolidation of the targeted motion-vector / particle-lighting investigation (passes 1–13) and maintainer feedback. See [established renderer design](../../graphics/research/RENDERER-DESIGN.md), [native research index](README.md), [native shader archive](../../graphics/research/native-shaders/README.md), [Track B integration](../agents/track-b/INTEGRATION.md) and [Track C #3](https://github.com/s-ilent/psu-shell-dev/issues/3).

## Evidence scope

This is a retrospective transcription of earlier static-analysis reports, not a new executable verification receipt. The reports used the supplied AOTI offline/online executables and decompiled.zip; their address/field findings below must be rechecked against the pinned executable and read-only verifier before promoting them to the machine-readable native topology or using them as ABI dependencies. No Windows captures establish these behaviors. No game assets, binaries or logs are included. Names are analyst labels unless identified by RTTI or the original shader archive.

## Maintainer decisions

- Prefer existing MSAA + alpha-to-coverage + anisotropic filtering and appropriate mipmaps over TAA. Supersampling is a possible option. Do not prioritize skeletal motion vectors merely to enable TAA. Camera reprojection may still benefit temporal GTAO.
- Preserve directionless baked vertex lighting and existing shadow/effect appearance. No broad new environmental shadow maps, generic PBR conversion, bent normals or baked irradiance. Capsule-based ambient grounding for characters/enemies is worth investigating; PCSS low priority.
- Multi-bounce GTAO and approximate skin shading remain existing goals. AO belongs in the ambient material term, not a final color multiply.
- Particle-derived local illumination is promising; preserve deliberate subtractive and screen-darkening effects. Refraction and debanding/dithering worth investigating. HDR/precision is longer-term, with original SDR blend semantics preserved.
- Improved depth of field is a **future feature**: maintainer reports visible DoF on Xbox 360 but not PC. Investigate original authored parameters and actual PC activation before restoring/modernising it. Do not enable arbitrary gameplay DoF.
- Weighted blended OIT is conditional on concrete sorting problems. D3D9 separate-alpha blending and MRT blending capabilities can support variants of the original algorithm (McGuire/Bavoil, JCGT 2013, Listing 4); verify format/device capability, MSAA compatibility and blend semantics. Do not globally replace transparency. SSGI experimental; water improvements material-specific; height fog/volumetrics low priority.

## Original velocity shaders

Archive techniques: VelocityPlayerRigid, VelocityPlayerBone, VelocityMap. Original assembly is authoritative over reconstructed HLSL. Prior analysis reports a 2.5D per-object blur: project two object poses through the same current VP; choose current/previous vertex using displacement dot normal to approximate a swept silhouette. Encode NDC displacement with +0.5 bias in RG, projected depth difference in B, alpha 1. Blur reads RG only; five equally weighted scene taps, offsets i/9 times decoded velocity (i=0..4). Not suitable directly as temporal reprojection vectors. Confirm sampler mapping from assembly, not this prose.

| Native anchor | Offline | Online |
|---|---|---|
| Shader descriptors | 0x00895D30 | 0x0087EA58 |
| Manager singleton | 0x00D610B0 | 0x00B672C8 |
| Array selector | 0x006CBE30 | 0x006CD080 |
| Specialized selector | 0x006CBE90 | 0x006CD0E0 |
| Indexed selector | 0x006CBED0 | 0x006CD120 |
| Loader | 0x006CBFE0 | 0x006CD230 |
| Velocity technique indices | 14,15,16 | 15,16,17 |
| Glare positive control | 0x0049E814 | 0x0049E7A2 |

Prior reports identify 16-byte descriptor and 20-byte loaded-record strides. Fixed array-selector callers pass index zero (offline 0x004D9F87, online 0x004D9C3A). Direct selection of velocity techniques was not found; separate lookup arrays leave indirect selection unresolved. Current palette c67–82 is shared with skeletal shadows, not proof of history; second palette c39–54 has no identified producer. Rigid c8–11 and c16–19 likewise lack identified uploads. Offline callback registration 0x00734ED0, online 0x007310C0; current palette upload 0x00734E60 / 0x00731050. Native pose gather offline 0x00734CA0; scratch 0x00A5DFF0 is temporary. Four mesh-local matrices; reproduce native weight handling, not generic skinning assumptions.

Offline model allocation 0x004DDBB0 and cleanup 0x004DDC90: resource +0x28, evaluated matrices +0x2C, traversal stack +0x30–3C, node state +0x19C. Hierarchy evaluation 0x0072F960, stack push/pop 0x0072F690/0x0072F6D0: spatial workspace, not temporal history. Model submission 0x004F46B0; prior reports identify six lower-level rendering paths (0x00726930, 0x00727570, 0x00727A60, 0x00728460, 0x00728850, 0x00728F00). Do not attach a competing history owner to every draw. Shared post-process targets reported allocated at 0x0049B214, released 0x0049B3E0 (four base-sized, one half-sized); no identified velocity producer or neutral clear/composite.

Independent blur systems: TBlur fixed-function compositing (offline draw 0x0049BD90); TPlayerBlur geometry trails (offline vtable 0x008C87C4, update 0x006117A0, draw 0x00612140; pairs of positions). Specific Photon Art resource-to-class mappings unresolved. No evidence that Photon Art trails use the velocity map.

### Authored Photon Art blur acquisition and history boundaries

Source: archived **Particle lighting & motion vectors**, investigation 1 (2026-12-13). Historical native report, not newly re-disassembled: TPlayerBlur history capacity 256 records of 24 bytes (paired XYZ positions); draw vertex count reported as 2 * sampleCount + 4. Additional function anchors reported at 0x00611340 (role unconfirmed), 0x00612240 (copy), and 0x0071DD40 (3D immediate submission). Verify initialization/reset, sample clock, topology and ordering before treating these as an implementation contract. Do not confuse this history with per-particle YPD trail storage; [YPD atlas/trails](../../research/compatibility/YPD-ATLAS-TRAILS.md) documents the separate 56-byte trail object and 12-byte XYZ samples.

The original investigation named eight Photon Art blur resources. All eight stems were independently found in the owner-supplied Archive Explorer filename index (snapshot c01f86528e1ee86e363c612be27eec0e8e55d765): one DAT and one XNT path in each of two outer index IDs, `2edde1494de5fff83fa745c22ef8fe61` and `b9c99662069003d59804b8cfbd754af7` (32 total paths). Nested folder and stem:

| Nested archive folder | Stem |
|---|---|
| eff_skill__sl01.nbl_ext | eff_skill2_sl_str_c_blur |
| eff_skill__sl00.nbl_ext | eff_skill2_sl_qik_c_blur |
| eff_skill__cl04.nbl_ext | eff_skill2_cl_nob_b_blur |
| eff_skill__da00.nbl_ext | eff_skill_da_b_01_blur |
| eff_skill_2da01.nbl_ext | eff_skill2_2da_air_b_blur |
| eff_skill__ax04.nbl_ext | eff_skill_ax_f_01_blur |
| eff_skill__ds01.nbl_ext | eff_skill2_ds_nun_c_blur |
| eff_skill__kn01.nbl_ext | eff_skill2_kn_sui_b_blur |

The index confirms names and co-occurrence only. It does not identify DAT signatures, actual resource versions, or a TPlayerBlur/YPD/velocity shader binding. The two outer IDs are coherent acquisition targets for matching the actual Photon Art action to its effect resource and native renderer; neither is assumed to correspond to a particular installation. No new runtime observation.


**Disposition:** likely dormant/incomplete velocity effect in examined PC builds; not proven unreachable or runtime-disabled. No restoration planned. If temporal rendering later warrants it, reuse native model traversal and current transforms, maintain previous *rendered* camera/pose state, respect high-FPS interpolation and instance generations, write non-extruded visible-surface motion. Camera/depth reprojection for static geometry first. No new temporal pass authorized by these notes.

## Native depth of field

| Anchor | Offline | Online |
|---|---|---|
| TDepthOfField vtable | 0x008AD758 | 0x00896490 |
| Render | 0x0049D980 | 0x0049D8F0 |
| Setter | 0x0049D950 | 0x0049D8C0 |
| TYPDParamDepthOfField vtable | 0x008ADB90 | 0x008968CC |
| YPD apply | 0x004A9540 | 0x004A94C0 |

Prior reports: YPD type 0x0E, five-value override; default block offline 0x0096A8E8: floats -200, -100, integer 0, floats 1, 0.5. Iteration count <=0 skips rendering at 0x0049D9BB. Other field meanings provisional (depth start/increment, blur offset scale, opacity). Fixed-function textured strip processing uses shared targets. Subsequent [original PC YPD asset verification](../../research/compatibility/ORIGINAL-ASSET-CORPUS.md#authored-ypd-depth-of-field-and-lens-flare-controls) found 14 type -15 records with requested count 2 or 3 and one referencing cue each. At PC quality 0.33 the original integer gate would suppress all 14 if selected. Console authored data and actual in-game selection/execution are still not established by this evidence. Future comparison should distinguish disabled data, platform-specific implementation differences and rendering failures.

## Particle lighting — native research

Skyrim references (study behavior, do not copy incompatible licensed code):
- [Community Shaders LightLimitFix.cpp](https://github.com/community-shaders/skyrim-community-shaders/blob/dev/src/Features/LightLimitFix.cpp): effect geometry/material eligibility, configured textures, world bounds/position, alpha-weighted vertex colors, queued local lights. Automatic parameters do not imply indiscriminate automatic eligibility.
- [ENB Lights For Effect Shaders](https://github.com/powerof3/ENBLightsForEffectShaders): automatic color and overrides; GPLv3 reference only.

### Receiving side and effect ownership

Offline TLight vtable 0x008B2224, TLightManager 0x008B22B0, TYPDParamSpotLight 0x008ADF70; positional/directional branches and D3D SetLight update 0x007304B0, translation 0x007300B0. Existing SceneT1N directional shader does not automatically consume positional lights. Extend coherent replacement materials with bounded diffuse contribution, retaining original baked lighting. TPlyEffFlareLight (vtable 0x008B4498) may be visible flare geometry rather than a real light; no verified manager connection.

TParticleRepeat constructor 0x006395E0 / update 0x006397D0: position-related fields +0x20–40, handles +0x50–54, repeat interval/countdown +0x58/5C, resource-name storage +0x60–7F. Not a universal emitter layout.

### Effect lifecycle and geometry

| Offline anchor | Prior reported behavior |
|---|---|
| TYPDItemTask vtable 0x008AD964 | +0x08 update 0x004A4AA0, +0x0C prepare 0x004A4EC0, +0x10 draw 0x004A4F10 |
| 0x007C9D50 | Native effect clock/evaluation, type-specific update slot +0x14 |
| 0x007CA350 | Draw dispatch, type-specific slot +0x18 |
| 0x00863CB4 | Examined effect implementation vtable |
| 0x007C6380 | Concrete update callback |
| 0x007C95D0 / 0x007C9560 | Concrete draw callback / selector |
| 0x007C77A0 | Draw-time geometry generation |
| 0x007C7962 | Writable channel descriptor request (primitive virtual +0x04) |
| 0x004AECE0 | Primitive factory |
| 0x004A3A00 / 0x0071DD40 | 3D vertex submission callback / native immediate renderer |

Primitive type pairs 0–1 TYPDDrawPrimitive2DPC (12-byte stride), 2–3 TYPDDrawPrimitive2DPCT (20), 4–5 TYPDDrawPrimitive3DPC (16), 6–7 TYPDDrawPrimitive3DPCT (24). Exclude 2D. 3D objects: +0x04 buffer, +0x08 vertex count, +0x0C render mode. Setup functions 0x004A3880 (3DPC), 0x004A3B40 (3DPCT), 0x004A3660 (2DPCT). 3D layouts XYZ/packed color, optionally UV. Geometry generator fills transient contents during draws; persistent allocation is **not** a complete post-update snapshot. Do not replay stateful callbacks. Some effect types dispatch multiple passes (type 0 two, type 1 attached effect handling, type 21 skips ordinary dispatch); deduplicate by native ownership, not draw count.

Mode 3 reverse-subtractive SRCALPHA/ONE/REVSUBTRACT; exclude from light candidates. Inspect actual blend operation and factors, not just additive-looking factors. Ordinary alpha blend, multiplicative, screen overlays excluded by default. Preserve original darkening and draw order.

Effect material preparation 0x004B05B0 copies +0x98–A4 to color global 0x0096A9A0, +0xA8–B0 to 0x00D5D048, +0xB4 to 0x00D5D054; reset 0x004B0600. Verify modulation semantics to avoid double multiplication. Native texture list 0x00A5DE24, lookup 0x0071EC80, record handling 0x0071EB60, binding 0x00720060; 96-byte record, D3D texture at +0x20. Stage-zero cached pointer 0x00D6D984. Stable resource identity, atlas region and lifetime unresolved. Matrix copy/set 0x0071BB20/0x0071CB90; destination 0x009AFF50; indexed context 0x00D5CF5C, context array 0x00D50F30. XYZ is not necessarily world space.

### Persistent particle state (pass 13, key lead)

Examined concrete update path reportedly uses 0x110-byte records; expiration compacts by moving last active record into vacant slot. Index/address is not a stable particle identity.

| Offset | Reported interpretation | Status |
|---|---|---|
| +0x00–4F | Five groups of float4 colors | Consumer identified; exact primitive mapping pending |
| +0x50–58 | Position | Consumer identified; space pending |
| +0x64 | Rotation scalar | Candidate |
| +0x68–70 | Geometric scale | Consumer identified; full/half extents and units pending |
| +0x74–7C | Position displacement, not divided by dt | Update arithmetic reported |
| +0x80 | Elapsed time | Reported |
| +0x84 | Duration | Candidate |
| +0x88 | Readiness/update counter | Reported |
| +0x98–9C | Animation evaluation state | Partial |
| +0xA0–A4 | Animation cursors | Partial |
| +0xA8 | Associated object | Partial |
| +0xB0–F4 | Other transformation channels | Partial |

Evidence anchors: 0x007C69DF–0x007C6A11 new minus old position then store; 0x007C7FA3–0x007C80BB reads 20 float components, modulates context and converts using 255; 0x007C7E76 uses scale in basis calculations. Authored animation records reportedly stride 0x7C. Do not assume all five color groups used, every particle is a rectangle, or values >1 are valid. Full ABI, active-array owner offsets, channel types and parent/attachment transform unresolved.

## Proposed implementation and finite next steps

1. Verify above against pinned offline binary, cross-link exact instruction/field/slot evidence in native ledger and verifier; reconcile Track B replay ownership. Do not silently treat this historical consolidation as verified topology.
2. Finish parent/attachment transform and texture/atlas identity, blend classification and update ordering relative to opaque buckets 5/12/13. Determine when interpolated render pose is available at arbitrary FPS. Need same-frame light list without advancing effects twice or using stale/off-screen-only draws.
3. Read-only candidate collector behind existing shared lifecycle, no independent proxy or per-draw stateful replay. Debug visualize position/radius/color/intensity, source identity and exclusions. Verify ordinary additive, subtractive, attached, multipass, off-screen, expiring and paused effects; reset and scene change; no simulation changes.
4. If validated, aggregate by emitter/spatial cluster, not raw particle count. Estimate emitting area from scale and cached texture region statistics, effective vertex/context color and correct blend equation. Reject screen overlays/subtractive/ordinary smoke. Small explicit override/exclusion list for false positives. Bound intensity/radius; choose relevant lights smoothly and consistently. Proposed initial budget 16–32 candidates and up to four lights per receiving object, subject to profiling; not fixed requirements.
5. Add bounded local diffuse term to shared replacement material library; preserve native colors, fog, shadows, emissive and original transparent order. Evaluate in-game A/B with real combat at original and elevated FPS; no claim of runtime support until verified.

Potential capsule shadow investigation remains separate: derive bone-attached capsules and radii from skinned meshes, use ambient grounding, avoid double-darkening with GTAO. No implementation or runtime validation yet.

The open blockers are same-frame ordering, reliable coordinate/resource semantics, effect coverage, pinned-binary revalidation and actual Windows captures. This document does not authorize native patch sites or mark features complete.

## Pass 14 — Pinned offline revalidation: array owner, transform and texture state

2026-12-15. Fresh read-only disassembly of supplied PsuIlluminusOff.exe, extracted from PHANTASY STAR UNIVERSE Illuminus.zip. SHA-256 independently computed as 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32, matching the canonical offline research index. GNU objdump -d -Mintel with explicit address ranges. This validates the following subset only; no formal topology verifier or runtime test run.

### Callback context and active storage

0x007CA270–0x007CA2C6 constructs six DWORDs on the stack before virtual update slot +0x14, then clears effect+0xF8 after callback. 0x007CA350–0x007CA3B3 constructs the corresponding context for draw slot +0x18, with the second DWORD set to its attachment argument instead of zero. 0x007C9800 corroborates the six-field layout. First DWORD = effect pointer, +4 = attachment/context argument, +8 = effect+0x10C, +0xC = effect's first DWORD, +0x10 = effect+0xF8, +0x14 = effect+0xFC. Do not retain this stack record itself.

In concrete update 0x007C6380 (ECX implementation object, one stack argument, ret 4 at 0x007C6C60), 0x007C6390 reads context+8. That pointed-to runtime state owns +4 active count and +8 particle array (0x007C6404–0x007C640E). +0x10 is an optional parallel array of 64-byte matrices. Expiration 0x007C6B70–0x007C6C50 releases optional particle+0xA8 object, decrements count, copies the last record via 0x007C4700 and, if present, copies corresponding matrix via 0x00778C70. Iteration strides 0x110 and 0x40. Do not cache particle addresses or indices across updates.

Particle+0x88 is incremented until it reaches 2 (0x007C6A12–0x007C6A24). The examined draw generator explicitly skips records with counter <2 (0x007C79B8–0x007C79C5). Active count is not visible/eligible count. Definition of readiness beyond this gate remains provisional. Position displacement and store at 0x007C69DF–0x007C6A0F revalidated.

### Transformation modes

0x00778FF0 is an affine point transformation (ECX matrix; stack destination and source; ret 8), three groups of four floats, including translation at +0xC/+0x1C/+0x2C. At 0x007C6853–0x007C699C, update branches on runtime state+0x10 and authored descriptor (implementation+8) field +0x88: transforms through effect+0x48 or parallel matrix, or blends the two transformed positions. 0x007C699C–0x007C69DB optionally adds another evaluated offset under implementation+0x30 bit 0x20. Draw 0x007C7A66–0x007C7B0A separately chooses effect/parallel matrix for orientation-related processing; do not blindly transform the stored position again. 0x007C7CD0–0x007C7D07 applies another matrix and projection callback for an alternative branch. Native flag meanings, world-space proof, final submission transform and high-FPS render-time pose still unresolved.

### Texture/atlas lead

Draw 0x007C79C5–0x007C7A25 passes particle+0x98/+0x9C and elapsed/duration to the optional implementation+0x34 object's 0x007CBF90 routine. That routine returns multiple pairs of values and selects bounded frame indices through a 16-byte descriptor array at object+0x14 (0x007CC021–0x007CC0B7), with an optional cache check against object+0x18. It can also write that cache (0x007CC002). This is a strong animated texture-region candidate, not yet a full UV/resource-identity contract. Do not invoke it from a supposedly read-only collector. 0x007CBBC0 calls the resource interface's virtual +0x6C using object+0xC; 0x007CBBD0 onwards resolves an indexed resource through virtual +0x5C and queries a pair via +0x68. Actual texture identity, frame selection and UV meaning must be confirmed against asset data and native draw output.

### Remaining gate

No evidence yet proves global update-before-opaque ordering for every effect; the per-effect update and draw split is not sufficient. Need compare the task scheduler/opaque bucket boundaries and Track B render replay. Restrict initial diagnostic collection to a verified world-space effect family, exclude unready records and all uncertain blend/transform branches, and compare with native submissions. No new hook, code, light shader or runtime test in this pass. Earlier historical findings outside the above subset remain pending pinned-binary verification.

## Shared reference (2026-12-16)

Subsequent native findings and cross-track provenance are consolidated in [YPD-SYSTEM.md](../../research/aoti-offline/YPD-SYSTEM.md). That page supersedes the unresolved texture-handle lead above; original historical observations remain intact. See PR #205 for implementation-specific experiments and PR #208 for separate Xbox 360 screen-effect research.
