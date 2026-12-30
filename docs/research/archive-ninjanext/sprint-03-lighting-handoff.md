<!-- Recovered historical research report from Library UnityNN_NinjaNext_shader_handoff.md; indexed text, not an original-byte export. Historical status statements and commands refer to the original sprint. See ../archive-ninjanext-common-shaders.md for current repository scope and reproduction status. -->

# UnityNN agent handoff — PSU AOTI Xbox 360 common NinjaNext shader research

## Objective and scope
Use the recovered generic material shaders as a source-level reference for UnityNN, not as a global replacement for every NinjaNext game or platform. The PSU Xbox 360 common shader cache is distinct from the named PC Scene/Shadow/Velocity/Glare shader library. Do not change the importer or runtime defaults until the source material-to-key mapping and per-platform behavior are established. This handoff summarizes three research sprints. No edits to UnityNN or psu-shell-dev have been made.

## Source and reproducibility
- User-provided `iluminas.zip` contains `iluminas.csb` (SDCF big-endian, SHA-256 `d866ef8da0ecde0696470d60dfba5e2cc8f6bb92214fa0a444e581b9c967ed5d`). 1,936 entries: 1,896 VS (1,256 unique complete binaries), 40 PS (all unique). Strict byte-identical superset of earlier `cmpsdr.csb` (1,904 entries). 16-byte records are stage, **size**, word1, word2; binaries follow sequentially. Prior included extraction incorrectly treated sizes as offsets and decoded Xenos microcode as PC D3D9 tokens. Discard that assembly.
- Sprint 1 package: `psu_xenos_sprint1.zip`: corrected extractor (`catalog.py`), decoded `catalogue`, symbolic pixel equations, HLSL and validation. Sprint 2: `psu_xenos_sprint2.zip`: key codec, transforms, interface candidates, rigid symbolic lift and skinning numerical probe. Sprint 3: `psu_xenos_sprint3.zip`: lighting interpreter/differential probe, full VS key table, raw exception evidence, HLSL references and this handoff. Use Sprint 1 catalogue as input to Sprint 3. These are research artifacts, not production-ready Unity shaders. Xenia source layout: https://github.com/xenia-project/xenia/blob/master/src/xenia/gpu/ucode.h ; dual issue store order in https://github.com/xenia-project/xenia/blob/master/src/xenia/gpu/dxbc_shader_translator_alu.cc (`ProcessAluInstruction` writes vector then scalar).

## 1. Native generic material pipeline and data model
Separate source material descriptor, texture descriptors, vertex format, global/draw state, shader profile, compiled key, sampler state and framebuffer state. Do not identify serialized `fFlag`/`fType` with the compiled bits. `NinjaMaterialLogic` contains independent blend/alpha/depth state; it is not the texture-combining equation. Source inputs must be preserved even when preview cannot represent them.

Observed compiled fields: VS word1 `C0000000` transform mode, `00000004` scene lighting, `00000008` secondary color export, `00000400` vertex COLOR0 input. VS word2 `00002000` fog-coordinate output / g_Output, upper 16 bits lighting profile. PS word1 zero; PS word2 `80000000` secondary RGB addition, `70000000` nonzero combiner field count (not texture count), `0FFFF000` four operation nibbles, `00000800` fog, remaining low bits `0x200`. All 1,936 keys round-trip. 83 base VS configurations (77 have 3 lighting profiles, 6 only one); four transform modes; fog flag on/off. These do not establish the original CPU selector. Candidate VS/PS pairs from interface compatibility are not proof of pairing.

## 2. Transformation and lighting reference
Position: source xyz forced to homogeneous w=1. Mode 0: world-view then projection. Mode 1: non-indexed 4-matrix blending. Mode 2: indexed 32-matrix palette, decoded index fetch WZYX, raw stream packing still unverified. Fourth weight = 1 - sum(first three); mode 3: projection only. Use logical matrix rows, not an assumed platform upload layout. Normal for modes 0–2: transform by upper 3x3 matrix (weighted for skinning) then normalize, **not inverse transpose**. Mode 3: input normal directly, no normalization. These are original semantics; modern correct normal handling under nonuniform scale is a separate enhancement.

Lighting profiles when lighting is enabled: `0x00000000` zero directional lights; `0x50000000` one; `0x94000000` two. `u_Light[8]` has 7 float4 fields per element; compiled active spans 5 or 12 registers for 1 or 2 directional lights. No point/spot attenuation in these compiled profiles; no claim of engine-wide absence. Register table: `u_MtxP` c8..11, `u_MtxWV` c16..19, `u_MtxB` c24 onward (16/128 registers), `u_MatCol` c164 Diff, c165 Ambi, c166 Spec, c167 Emis, c168 Misc; `u_LitSceneAmbi` c169; `u_Light` c170 + 7*i, members Diff, Spec, Ambi, Pos, Direc, Misc0, Misc1. `Misc.x` is the specular exponent in the recovered shaders. CPU-side meaning of source gloss/level and conversion to these fields not established.

For lit ordinary variants, choose **either** vertex COLOR0 or material Diff (entire RGBA) as diffuseSource. In unlit variants return the same chosen diffuseSource directly. For lit variants:

```
D = sum(light.Diff.rgb * max(dot(N, -light.Direc.xyz),0))
A = (sceneAmbient.rgb + sum(light.Ambi.rgb)) * material.Ambi.rgb
COLOR0 = float4(D * diffuseSource.rgb + A + material.Emis.rgb, diffuseSource.a)
H_i = normalize(-normalize(viewPosition4) - light[i].Direc).xyz
S = sum(light.Spec.rgb * pow(max(dot(N,H_i),0),material.Misc.x))
COLOR1 = float4(S * material.Spec.rgb, material.Spec.a)
```

The view-position normalization and half-vector normalization are **four dimensional** in the recovered programs, before extracting xyz; do not silently substitute conventional float3 Blinn-Phong. No explicit NdotL gate on specular, no explicit final color saturate. Secondary RGB is added after fog; alpha is not used by the common PS. Ambient-only variants still export material specular alpha where secondary output exists. Vertex color replaces diffuse, not ambient/emission or the entire final result. This differs from common modern PBR and multiplicative vertex-color workflows. Use an explicit authentic mode and optional modern lighting mode rather than conflating them. Keep authored gamma/linear handling separate: this corpus does not prove Unity color-space conversion, vertex color intensity scaling or texture color-space policy.

## 3. Exceptional compiled primary outputs — do not generalize
Of 1,896 VS entries, 1,843 match the standard unlit/lit model. Remaining 53 keys have distinct outputs in the current interpreter: 35 omit emission; 6 export floor(c226.x) in alpha; 4 export unmodulated direct light RGB; 3 export normal RGB; 3 export ambient-only RGB; 2 export first normalized half-vector RGB. All retain the ordinary alpha except UV-index alpha. `lighting_exceptions.csv` enumerates exact keys and SHA-256. `exception_raw_evidence.json` contains raw export words verified against archive bytes for all 53. For example `0000000C/50000C00` exports r1 from instruction slot 43 (`c80f8000 00000000 e2010100`), where r1.rgb holds transformed normal and r1.a diffuse alpha. Six UV-alpha cases co-issue overlapping vector/scalar W writes; interpreter follows Xenia's vector-then-scalar result storage convention. These could be original compiler register-allocation anomalies or some unmodeled instruction behavior; not proven intended or visible in shipped gameplay. Keep them quarantined as exact-key research exceptions; do not apply globally or auto-correct game appearance. Independent Xenia/console checks needed.

## 4. Pixel combiner: all 20 non-fog keys
C = COLOR0; C1 = COLOR1; T0–T2 = sampled texture values (slots matter, may have gaps); B=C*T0. `Over(B,T) = float4(lerp(B.rgb,T.rgb,T.a), lerp(B.a,1,T.a))`. All operations componentwise RGBA unless noted. No final clamp assumed.

| Key | RGBA expression before fog and secondary RGB addition |
|---|---|
| 00000200 | C |
| 11000200 | B |
| 21500200 | Over(B,T1) |
| 21900200 | B+T1 |
| 21A00200 | B-float4(T1.rgb,0) |
| 31560200 | C*Over(B,T1) |
| 31650200 | Over(C*B,T2) |
| 33560200 | C*Over(T0,T1) |
| 33650200 | Over(B,T2) |
| 33690200 | B+T2 |
| 33960200 | C*(T0+T1) |
| 33A60200 | C*float4(T0.rgb-T1.rgb,T0.a) |
| 3AA60200 | C*float4(C.rgb-T0.rgb-T1.rgb,C.a) |
| 43616200 | C*B*T2 |
| 43656200 | C*Over(B,T2) |
| 80000200 | C |
| 91000200 | B |
| A1900200 | B+T1 |
| B3560200 | C*Over(T0,T1) |
| B3690200 | B+T2 |

If bit 0x800 is set, blend RGB towards fog using `visibility=saturate((fogMisc.y-fogCoordinate)/(fogMisc.y-fogMisc.x))`, `result.rgb=lerp(fogCol.rgb,result.rgb,visibility)`; alpha unchanged. Then if bit 0x80000000 is set, add C1.rgb. This matches all 20 fog/no-fog pairs and all 160 channel symbolic expressions. Distinct decal/additive operations are proven; subtract preserves previous alpha; repeated COLOR0 multiplication is real. Texture sampling/filtering/addressing and framebuffer blending are independent. Fog coordinate `length(viewPosition4)` matches 937/948 VS fog outputs numerically, including all 474 skinned variants; 11 rigid exceptions in `summary.json`. Don't assume exact universally. Representative UV equations from Sprint 2: direct UV, affine rows, view-position XY, normal-derived XY, dynamic u_UvIdx (not fully recovered). No common-CSB DOF/bloom/post processing found.

## 5. UnityNN source audit and proposed implementation work
Inspected relevant existing sources via GitHub in prior sprint:
- https://github.com/s-ilent/UnityNN/blob/HEAD/Marathon/Ninja/NinjaFlags.cs ; `MaterialType` declares sequential 1,2,3,4 with `[Flags]`. `NinjaTextureMap.Read` uses `HasFlag` for counts: 3 overlaps 1/2 and is not a one-hot flag; preserve high type bits and explicitly verify count extraction per platform before changing parser. `NinjaMaterial`, `NinjaMaterialColours`, `NinjaMaterialLogic`, `NinjaTextureMap` are the source descriptors.
- https://github.com/s-ilent/UnityNN/blob/HEAD/Marathon/Editor/UnityParsers/NinjaMaterialResolver.cs ; current raw flag tests cull off=0x02, unlit=0x04, fog disabled=0x08. Cross-reference Sonic 4 WP7 `nnPutMaterialFlagGL`: https://github.com/WanKerr/Sonic4Episode1/blob/HEAD/Sonic4Episode1/AppMain/Nn/NnDraw.cs ; GL no cull mask=0x09, disable lighting=0x02, disable fog=0x04, with draw overrides and global fog state. Discrepancy is a **platform hypothesis**, not proven UnityNN bug. Do not blindly change bits. Sonic 4 `NNS_SHADER_PROFILE` and `NNS_SHADER_CONFIG` demonstrate separate profile state (different implementation/128-bit names). Sega NN Tools reference https://github.com/Argx2121/Sega_NN_tools/blob/HEAD/modules/nn/object_assets/materials.py ; serialized texture enums differ from compiled operation nibbles. NN spec https://gist.github.com/Radfordhound/5650ef12209da2709a6bf9b705bdd79c .
- https://github.com/s-ilent/UnityNN/blob/HEAD/Shaders/NN_Core.cginc ; current `ApplyTextureBlend()` maps decal and additive to addition, commented interpolation alternative; gamma-space vertex color multiplication and grey scaling are approximation policies. No proven source enum-to-PS-key mapping. https://github.com/s-ilent/UnityNN/blob/HEAD/Docs/shader_decomp.md covers separate named shaders; don't replace those with common CSB shaders.

Recommended agent tasks:
1. Inspect the current UnityNN implementation and any changes since prior audit. Keep original serialized material/texture flags, blend coefficients, UV source, render state, vertex attributes and platform dialect. Validate the texture-count interpretation against real files, not HasFlag assumptions. Avoid rewriting old enum semantics without fixture proof.
2. Add a pure typed generic material/profile layer with distinct enums for source texture types and compiled combiner operations. Implement the exact reference combiner (including alpha) as an opt-in experimental path, backed by 20 keys plus fog flag. Keep the current shader path for assets whose mapping is unresolved. Test nontrivial RGBA, negative subtraction, repeated C, gaps in sampler slots, and fog/secondary ordering. Explicitly separate source controls, compiled operation codes, render state, and color-space policy.
3. Add CPU and shader fixtures for directional lighting: material-vs-vertex diffuse source, scene/light ambient, separate emission, zero/one/two lights, normalized view/normal semantics, specular exponent and alpha. Preserve the choice between reference vertex lighting and modern pixel-frequency evaluation. Test vertex interpolation separately; pixel lighting is an intentional visual upgrade, not exact original reproduction. Don't add point/spot formulas and call them recovered from this cache.
4. Recover actual selector mapping from real PSU NN material records plus PC/Xbox 360 runtime selection functions. Where native code is unavailable, build asset census and record hypotheses with confidence, not synthetic mappings. PC may use fixed-function or separate named shader paths, so treat Xbox 360 generic equivalence as a question. Obtain fixture pairs of raw material data and observed native selected keys. No fallback for unrecognized keys; report them explicitly.
5. Validate with independent emulator or console and actual Unity rendering before enabling defaults. Prioritize environment mapping/dynamic UV, color-space and material upload mapping, then representative assets in each supported platform dialect. Investigate exact 53 exception keys separately; never generalize them to all NN games.

## 6. Validation limits / current acceptance
- Archive round-trip and 1,904 byte-identical shared keys; instruction structure and symbolic PS verified in Sprint 1. Rigid positions 948/948 structurally matched; 948 skinned entries x 8 synthetic cases matched in Sprint 2.
- Sprint 3: 24 deterministic cases plus 4 separate seed holdout cases per VS key (53,088 entry-cases; decoder executions deduplicated where possible). All 1,896 primary outputs uniquely match one of seven candidate behaviors in both sets at 1e-6 absolute threshold. All 184 secondary outputs match the specular reference; maximum observed error ~4.44e-16 in host double precision. Non-unit normals, nontrivial affine matrices, weight extremes, normalized light directions with w=0, and positive exponents 0.5–64. All 474 skinned fog outputs match homogeneous view length. Raw evidence rechecked for all 53 exception keys. No independent emulator, native HLSL compilation, hardware render equivalence, physical vertex packing validation, CPU material selector, or actual material-to-key asset correlation. Model uses finite-real/double precision, not Xenos rounding/denormal/exception semantics; assumes known loop constant interpretation and decoded fetch values. No production patch or commit.
