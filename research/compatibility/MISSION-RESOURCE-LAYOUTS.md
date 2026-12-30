# Mission resources: script, placement and spawn graphs

Scope: read-only inspection of the supplied PSU Archive Explorer snapshot `c01f86528e1ee86e363c612be27eec0e8e55d765` (ZIP SHA-256 `9edbb0c99614b920f7a37c9d79021233b953a9ee8ba9ca4e67dbee012fe0ff77`). The parser source and accompanying filename index are independent format leads, not native instruction/ABI verification. These resources are not in the eleven-file Track I payload corpus. See [source provenance and scope](ARCHIVE-EXPLORER-REFERENCE.md) and [native quest and actor ownership](../../docs/research/archive-quest-actor-resource-topology.md). No tool code or asset bytes copied.

## Quest and resource selection

The readers below generally take the member-relative root offset from +8 and normalize nested pointers by subtracting the supplied member base. The tool dispatches exact `filelist.rel` to QuestListFile, other names ending in filelist.rel to ListFile: these are different layouts.

| Reader (PSULib/FileClasses) | Observed serialized layout |
|---|---|
| Missions/QuestListFile.cs | Root pointer/count; 8-byte rows (quest number DWORD, NUL-terminated filename pointer). Writer emits Shift-JIS names, reader consumes bytes as individual characters; not a verified non-ASCII roundtrip. |
| General/ListFile.cs | Up to 16 root DWORD pointers; nonzero points to count/pointer pair then array of NUL-terminated filename pointers. Reader fills 16 lists even when fewer root words are present. No category meanings established. |
| Missions/TableFile.cs | Root contains two unknown shorts, timestamp DWORD, category/quest-list pointers, two count shorts, name/description indices, XY, background enable/number, icon, return-to-city index, return pointer. Quest array DWORD IDs. Category stride 32: first quest index/count, name/description indices, two unknown shorts, 20 opaque bytes. Optional return record 12 bytes (quest DWORD, zone/map shorts, entry DWORD). This is a source reader, not a verified dispatch or live quest-counter implementation. |

The source distinguishes a mission's script, placement and enemy layout files from its localized quest/text resources. Their co-occurrence in the index establishes an acquisition group, not the mapping of every reference or category.

## Placement (SetFile)

`Missions/SetFile.cs` takes an explicit endian flag. Root: area ID and map count (signed 16-bit), map-table pointer. Map stride 12: map number, list count (shorts), list pointer, trailing four bytes not consumed by this reader. List header stride 0x28:

| Offset | Field read |
|---|---|
| 00 | Unknown int, source reports -1 |
| 04–13 | Four floats; proposed bounding sphere only |
| 14–1B | Two shorts, one DWORD |
| 1C–23 | List index, two unknown shorts, placement count (four shorts) |
| 24 | Placement array pointer |

Placement stride 0x34: +00/+04/+08 unknown DWORDs; +0C short, +0E object ID short; +10 unknown DWORD; +14/+18/+1C position XYZ; +20/+24/+28 rotation XYZ; +2C length and +30 pointer to opaque metadata. Units, angle convention, list flags, ownership and spawn semantics remain native research questions. Retain exact metadata bytes and unresolved header fields, rather than discarding them.

`Missions/Sets/SetObjectDefinitions.cs` supplies example authored IDs and declared metadata lengths for AOTI/PSP2, useful for locating the corresponding native constructors. Selected entries: 5 TObjSwitchContact 60/64, 9 TObjColliEvent 68/72, 14 TObjUnitTransporter 92/92, 18 TObjNpc 36/36, 20 TObjDoor 28/32, 23–25 TEnemyGateway 100/100, 26 TObjColliStartWithEvent 144/144, 27 TObjColliGoalWithEvent 108/108, 31 TObjKey 24/24, 33 TObjColliCamera 16/16, 35 TBossGate 28/28, 40 TObjSavePoint 16/0, 46 TObjColliQuestCounter 64/64, 48 TObjBossTransporter 60/60, 58 TObjColliVehiclePos 4/0, 64 TObjRadarMapMarker 44/44, 70 TObjFixedBatteryIlminas 124/124, 71 TObjBurstTrapIlminas 136/140. These are source labels and expected lengths, not a recovered factory switch. A zero in this table is not proof of a zero-length supported object; do not conflate platform differences with runtime object sizes. Confirm IDs using actual placement assets and native factory dispatch.

### Placement editor provenance and unresolved fields

Fresh direct inspection of the mounted Archive Explorer source, SetObjectDefinitions.cs SHA-256 89735d1c53343ee7eacb5aa256a7f1f636dedf9656255f111c5ca14d6928b6c4. There are 81 dictionary entries across PC/portable variants. 55 have a nonzero AOTI length (4..144 bytes); 43 also have a nonzero PSP2 length, with five differing between those two values. The remaining 12 nonzero AOTI entries have zero PSP2 length. IDs 72..97 have zero AOTI length. The table is used by SetFileViewer and HexMetadataEditor for display/editing, not by SetFile's serialized placement parser: the latter reads each entry's own +0x2C length. Therefore this is a useful candidate ID/name/length map, not a native factory inventory or strict reader admission table.

Additional authored object leads not listed in the preceding examples (AOTI length in bytes):

| Family | ID, source label, length |
|---|---|
| Map/event | 4 TObjUnbreak 44; 6 TObjColliEffect 64; 10 TObjColliBlock 52; 12 TObjBreak 68; 17 TObjFence 60; 22 TObjSwitchTerminal 44; 28 TObjColliPositionFlag 4; 29 TObjColliPath 12; 37 TObjScenario 8 |
| Combat | 39 TObjDamage 64; 41 TObjTentacle 56; 43 TObjFixedBattery 112; 44 TObjBurstTrap 120; 52 TObjSeedFlower 76; 54 TObjSeedCore 92 |
| Facility and interaction | 45 TObjColliShopCounter 64; 47 TObjColliJobCounter 56; 49 TObjCheckPoint 60; 50 TObjCureMachine 36; 51 TObjColliSearch 60; 53 TObjNameBoard 52; 55 TObjPhotonPoint 36; 56 TObjColliChair 40; 57 TObjItem 24; 59 TObjImageBoard 60; 60 TObjServerTransporter 36; 62 TObjCureMachinePP 12; 63 TObjColliDressRoom 8 |
| Room and specialized | 42 TMyRoomSetter 32; 61 TObjLODModelPlayer & TObjLODModel 12 (one ambiguous label); 65 TMyRoomSetterIlminas 24; 66 TSacredLotCounter 56; 67 TRouletteCounter 56; 68 TSlotMachineCounter 60; 69 TMyRoomSetterCamera 28 |

The source reports a possible runtime sensitivity to the signed short at list header +0x16: it normally initializes this to -1 and comments that the game behaves incorrectly with other values. Preserve the field exactly; no native predicate, trigger or value domain established. Four sphere-shaped floats remain an author hypothesis. The +0x14 short is described as a possible editor hint, not a verified unused field. SetFile.ToRaw always uses a little-endian BinaryWriter even when the original reader was invoked in big-endian mode, and writes zero into the previously unread trailing map-record word (+8). It rebuilds the pointer list from the projected graph rather than retaining original storage, aliasing or padding. A successful parse/editor export is therefore not a lossless roundtrip or proof that every opaque metadata field is understood.

## Enemy spawn layout (EnemyLayoutFile)

`Missions/EnemyLayoutFile.cs` uses LE. Root list pointer/count. Each 24-byte spawn group is three pointer/count pairs: spawn data, arrangements, monster groups.

- Spawn data: stride 12, six shorts (spawn number, two unknown flags, three labelled unused). Arrangement: stride 16, eight shorts (ID, delay, formation, initial count, respawn trigger, three unknown). Names are parser interpretations, not verified game timing units.
- Monster-group array: stride 8, pointer/count to contiguous 36-byte rows.
- Monster row: +00 monster number and +02 element (shorts); +04–09 six bytes labelled king/shield/sword/unknown/staff/unknown; +0A spawn animation, +0C unknown, +0E delay, +10 count, +12/+14/+16 unknown, +18 level modifier, +1A level-cap candidate, +1C/+1E unknown (shorts); +20 unknown DWORD.

The source has two separate comments about possible flag relationships: spawn-data +2/+4 values reportedly 0/1, and monster +0x0C reportedly accepts 0..3 with higher values treated as 3. These are external author observations, not checked native limits. In MonsterEntry.ToString, the displayed levelMod label uses unknownShort5 (+0x16), while the displayed unkShort5 uses levelModifier (+0x18); the binary reader and writer use the latter field at +0x18. Use the serialized offsets, not the misleading debug text. DefaultEnemyText.cs maps element selector 1 to Default and 2/4/8/16/32/64 to the six infected elements (fire, ice, lightning, ground, light, dark). That dictionary treats other values as INVALID; no native bitwise combination or elemental damage formula is established. Do not infer difficulty scaling, server authority, actual respawn semantics or HighFPS conversions from these labels. An enemy resource/action ID is a different domain from a mission placement ID.

### Comparison with UnityNN's placement/spawn projections

The pinned UnityNN SetFileParser.cs (blob f6d35ae1b6fdbb350d63ad13106831598e0f94ae) reads the same 12-byte map, 0x28-byte list and 0x34-byte placement strides as the Archive Explorer source. It uses a candidate offset resolver and caps map/list/object counts at 200, 499 and 1999 respectively, clipping metadata reads to the remaining member length when declared length is below 10000. These are import admission choices, not original game limits, and truncated metadata cannot be treated as a complete record. Its broad filename rule would also classify LndSet.rel as SetLayout; no actual shared schema proven. The [stage corpus index](NN-MOTION-AND-COLLISION-LAYOUTS.md#stage-block-route-and-set-acquisition) identifies 388 LndSet candidates separately from mission set_rN.rel.

UnityNN EnemyLayoutParser.cs (blob b1ae9ccdc99e12f6b39aa46d09268c2c903eeeb3) reads all three pointer/count pairs in the 24-byte group header, but only follows the monster array. It skips the spawn-data and arrangement arrays, and concatenates monster rows from each subgroup into one group list. This loses the original spawn/arrangement/subgroup graph even if the preview displays all monsters. Its 36-byte monster row matches the earlier external reader's widths and the level modifier offset +0x18; byte labels differ (generic Buff1–4 instead of named modifiers). Do not use flattened imported rows to reconstruct spawn ordering, respawn conditions, composition or timing. Actual mission assets and native event/AI consumers are still required.

## Script container and instruction stream

`General/ScriptFile.cs` is dispatched when script parsing is enabled and the name contains script.bin or Tutor.bin. External wrapper: decompressed length DWORD at +0, compressed length at +4, PRS bytes at +0x1C. The reader has an endian heuristic for one named case; do not generalize it as a validated console decoder.

Decompressed payload: string-table offset at +4 and byte length at +8. Strings are fixed 32-byte UTF-8 slots at offset +0xC relative to that table pointer. Subroutine traversal starts at +0xC. Each record has next offset (relative to +0xC; zero terminates), 32-byte name, code byte length, type (explicit LE even in BE path), local count/buffer length. Code follows the 48-byte header. For type 0x4C the code is followed by local records (name-table index, code-relative operand word offset); offset is multiplied by four. Types 0x3C and 0x49 are treated by editor validation as numeric and string variables, respectively.

Instructions are DWORD opcodes with variable-size operands; the source's operand table is the important parsing boundary:

| Opcode(s) | Operand encoding according to reader |
|---|---|
| 02, 4D, 61 | 32-bit integer |
| 03 | float32 |
| 2C, 2D, 2E | signed DWORD branch displacement in words; destination = code-relative opcode offset + 8 + 4 * displacement |
| 3C, 3D | numeric variable name via local reference |
| 49, 4A | string variable name via local reference |
| 4C | script function name via local reference |
| 46 | DWORD word count, then count * 4 bytes Shift-JIS inline string |
| 60 | stored string (local-reference operand), labelled system subroutine |
| 2F–3B, 3E–45, 47–48, 4B, 4E–4F, 53–54, 57–5F | Source marks stored-string operands tentatively; verify native dispatch before relying on these widths |
| Remaining | No operand in this reader; not proof of unused or valid native opcodes |

Local references consume a DWORD in code but the reader resolves the string via the local table at the operand's byte location; missing records become UNKNOWN_LOCAL. Preserve raw operands and unknown opcodes instead of reconstructing from mnemonic alone. Source labels 00 return; 04–19 arithmetic, bitwise, comparisons and boolean operations; 1A–29 stack manipulation; 2A/2B casts; 2C/2D/2E branch/false/true; 55/56 async/sync menu; 60/61 system subroutine/system call. Opcode labels and behavior remain unverified against native VM. Editor validation checks named local references, positive string-buffer length and branch labels, not stack integrity or system-call validity. No script executed or edited.

### Script execution and thread acquisition leads

Fresh source verification: ScriptFile.cs SHA-256 1460d00a3f5abdcb5ce3855dadca63eae17b36835ef9bb2422eb94277e09a838. Its opcode label array has 98 entries (0..0x61), 64 nonempty labels and 34 unnamed entries; the operand dictionary has 51 entries. All 34 unnamed entries are assigned the tentative stored-string operand width. This makes a named opcode count, an operand count and a native handler count three different things. The source assigns 0x4B a speculative compare/call-top-subroutine label, 0x4D a parsed-subroutine call label, 0x4E..0x51 stack diagnostic labels, and 0x52 event/syscall enumeration. Only 0x4B/0x4E/0x4F of those diagnostic/speculative operations consume a stored-string word in this reader, while 0x4D consumes an integer. No native handler verification.

The one concrete mission script example in the source's dumpSubroutine method documents a conditional selection of two music threads: push integer 65, invoke script routine work.qstwork_get, branch on false, push either cwMission_Bgm_Boss_Thread or cwMission_Bgm_Thread as an embedded string, invoke system routine thread.create and pop its result. This is an example quoted in the external tool's source comments, not an independently extracted mission payload. It identifies concrete names for later native VM/resource joins; it does not establish what work slot 65 means in every quest, the thread handle contract, or thread scheduling. The source dependency extractor follows direct named calls/variables and recognizes only an immediately preceding embedded string for thread.create. It explicitly does not emulate the VM stack, so it cannot recover all dynamic thread/subroutine dependencies. Do not assume those exports are dependency-complete.

Writer emits LE magic TSB2 (0x32425354), then the existing relative table convention; reader seeks directly to +4 and does not check that magic. Writer computes branch offsets relative to the end of the branch operand, emits local-reference pairs in reverse collection order, and writes subroutine-name slots as padded Shift-JIS although the reader decodes names as UTF-8. The name table writer pads to 32 characters before UTF-8 encoding, not to 32 bytes after encoding. In the reader, the subroutine loop compares absolute stream position to the unadjusted stringListPtr, even though the actual string table begins at stringListPtr+0xC. Together with the missing whole-stack validation, these are limitations of this particular external editor, not game VM semantics. Preserve raw source bytes and encoding/relative-pointer domains until verified on actual original mission assets. Do not restore or adopt its serializer on the basis of this review.

## Coherent acquisition set

Recounted the index using case-insensitive leaf patterns, one count per path (including locale and nested-container duplicates). These are not unique payload counts or proof of installation availability.

| Pattern | Paths | Outer IDs |
|---|---:|---:|
| Exact filelist.rel | 3 | 3 |
| Other *filelist.rel | 12500 | 1175 |
| Exact quest.xnr | 5220 | 522 |
| Exact script.bin | 10810 | 501 |
| set_r followed by digits and .rel | 20810 | 501 |
| enemy.._...._r. with rel/xnr/snr/unr suffix (reader pattern) | 47270 | 479 |
| table* with rel/xnr/snr/unr suffix | 203 | 23 |

Outer ID `0012e7b5f14bdfdfa754eec6c64cca5b`: quest_ae.nbl_ext/quest.xnr and text.bin, plus zone00_ae.nbl_ext/script.bin, set_r0.rel, enemy00_4160_r0.xnr, enemy00_4240_r0.xnr, enemy00_4241_r0.xnr. The ID also contains other languages. Exact filelist.rel occurs in `6a0c789cb1dcb986b84bfc8b2a12b4c2`; table0004_ae.nbl_ext/table.rel occurs in `0ff362f1701098dafc1efe5c40745575`. Use matched sets to establish real indices and byte lengths, then compare native quest VM, object factories, and spawn owner references. No claims that this index identifies a particular game revision or that a complete quest.xnr format is decoded here.

## Filename-level route and localization correspondence

Recomputed from the original supplied gzip index, `PSU Archive Explorer/Forms/FileIndex/psu_file_index.gz` (SHA-256 49f4dc9d76e05eb4c879a8eaf8792ff4b4edf79ff701db9ab16783f99f027254; the second copy at `PSU Archive Explorer/psu_file_index.gz` is byte-identical). Its archives object contains 2,472 outer IDs and 650,082 member paths. Join using outer ID and exact containing directory, not just basename. The case-insensitive leaf filters are exact script.bin, set_r followed by decimal digits and .rel, and enemy followed by two digits, underscore, four digits, underscore, r plus decimal digits, and rel/xnr/snr/unr suffix. Group the numeric r suffixes as sets, rather than assuming the number of enemy files equals the number of placements.

| Indexed script-containing directories | Count |
|---|---:|
| Script + placement + enemy layouts | 5,670 |
| Script + placement, no matching enemy layout | 4,250 |
| Script, neither matching placement nor enemy layout | 890 |
| Total | 10,810 |

All 5,670 triple-family directories have **identical sets of numeric r suffixes** in placement and enemy layout filenames. No unmatched r suffixes on either side in this subset. This establishes a useful lexical association for acquisition, not proof of the native selection algorithm or the meaning of r. In particular, do not require an enemy layout for every script-containing directory or treat lack of an indexed match as proof that a zone has no enemies.

Grouping by outer ID and zoneNN directory stem, removing only the locale suffix, gives 1,081 zone cohorts. Each has all ten indexed locales (ae, be, cs, ct, f, g, i, j, k, s). All 1,081 have identical case-folded script/set/enemy filename sets across their ten locale directories. These are 1,081 indexed zone cohorts, **not** 10,810 independent zones or independent copies of the same binary script. Payload equality, locale-specific dialogue/operands, and installation/version identity have not been checked. For a first structural comparison obtain all relevant members from one locale and outer ID; sample another locale of that same cohort to establish byte equality or actual differences before deduplicating.

The example outer ID above (0012e7b5f14bdfdfa754eec6c64cca5b) has zone00_ae.nbl_ext containing script.bin, placements r0..r3 and enemy layouts with the same r0..r3 set, including the 4160, 4240 and 4241 four-digit filename selectors. No meaning assigned to the two- or four-digit selector fields. This is a fresh local read-only computation on the filename index, not an extraction of original mission payloads, native VM execution or a new gameplay implementation.

### Recovered named quest resource identities

The [archived AOTI identity manifest](../../docs/research/archive-aoti-resource-identities.tsv) maps 0012e7b5f14bdfdfa754eec6c64cca5b to xf_qe_off02_fm_301_1_1.afs. This gives the earlier zone00_ae script/placement/enemy example a concrete outer filename. The manifest also identifies ga_QuestCommon.nbl as 6a0c789cb1dcb986b84bfc8b2a12b4c2, whose pinned index entry contains exactly filelist.rel and tableIdList.rel. The latter is an important distinct resource lead; no tableIdList record layout or native quest selector established. The related ga_statuschange_table.nbl (c04add9b95367cf4551c4af14ad6ad38) contains StatusChangeControlData.xnr, and de_saveworkflag.nbl (6a2a98e9b37f6558513c278b4c2d8ad3) contains CharaSaveWorkFlag.xnr. These are explicit member-name leads for status-control and quest/save-work state research, not proof of runtime effect semantics, persistence layout or mutation rules.
