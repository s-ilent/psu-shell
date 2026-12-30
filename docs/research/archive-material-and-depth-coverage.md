# Historical fixed-function material census and depth coverage

Archive recovery pass 17, 2026-12-16. Source: archived conversation Scope PSU Graphics Overhaul.md, lines 2290–2433, 2702–2846, 3106–3179, 3240–3277, 3368–3492, 3509–3657, 3783–4027. These are historical analysis reports of supplied captures, not newly parsed raw captures. Compare [early renderer capture](archive-early-renderer-capture.md), [common material research](archive-ninjanext-common-shaders.md), and [current renderer design](../../graphics/research/RENDERER-DESIGN.md). Main e43e6fb6ed841772f95eeaf1ee88bf817a4ef19e checked for overlapping receipts. Do not equate these early adapter versions with current runtime behavior.

## Original material-state census (v0.4)

Three captured frames: 3,138 draws, 2,307 draws with AF enhancement (73.5%), 2,316 successful sampler overrides, zero failed draws. The historical analysis reported anisotropic draw-state snapshots with maximum anisotropy 16, with UI and shadow map draws unaffected. Hardware capability queries succeeded for 2/4/8 samples with X8R8G8B8, A8R8G8B8 and D24S8; actual scene multisampling was disabled in this capture. These are instrumented observations, not a stock native setting audit.

Of 2,013 fixed-function draws, the historical vertex declaration and lighting classification was:

| Observed category | Draws |
|---|---:|
| Unlit vertex-coloured or textured 3D meshes | 1494 |
| Weighted normal-bearing meshes with lighting enabled | 261 |
| Rigid normal-bearing meshes with lighting enabled | 90 |
| UI/font submission | 153 |
| Screen-space effects | 9 |
| Other | 6 |

The 351 normal-bearing lit draws were further classified into six observed texture-stage operation combinations:

| Colour operations | Alpha operations | Draws |
|---|---|---:|
| Modulate | Modulate | 180 |
| Modulate | Modulate / Blend texture alpha | 72 |
| Modulate | Modulate / Add | 48 |
| Select / Blend texture alpha PM | Select / Blend texture alpha | 30 |
| Select / Modulate | Select / Modulate | 18 |
| Select / Subtract | Select | 3 |

Counts sum to 351. Original diagnostic labels are retained; the summary does not preserve complete ordered stage-state tuples, texture argument selectors, alpha references or material identities. For precise operation semantics use the separately verified PC combiner table, not this aggregate. The classification does not establish that weighted meshes are exclusively characters, or that all unlit environment draws share one shader.

The earlier analysis also reported 99 alpha-tested opaque-blend draws and 1,026 alpha-tested, alpha-blended draws with high rejection threshold. The actual threshold and complete state predicates were not preserved in the report. This is useful evidence against treating every alpha-tested material as an opaque cutout. Do not infer an alpha-to-coverage admission policy or a measured coverage fraction from these counts.

## Observed scene-copy boundary

The v0.4 report identifies two full-resolution RGBA8 colour surfaces; fullscreen copy at 0049DD4C, then two alpha-blended draws at 0049DF24 compositing back into the first surface, followed by UI. This sequence was reported in all three sampled frames. Neither named programmable glare shader was observed executing. This is not proof that the original effect is disabled globally, nor that the observed copies are necessarily depth of field. Existing later native effect and renderer documents take precedence for decoded ownership. The raw v0.4 capture has not been freshly inspected.

## Material coverage progression

Historical capture 3: FVF 0x112 rigid normal-bearing one-UV layout, 18 candidate draws; 0x11A weighted normal-bearing one-UV layout, 162 candidates over three frames. Early replacement omitted two-UV normal-bearing meshes and rejected some otherwise valid perspective fog configurations; the owner reported that the visible effect was initially limited to NPC shadow blobs. Successful shader compilation was not sufficient to establish coverage of actual character materials.

By v0.8.2, reported 99/116 candidate replacements per frame. Seventeen rejected third-stage material operations: modulation (11), texture-alpha blending (6). The subsequent v0.8.3 capture reported 150/150 candidate replacements per frame over three frames, including 119 weighted and 31 rigid meshes; 25 third-stage material replacements, no reported faults/rejections. The scene had 210 programmable environment draws and 155 other draws per frame in addition to 150 lit candidates (515 total). Different candidate totals mean the two captures are not a paired comparison of identical materials. Neither count proves universal scene coverage or original lighting equivalence.

The v0.8.4 report records 13 sampled lighting materials with identical colour parameters: white diffuse and ambient, zero specular and emission RGB. D3D material colours alone could not distinguish skin in that sample. It also reports nine skin palette references starting at 0099ECDC. The latter is historical static evidence; see current character palette documents for stronger source-level provenance. No palette mapping or skin classifier inferred from the colours.

## Depth replay and environment material evidence

Early auxiliary replay target A16B16G16R16F, RG octahedral eye-space normal, B linear eye-space depth, A material alpha. This was a capture-only experimental representation, not original native gbuffer format.

| Historical diagnostic | Character-only | v0.8.5 | v0.8.6 |
|---|---:|---:|---:|
| Lit mesh replay draws | 148 | 148 | 148 |
| Programmable environment | 0 | 193 | 196 |
| Fixed-function environment | 0 | 52 | 61 |
| Total replay draws | 148 | 393 | 405 |
| Reported replay faults | 0 | 0 | 0 |
| Environment replay rejections | Not reported | 2 | 0 |
| Valid depth coverage | 2.22% | 100% | 100% |
| Pixels with depth >1000 game units | Not reported | 78,143 | 307 |

All 8,294,400 pixels in the 4K v0.8.5 buffer were reported finite. The apparent full depth coverage still contained suspicious far-depth pixels along the floor trim. Two unsupported depth-writing materials were identified: a 484-triangle two-stage textured mesh with texture-coordinate transform and a 76-triangle untextured vertex-coloured mesh. v0.8.6 added support for those paths including the transformed UV and alpha operation. Both paths subsequently reported successful execution. The far-depth count fell by approximately 99.6%; camera positions differed, so this is not a controlled pixel comparison or proof that the two draws were the precise trim surfaces.

These observations are relevant to original geometry/material coverage: programmable and fixed-function paths coexist, environment meshes may lack smooth normals, and ordinary texture coordinates are not sufficient to reproduce alpha-tested depth for every mesh. A finite positive depth value at every pixel does not establish correct foreground depth. Preserve this negative result when evaluating later depth prepasses and AO.

## Archive disposition

The old renderer note survives on main (graphics/research/renderer-notes.md, blob b242fa68abca481e6340e1d97989a6b2b4cf9871); it records the named glare shaders' eight-position max and four-tap vector-map streak, scene shader families, and rendering design limits. No duplicate note imported. This pass preserves additional historical capture summaries, not superseded bloom/A2C/lighting implementation plans. No fresh GPU execution, raw v0.4 or v0.8.5/v0.8.6 capture verification, native code modification, asset import or build.
