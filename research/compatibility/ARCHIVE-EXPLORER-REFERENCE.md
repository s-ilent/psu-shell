# Supplied PSU Archive Explorer reference

Owner supplied PSU-Archive-Explorer-main.zip, archive comment c01f86528e1ee86e363c612be27eec0e8e55d765, SHA-256 9edbb0c99614b920f7a37c9d79021233b953a9ee8ba9ca4e67dbee012fe0ff77. Source project identified by its README as Sammmy1036/PSU-Archive-Explorer, with PSULib/Tenora Works credited to Agrathejagged. Read-only source inspection and local index census; no build or execution of supplied application. No upstream source, full index, binaries or assets copied into this repository. No root project license found in supplied ZIP; third-party notices do not establish permission to import PSULib or application code. Use as research reference; resolve licensing separately if code reuse desired.

## Related serialized resource references

- [Mission resources](MISSION-RESOURCE-LAYOUTS.md): quest/file lists, menu table, placement and encounter graphs, script container and opcode operand widths.
- [Item resources](ITEM-RESOURCE-LAYOUTS.md): catalog/economy, weapon and equipment data, Photon Arts, drop records.
- [Character resources](CHARACTER-RESOURCE-LAYOUTS.md): parts/name/texture references, skeleton records and NOM track encoding.
- [UI resources](UI-RESOURCE-LAYOUTS.md): XNCP scene/cast layout, XNCF glyph maps, UI XNR limitations, RIPC.
- [Container, texture and media formats](CONTAINER-TEXTURE-MEDIA-LAYOUTS.md): AFS/MiniAFS/PACK, XVR/UVR/GIM, ADX/DAT/SFD.
- [UnityNN motion/collision reference](NN-MOTION-AND-COLLISION-LAYOUTS.md): external generic motion, collision records, stage-route reader and its limits.

These references cover source-level layouts, not independently verified native runtime objects. Acquire matched original payloads before treating parser semantics as authoritative.

The [original NN corpus](ORIGINAL-NN-RESOURCE-CORPUS.md) independently validates 185 NXOB, 149 NXNN, 299 NXTL and 235 motion chunks from the supplied Track I assets, plus 420 XVRs. Actual .xnv members carry NXMA material motion; .xnd and .xni can carry two chunks. Keep this payload evidence distinct from the following filename-index counts.

## Asset acquisition

Gzip JSON at PSU Archive Explorer/Forms/FileIndex/psu_file_index.gz (SHA-256 49f4dc9d76e05eb4c879a8eaf8792ff4b4edf79ff701db9ab16783f99f027254) maps 2472 outer archive identifiers to 650082 member paths, plus one loose record. Counts include duplicates across archives and nested paths, not unique binary assets. No provenance/version of each game payload established. Indexed names do not prove present installation contents.

| Indexed outer identifier | Members / relevance |
|---|---|
| 87e19534e724ac860eb9b0421c65bae0 | 16 core AE text members |
| 42e8b3e0a600f9b9c293a3944d3c3175 | 16 core J text members |
| cee627404e0b76d477f2f45814b45c1e | same 16 J names; exact version unknown |
| decbf5f58389044d6480b717097785a7 | 16 core F text members |
| b97149a272d0eaa774441d1e36f30aad | 16 core G text members |
| 59e2ce92df3bdc825532193c9eb705b6 | sega.bin, segafon.bin, sjis2uni.bin |
| 06a524c2a033a79511bc11c0df50159f | sole ypdEvent.xnr |
| 02320ca48f9c6420797c93ac085dee20 | 15 members, includes moreyokoku09_1.dat, moreyokoku09_2.dat, associated XNT/XVR and ypdCompileListTmp.xnt |
| 50562e7b37b57472ab5c80c4089a0010 | 11 members, includes en_xxx_1udkf.xnv and associated models/textures |
| d676f60b96e809c3169da19ffb5fee32 | 25 PSO, 24 VSO (VelocityPlayer.pso lacks same-stem VSO) |

The first four language suffix sets correspond exactly to native ordered 16-member tables; CT PlayerText/WindowText/QuestText not indexed. No direct inference of actual CT support. Japanese variants cannot be assigned original versus up3 by member names alone. No outer identifier derived by hashing the friendly name. 46059 XNV member paths across 1218 archives, 1102 obj_particle_info entries (all in XNV-containing archives), 49 ypdCompileListTmp.xnt paths in 30 archives, zero .ypd suffix paths. Three ypdEvent.xnr hits (also 6f98632e353c73917956e3a63432b640 and c350fa9e8747437372770fde752308a5). XNV and related DAT entries are acquisition candidates, not proof of YPD0 payload. The README explicitly says the separate approximately 500 MB string-content index is not included; no actual game string corpus in supplied ZIP.

## Independent YPD evidence

PSULib/FileClasses/General/EffectFile.cs SHA-256 bdefd076af04fd764533463f2bcd38015697d07bf2f86c4d3d3008161c59e65f: recognizes a fixed layout with DWORD at +Ch equal to 300, two counted ASCII string tables (n+1 offsets, successive differences), two typed length-prefixed collections and a final 16-DWORD/64-byte sequence-cue collection. Names first table external references, second filenames; cue fields include links, effect ID, start/end times, translation/rotation, and explicitly unknown integers. It describes type-zero first-collection texture lookup/cell size/count and 4-DWORD sequence entries; second-collection type-zero header 46 DWORDs and modifier count at DWORD 39 with 31 DWORDs per modifier. This independently agrees with the native 184-byte descriptor, 124-byte modifiers, +9Ch count, and 16-byte atlas sequences. Source comment saying 31 bytes is inconsistent with its actual DWORD-based indexing. Native parser is more general (version >=27 extra header DWORD and headerless path); the reference parser's fixed offset/sentinel is not an adequate general decoder. No direct new EffectFile dispatch found in supplied PsuFiles.cs; do not assume GUI currently exposes a working YPD editor. Actual original payloads were subsequently validated; see [ORIGINAL-ASSET-CORPUS.md](ORIGINAL-ASSET-CORPUS.md) for version-sensitive parsing and counts.

Source labels second collection -3..-20 as TYPDParam classes. Independently verified in the three local executables: TYPDSystem vtable +BCh points to factory 4B0020/4AFF90/4B31C0; index bounds 0..17, jump tables 4B0520/4B0490/4B36C0. At emitter factory +154h the three images share the byte sequence that computes -3-type and invokes virtual +BCh (exact verified bytes 8b4424288b0e8b1150b8fdffffff2bc75056ff92bc000000). Local objdump decoded each branch's allocation call and subsequent constructor call, then checked an actual MOV immediate vtable store and RTTI COL/type descriptor in the first 180 constructor bytes. 18/18 correspondences in each of the three supplied images (54/54). These are positive constructor identity receipts, not complete ctor/ABI/asset field verification.

| Type | RTTI suffix TYPDParam... | Offline constructor | Earlier online | PSUC |
|---:|---|---|---|---|
| -3 | Light | 4A9A00 | 4A9980 | 4ACB30 |
| -4 | Text | 4AD0D0 | 4AD030 | 4B0210 |
| -5 | Stream | 4ACA20 | 4AC990 | 4AFB70 |
| -6 | ADXStreamSound | 4A7060 | 4A6FF0 | 4AA180 |
| -7 | SE | 4AB910 | 4AB890 | 4AEA70 |
| -8 | Player | 4AA4C0 | 4AA440 | 4AD620 |
| -9 | SpotLight | 4AC3B0 | 4AC320 | 4AF500 |
| -10 | Script | 4AB760 | 4AB6E0 | 4AE8C0 |
| -11 | Thunder | 4AD610 | 4AD570 | 4B0770 |
| -12 | PlayInfo | 4AB040 | 4AAFC0 | 4AE1A0 |
| -13 | Blur | 4A7C90 | 4A7C20 | 4AADB0 |
| -14 | ScreenFog | 4AB0D0 | 4AB050 | 4AE230 |
| -15 | DepthOfField | 4A9520 | 4A9490 | 4AC650 |
| -16 | ShadowVolume | 4ABF60 | 4ABED0 | 4AF0B0 |
| -17 | Boid | 4A7D10 | 4A7C80 | 4AAE10 |
| -18 | AlphaTest | 4A7890 | 4A7800 | 4AA9B0 |
| -19 | Lensflare | 4A9580 | 4A9500 | 4AC6B0 |
| -20 | AmbientLight | 4A7C10 | 4A7BA0 | 4AAD30 |

These are second collection effect-object IDs, distinct from 0..14 modifier IDs inside an emitter. YPD therefore also schedules lighting, sound, text, script and screen-effect operations, not merely particle generation; exact action implementations and sequencing still to trace. Source's descriptions of type -2/1 are explicitly tentative. ObjectParticleInfoFile.cs independently parses 20-byte NXR records with index, two ASCII string pointers, float and int (last two unknown). Useful for mapping object references to effects when assets supplied.

## Text and sampler cross-check

TextFile.cs SHA-256 d2b40fded2ec216891c0cfc0f76708edb50bb4c56fcb585a4720556262f1f8e6. On-disk header first DWORD total length, then three levels of relative pointer tables, then NUL-terminated little-endian 16-bit text. The native indexed helper described in TEXT-RESOURCES.md takes the first outer table pointer at B+4 and indexes two subordinate levels; it does not enumerate every outer group. Rechecked identical 410-byte lookup/fixup hash aa27eba34a7e24a1d5c3cbadb8b67bf218f9dc7377194dd56ae9cf35e1a0cbaa across three game images. Native relocation traverses all three levels to first string offset to determine end of contiguous fixup region. Correct distinction: three on-disk levels, two lookup indices on this native entry. The supplied core text payloads have subsequently been validated in [ORIGINAL-ASSET-CORPUS.md](ORIGINAL-ASSET-CORPUS.md); multi-outer-group and dialogue control samples remain outside that corpus. Tool escapes private/control WORDs as little-endian hex, combines F701/F890 and F700/F703 parameters but omits special handling for F702/F705/F880. It also normalizes CR and LF to CRLF and treats broad >9FA5 and <FF00 region as escaped. Not a lossless raw stream model. Source writer increments first-level table pointer by 4 rather than by 4*group count; multi-outer-group files with a prior group count >1 risk wrong pointers. Static code observations, no C# roundtrip executed.

TextureFilterEnums.cs independently lists all nine min/mip presets and notes maximum anisotropy always 1, agreeing with native sampler work in #168. XncfFile.cs documents font character-to-subimage mapping, including wrapper, NXIF and nCFL chunks and 8-byte character/index entries; useful for A's bitmap UI fonts independently of sega.bin/segafon.bin. Treat its heuristics as source claims pending asset checks.


## Environment and object resource layouts

The original supplied PC [FogBank.rel extraction](ORIGINAL-SCREEN-EFFECT-RESOURCES.md#fogbankrel) has now independently confirmed the 32-entry, 28-byte record/relocation arrangement below. The same asset corpus also validates glare and lens-flare parameters; other environmental and object formats remain source-reader evidence.

Evidence: static review of the supplied snapshot at `c01f86528e1ee86e363c612be27eec0e8e55d765`, under `PSULib/FileClasses`. These are external parser layouts, not validated native C++ structures. Names assigned by the tool are provisional semantics. The readers below use little-endian DWORDs and floats; for these formats, the header DWORD at +8 is a member-relative root offset, whereas the nested pointer values are normalized by subtracting the member base. Null pointers must be tested before normalization where optional. Do not extrapolate to Xbox 360 or other versions without checking actual bytes and relocation metadata.

| Member / parser | Root and payload |
|---|---|
| `LndCommon.rel` / `Maps/LndCommonFile.cs` | Root has optional float pointer and optional sublist pointer. Sublist has three optional string pointers, interpreted as two XNT name fragments and an NBL name fragment (default "scene"). Float meaning unknown. |
| `LndEffect.rel` / `Maps/LndEffectFile.cs` | Seven pointers in root order: player light 1, player light 2, player ambient light, paired gradients, fog, sun, blur. Each light is 24 bytes: XYZ then RGB floats. Each gradient is 48 bytes: start/end heights, two RGBA colors, two multipliers. Fog is 28 bytes: near/far, initial intensity, ramp-up, RGB. Sun is 16 bytes: XYZ and unknown float. Blur is 20 bytes: start distance, unknown float, signed integer pixel count, distance, opacity. These are authoring-tool names, not proof of camera space, color space, units, or actual blur effect algorithm. |
| `LndEnemyLight.rel` / `Maps/LndEnemyLightFile.cs` | Root has three light pointers; same 24-byte layout as LndEffect, interpreted as two enemy lights and ambient light. Separate resource from player lights. |
| `FogBank.rel` / `General/FogBankFile.cs` | Reader derives entry count from (root offset - 0x10)/28, then reads that many pointers at root into the 28-byte fog records. Source author reports typically 32 entries. The count derivation assumes tightly packed records; verify it against actual members rather than hard-coding 32. |
| `obj_particle_info.xnr` / `Maps/ObjectParticleInfoFile.cs` | Root is list pointer then count. 20-byte entries: index, symbolic name pointer, filename pointer, unknown float, unknown integer. |
| `obj_param.xnr`, `npc_param.xnr` / `Maps/ObjectParamFile.cs` | Root is object count then table pointer; 8-byte table entries are object ID and definition pointer. Each definition is five optional pointers, detailed below. |

The five object-definition groups (offsets relative to the definition, not a native object):

- +0x00: count and array pointer, 8 opaque bytes per record. Do not interpret as two host-endian integers; the source explicitly leaves byte semantics unresolved.
- +0x04: one 36-byte hitbox record. DWORD shape, three floats, DWORD, float, three DWORDs. Source reports shape values 0–3, two normally zero words, final values 0/4/8; dimensions and shape meanings remain open.
- +0x08: count and array pointer, 48-byte animation records. Two groups of identifier, optional name pointer and three floats, followed by two unknown DWORDs. Tool labels names texture animation and bone animation.
- +0x0C: 12-byte event-binding header: particle list pointer, sound list pointer, byte particle count, byte sound count, unknown 16-bit value. Both list strides are 24 bytes. Particle row: effect-name pointer, event-name pointer, four unknown DWORDs. Sound row: sound ID, event-name pointer, unknown float, three unknown DWORDs. This is an authored event association, not a live emitter handle or voice token. It is a useful join between the object definition, symbolic name in obj_particle_info, YPD payload, and native sound/effect dispatch, but that join still requires confirmation on actual object assets and native consumers.
- +0x10: count and array pointer, 8-byte model rows (ID and optional pointer). Pointed record: filename pointer and unknown float. Source suggests often eight rows, not a universal limit.

Color component order follows `PSULib/Support/BinaryReaderExtensions.cs` (RGB/RGBA floats). `General/PsuFiles.cs` dispatches LndCommon and the object/NPC formats to their dedicated readers. No constructor call found for LndEffectFile, LndEnemyLightFile or FogBankFile in the supplied C# tree; their classes alone do not establish working editor integration.

### Indexed acquisition targets

Recounted case-insensitive leaf-name prefixes in the same gzip JSON index; counts are member paths, not distinct content.

| Leaf | Paths | Outer archives |
|---|---:|---:|
| LndCommon.rel | 1150 | 1150 |
| LndEffect.rel | 1149 | 1149 |
| LndEnemyLight.rel | 1013 | 1013 |
| FogBank.rel | 3 | 3 |
| obj_param.xnr | 1166 | 1166 |
| npc_param.xnr | 279 | 1 |
| obj_particle_info.xnr | 1102 | 1102 |

Outer index ID `00155ad761345a0eb8fc6460f1d04b0a` contains all three Lnd resources, obj_param and obj_particle_info. NPC parameters are nested under `5c2a9f55f6c5267f1307fc13c1734b28` (example `ob_000_mh_0.nbl_ext/npc_param.xnr`). FogBank.rel appears in `6f98632e353c73917956e3a63432b640`, `b7451dc956bab799e80f87faa2176bb0`, `c350fa9e8747437372770fde752308a5`. These are acquisition candidates only, not version identification or evidence of installed assets. The original Track I corpus already includes ga_fogbank.nbl; its extraction is recorded in [ORIGINAL-ASSET-CORPUS.md](ORIGINAL-ASSET-CORPUS.md), but the fog record semantics are not independently validated by that receipt.

For native topology and consumer boundaries, see [area and collision](../../docs/research/archive-area-terrain-collision-topology.md), [quest and actor resources](../../docs/research/archive-quest-actor-resource-topology.md), [YPD system](../aoti-offline/YPD-SYSTEM.md), and [audio topology](../aoti-offline/AUDIO-TOPOLOGY.md). No third-party code, asset bytes or full index copied. No runtime behavior asserted from parser names.


## Enemy action, damage-reaction and sound resource layouts

Recovered format-reference detail from the same supplied PSULib snapshot, `FileClasses/Enemies`. These are serialized records, not native task fields. All rows below describe the little-endian reader and its labels, not a newly verified engine ABI. Most roots use list pointer followed by count; nested pointer values are member-base adjusted. Do not use one generic root layout: EnemySoundEffect and ObjectParam have count first.

| File family / reader | Parsed structure |
|---|---|
| `MotTbl<enemy>.xnr` / EnemyMotTblFile | Root pointer/count, flat 24-byte rows: file identifier, start frame, end frame, animation speed, smoothing modifier (four floats), unknown signed short, repeat count (signed short). The tool's frame/speed names do not establish time units or interpolation semantics. |
| `ActData<enemy>.xnr` / ActDataFile | Root pointer/count; array of 8-byte action pointer/count pairs. Each action contains 0x88-byte entries, with two additional nested arrays. See offsets below. |
| `AtkDat<enemy>.xnr` / AtkDatFile | Root pointer/count; array of 8-byte attack pointer/count pairs, each referencing 28-byte rows: unknown index, two unknown floats, four DWORDs labelled technic type, element, number and level. No damage formula established. |
| `DamageData<enemy>.xnr` / DamageDataFile | Root pointer/count; array of 8-byte list pointer/count pairs. Each list contains 12-byte entries (damage type, angle-list pointer/count); each angle row is 16 bytes (two unknown DWORDs, action-list pointer/count), referencing a flat array of action IDs. This is a candidate damage-reaction selection graph, not a raw HP table. |
| `Se<enemy>.xnr` / EnemySoundEffectFile | Root count/pointer; 20-byte rows. Packed DWORD: low 16 bits file ID, high 16 bits sound index; followed by flags DWORD, effect ID DWORD, two unknown floats. Source explicitly cautions PSU and PSP2i differ. Not a live SNDF voice ID. |
| `EnemyLevelBaseParam.xnr` / EnemyLevelParamFile | Parser derives level count from (root offset - 0x10)/24. Root points to 24-byte level rows: signed 32-bit HP and ten signed 16-bit stats; remaining root words interpreted as unknown floats. Source claims offline/portable use only, not independently established. Check relocation convention and padding before generalizing count or field meanings. |

Selected ActData entry offsets relative to its 0x88-byte serialized row:

| Offset | Reader interpretation |
|---|---|
| +0x04 | Motion table ID |
| +0x0C, +0x10, +0x14 | Integer labelled vertical exaggeration, two motion floats |
| +0x34, +0x38, +0x3C | State selector, two float modifiers (source reports -1 disabled, 0/1/2 observed) |
| +0x40/+0x44 | Subentry array 1 pointer/count |
| +0x48/+0x4C | Subentry array 2 pointer/count |
| +0x50 | Attack ID |
| +0x64 | DamageData list selector (source comments: reaction list when attacked in this action) |
| +0x70 | Unknown flags DWORD |
| +0x78 through +0x84 | Four DWORDs labelled unused; retain their raw values |

Both subentry arrays have 12-byte records (integer, float, integer); their action semantics and time domain are unresolved. Fresh source inspection of ActDataFile.cs (SHA-256 a0aced199eeac121b84d75c8b40cb6d09b046d11e59d1e4c8ea37580b7ccb217) additionally identifies the full scalar-type partition of the 34 DWORD-sized fields: float at +08/+10/+14/+1C/+20/+38/+3C/+58/+60/+74, pointers at +40/+48, signed integer elsewhere. The reader normalizes relocation positions by subtracting baseAddr, then calls PsuFile.expectNonPointerInt for each scalar integer including the array counts; that helper throws if a relocation is listed at the current byte position. It does not apply the same check to float reads. This is external parser evidence for the field types, not proof of completeness of the original relocation list or the action semantics. This is an authored motion/action/attack/reaction association. The file-level IDs are leads for joining data, not yet verified indices into native arrays or claims that every ID is valid. In particular, use actual motion/event consumers to determine whether any motion floats participate in HighFPS rate conversion; do not rescale serialized values based on names alone.

The format dispatch in `General/PsuFiles.cs` selects these readers by basename pattern, including MotTbl followed immediately by a letter (as opposed to player MotTbl_ names); several readers fall back to a generic pointered file on exception. That dispatch does not independently establish asset validity or compatibility with all extensions.

### Enemy level stat labels and raw indices

EnemyLevelParamFile.cs SHA-256 5d0761ea5a21be995ee56ffa2f6b7d920b9dda26be019963af64e204cace7079, and the actual viewer binding in `PSU Archive Explorer/Forms/FileViewers/EnemyStatEditor.cs` and its Designer.cs (designer SHA-256 3f8496d05211b2ab6daa9ff803a23f43424243447edfcc9ae8c223d41b1c7193). The viewer assigns the first cell to HPperLevel[i] and the next ten cells in their original array order. Thus the source's stat labels correspond to these 24-byte row offsets:

| Offset | Source label | Serialized type |
|---|---|---|
| +00 | HP | signed i32 |
| +04/+06/+08/+0A | ATP/DFP/ATA/EVP | signed i16 each |
| +0C/+0E/+10/+12 | STA/LCK/TP/MST | signed i16 each |
| +14/+16 | ELE/EXP | signed i16 each |

The viewer displays zero-based row numbers, not i+1. The source derives count from (root-0x10)/24, then reads row data from the first relocated root pointer; tail length is inferred from actual raw length, not declared NXR chunk length. This is an externally labelled stat order and display convention, not proof of the level-to-row index conversion, multiplication order, rounding, growth, caps, element or EXP formula. In particular, the 11 labels appear in the same order as the 11 float modifiers in EnemyParamFile's base record, which is a concrete join hypothesis for native stat composition; no native multiply/add operation has been verified from the reader. Do not use the editor's labels to hardcode a new damage or level calculation.

### Indexed combat acquisition targets

The same gzip index was filtered by case-sensitive leaf patterns matching the named families and xnr/snr/unr suffixes. Counts include nested paths and platform/version duplicates.

| Family | Member paths | Outer archives |
|---|---:|---:|
| MotTbl followed by letter | 188 | 146 |
| ActData followed by alphanumeric | 498 | 174 |
| AtkDat | 166 | 139 |
| DamageData followed by alphanumeric | 138 | 138 |
| Se followed by capital letter and word characters | 136 | 136 |
| EnemyLevelBaseParam. | 1 | 1 |

Index ID `167022a4f3a302793697d479eb58cad5` contains all five Ageeta members (MotTblAgeeta.xnr, ActDataAgeeta.xnr, AtkDatAgeeta.xnr, DamageDataAgeeta.xnr, SeAgeeta.xnr). The corresponding SEEDGuardianSa set appears in `02288518eb363805ee96590b62751133`; EnemyLevelBaseParam.xnr in `d680c916072155b07bac8734d926a903`. These are useful coherent acquisition sets for independent ID/stride validation, not proof of specific build provenance. No such enemy payloads occur among the eleven supplied Track I archive filenames. A stronger same-stem join was independently computed on the actual gzip index (SHA-256 49f4dc9d76e05eb4c879a8eaf8792ff4b4edf79ff701db9ab16783f99f027254). Match case-insensitive leaf pattern (MotTbl|ActData|AtkDat|DamageData|Se|Param) followed by a letter and zero or more letters/digits/underscores and then .xnr/.snr/.unr. Group by outer ID, case-folded containing directory, case-folded suffix stem and extension. Exactly **136 groups** have all six prefixes, each with one member of each family, all .xnr, in 136 distinct outer IDs with 136 distinct stems. This avoids the misleading result of grouping by outer archive alone (some contain unrelated families or alternate stems). Ageeta and SEEDGuardianSa above satisfy the six-way join; Rappy is in 9046c8e4dca02c2fc10fbc57ef58281c and Deljaban in cbf4f78fd6d89d70bf9a73031978b93d. Acquisition should preserve the full six-member group from one archive, then use matching actual payloads to establish cross-table ID domains, before comparing versions. These are 136 filename cohorts, not a count of playable enemy species or verified decoded graphs. The original 59 Track I NBLs do not supply these six-family enemy tables.

Native context: [combat and state topology](../../docs/research/archive-combat-item-state-topology.md), [native rates](../aoti-offline/NATIVE-UPDATE-RATES.md), [audio topology](../aoti-offline/AUDIO-TOPOLOGY.md).


## Enemy statistics, hit volumes and boss decision-resource layouts

Additional static observations from `PSULib/FileClasses/Enemies/EnemyParamFile.cs`, `Bosses/ParamServerFile.cs`, `Bosses/ThinkDragonFile.cs`, and `Support/BinaryReaderExtensions.cs` in the same supplied snapshot. These supplement the action/motion/reaction graphs above, not the native object layout. No actual enemy resource or runtime verification in this pass.

`Param*.xnr` and variants: EnemyParamFile reads five pointers at the root, to base parameters, buff parameters, attack parameters, hitbox parameters and a final unresolved group. Reader details:

- Base record: 96 bytes, first 11 floats labelled HP/ATP/DFP/ATA/EVP/STA/LCK/TP/MST/element/EXP modifiers. Five DWORDs follow (three unknown, status-resist and damage-resist candidates), two floats, two DWORDs, three floats and one DWORD labelled element. No native stat-composition formula or unit scale established.
- Buff group: five 72-byte rows. Four shorts and an unknown DWORD; nine stat-modifier floats (ATP through EXP, excluding HP and element); another DWORD, three floats, and two resistance DWORDs. The fixed five-entry assumption is source-specific; no mapping to the mission enemy-layout buff flags established.
- Attack group root: count short and skipped short, then three parallel-array pointers. Per index: 24-byte bone-name pointer plus XYZ offset and two floats labelled cylinder width/height; 20-byte on-hit effect/status/unknown/unknown/sweep-angle DWORDs; 56-byte modifier row (11 labelled stats plus three unknown floats). These are parallel arrays, not an interleaved native attack record.
- Hitbox group root: same count/pointer structure, but first array is a short per entry (reader labels value 1 targetable), second is the 24-byte named-bone volume, third is the 56-byte modifier row. Attack and hitbox roles have distinct arrays.
- Unknown group has two optional pointers: parser reads four 24-byte records (unknown DWORD plus five floats), and two 36-byte records (two DWORDs, float, six DWORDs). Its pointer-list checks are not a semantic decoder.

`ParamServerFile.cs` is a different boss-oriented layout: root reads 11 unknown floats, 11 stat-modifier floats, two ushorts, element DWORD, then hitbox pointer/count and attack pointer/count. Hitbox rows are 16 bytes: flags DWORD and defense/evade/unknown floats. Source helper labels bits 1/2 melee resist/absorb, 4/8 ranged, 0x10/0x20 tech. Attack rows 24 bytes: flags, status and level DWORDs, then three floats (unknown, attack, accuracy). The source separately warns of different ordering in dragon/gargoyle Form1; the status level would be last there. These are authoring-tool interpretations, not verified combat rules. General/PsuFiles.cs tries the generic EnemyParamFile for Param*; no direct ParamServerFile constructor dispatch found in the examined source. Do not infer a successful parser selection or game network authority from the filename.

`ThinkDragonFile.cs` reads two root pointers and two count bytes. It parses only one record from each root pointer regardless of these counts (comment reports both are one for De Ragan). Group 1: four floats, two pointers, four bytes (first two are counts); child arrays of two-float and three-float tuples. Group 2: five pointers, five count bytes, three unknown bytes, unknown DWORD. First four branches are arrays of 8-byte pointer/count pairs referring to 8-byte float/int tuples. Fifth is also a pointer/count graph, but each leaf is 20 bytes (tuple pointer, two floats, tuple count byte and seven unknown bytes), pointing to another float/int tuple array. No verified AI opcode, threshold, transition or decision-weight interpretation. The parser retains the original raw pointered resource; its graph description is not evidence of a complete semantic decoder.

Index leaf counts, case-insensitive: Param* with xnr/snr/unr suffix = 231 paths / 148 outer IDs, including boss variants; ParamServer* = 8 / 8; (ParamServer|Think)*Dragon with those suffixes = 4 / 1 (the pattern is not an exhaustive boss inventory). `02288518eb363805ee96590b62751133` contains ParamSEEDGuardianSa.xnr with the corresponding action/motion/attack/reaction set mentioned above. `132b8c3bc32cb516c67106ab97e3cc65` contains ParamServerAdahnaDegahna.xnr; `d0416829397b55849a1713d8052a0674` contains su_boss_dragon_dualhead.nbl_ext/ThinkDualHeadDragon.xnr and su_boss_dragon_newdaiz.nbl_ext/ThinkNewdaizDragon.xnr. These are matching acquisition targets, not identification of revision or actual serialized payloads. For the native boss hierarchy and state owner see [combat and state topology](../../docs/research/archive-combat-item-state-topology.md); for weapon and drop data see [item resources](ITEM-RESOURCE-LAYOUTS.md); for spawned monsters see [mission resources](MISSION-RESOURCE-LAYOUTS.md).

## Independent stage and actor reader comparison

The pinned UnityNN snapshot c0a9785ed5fafea01a6b21b41f8b7ab2106c4959 supplies a second source projection of ObjectParam. ObjectParamParser.cs (blob fc4d6ffa6c6f33f521593ef06c1875fa258df345) agrees with the five group structure and 8/36/48/24-byte record layouts above, but labels group one State/Interaction and the last model-reference float RenderDistance. Those are importer labels, not corroborated native semantics. It drops model rows with ID -1 or null leaf and stores definitions by object ID in a dictionary (later duplicate keys replace earlier entries). Preserve original sequence, null slots, duplicate identities and opaque fields in a format-preserving tool. Its group-four bounds test requires only ten bytes before reading twelve, illustrating why a successful importer preview is not a structural proof.

The Archive Explorer LndCommon writer emits three strings, a three-pointer sublist, the two-pointer root, and the float after the root; its author explicitly notes changing the declared size to include the float originally encountered in padding. It keys string locations by string value, so repeated strings share the last generated offset and the original pointer graph is not preserved. Its reader defaults the NBL name fragment to scene when absent. Those defaults and the writer's layout are tool behavior, not the original format's mandatory fields or native filename composition rules. The [actual indexed stage cohorts](NN-MOTION-AND-COLLISION-LAYOUTS.md#stage-block-route-and-set-acquisition) now establish LndBlock, LndRoute and LndSet acquisition names and their matching scene/object file lists. No new native binding asserted.

## Reproducible gameplay filename associations

The companion [named actor index verifier](verify_named_actor_index.py) uses the recovered AOTI filename/ID manifest to check 72 matching APC character/item/parameter IDs, localized dialogue omissions, 338 room common/effect/object groups, five vehicle archives, 29 shared drop-model pairs and the 28 source skeleton parents. The APC Param_aNN/Param_pNN names also match this source's broad EnemyParamFile dispatch regex; no dedicated APC reader is supplied. A generic parser result is not proof of an APC layout. See [APC cohorts](../../docs/research/archive-quest-actor-resource-topology.md#named-apc-character-inventory-parameter-and-dialogue-cohorts) and [room/vehicle cohorts](../../docs/research/archive-resource-creation-vehicle-room-topology.md#named-vehicle-resource-families).

Run `python3 research/compatibility/verify_gameplay_index.py /path/to/PSU-Archive-Explorer-main.zip` to check the pinned source archive and independently reproduce 136 six-family enemy cohorts, 10,810 script-containing directories, all 5,670 matching placement/spawn suffix sets, 1,081 ten-locale zone cohorts, and four identical 91-name item cohorts. Add `--enemy-ids` to emit a compact tab-separated acquisition list, without copying the entire index into the repo. Local PASS against the actual mounted ZIP; separate Track I ZIP rejected by identity. The expanded checker also verifies the 981 complete stage cohorts (858 with route; 388 also with LndSet), 279 NPC parameter cohorts, and the matching player, action-motion, creation and room filename sets. The expanded script's Git blob is 841d7c3d09ceb622110a3f89a4f1304461e20ca6, verified against main and the actual mounted ZIP; the unrelated Track I ZIP is rejected. See [stage resources](NN-MOTION-AND-COLLISION-LAYOUTS.md#stage-block-route-and-set-acquisition) and [character resources](CHARACTER-RESOURCE-LAYOUTS.md#coherent-player-motion-and-character-creation-filename-sets). See [mission layouts](MISSION-RESOURCE-LAYOUTS.md#filename-level-route-and-localization-correspondence) and [item layouts](ITEM-RESOURCE-LAYOUTS.md#verified-complete-item-filename-cohorts). No asset payload or native semantics tested by this checker.

## Disposition

High-value independent reference and precise asset acquisition guide, not a substitute for actual data. No executable/tool launched, no third-party code imported, no runtime or settings changes. Forward asset identifiers to #149/#3, and positive YPD type correspondence to #44/#2/#82. Those English/Japanese text, ypdEvent, YPD and compiled shader resources have since been obtained and checked; use the current original asset corpus for verified results and outstanding questions. The original source review did not add a native constructor verifier; the later filename-cohort checker above verifies indexed acquisition correspondence only. Constructor correspondence and full profile admission remain separate.
