# Original asset corpus validation

Refs #44/#149/#170/#2/#3/#82. Owner-supplied psu_trackI_work.zip SHA-256 7f61b34420f0725fd75ba46736edc63714d1dcd81bc40cff3fae7d07b1be1ca7; decompiled.zip SHA-256 bb27fc9e2ac8e900a9699afc1732d921d88e14ed49b2a0970ee88270b81303a5. These are actual original resource payloads, not the Archive Explorer filename index. Use original filenames. No asset bytes or third-party tool source committed.

## Extraction receipt

Read-only local Python extraction using the previously established LE NMLL Blowfish/PRS algorithm and version-2 group headers, extended to multiple member types, pointer table bounds, TMLL groups and nested AFS tables. All 10 direct NBLs extracted (481 members); xf_ypdEvent.afs contains 49 inner AFS containers, each with one NMLL entry (not 49 direct NBL entries). All 49 nested NBLs extracted (1075 members). Total 59 NBL containers, 1556 member payloads. No native game/tool execution. Decryption and decompression checked exact expected size and PRS termination for compressed groups; checked payload and pointer-list ranges. This is a scoped extraction receipt, not general malformed-archive support or repacking validation.

| Archive | Extracted members | YPD0 payloads |
|---|---:|---:|
| ga_fogbank.nbl | 1 | 0 |
| ga_Glare.nbl | 2 | 0 |
| ga_lensflare.nbl | 3 | 0 |
| ga_ParticleCommonGa.nbl | 37 | 8 |
| ga_shader.nbl | 49 | 0 |
| ga_Text_AE.nbl | 16 | 0 |
| ga_Text_J.nbl | 16 | 0 |
| ga_ypdEvent.nbl | 1 | 0 |
| su_ParticleCommonSu.nbl | 341 | 113 |
| xa_moreyokoku09.nbl | 15 | 2 |
| xf_ypdEvent.afs (nested) | 1075 | 49 |

ga_ypdEvent.nbl contains 1280-byte ypdEvent.xnr (NXR magic), with terminal DWORDs 49 and 370h at 4F8h/4FCh. The table has now been independently joined to all 49 AFS entries; see below.

### Verified nested AFS structure

Fresh read-only examination of the owner-supplied xf_ypdEvent.afs (SHA-256 cd88506d2eee1105a12f6d9a02d1a508b65acf4b49ba823cc2dd087368d3c1f6, 13,221,888 bytes). Standard AFS magic, 49 outer entries. Every outer entry begins AFS magic; every inner archive declares exactly one entry, all NMLL. The total size of the 49 NMLL payloads is 13,015,040 bytes, including their own container structure. Both levels use the LE count at +4, offset/size pairs at +8, followed by the metadata offset/size pair. Outer metadata at 13,217,792 is 2,352 bytes (49 × 48). Every inner metadata extent is also in bounds and exactly 48 bytes. All 98 member offsets are 0x800-aligned relative to their own container, all member extents end before metadata; outer entries do not overlap and inter-entry padding is zero. No assumption of absolute offsets in the inner archives.

Metadata first 32 bytes decode as NUL-terminated Shift-JIS names. The outer and inner name multisets are both OnBoss:22, o:10, P:6, PC:6, LastBo:5. Names are not unique; preserve ordinal identity rather than keying a dictionary solely by filename. The last metadata DWORD equals the declared member size for only one outer entry and none of the inner entries. Do not use it as the payload length. The offset/size table is authoritative for this corpus. These short labels have no established game-event meaning; the exact ordinal join below instead uses the unique YPD member names. This is structural AFS validation, not a new decompression or runtime test.

### Verified event lookup and nested resource association

Fresh extraction from ga_ypdEvent.nbl (SHA-256 b524e7de9efd4e351342bed8971af24cd2c16c8cfdd5374a65c0ed05f2d41df6) and all 49 original nested NMLL containers. Extracted ypdEvent.xnr SHA-256 48942dacc41cced3c4dedbce2d66185d7268dd779b21fa093c5dc416b08630ae, 0x500 bytes, member base zero, NXR magic. The +4 declared chunk length and +8 root offset are both 0x4F8 in this member. The root is 49 (count), 0x370 (entry pointer). The entry table occupies exactly 49 * 8 = 0x188 bytes, ending at the root. Row layout: DWORD name pointer, DWORD unknown (all 1). The name pool begins at +0x10, with unique NUL-terminated ASCII names, 4-byte aligned. The relocation list contains 50 entries: each row's first DWORD and the root pointer at +0x4FC, not the second row word. This is one observed format revision, not a claim that other versions use identical layout.

**49/49 ordinal matches:** each table row i names the sole YPD0 member of inner NMLL in outer AFS entry i (same basename, excluding .dat). Checked nested AFS count=1, NMLL signature and full extraction for every ordinal; no duplicate event names or ambiguous matches. Examples:

| Zero-based index | Name | Inner NMLL member count |
|---:|---|---:|
| 0 | off_ev02b07 | 38 |
| 6 | DulkFakis_f1_death_to_ed | 22 |
| 7 | DulkFakis_f1_death_to_f2 | 54 |
| 11 | on_DiLagan_death | 20 |
| 12 | on_DiLagan_start | 37 |
| 23 | on_g_colony_fall | 30 |
| 24 | on_g_colony_sep | 25 |
| 29 | on_DarkFals2_Op | 36 |
| 33 | on_MotherBrain_Op | 21 |
| 39 | ev13_omake | 12 |
| 48 | ev22_omake | 12 |

Rows 0–5 are off_ev names, 6–10 DulkFakis, 11–38 on_ names, 39–48 ev13 through ev22 omake. These are authored names, not proof of the actual quest trigger, mode of activation or event timing. Neither the meaning of the constant 1 nor the native lookup's argument contract was independently traced. Keep ordinal, full name and containing archive as distinct resource keys; do not key by the nonunique AFS metadata labels.

### Original fog, glare and lens-flare resources

See [original authored screen-effect parameters](ORIGINAL-SCREEN-EFFECT-RESOURCES.md) for independently extracted record layouts, actual glare directions and spacing, atlas dimensions and lens-flare element ranges. They are PC resource evidence, distinct from Xbox 360 executable defaults.

### Whole-corpus relocation validation

The same 59 original NBLs (1556 members) contain 883 members with relocation lists, totaling 15,049 relocation entries. Fresh verification of both the relocation *location* and stored *target*: subtract the member's group-relative base from the relocation-list entry to locate the DWORD, then subtract that same base from the DWORD's value to obtain a member-relative target. The member-relative chunk root at +8 is a different domain. Every listed location is DWORD-aligned and within its member; each list is strictly ascending without duplicates. All 15,049 target values are nonzero and resolve strictly inside the member (no start/end, self or out-of-member target). However, **2,161 target offsets are not DWORD-aligned**. Pointer locations are aligned, pointed-to data need not be (e.g. packed strings). Do not reject valid strings or round pointers to alignment. This establishes a structural invariant for this exact corpus, not a rule for all versions or permission to discard unknown relocation records.

| Member suffix | Relocation-bearing members | Entries |
|---|---:|---:|
| .xnj | 185 | 3625 |
| .xna | 149 | 3058 |
| .xnt | 299 | 1117 |
| .xnm | 153 | 6555 |
| .xnv | 19 | 103 |
| .xnd | 72 | 492 |
| .xni | 2 | 14 |
| .xnr | 3 | 53 |
| .rel | 1 | 32 |

The [text and relocation verifier](verify_original_text_and_relocations.py) checks these aggregate invariants on the pinned ZIP. It uses the existing corpus extractor, with an optional member-base return that does not change the previous caller interface. Both the original YPD verifier and new text/relocation verifier passed locally; see the text section for reproduction.

## YPD payload validation

All 172 YPD0 payloads are byte-distinct. Parse with version-sensitive header (version >=27 extra DWORD, >=20 timing DWORD), two counted n+1 relative-offset string tables, two counted typed/length-prefixed collections, then count and 64-byte cue records. Every resource reaches exact payload end; no leftover bytes or guessed padding. Versions 23:1, 27:19, 30:2, 31:37, 32:113; all 172 timing bases 300. ef_th_fire_tame.dat version 23 lacks the newer extra DWORD, proving the distinction matters in actual supplied assets.

First collection: 462 type-0 (each exactly 12+16*sequence_count bytes), 184 type-1. Second collection:
- type 0: 689; every descriptor exactly 184+124*modifier_count bytes with count at +9Ch.
- type 1: 199; type -2: 89.
- TYPDParam types: -3 Light 37; -4 Text 41; -6 ADXStreamSound 64; -11 Thunder 4; -12 PlayInfo 15; -13 Blur 11; -14 ScreenFog 75; -15 DepthOfField 14; -19 Lensflare 3; -20 AmbientLight 19.
- Other factory types absent in this supplied sample, not unsupported.
- Total 1667 final 64-byte cues.

Modifier frequencies by IDs 0..14: 1672,14,129,121,20,275,69,3,2,666,115,32,19,0,370. All observed modifiers are in recovered 0..14 domain. Type 13 absent in this sample. Emitter geometry field +18h distribution: 0=616, 1=63, 3=10. 45 descriptors have trail duration +38h >.001. Ordinary modeled capacities from descriptor +14/+8C/+90 and flag 4000h reach 700 (on_g_colony_sep.dat), whereas common archives alone reach 100 (ef_pl_state_ch_ice_end.dat). Sum of modeled capacities across all 689 descriptors 18012, NOT simultaneous live particles. Python model operates on unpacked float32 values using host double arithmetic, not exact x87 evaluation or runtime allocation; near integer boundaries can round differently. No capacity expansion justified by this census alone.

### Cue and atlas association checks (fresh complete corpus)

Fresh extraction and parsing of all 172 YPD0 payloads, all 59 NBL containers, including the 49 event resources. Header version handling, both relative-offset string tables (initial offset zero, nondecreasing), both typed collections and 64-byte cue table reach exact member length. No native execution. The following joins are structural checks of the actual authored data, not a complete event runtime decoder.

- All 1667 final cue records: words +00 and +04 are nonnegative multiples of 64 and within the same resource's cue-array byte extent (including zero). This supports the external reader's link-offset interpretation, not two group-2 element indices. Zero's sentinel/root semantics remain to be traced.
- Cue signed DWORD +08: 215 values -1; all other 1452 values index an existing second-collection record. Cue signed DWORD +0C: 1183 values -1; all other 484 index the first string table (external references). No out-of-range positive values in these two fields. The interpretation as a particular attached bone or model ID still requires native consumer tracing.
- Integer +10/+14 (source labels start/end): all 1667 pairs satisfy 0 <= start <= end, 139 equal. Maximum start 59240, end 59640. Every timing-base field is 300; do not assume seconds or milliseconds solely from the stored integers. Native static timing conversion in [YPD resource layout](YPD-RESOURCE-LAYOUT.md) supplies separate evidence.
- All 462 first-collection type-0 descriptors have a valid nonnegative index into the second string table. Each resolves by filename: 344 to an XVR in its containing NBL, 118 to a matching name elsewhere in the supplied corpus, with exactly one dimension pair per nonlocal name. Nonlocal resolution is an independent metadata association, not proof of native archive search order or actual loaded texture identity. Dimensions are read from the separate XVR header's +0x1C/+0x1E, not from the raster bytes. No unknown or dimension-ambiguous nonlocal name in this sample.
- 260 descriptors have no sequence; 92 have one, 28 two, 66 three, 16 four (410 sequence records total). Using the native [atlas grid rule](YPD-ATLAS-TRAILS.md), floor(W/cell)*floor(H/cell), 456 descriptors produce positive grids. Six descriptors have zero cells: five use eff_grass.xvr (16x16, cell 32, no sequence), one uses eff_en_tdragonbreath_light.xvr (32x32, cell 64, one sequence). The latter occurs in event[12] on_DiLagan_start.dat, has range [0,0] and control 1. Thus **409/410 sequence ranges** satisfy 0 <= first <= last < cell count, not 410/410. The native constructor's positive-row/column gate is important; do not allocate or index a fictitious grid, force cell size, or reinterpret this authored asset as proof of a live crash. The other zero-grid instances occur in eff_en_ap_wood.dat, on_DiLagan_death.dat, on_Onmagoug_death.dat, on_Ep2_Doragon_start.dat and on_Ep2_Doragon_death.dat.

Most frequent dimension/cell combinations across both local and same-name nonlocal associations: 256x256/32 (102), 32x32/32 (98), 64x64/64 (77), 64x64/32 (57), 256x256/256 (52), 256x256/64 (33), 128x128/128 (24). The remaining 19 are nine 128x128/32, five 16x16/32, two 256x256/128 and one each 16x16/16, 32x32/64 and 128x128/64. Preserve the native grid/fallback branches rather than treating every descriptor as an animation sequence. No actual UV, texel sampling, interpolation or GPU validation in this check.

### Cue graph and resource dependency closure

Fresh independent traversal of the same 172 original payloads. All nonzero cue link offsets point strictly forward in the resource: +00 has 556 nonzero links and 1111 zero; +04 has 939 nonzero links and 728 zero. Exactly 1495 distinct non-root nodes have one incoming link each; every resource has one root (index zero), all nodes are reachable, no backward/self links and no multiple parents. Under the observed zero-as-null interpretation these are 172 rooted binary trees, not arbitrary cyclic graphs. The original record ordering is significant. This does not establish which edge is the native child/sibling operation, inherited time/transform, or evaluation order: 156/556 +00 edges and 331/939 +04 edges have target time intervals not contained within source intervals. Do not assume both edges imply hierarchical time containment. Preserve both links separately.

All 1260 second-collection records are referenced by at least one cue; 1452 cue selectors are nonnegative and 215 are -1. Per-type counts, including repeated references to one record:

| Signed type | Payload bytes | Records | Referencing cues |
|---:|---:|---:|---:|
| 0 | 184 + 124 * modifiers | 689 | 844 |
| 1 | 12 | 199 | 222 |
| -2 | 4 | 89 | 92 |
| -3 | 52 | 37 | 37 |
| -4 | 20 | 41 | 41 |
| -6 | 28 | 64 | 64 |
| -11 | 152 | 4 | 4 |
| -12 | 4 | 15 | 15 |
| -13 | 4 | 11 | 11 |
| -14 | 196 | 75 | 86 |
| -15 | 20 | 14 | 14 |
| -19 | 1184 | 3 | 3 |
| -20 | 12 | 19 | 19 |

These lengths are observed serialized payload sizes excluding the signed type and byte-length words, not runtime class sizes. No inference for absent factory types. Extra header DWORD for versions 27/30/31/32 is zero in all 171 records with that field (version 23 omits it). Cue trailing DWORDs +30/+34/+38/+3C: observed +30 values 0:1312, 128:179, 2:122, 4:54; +34 values 0:1649, 60:1, 100:2, 150:4, 500:5, 1000:6; +38 values 0:1663, 1:4; +3C all zero. No semantic names assigned.

The external EffectFile.cs reader labels first-collection type 1 as model references. The actual 184 records validate its three signed DWORD header (model filename index, core count, motion count) and length 12+4*(core count+motion count). Across all records: 184 XNJ references, 240 core refs (147 XNA, 73 XNT, 20 XNV), 155 XNM refs, no -1 slots in this sample. All **579/579** filename indices are valid in the second string table and resolve to same-name local NBL members; duplicate references are counted separately. The 199 second-collection type 1 records' first DWORDs all select first-collection type 1 entries. Its other two DWORDs remain unclassified. For type 0, interpreting its first DWORD unconditionally as a first-collection index fails: 664 in-range (307 type 0, 357 type 1), 25 outside range (24 equal to collection count and one greater). Preserve original value and native factory branch; do not clamp it into the table or label those resources malformed based on this tentative interpretation.

All 89 type -2 payloads are a valid second-string-table index (72 XND and 17 XNV), all resolve locally; this supports a resource selector but does not identify the native playback method. All 64 type -6 (TYPDParamADXStreamSound) records have a second signed DWORD at +4 indexing the **first** string table to an ADX filename (52 distinct case-insensitive names). No such ADX payload occurs in any of these 59 supplied NBLs, so no native sound ID/loop/playback claim. The second string table at that same numerical index instead names XNJ/XVR/XNM/XNA/XND in this sample; use the correct reference domain. Type -6 other words: +0 in {0,4}, +8 in {0,1}, +C..+18 zero in all 64. Native event consumer and timing need independent verification.

The 75 type -14 screen-fog payloads are 196 bytes, consisting of two 96-byte spans separated by a DWORD at +0x60 (0 in 58, 1 in 17). In 53/75 the two spans are byte-identical. The two spans are each consistent in length with a pair of 48-byte native layer records; the observed marker and layout alone do not prove interpolation semantics or a complete native mapping. This is not the 100-byte SF00 runtime parameter block or 28-byte FogBank.rel record. All three type -19 lens-flare payloads are byte-identical (but their enclosing effects/cues differ); no interpretation of the 1184-byte internal layout inferred from that equality. Keep authored and runtime structures distinct.

### Attachment-name and other authored event-control evidence

Further read-only comparison of all 172 resources with the actual local NXNN name tables: 484 nonnegative cue +0C selectors reference 91 distinct case-sensitive first-table strings. 326 of those 484 references match a node name in at least one XNA in the containing NBL, by case-insensitive name. The other 158 do not. This supports an attachment-name domain, but does not identify the specific owning model, native case-matching rule, external actor or fallback. A match in a local name set is not proof of native attachment; do not replace an unresolved selector with a local index. Some observed strings are ordinary names (Belly, Pelvis, Head, Spine1), others are non-bone-looking names (1/4, anim). Preserve names and their original per-resource identity.

The external EffectFile.cs reader's typed-record descriptions were checked against the actual records. The source reader itself assumes timing marker 300 at byte +0C and therefore does not accommodate the version-23 example where the timing field is at +08. Its interpreted field names remain provisional.

- **Text (-4):** all 41 five-DWORD records are exactly (0, -1, 0, 0, -1). They occur in event ordinals 0 through 38, with two records rather than one at 11 and 28. The external reader's possible filename selector at +04 is -1 in every record. No concrete text filename or subtitle string association is established by these records; do not claim to have decoded authored subtitle selection or identify the task as TSubTitle.
- **PlayInfo (-12):** all 15 four-byte payloads contain DWORD 1. No further mode semantics established.
- **Blur (-13):** all 11 payloads are a single finite float, rounded authored values 0.31 (3), 0.49 (3), 0.58 (3), 0.43 (1), 0.69 (1). The original source formats this word as float. It is a useful corpus for comparing the native blur override path, not proof that the float is opacity or mode by itself.
- **Light (-3):** all 37 payloads 52 bytes. First five DWORDs interpreted by the source as integer-like; +0 is 0 or 4, +4 is -1 in 35 cases and 50/22 in the remaining DulkFakis event records (both out of the local first string-table domain), +8 and +0x10 zero, +0x0C 0 or 1. All +0x14 floats exactly 100; remaining seven float words have varying values. Do not blindly resolve the second word using the text/audio filename rule.
- **Thunder (-11):** all four payloads 152 bytes, from eff_it_mac_bullet_normal, ef_pl_state_un_electric, ef_th_kaminari_launch and ef_it_photon_eraser. First signed DWORD 49,55,36,49 respectively is outside both the resource filename table and first collection in each. Next five DWORDs contain small nonnegative integers or -1; not uniformly valid first-table attachment indices either. Retain these control words rather than interpreting them as generic resource pointers.
- **AmbientLight (-20):** 19 payloads of three finite floats, seven distinct triplets in the corpus, all components in [0,1]; consistent with the source's RGB interpretation, not proof of the native lighting space or evaluation.

These are actual stored record values. No claim that the game activates every control, that its flags share a common domain, or that the stored float values match current GPU state. Related native owner evidence: [subtitle](../aoti-offline/SUBTITLE.md), [camera and media tasks](../../docs/research/archive-camera-media-effect-topology.md), [screen effects](../../graphics/research/xbox360-screen-effects/README.md).

### Authored YPD depth-of-field and lens-flare controls

All 14 second-collection records of signed type -15 have exactly 20 bytes and each has exactly one referencing cue (+08 selector). This directly confirms authored positive pass counts in the supplied PC event assets, not merely dormant executable support. Interpreted against the independently traced [PC DoF parameter block](../../graphics/research/xbox360-screen-effects/pc-dof/README.md), all fields match five-word float/float/i32/float/float layout. Rounded decimal values below describe the original float32 fields.

| Resources | Records per resource | Threshold, step, count, displacement, alpha |
|---|---:|---|
| off_ev02b07.dat, off_ev07b08.dat, off_ev09b10.dat (event[0..2]) | 3 | (-100,10,2,1,0.2); (-100,10,3,0.7,0.15); (-100,10,3,1,0.15) |
| off_ev02b14.dat, off_ev07b14.dat, off_ev09b14.dat (event[3..5]) | 1 | (-100,10,2,0.5,0.2) |
| on_DiLagan_death.dat, on_Ep2_Doragon_death.dat (event[11], [28]) | 1 | (-200,-50,2,1,0.5) |

The corresponding cue start word is 0 in all 14, end words 1500/300/1200 for the three repeated parameter sets; 2090/2000/2100 for events 3..5; 3200 for each dragon death. These values are authored cue fields, not measured durations. The existing PC quality arithmetic truncates requested count * quality; at 0.33 both 2 and 3 yield zero, at 0.66 both yield one, at 1.0 the count remains 2 or 3. Therefore every one of these observed positive-count records would be suppressed by the original low-quality gate **if** selected and evaluated at Q=0.33. This does not establish the active quality setting, actual native event activation, scene target selection or GPU output. It is a concrete original-asset test case for Track C rather than a reason to force an effect globally.

All three -19 lens-flare records are 1184 bytes, one per event[3..5], each exactly one referencing cue with matching start/end words to the DoF cue in that event. These longer YPD blocks must not be confused with the separate 36-byte sprite record or root descriptor in [original lens-flare resources](ORIGINAL-SCREEN-EFFECT-RESOURCES.md#lensflareparamxnr-and-its-texture-binding). Their internal field mapping, interpolation and native activation remain unresolved.

## Original NN model, motion and texture corpus

The [follow-up NN resource corpus](ORIGINAL-NN-RESOURCE-CORPUS.md) walks all 883 NXIF-bearing members, 946 chunks, 185 model node arrays, 235 motion roots (6855 submotions, 214967 keys), 299 texture lists and 420 actual XVRs. All 147 named-node/model associations are in bounds, but eight of 155 explicit XNM/model associations include selectors beyond their referenced model's node count. Preserve the original channel values. Camera/light members can contain two chunks, and actual authored motion roots all report 30 fps. Runtime clocks, interpolation, channel semantics, original player NOM and collision remain distinct gaps.

## Text payload validation

Each of 32 core text members has length DWORD exactly equal to member length, first outer pointer 8 (one outer group), contiguous three-level relative pointer tables, valid aligned sorted pointer values and bounded NUL-terminated 16-bit entries. Checked all entry boundaries and only zero padding following each terminator; parameters consumed with previously recovered 7-command lengths. Both languages have 253 second-level groups. English 5516 entries, Japanese 5508. Two group-count differences: DungeonLobbyText group 7 (zero-based) AE 71 vs J 64; WindowText group 7 AE 33 vs J 32. Thus never assume identical localization index cardinality across languages. No F480..F8FF token or E000..E07F private glyph token occurs in any of these 11024 entries. This is a real negative result for these archives only; mission/dialogue text still needed for embedded control/glyph usage and multi-outer-group layouts. Native lookup selecting first outer pointer is consistent with every supplied core resource. No full content dump or translations committed.

A second, independent structural reconstruction rebuilt all three pointer tables and each string's extent from the extracted records, including empty groups, empty string slots and original raw UTF-16LE units. **All 32 reconstructed files equal their original member bytes exactly**. All 11,024 string pointers are distinct, all entries have precisely one terminating zero word (no additional zero padding between strings), and the only sub-0x20 nonzero control observed is LF (0x000A). No CR, surrogate or private-use code units, and no literal angle-bracket hexadecimal sequences recognized by the external editor's token grammar, occur in these payloads. The corpus does not validate any native special-token decoding or multi-outer-group writer.

| Property | AE | J |
|---|---:|---:|
| Members | 16 | 16 |
| Second-level groups | 253 | 253 |
| String entries | 5516 | 5508 |
| Empty string entries | 1909 | 1903 |
| Nonterminating UTF-16 units | 81626 | 46012 |
| LF units | 1109 | 1020 |

Of the 251 equal-cardinality groups, 5412 corresponding slots compare by index: 1900 empty in both, four empty only in AE, three empty only in J. This does not establish translation equivalence; even equal group lengths do not authorize replacing text IDs with a dense nonempty list. Retain 3812 total empty slots. The two unequal-cardinality groups above were excluded from the per-index empty comparison. This evidence concerns shipped core text tables, not arbitrary dialogue payloads or the portable text format.

Reproduce with `python3 research/compatibility/verify_original_text_and_relocations.py /path/to/psu_trackI_work.zip` (same mpmath dependency as the YPD checker). Tested Git blobs: new verifier 35c928cf6cc29c0f36f8358c909b675936145556; modified YPD helper 1de31b4d2381e860642e3f477cf7e68785839bc2. Both match committed source. After the initial run with the locally reconstructed NblCipher/PRS helper, the entire committed tools/font_bake/extract_nbl.py was recovered and byte-compared (Git blob 66fa0bd7889eaecd6e0798529ff09df8c0caa790). Both corpus verifiers passed again using that exact helper; the new verifier also rejected the separate modernization handoff ZIP by identity. Independent earlier asset extraction using the supplied source constants agrees with the counts. The checker initially rejected empty groups; corrected to permit equal adjacent group pointers and reran successfully. No asset strings or proprietary payloads written to Git. See [serialized text reference](TEXT-RESOURCES.md#serialized-text-formats-and-editor-limitations) for the external reader and writer limitations.

## Original shader archive vs supplied assembly

ga_shader.nbl SHA-256 3622612db85b47a6a7ab18c9ad496bbe338a2a3cedf6244372c94dde62c3f959. 25 pixel shaders (all ps_2_0), 24 vertex shaders (all vs_1_1), all 49 contain CTAB comment. Full compiled member bytes, including CTAB, give 17 distinct PS and 21 distinct VS identities. Every filename has matching .msasm in decompiled.zip. Parsed bytecode to END using SM2 encoded instruction lengths and fixed VS1.1 instruction arities, skipped COMMENT blocks, normalized declaration opcodes and TEXLDP control bit, compared ordered instruction mnemonics and float32 literal bits. 49/49 ordered opcode sequences match; 89/89 DEF vectors (356 float32 words) match. Ignored trailing nonprinting bytes in three text listings (SceneC1T2.vso 01, SceneUserMatCallback.vso 01, VelocityPlayerBone.vso AD01), not instructions. No register operand equality or reassembly byte-for-byte proof claimed. ga_shader.xml is a Repomix text export, not a binary archive. Do not treat decomp.md/decomp2.md HLSL as ground truth over assembly/bytecode.

Identical full compiled PS sets:
- SceneNrm, SceneTex0, SceneTex1, SceneTex2.
- SceneC1T2_Desert, SceneC2T2.
- VelocityPlayerBone, VelocityPlayerRigid.
- ShadowPlayerBone, ShadowPlayerRigid.
- SceneC1T1, SceneC2T1Add, SceneT1.

Identical full compiled VS pairs: SceneC1T2/SceneUserMatCallback; GlareSecondStage/VelocityMap; SceneC1T1/SceneC2T1Add. These are actual compiled identities, unlike the earlier listing-text hashes. Use verified bytecode identities to deduplicate C's shader cache while preserving distinct material bindings. Runtime-created shaders still need capture identity comparison; no renderer changes or parity test.

## Boundary

All results above were produced by local read-only Python scripts on the actual owner uploads, not inferred from an index. The [pinned original YPD corpus verifier](verify_original_ypd_corpus.py) now reproduces the NMLL/TMLL and nested AFS extraction, event-name join, cue tree/selector counts and local model, type -2 and ADX-name reference checks using the repository's existing NblCipher/PRS helper (requires mpmath). Run python3 research/compatibility/verify_original_ypd_corpus.py /path/to/psu_trackI_work.zip. Local run passed on the supplied ZIP and was subsequently repeated using the entire byte-compared current helper (Git blob 66fa0bd7889eaecd6e0798529ff09df8c0caa790); see the text/relocation verification receipt below. Remaining atlas, effect-parameter and shader-specific comparisons used local exploratory scripts. This is a pinned-corpus verifier, not a generic importer or malformed-archive acceptance claim. No game files, archive contents, compiled shader bytes or extracted strings committed. No Windows/runtime performance or visual acceptance. Event-table to nested-archive correspondence is now verified above. Remaining: trace the native event-selection consumer and cue timing/clock conversion against the now-validated records; establish actual runtime texture resolution/UVs and zero-grid fallback, decode the YPD lens-flare control block, and extend the pinned-corpus checker to cover those additional details. The supplied core text archives did not contain the unknown controls, so further dialogue samples should use the actual mission archives named in filelist.txt.
