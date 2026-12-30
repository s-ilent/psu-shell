# Character assembly, NOM tracks and NN asset binding

Evidence: read-only source inspection of the supplied Archive Explorer ZIP, snapshot `c01f86528e1ee86e363c612be27eec0e8e55d765` ([provenance](ARCHIVE-EXPLORER-REFERENCE.md)), plus exhaustive arithmetic evaluation of its NOM decoder and index census. This is external serialized-format evidence, not native runtime ABI verification. Actual player NOM/XNJ/partsinfo payloads were not present in the supplied Track I archives. The supplied effects/cinematics do contain 185 NXOB model resources and 149 XNA name resources, now structurally checked in [the original NN corpus](ORIGINAL-NN-RESOURCE-CORPUS.md); do not conflate these with the missing player-specific samples. For runtime model ownership see [character draw and vertex lifetime](../../docs/research/archive-character-draw-and-vertex-lifetime.md), [native timing](../aoti-offline/NATIVE-UPDATE-RATES.md) and [palette pipeline](../aoti-offline/CHARACTER-PALETTE-PIPELINE.md).

## Parts and references

- `Characters/PartsInfoFile.cs`: member-relative root offset at +8, list pointer/count, 16-byte records: part number, name pointer, file number, unknown flags (DWORDs). The reader takes 32 bytes of Shift-JIS text at each name pointer and truncates at NUL. This connects candidate part/resource IDs and filenames; no character customization or palette-selection formula derived. The source writer rebuilds names first (Shift-JIS, NUL, padding to four-byte boundary), then 16-byte rows, then the pointer/count root; it emits one relocation per name pointer plus the root list pointer. Its standalone NXR import computes the member bias from the assumption that the entry array immediately precedes the root. The XNR-wrapper import hard-codes a 0x60-byte offset. Neither is a general validation of original layouts; string reads are capped at 32 bytes and require a NUL, so the tool's writer does not establish that longer encoded names roundtrip. Preserve unknown flags, IDs, raw names and the original storage separately. ItemSuit/Parts appearance and color data are documented in [item resources](ITEM-RESOURCE-LAYOUTS.md).
- `Models/XnaFile.cs`: root is unknown DWORD, count and table pointer; rows are 8 bytes (bone ID, NUL-terminated name pointer). Reader maps explicit IDs, not necessarily row order. No guaranteed mapping from a NOM track index to an arbitrary XNA ID.
- `Models/XntFile.cs`: count/table pointer at root, stride 20: flag DWORD, name pointer, min/mip and mag filter shorts, two unknown DWORDs. Names read as Shift-JIS. Source comments assign flag 0x200 a point-filter override; compare to verified [native sampler and shadow consumers](../aoti-offline/SETTINGS-SAMPLER-SHADOW.md) rather than assuming that tool label proves a live state. XNT indexes and filename references also matter for YPD resource association.

All three readers use LE and normalize nested pointer values by subtracting the member base. This does not establish the relocation format for every NN variant or the Xbox 360 encoding.

## XNJ skeleton observations

The subsequent original corpus verifies the NXOB root +0x28 node count and +0x30 relocated pointer, all 2958 observed node records and 147 explicit XNA/model associations. This is preferable to the source reader's heuristic record scan. Eight actual dragon model/motion associations contain out-of-range node-like selectors; see [authored association exceptions](ORIGINAL-NN-RESOURCE-CORPUS.md#authored-modelmotion-association-exceptions). Preserve these without claiming native semantics or discarding channels.

`Models/XnjFile.cs` reconstructs a buffer by prepending the supplied header only if it begins NXIF or NYIF. It searches for NXOB, then scans +0x10 through +0x80 from the magic for a candidate bone, usually +0x20. Candidate first byte is 0x84/0x85/0x86/0xCF, second byte 1; normally it expects a second matching record at +0x90. It consumes consecutive matches at stride 0x90. This is a heuristic scan, not validation of chunk lengths, bone count, full hierarchy or all rotation flags. Use the formal NinjaNext format and actual chunk metadata for robust parsing.

| Record offset | Observed field |
|---|---|
| 00 | Type DWORD (flags; reader signature heuristic) |
| 04/06/08/0A | Signed shorts: weight-used, parent, first child, next sibling |
| 0C–17 | Local translation, three float32 values |
| 18–23 | Three signed 32-bit BAMS rotation values; source converts with 2π/65536 radians per unit, labels order XZY |
| 24–2F | Local scale, three float32 |
| 30–6F | 16 float32 inverse-bind matrix elements; source labels row-major |
| 70–8F | Not parsed by this reader |

Weight-used at +4 is not a previous-sibling link. Matrix convention, axis ordering and actual flag interpretation remain subject to native/NN verification, not a blanket rule for every XNJ. The source's VanillaPSUSkeleton fallback claims to derive a 28-bone player skeleton from np_xxx_900_mh.xnj; this is a tool reference rest pose, not proof of all players or all enemy rigs sharing a skeleton. Do not import its baked asset data or round small pose components in a preservation tool.

Direct source recheck of VanillaPSUSkeleton.cs, SHA-256 1712f89cefef962ed6c88761691ce9d7146cd366866c1a9bdbe45dba9f52428a: the 28 AddBone rows have contiguous indices 0..27 and ordered parents -1,0,1,2,3,4,2,6,7,1,9,10,11,12,11,14,15,16,17,11,19,20,21,22,10,10,9,0. In this specific reference, Body (27) is a direct child of Root, both clavicles attach to Neck_root (11), the breast slots attach to Spine1 (10), and Belly to Spine (9). The hardcoded source supplies both radian and degree rotations (maximum discrepancy from radian conversion 0.000037 degrees), local scales 0.9999993..1.000001, and comments XZY Euler order. It deliberately leaves child, sibling and weight-used fields at -1 because its export path walks parents and is not a skinning implementation. This is a source-defined topology with an author-attributed NPC XNJ origin; the original model bytes were not available for independent comparison. The verifier checks only the source identity and parent sequence, not a universal rig or native rotation evaluator.

Generic NN motion records and key representations are documented separately in [NN motion and collision layouts](NN-MOTION-AND-COLLISION-LAYOUTS.md#generic-nn-motion-versus-nom). They must not be conflated with NOM or the native evaluation clock.

## NOM format (player motion)

`Characters/NomFile.cs` reads frame count (ushort) at +6, nominal frame rate (float32) at +8; bytes +0–5 and +0xC–3F are not decoded. Four consecutive 28-entry DWORD offset tables occupy +0x40–1FF in order rotation, X position, Y position, Z position. Offset values are absolute member offsets, zero means absent; this is not an NXR relocation table. Frame-list region begins after +0x200 in the source writer.

The source's explicit 28-slot bone name order, as recorded in NomFile.cs (SHA-256 5beecacf29b586d5d988a82229f71fce2e4f93946395953aae01465de7bd061d), is:

| Slot range | Names in source order |
|---|---|
| 0–2 | Root, Navel, Pelvis |
| 3–8 | L_thigh, L_calf, L_foot, R_thigh, R_calf, R_foot |
| 9–13 | Spine, Spine1, Neck_root, Neck, Head |
| 14–18 | L_clavicle, L_upperarm, L_forearm, L_hand, L_weapon |
| 19–23 | R_clavicle, R_upperarm, R_forearm, R_hand, R_weapon |
| 24–27 | L_breast, R_breast, Belly, Body |

These are tool-defined NOM slot names, not an independently checked native XNA ID map. In particular the source has an explicit Body slot, separate from Root, and separate L/R weapon slots; do not substitute a generic humanoid rig index.

A key has byte frame index, byte type (high and low nibbles), followed by signed 16-bit encoded values. The high nibble determines value count as follows (source decoder, not confirmed native interpolation semantics):

| High nibble | Rotation shorts | Position shorts |
|---|---:|---:|
| 0 | 4 | 1 |
| 2 | unknown | 4 |
| 4 | unknown | 3 |
| 5 | 2 | unknown |
| 6 | 2 | 3 |
| 7 | 2 | unknown |
| 8 | 0 | 0 |
| 9 | 0 | unknown |
| A | 0 | 0 |
| B | 0 | unknown |

The source labels rotation type 0 quaternion, 5–7 single-axis interpolation, 8–B reset variants. Position 2 and 6 consume data despite older tool comments/implementations missing them. The low nibble's semantics are not established. A list ends at frame index equal to frameCount; the terminal record may carry values. Rotation expects low nibble 8 there; position subtracts 2 from high nibble before sizing terminal data. For the position terminal, stored high nibbles 2, 4, 6, 8, A, C therefore consume 1, 4, 3, 3, 0, 0 shorts respectively in this reader; these are terminal-only interpretations, not additional ordinary key types. Writer synthesizes 0x88 rotation and 0xA0 position zero-data terminals, or reuses original type and raw values. Unknown type must be treated as unresolved width, not silently skipped; the source reader's warning-and-continue can desynchronize.

Frame index is a byte; the supplied writer refuses counts above 255, while header count itself is a ushort. This limits the writer, not a proof of how every native long animation is stored. No assertion that runtime motion clock is an integer byte; preserve the independently established fractional native clock.

### Encoded values: independent arithmetic check

The source decoder and NomValueCodec describe the same custom sign/exponent/mantissa conversion, which is **not IEEE half precision**. Interpret the 16 input bits as both signed short s and unsigned u. Shift u left 13, extract exponent bits with 0x0F800000 and fraction bits with 0x007FE000. Exponent field zero maps to float zero. Otherwise add 0x37800000 (position) or 0x30000000 (rotation) to the exponent field, combine with the fraction, interpret resulting bits as float32 and apply the sign of s. Do not decode magnitude from abs(s); the negative bit patterns retain two's-complement bits in the exponent and mantissa.

Re-evaluated that arithmetic using explicit little-endian float32 bit reinterpretation for **all 65,536 possible patterns in each mode**:

| Mode | Distinct float values | Encodings of zero | Min/max |
|---|---:|---:|---|
| Position | 63,489 | 2,048 | ±65,504 |
| Rotation | 63,489 | 2,048 | ±1.9990234375 |

Position input +1024 -> 0.000030517578125; -1024 -> -32768. Rotation +1024 -> 9.313225746154785e-10; -1024 -> -1. These examples make the sign asymmetry explicit. Float equality after decode/encode cannot establish bit-preservation because 2,048 codes collapse to zero. Preserve raw short values for unchanged keys. The source writer builds a nearest-value table rather than analytically inverting this encoding. This pass reproduced the decoder arithmetic only; it did not run the C# codec, compare native instructions, or decode an original NOM.

`NomFileSerializer.cs` copies unknown header bytes from a template, rewrites frame count/rate, rebuilds four offset tables and appends the lists in table order. It prefers raw shorts when their count matches, otherwise encodes available float values and fills missing values with zero. The claim of unconditional byte-identical reserialization is not established: rebuilt list order, aliasing, original padding and unparsed trailing bytes may differ. Require actual corpus byte roundtrips; retain original bytes for unchanged assets. Existing raw values also take precedence over edited floats unless explicitly invalidated. Do not treat this as a native animation reimplementation. The serializer validates exactly 28 slots per table and frameCount <=255, but does not reject nonterminal frame indices above frameCount, out-of-order keys, or repeated terminal keys. It gathers the last key whose frame equals the current frameCount and writes it at the end. The 257-record reader guard can discard a list on exhaustion; it is not evidence of an engine animation limit. Preserve original terminator identity, track offsets, frame ordering and data even where the editor accepts a projected representation.

## Indexed acquisition

The source filename index contains 2,682 paths ending .nom across 7 outer IDs; exact partsinfo.xnr/snr/unr occurs 4 times across 4 IDs (case-insensitive leaf counts, not distinct data). Example animation archive `031f0e89486c75f751353f4d82238530` has xf_PlyMotActDat_01_DK_SWORD_M.nb_ext/pm01M_pl_nm_sw_act0_a1.nom and a2.nom. Matching-looking second cohort `2934a6c858c48e2015450ff2fed2a275` also has those names; no revision identity inferred. Partsinfo.xnr candidates: `44ea783672980671cefa5aabe6b051c4`, `6f98632e353c73917956e3a63432b640`, `c350fa9e8747437372770fde752308a5`, `f074667965d06244f65a4225e0ab5d84`. Exact np_xxx_900_mh.xnj occurs in `5c2a9f55f6c5267f1307fc13c1734b28` as ob_000_mh_0.nbl_ext/np_xxx_900_mh.xnj.

Acquire matched skeleton/name/motion and part resources before joining IDs or inferring animation timing. The [Photon Art resource reference](ITEM-RESOURCE-LAYOUTS.md#photon-arts-and-projectile-data) and [authored blur resource leads](../../docs/research/particle-lighting-and-velocity.md#authored-photon-art-blur-acquisition-and-history-boundaries) complement these references. No runtime policy changes.


### Coherent player motion and character-creation filename sets

The recovered [AOTI identity manifest](../../docs/research/archive-aoti-resource-identities.tsv) resolves the previously anonymous acquisition IDs: the 1,129-path motion archive is xf_PlyMotActDat.afs, the 154-name eb1cbb9815e67599d2498577cb5361d0 cohort is ga_PlyCommon.nbl, the 531-path c350fa9e8747437372770fde752308a5 cohort is ga_tbl.nbl, and the 110-name f074667965d06244f65a4225e0ab5d84 cohort is ga_PlyMakeCommon.nbl. The 26 room animations belong to su_PlyExtMyRoom.nbl; the 279 NPC directories are in xf_obj_npc.afs. Names and IDs are independently joined from the recovered manifest, and corresponding member-path counts have been checked in the supplied index. The larger comparison cohorts remain unassigned revisions; do not label them base PSU or another release solely from the differing filename sets.

The [expanded gameplay index verifier](verify_gameplay_index.py) checks the pinned 650,082-path index rather than inferring archive roles from one example filename. All seven outer IDs with NOM paths are accounted for (2,682 paths total):

| Outer ID | Paths and related resources |
|---|---|
| 031f0e89486c75f751353f4d82238530 | 1,207 action NOM paths, 59 containing directories |
| 2934a6c858c48e2015450ff2fed2a275 | 1,129 action NOM paths, identical 59 directories |
| bec5993e92a6ab228272464acf0b60d1 | 154 total filenames, including 80 NOM and 62 MotTbl_ tables |
| eb1cbb9815e67599d2498577cb5361d0 | Same 154 filenames |
| 6f98632e353c73917956e3a63432b640 | 532 total paths, contains the same 154 player filenames |
| c350fa9e8747437372770fde752308a5 | 531 total paths, same 154 player filenames |
| 4259e94eed727de0a84956479153b987 | 26 NOM, plus MotTbl_pemr00_COMMON_M.xnr and _W.xnr |

The smaller action archive is a strict case-sensitive filename subset of the larger. All 78 additional paths are in numbered directory families 01..13 and 51: counts respectively 8,12,6,2,4,6,4,2,8,8,4,2,8,4. Other action directory families have identical path sets between these two IDs. Examples of additional files are pm01M_pl_nm_sw_pa_flame.nom and pm03M_pl_nm_sw_act6_b.nom (sword group), pm02M_pl_nm_kn_pa_air_b.nom (knuckle group), and corresponding W variants. No equality of the common file payloads or association with a particular retail revision follows from this subset.

The 154-file common intersection contains body.xna, PlyLevelParamData.xnr, 62 MotTbl_ records and 80 NOM paths, plus LOD wait/walk .xnm, model/name pairs pl_mua_la_000 and pl_wua_la_000, and pl_xxx_shadow000 model/name/texture-list/texture resources. These supply concrete acquisition names for motion-table binding, level-stat composition, base skeleton and LOD; do not apply EnemyMotTblFile's reader to player MotTbl_ files solely on prefix similarity. The source dispatcher distinguishes a letter immediately following MotTbl from an underscore. Matching actual payloads are needed to resolve motion/animation IDs and the relation between body.xna and the 28 NOM slots.

Creation-specific outer IDs 44ea783672980671cefa5aabe6b051c4 (111 filenames) and f074667965d06244f65a4225e0ab5d84 (110) differ only by faceset.xnr, present in the first. The 111/110 sets are exact filename subsets of 6f98632e353c73917956e3a63432b640 / c350fa9e8747437372770fde752308a5 respectively. Both larger archives contain the 154-file common-player set. All four creation cohorts contain partsinfo.xnr, looks.xnr, figure_male.xnr, figure_female.xnr, selectable.xnr, PlyMakeCommon.xnt and features_female, features_male, features_male_2 pairs (.xnf/.xng). The 110-name creation set includes 38 eyebrow .bin names (19 per M/W group), 16 eyelash names (13 female, 3 male) and 32 eye-image names. These are source acquisition names for character assembly, facial features and selection rules, not decoded texture formats, selectable category IDs, body slider formulas or proven version equivalence. The separate pemr room-motion cohort supplies a concrete lead for sitting and room-object animation; see the [native room and creation topology](../../docs/research/archive-resource-creation-vehicle-room-topology.md).

### NPC model and parameter resource cohorts

Outer ID 5c2a9f55f6c5267f1307fc13c1734b28 has 4,446 indexed paths. Group by exact containing directory: all 279 directories with npc_param.xnr also have nbl_obj_npc_filelist.rel and at least one .xnj, .xna, .xnt, .xvr resource; 261 have at least one .xnm. The other 18 do not have an indexed local XNM, which is not proof that the actor has no animation. For example ob_000_mh_0.nbl_ext contains the np_xxx_900_mh skeleton/name/texture-list and body/face/hair/protec textures, six XNM members, npc_param.xnr and the NPC file list. This supplies a coherent acquisition set for the separate native NPC draw and object-parameter path. Do not assume NPC rigs equal player NOM skeletons or global filename equivalence. All counts describe indexed filename correspondence; actual NPC, player and creation payloads remain unverified.

### Character draw-resource parts and palette acquisition

The restored manifest identifies xf_PlyDrawResParts.afs as 86bc848e368c25256c86ec12229dcb6b. Its matching index entry has 11,043 member paths in 1,589 containing directories: 2,077 XNR, 6,907 BIN, and 2,059 REL. Every directory has all three extensions. Counts by outer directory's filename family:

| Family | f_ directories | m_ directories |
|---|---:|---:|
| hair | 342 | 348 |
| upper | 115 | 103 |
| lower | 115 | 103 |
| shoes | 115 | 103 |
| face | 33 | 91 |
| ear | 14 | 13 |
| bind | 57 | 37 |

The 94 bind directories contain multiple part families, not simply one part each. Match each member name stem before _res_NN.xnr to the stem of nbl_<stem>_filelist.rel in the **same directory**. This yields 2,059 distinct XNR stems and 2,059 file-list stems with exact set equality. There are 18 additional XNR members sharing these stems. For example f_bind_80100.nbl_ext contains six part stems (ear, face, hair, lower, shoes, upper), each with its _res_00.xnr, at least one corresponding BIN and a separate file list. These observations establish acquisition relationships, not the binary format or composition meaning of each resource. Keep the containing directory when resolving IDs, including repeated stems in different bind directories. No actual part member payloads are present in the supplied Track I archive.

The manifest also resolves ga_PlyMakeCommonPal.nbl (dbbd252b08c2ff7cc14d684ac0b4f236). Its 78 indexed BIN names cover 13 lexical families: seven each android_cam, eyebrows, eye_android_female/male, eye_mankind_female/male, hair, moustache, protector; six android_sub; and three each skin_android/female/male. This total agrees with the native 78-resource palette bank census in [CHARACTER-PALETTES.md](../aoti-offline/CHARACTER-PALETTES.md), but the 13 lexical families must not be substituted for the 12 native initialization groups or their order. Acquire this archive alongside ga_PlyMakeCommon and xf_PlyDrawResParts for native palette/parts joins. The index does not prove palette contents, raw BIN color format, part ID mappings, or race-selection constraints.


### Partner-model evolution and player LOD families

The named AOTI manifest and pinned Archive Explorer index establish 45 ss_pa archives, of which ss_pa_evolution.nbl contains exactly Evo_param.xnr and the remaining 44 are model/motion cohorts. Do not expand the pa filename prefix as Photon Art merely from its spelling; these archives contain model and named gesture resources, consistent with partner-model/evolution research. The original evolution parameter bytes and native progression rules are not decoded.

| Outer filename family ss_pa_xxx_..._00.nbl | Cohorts | Member paths | XNM paths |
|---|---:|---:|---:|
| 01_000..001 | 2 | 10 | 2 |
| 02_002..003 | 2 | 10 | 2 |
| 03_004..010 | 7 | 49 | 7 |
| 04_959,963,969..999 | 33 | 798 | 561 |
| Total | 44 | 867 | 572 |

Each has exactly one XNA/XNJ/XNT model/name/texture-list set, plus XVRs and XNM. All but 03_010 use pa_xxx_<family>_<id>_00 as the model stem; 03_010 omits the final _00. The first three groups have only pa_mot01_wai_<family>_<id>.xnm. All 33 group-04 cohorts have 17 numbered motion names, with common labels wai, ready, ama, an1, an2, ask, bow, cry, exp, nod, per, reg, sal, suc, sur, tea, rtn. Exception: 04_974 has pa_mot17_tea_04_974.xnm rather than the expected rtn suffix. Preserve actual authored names; the ordinal 17 filename mismatch is not proof that the two animations are equal or that the game corrects the label. No mapping between the numbered model families, APC pNN IDs, actual evolution requirements or native motion selector has been verified.

xf_playerlod_01/02/03.nbl each have ten member names, with nine exactly shared names (Idle.xnm, Walk.xnm, lo_model_c2l.xnj/.xnt, lo_model_c2r.xnj, lo_model_e2l/e2r.xnj and pl_mua_la_002/pl_wua_la_002.xnj); the tenth differs only in lo_model_c_01/02/03.xvr. The named xf_playerlod_online.nbl has 12 members and shares only Idle.xnm and Walk.xnm with those nine names. Its remaining members include LodManModel_F, LodWomanModel_G and lo_model_c3/e3 families. These are acquisition distinctions, not verified distance thresholds, platform mode selection or binary equivalence. Keep LOD and full-character resource paths separate. The [named actor verifier](verify_named_actor_index.py) checks all 44 model cohorts, the evolution member and four LOD filename sets.
