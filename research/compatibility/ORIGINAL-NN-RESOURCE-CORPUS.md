# Original NinjaNext model, motion, camera, light and texture resource evidence

Source: actual original PC assets in owner-supplied psu_trackI_work.zip, SHA-256 7f61b34420f0725fd75ba46736edc63714d1dcd81bc40cff3fae7d07b1be1ca7; all 59 NBLs (including 49 nested event archives), 1556 members. Fresh local Python analysis of the extracted bytes using the same NMLL/TMLL framing as [the original corpus](ORIGINAL-ASSET-CORPUS.md). The serialized layout interpretation is cross-checked against the owner-supplied Archive Explorer snapshot c01f86528e1ee86e363c612be27eec0e8e55d765 and [UnityNN c0a9785](https://github.com/s-ilent/UnityNN/tree/c0a9785ed5fafea01a6b21b41f8b7ab2106c4959). No proprietary asset bytes or external reader source copied. Scope is effects and cinematic assets, not player NOM, character parts, stage collision or native animation ABI.

## Chunk and pointer conventions

883 members carry an NXIF subheader. Use its +8 DWORD chunk count; the actual member begins at the first chunk, not at NXIF. All chunks walked by 8 + little-endian DWORD at chunk+4. Chunk+8 is a **member-relative** root offset, including the second chunk in compound camera/light assets. In contrast the relocatable words in the member contain **group-relative** offsets: subtract that member's group base. The outer pointer-list locations themselves are group-relative as well. No out-of-range chunk roots or ends in this census. 798 members end exactly at the last chunk end; 85 have exactly eight trailing zero bytes. Do not require the final chunk length to equal the padded member length.

| Member extension | First / subsequent chunk | Members |
|---|---|---:|
| xnj | NXOB | 185 |
| xna | NXNN | 149 |
| xnt | NXTL | 299 |
| xnm | NXMO | 153 |
| xnv | NXMA | 19 |
| xnd | NXCA only | 11 |
| xnd | NXCA, NXMC | 61 |
| xni | NXLI, NXML | 2 |
| xnr/rel | NXR NUL | 4 |

946 chunks total. This is why counting only .xnc/.xnl suffixes misses the actual authored PC cameras/lights. Do not flatten a compound member to one chunk by filename. The NXR rows are the previously verified event, glare, lens-flare and fog-bank records.

## NXOB node table and XNA names

UnityNN NinjaObject.cs (blob 6906c5a94563e0d8b46e72e5f56ec3aa419ff5b2) reads a 68-byte object-root structure: float3 center, float radius, followed by material count/pointer, vertex-list count/pointer, primitive-list count/pointer, node count, maximum node depth, node pointer, matrix index count, subobject count/pointer and texture count. In every one of the 185 original NXOB members, root +0x28 node count and +0x30 relocated pointer identify an in-bounds array of 0x90-byte node records. Node fields match the start of the [external skeleton layout](CHARACTER-RESOURCE-LAYOUTS.md#xnj-skeleton-observations) and UnityNN NinjaNode.cs (blob 6d4818c32ec68f3ad5c800e8c02b2743eac2f0f1); the root pointer is stronger evidence than scanning arbitrary nearby bytes for plausible bones. Preserve node flags and full signed BAMS words. Do not presume every node uses the same Euler order.

Across all models: 2958 node records, 185 root nodes (one per object), 247 declared matrix-index slots in aggregate, 171 declared texture slots in aggregate. These are counts of authored objects, not live GPU palette sizes. All signed parent/child/sibling indices are -1 or in the object's node range; all matrix indices are -1 or within its declared matrix-index count. Each non-null first child points back to its parent, and each non-null sibling has the same parent. This checks local adjacency and bounds, not a complete native world-transform or skinning evaluation.

All 149 NXNN resources have a valid root name count/table pointer and in-range relocated string pointers at the eight-byte name records' +4. 2909 name rows total; each file has distinct IDs constituting 0..count-1 (not necessarily table order). Explicit YPD model-core references join 147 XNA records to their corresponding XNJ model: all their named node IDs are within that object's declared node count. Do not promote dense ID behavior in these effects into a general restriction on all XNA/NOM resources.

## Motion tables

Generic [UnityNN source motion layout](NN-MOTION-AND-COLLISION-LAYOUTS.md#generic-nn-motion-versus-nom) independently validated structurally for 235 original chunks. Each 32-byte motion root contains a relocated pointer to a table of 40-byte submotions. Each submotion +0x24 key pointer is a listed relocation site. All key byte extents (count * stride) fit within the containing member after rebasing; observed strides 4, 8 and 16. No reverse start/end or key-start/key-end frame intervals; all root/submotion frame values checked are finite. All 16-byte-stride key-frame float timestamps are finite and nondecreasing within each track. This does not validate semantic interpretation of every key value or interpolation flag.

| Chunk | Motion records | 4-byte keys | 8-byte keys | 16-byte keys |
|---|---:|---:|---:|---:|
| NXMO | 153 | 22772 | 146126 | 15496 |
| NXMA | 19 | 0 | 451 | 963 |
| NXMC | 61 | 1371 | 22622 | 4981 |
| NXML | 2 | 0 | 88 | 97 |

6855 submotion records and 214967 key records overall. Every root frame rate is exactly 30.0; both reserved DWORDs are zero. This is authored timing metadata, not a claim of 30 Hz game updates or that the importer should duplicate frames. Raw motion type distribution: NXMO 0x10010001 (91), 0x10020001 (33), 0x10040001 (29); NXMA 0x10010010 (19); NXMC 0x10010002 (55), 0x10040002 (6); NXML 0x10010004 (2). The high bits and low category bits should be retained, not collapsed to a generic node track.

The category matters: e.g. raw submotion type 0x1C0001 with 16-byte stride occurs in camera, material and light motion, and 0x701 with 16-byte stride occurs in object, camera and light motion. The most common object submotion type/stride pairs are 0x3812/8 (2349), 0x1012/4 (669), 0x701/16 (621), 0x101/8 (589), 0x401/8 (488), 0x201/8 (484), 0x38001/16 (422), 0x3809/16 (297), 0x2012/4 (256), 0x812/4 (128). Width alone cannot establish value semantics.

### Authored model/motion association exceptions

155 XNM associations from the actual YPD model records resolve to same-archive model and motion members; 6404 track references counted (including repeat associations). Eight associations have at least one out-of-model node/channel index when interpreted directly as a zero-based node index; 18 track references total. The files pass the structural checks. Preserve the selector and association rather than deleting tracks, clamping to a valid node or inventing skeleton entries.

| Event ordinal | Referenced XNJ model | Node count | Motion name | Out-of-range selectors |
|---:|---|---:|---|---|
| 17 | en_xxx_boss_dragon_root.xnj | 39 | f08c18_twdra_root.xnm | 39 |
| 18 | same root | 39 | cut2_B_twdB.xnm | 39 |
| 18 | same root | 39 | cut5_D_twdB.xnm | 39 |
| 31 | same root | 39 | f08c18_twdra_root.xnm | 39 |
| 31 | en_xxx_boss_dragon_neck.xnj | 17 | f08c18_Tail.xnm | 17 twice; 18,19,20 |
| 32 | same root | 39 | dra2H_st_cut02_twdra.xnm | 39 |
| 32 | same neck | 17 | dra2H_st_cut01_Tail.xnm | 17,18,19,20 |
| 32 | same neck | 17 | dra2H_st_cut02_Tail.xnm | 17,18,19,20 |

These are actual resource joins, not proof of a malformed authoring export or that the original engine processes every channel. Native bounds, model substitution, index convention and runtime association must be verified before implementing a fix.

## Cinematic camera/light resources

All 72 NXCA roots contain a type DWORD and a relocated leaf pointer; the leaf-to-root span is 48 bytes, consistent with the external camera reader's consumed field count. Type values 0xFF (60) and 0xC3F (12). 61 have a subsequent NXMC motion in the same member; 11 are camera-only. Both XNI assets, f1_death_tof2.xni (event 7) and f2_main_start.xni (event 10), have NXLI type 0x10 and a 64-byte span from leaf start to root, followed by NXML motion. UnityNN NinjaLight reads only 44 bytes, so 20 bytes of the observed leaf-to-root span are unaccounted for by its fields. Last two DWORDs of that span are 0x5368D4A5 in both files; do not assign meaning or assume they are necessarily live fields. Remaining light layout, camera projection parameters, exact key-channel semantics, native interpolation and camera/event ownership remain open. These are actual camera/light motion records, not just a filename-index lead.

## NXTL texture lists and actual XVR payloads

All 299 texture lists structurally validate the root count/pointer and 20-byte records with name pointer at +4; 52 lists empty. 818 texture names counted with repeated references. 687 resolve in the containing archive, 131 elsewhere in the supplied corpus; none absent by case-insensitive filename. Cross-archive matches are not proof of runtime lookup precedence. All flags and two trailing DWORDs zero, magnify selector 1; min/mip selector 5 (653), 1 (90), 4 (75). Source enum in Models/TextureFilterEnums.cs labels these linear minification with respectively linear, nearest, or point mip modes. These are authored selector values; compare native sampler logic before asserting D3D state. No flag-0x200 or anisotropic authored example in this sample.

420 XVR members (193 distinct case-insensitive names), all square power-of-two dimensions, from 16x16 to 256x256. Each has separate texture header and raster metadata marker 0x00840001; width/height exponents in payload +0x0E agree with header dimensions. 417 payloads select raster offset 0x20; three select 0x7E0 by the +0x14 test. Counts by format/storage flag (hex):

| Pixel format code | Storage code | Members |
|---|---|---:|
| 05 | 70 | 252 |
| 04 | 70 | 97 |
| 06 | 70 | 25 |
| 02 | 70 | 5 |
| 06 | 71 | 23 |
| 05 | 71 | 11 |
| 04 | 71 | 2 |
| 06 | 7B | 5 |

All 379 raw non-mipped textures match exact 2- or 4-byte-per-pixel lengths, all five 0x7B textures match expected DXT5 single-level block-byte lengths. All 36 raw mip chains report full levels to 1x1: 2 at 16px, 10 at 32px, 6 at 64px, 12 at 128px, 6 at 256px. Their raster spans are consistently **three pixels' worth larger** than the tightly packed full-chain sum: 6 extra bytes in all 13 two-byte-per-pixel chains and 12 extra bytes in all 23 four-byte-per-pixel chains. Consistent with a minimum four-pixel storage unit for the terminal mip, but byte-count evidence alone cannot distinguish end padding or per-level packing. Do not trim or regenerate original mip data based on assumed packing; verify actual pixels/layout and native upload. No GPU channel or compression-quality validation.

Five names occur with distinct format codes despite identical dimensions: eff_explosion_render.xvr (04/05), and yokoku_bg01.xvr through yokoku_bg04.xvr (05/06). Each is 256x256, flag 70. Thus dimension-unique nonlocal atlas name association does not establish pixel-format or payload identity. Maintain archive/member context and distinct identities.

## Corrected acquisition leads

Recount of original Archive Explorer gzip index: .xnd 72 paths / 27 outer IDs, .xni 4 / 2, .xnv 46059 / 1218, .xnm 32875 / 1320, .xnj 69580 / 1434, .xna 39414 / 1425, .xnt 104255 / 1595. These are indexed paths, not content-confirmed platform revisions. ID 19156307ecf4817639a18dba69c30479 includes f1_death_tof2.xni and f2_main_start.xni; ba4e2ce3a27629b032ab0dfd454fbe57 has Direct01.xni. The actual Track I corpus proves .xnd/.xni are the relevant extensions here. Original model and motion evidence does not close the separate player NOM, stage-route or collision payload gaps.

## Verification boundary

All structural counts above were produced by local read-only scripts against the mounted original ZIP, not inferred from a reader or index. The extraction and YPD core checks have a committed [pinned verifier](verify_original_ypd_corpus.py); the NN and XVR follow-up checks in this document were exploratory local scripts. No Unity execution, native game launch, runtime GPU capture, or implementation changes. No independent validation of every vertex declaration, key-value representation, light field or actual motion evaluator.
