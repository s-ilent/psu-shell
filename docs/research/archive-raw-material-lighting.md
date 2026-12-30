# Original fixed-function material and lighting captures

Archive recovery pass 26, 2026-12-16. The actual owner-provided text logs were recovered through Library materialization, not reconstructed from conversation summaries. This supplements [historical material/depth coverage](archive-material-and-depth-coverage.md) and [early renderer capture](archive-early-renderer-capture.md), and does not replace current renderer design or prove native ownership across all scenes.

## Source identities

| Input | Bytes | SHA-256 |
|---|---:|---|
| psu-graphics-capture-1.log | 1811414 | 141376a030a320f44bc14851a3445a0998a8d60c6ac8466910b50c2c94e21cab |
| psu-graphics-capture-3.log | 3405794 | 1c47d0c62ac649468d425c9fcd697cf28fe49788823f025b07776ae4b4b1a42f |
| psu-graphics-capture-4.log | 3047923 | 5952750612553c64e5888c2f055d07a7245fda76defe4b5f847ab8baf456ca06 |

CRLF source logs; SHA-256 is over unmodified bytes. Parsed records in source order. All 4,674 fixed_function records have a preceding draw_state in the same draw scope, matching site and both shader pointers null; each has a following declaration record. No raw process addresses retained in the derived tables. Capture file numbers are local to a test build, not a chronology.

| Observation over three frames | Capture 1 | Capture 3 | Capture 4 |
|---|---:|---:|---:|
| Native frame serials | 1363–1365 | 2655–2657 | 945–947 |
| All draw_state records | 1434 | 3138 | 2787 |
| Indexed draws | 1032 | 2973 | 2622 |
| Draw-up records | 402 | 165 | 165 |
| Fixed-function records | 966 | 2013 | 1695 |
| Lighting on and FVF normal bit set | 348 | 351 | 231 |
| Full-size RGBA8/D24S8 draws | 1350 | 3054 | 2703 |
| Full-size target and depth multisamples | 8 | 0 | 0 |
| 1024-square R16F/D24S8 draws, no MSAA | 84 | 84 | 84 |
| Min anisotropic / linear mip / max AF 16 snapshots | 561 | 2307 | 2109 |

Every frame's observed_draws count agrees with the trace (478, 1046, 929 respectively); zero reported failed draws or detail truncation. Not paired scene comparisons, no pixel accuracy or performance claim. Capture 3's 351 lit draws match the earlier v0.4 conversation-derived census. The new tables preserve finer data rather than replacing it.

## Declaration and combiner evidence

[Declaration inventory](archive-material-declarations.tsv) stores the complete ordered D3DVERTEXELEMENT9 word pairs (including D3DDECL_END) of all 11 observed FVF layouts with per-capture counts. [Lit material combiner inventory](archive-lit-combiner-tuples.tsv) stores all 11 distinct combinations of normal-bearing lit FVF and the first two stages' D3DTSS_COLOROP, COLORARG1, COLORARG2, ALPHAOP, ALPHAARG1, ALPHAARG2 (IDs 1–6 in that order). The column totals are 348/351/231, for 930 lit draws. These are actual native state observations rather than derived shader program labels. Unused argument fields are preserved even for disabled/select operations.

For the 0x112 and 0x212 families the vertex declaration is position float3, normal float3 and one or two float2 UVs. For 0x11A and 0x21A it is position float3, blend weights float3, normal float3 and one or two float2 UVs (offsets 0,12,24,36[,44]). All of the weighted lit records have state 151=3 (three explicit weights), state 167=0 (no indexed blending). This is evidence for the observed non-indexed four-matrix blend contract, not evidence that every model has only four bones. Other captured declarations include POSITIONT, diffuse/specular colour and UV-only arrangements; retain those as distinct domains.

In capture 1 the per-pixel diagnostic separately reports 348 candidates, 297 replacements (87 rigid one-UV, 204 weighted one-UV, 6 weighted two-UV) and 51 rejections. All 51 rejections are code 3 and key 00010201, actual value 4 (33) or 13 (18), expected 1. Rejected layouts: 0x212 (3, actual 4), 0x21A (30 actual 4, 18 actual 13). The earlier conversation identifies this as a later-stage operation mismatch. The two-stage log above does not record that later-stage selector; do not reconstruct the unlogged stage by assuming the two-stage tuples are complete material keys. Preserve the failure evidence rather than relaxing admission.

## Bounded lighting snapshots

Capture 1 contains 39 complete sampled groups over three frames, 39 material records, 39 state arrays, 78 light records and 234 matrix records. The current retained [lighting trace source](../../graphics/modules/graphics_lighting_trace.inc) specifies the 17-word D3DMATERIAL9, 26-word D3DLIGHT9, 18 ordered state IDs and six matrix indices; record counts/word lengths match the historical format. Sampling is limited by layout and per-frame caps, so not a census of every object or bone. All sampled material colours: diffuse and ambient (1,1,1,1); specular and emissive (0,0,0,1). Power words 40FFFFFF (30 samples) and 41000000 (9), both approximately 8. No basis for a skin classifier from these material colours.

Two enabled directional light records are identical within each slot in all 39 samples:

| Slot | Diffuse RGB (also specular RGB) | Direction XYZ |
|---:|---|---|
| 0 | 0.65, 0.65, 0.60 | 0.366417259, -0.590874434, -0.718752980 |
| 1 | 0.23, 0.27, 0.41 | -0.760545790, -0.110272080, 0.639851689 |

Type 3, diffuse/specular alpha 1, ambient RGBA and position XYZ zero, range/falloff zero, attenuation0 one and remaining attenuation/cone values zero. Exact diffuse/specular RGB words: slot 0 = 3F266666 3F266666 3F19999A; slot 1 = 3E6B851F 3E8A3D71 3ED1EB85. Exact direction words: slot 0 = 3EBB9B0B BF17438C BF380032; slot 1 = BF42B321 BDE1D654 3F23CD52.

The 18 state IDs in order are 139,141,142,143,145,146,147,148,151,167,28,34,35,36,37,38,48,140. State words in that order (hexadecimal):

    FF8C8CB2 00000000 00000001 00000001 00000000 00000002
    00000000 00000000 00000000 00000000 00000001 FFA5A5BF
    00000003 42C80000 457A0000 00000000 00000001 00000000

This vector occurs 15 times; the other 24 replace the ninth word (state 151) with 00000003. Global ambient is FF8C8CB2, fog colour FFA5A5BF, fog mode state 35 = 3 and start/end floats 100/4000. These are recorded D3D state values, not universal PSU stage constants. In particular matrix index 2 (view) is identity in all 39 samples, while index 3 (projection) is one repeated non-identity matrix. World matrix indices 256–259 have respectively 27,24,24,24 distinct word arrays, none identity; all 234 matrices are finite. This is evidence that the view transform can already be represented in the world/palette path; never multiply an independently reconstructed camera transform on the assumption that the D3D view slot contains it. No inference of complete model-space/bone-space transformations from these samples alone.

## Reproduction and boundaries

Parse the source logs in order; start a draw scope at draw_state, associate its fixed_function and vertex_decl records before the next draw_state. Count FVF/declaration pairs and normal-bearing lit combinations (state r137 nonzero, FVF bit 0x10), using t0_1…6 and t1_1…6 as raw integers. Decode the lighting word arrays as little-endian float32 only for fields documented as floats. Group repeated material/light/state arrays ignoring sample index, and count distinct matrix words separately by D3D transform index. No original assets, shader bytecode, raw trace or game executable added. No new rendering experiment; the three captures were independently parsed in this pass.

### Offline verifier

Run `python research/aoti-offline/verify_archived_material_capture.py /path/to/original/logs` from the repository root, with the three original named logs in that directory. The verifier pins the input SHA-256 hashes, checks draw/declaration scope, declaration terminators and per-frame counts, rejects truncated detail, reproduces both TSVs and compares them with the committed tables, and reports lighting record widths and distinct-array counts. The independent local run against all three pinned inputs reproduced both TSV Git blob IDs exactly. It does not verify rendered pixels, infer native owners, or validate the later material-replacement policy.
