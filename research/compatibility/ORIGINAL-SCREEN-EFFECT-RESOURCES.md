# Original PC fog, glare and lens-flare resource contracts

Read-only verification on the actual eleven-member owner-supplied psu_trackI_work.zip (SHA-256 7f61b34420f0725fd75ba46736edc63714d1dcd81bc40cff3fae7d07b1be1ca7). Fresh local NMLL version-2 extraction using the supplied Archive Explorer reference for LE archive framing and PRS, with exact decompressed length/termination, member and relocation bounds checked. The three archives below were independently extracted, including the TMLL texture group of ga_lensflare.nbl. No original assets, texture pixels or third-party source committed. PC corpus, not an Xbox 360 payload or proof of runtime activation. Native comparison: [glare and blur](../../graphics/research/xbox360-screen-effects/02-glare-and-blur/README.md), [lens flare and fog](../../graphics/research/xbox360-screen-effects/05-flare-fog-shadow/README.md), [PC comparison](../../graphics/research/xbox360-screen-effects/06-pc-comparison/README.md).

## Input identities and pointer coordinates

| Outer archive | SHA-256 |
|---|---|
| ga_fogbank.nbl | 82c3ec91af86e9892726016ea283e512ab38eafb8605d6857e2aa41f8cc69faf |
| ga_Glare.nbl | 23b8d076d42f716e84d219cd24bce0b2897eac1d4e758b1c75fcc65086a9b812 |
| ga_lensflare.nbl | f909fac45a66a5510170063f9d0ba1a64a38b6abe6a802aa3810f3b7c579d985 |

| Extracted member | Base in group | Byte length | SHA-256 |
|---|---:|---:|---|
| FogBank.rel | 0 | 1040 | 11f834610d349e7983b3881d275a845c045f233e6eff9cb4c0e537f8dcc1e9e1 |
| Glare.xnt | 0 | 32 | 09e41b39c0bdd03219af3be6aa5cbd2407f319e2e00324b892a8c2302939d32d |
| Glare.xnr | 0x20 | 112 | 3763e506e4d27170b05d0241e8edcede6aa5a3d50ece470b5fe98e595ecffeb5 |
| lensflare.xnt | 0 | 80 | 0f1ecdab9ee9aa2ccfa0fc459777c1044412cef24f16a8c18904b18ab18fef0f |
| LensflareParam.xnr | 0x60 | 912 | ebc302160edcdb12d578bd43f9085a0ec5cc4b2503d0ece7c334c68b1e7350af |
| lens_all.xvr (TMLL) | 0 | 32800 | c6879633a37f1f601fe502b57c1e06e2077bfd42c4cd83e93a9161715cab9c02 |

Hashes describe extracted member payload, excluding the separate member subheader. For the NXR resources the DWORD +8 is member-relative root offset; pointer *values* in listed relocation slots are group-relative (subtract member base). Relocation *locations* in the group table also require member-base subtraction. Glare and lens-flare pointers below explicitly demonstrate this distinction; do not assume root offset itself is relocated.

## FogBank.rel

NXR chunk length word 0x408; root offset 0x390. Exactly 32 contiguous 28-byte records start at 0x10 and end at 0x390. Root consists of 32 DWORD pointers, covering offsets 0x390..0x40C inclusive; all 32 are relocation sites, all point in exact record order to 0x10 + 28*i. Member ends at 0x410. This directly validates the supplied FogBankFile reader's count and stride on one PC payload.

Seven LE floats per row. Using the external LndFog field names (not new native formula verification): near plane, far plane, initial intensity, ramp-up, RGB. There are six distinct rows: five unique entries at indices 0..4 and the same default-like row at indices 5..31. Initial intensity is zero in every row. The first near/far values are both approximately 9999.99; the other rows include 20/100, 0/1 and 10/1000. The ramp-up values are 0, 1, 0.5 or 0.25. Do not evaluate a generic (far-near) reciprocal unconditionally: the actual first row has equal distances. These data do not identify the native special-case behavior, units or exact material fog formula. This is not the two-layer SF00 screen-fog geometry descriptor.

## Glare.xnr

NXR chunk length 0x68, root 0x50. Direction array occupies 0x10..0x4F (eight float2 records, 8 bytes each). Root descriptor occupies 0x50..0x6F:

| Offset within descriptor | Interpretation from native PC/console consumers | Authored PC value |
|---|---|---|
| +00 | First pass count (i32) | 2 |
| +04 | First pass strength (float) | 0.5 |
| +08 | First pass spacing (float) | 1.8 |
| +0C | Second pass count (i32) | 2 |
| +10 | Second pass strength (float) | 0.2 |
| +14 | Second pass spacing (float) | 1.8 |
| +18 | Direction count (i32) | 8 |
| +1C | Direction pointer | 0x30 group-relative -> 0x10 member-relative |

The only relocation in this member is +0x6C. Ordered direction list: (-1,-1), (0,-1), (1,-1), (1,0), (1,1), (0,1), (-1,1), (-1,0). Four cardinal and four diagonal vectors, deliberately unnormalized in the serialized data. No zero direction. Do not normalize diagonals or substitute a radial pattern while claiming original authored behavior. At Q=1 the count=2 loops described in the native reference admit one shifted iteration; actual visual result also depends on the distinct PC shader/console blend paths and final target state. The authored PC spacing is **1.8 for both passes**, not the original Xbox executable constructor defaults 2.2 and 1.2. This does not establish actual Xbox authored values or prove that no PC overrides occur. Glare.xnt is an empty NXTL table (root 0x10, count zero, relocated pointer 0x18); ga_Glare.nbl has no texture member.

## LensflareParam.xnr and its texture binding

NXR chunk length 0x380, root 0x36C. Four root words: group-relative atlas pointer 0x70, atlas count 7, group-relative element pointer 0xFC, element count 20. After subtracting member base 0x60: atlas begins 0x10, 7*20 ends 0x9C; element array begins 0x9C, 20*36 ends 0x36C. Relocation sites are 0x36C and 0x374 only. Final 0x14 bytes from root+16 to member end are zero. All pointers, extents and selectors agree with the native Xbox research's two record strides, but this comparison does not establish byte equality of console resources.

Atlas rows: four float coordinates in pixel units consistent with the matching 128x128 texture, then DWORD flag. All seven rectangles have positive extent and coordinates within [0,128], including a boundary exactly 128. Six flags are 1, one is 0. These are serialized values; no guarantee of inclusive/exclusive texel convention, quadrant behavior or orientation beyond the native consumer evidence.

Elements are 36 bytes: DWORD texture/atlas selector, four floats, four DWORDs. Interpreted using the original console native-consumer research as selector, position factor, base extent, extra extent coefficient, aspect factor, alpha/enable, R,G,B. All 20 selectors are within 0..6; selector 4 occurs 13 times, selector 1 twice, every other selector once. Position factors span 0..2, both extent fields 5..400, aspect factor 0.05..1.0. Alpha/enable values span 16..128; RGB component ranges 32..255, 16..255, 16..255, respectively. All four integer color/alpha fields are in 0..255. The extra extent is nonzero in the actual authored table, even though the observed Xbox draw path multiplies it by zero. This is not a new proof of the PC draw formula.

Matching lensflare.xnt contains one 20-byte texture reference at +0x20, string lens_all.xvr at +0x10, min/mip selector 5, mag selector 1, flags and both trailing DWORDs zero. Root +0x34 has count 1 and pointer 0x20; relocation sites +0x24 and +0x38. TMLL contains the named lens_all.xvr with a separate 32-byte GBIX/PVRT header: format 0x04 (ARGB4444 by source-reader mapping), flags 0x70 (raw, no mipmaps), width and height 128. Payload starts 0x00840001, DWORD +0x14=1, raster offset 0x20 by source-reader convention. Remaining byte count 32768 = 128*128*2 exactly. No actual pixel layout or GPU sampling validation. The three members establish a complete authored name -> texture reference -> payload association in this archive. Lens-flare atlas is distinct from the general YPD cell system.

## Implementation and evidence boundaries

Use the original PC data when evaluating PC compatibility restoration. Keep console static defaults and PC authored records separate. Native runtime selection, resource override lifetimes, blend/quantization and visual parity still need current Track C validation. No default changes, patch, shader replacement, game execution or GPU test in this pass. The [original asset corpus](ORIGINAL-ASSET-CORPUS.md) records broader YPD and text extraction.
