# Quest, actor and placement class topology; resource filename census

Archive recovery pass 5, 2026-12-16. Companion to [live field task tree](archive-field-task-tree.md) and [task execution](archive-task-execution.md).

## Sources and scope

- Owner Library `PSU-AOTI-RTTI-Census.json` (3,390,456 bytes, schema 1, 130633 rendered lines). Header declares preferred-image VA, base 0x00400000, reference SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Indexed text retrieval succeeded despite denied raw-byte materialization. No fresh binary hierarchy extraction or byte hash of this JSON claimed. Individual complete JSON records parsed from bounded line windows. All inspected base displacement records used pdisp=-1 and vdisp=0, so the listed mdisp values are nonvirtual base offsets from the complete object, not arbitrary field offsets. Primary/secondary vtable identity joined with previously recorded and PE-verified field task census. No dynamic object cast performed.
- Owner Library `filelist.txt` (45,757 bytes; 2032 rendered lines), read in three non-overlapping line windows covering the whole text. Raw-byte retrieval failed, so no hash claimed. Nonempty trimmed lines counted exactly, preserving case. This is a filename index, not proof of presence on disk, decoded payloads, executable references, or a particular game version. The one literal UNKNOWN??? placeholder is retained in the count but excluded from actual filename count.
- Main tree 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54. Existing evidence/coverage/rtti-vtables.json contains 219 selected class keys, including only five TQuest-prefixed keys and no TQuestScriptVM, TQuestEvent, TObjNpc, TPlayerPad, TFlagManager, TStageManager or TSetterGroup keys. Existing extractor research/aoti-offline/extract_rtti.py and tools/export_native_catalog.py remain canonical mechanisms. This note preserves the higher-level relationships of the archived full census, not a competing extractor or full JSON copy.

The independent [mission resource reference](../../research/compatibility/MISSION-RESOURCE-LAYOUTS.md) describes serialized script, placement and enemy-layout readers in the supplied Archive Explorer snapshot. Those offsets and IDs are deliberately kept separate from the native objects below.

## Quest VM: task subobject is not the complete object

The following archived RTTI records match the previously recovered live task vtables. Offset is CompleteObjectLocator subobject_offset; primary denotes the offset-zero candidate for the same class, not necessarily the task vtable. Task traversal callbacks receive a task subobject pointer; complete-object field offsets cannot be assumed relative to that pointer. No assumption of universal adjustment across classes or executable profiles.

| Class | Captured task vtable | Task offset | Primary vtable |
|---|---|---:|---|
| TQuestManager | 008C57D8 | 0x04 | 008C580C |
| TQuestScriptVM | 008C3360 | 0x2B8 | 008C3390 |
| TQuestMovie | 008C5268 | 0x18 | 008C5298 |
| TQuestEvent | 008C4E50 | 0x28 | 008C4E8C |
| TQuestSubTitle | 008C54E8 | 0x18 | 008C5518 |
| TQuestRender | 008C5408 | 0x18 | 008C5438 |
| TQuestFukidasi | 008C521C | 0x18 | 008C524C |
| TQuestSystemWindow | 008C5534 | 0x18 | 008C5564 |
| TQuestDialogWindow | 008C4E00 | 0x18 | 008C4E30 |
| TQuestCamera | 008C4D40 | 0x18 | 008C4D70 |
| TQuestCollision | 008C4D8C | 0x18 | 008C4DBC |
| TQuestPlayer | 008C5370 | 0x18 | 008C53A0 |
| TQuestApc | 008C4CF8 | 0x18 | 008C4D28 |
| TQuestObject | 008C52DC | 0x18 | 008C530C |
| TQuestWork | 008C55D8 | 0x00 | 008C55D8 |
| TQuestRealEvent | 008C53BC | 0x18 | 008C53EC |
| TQuestSequence | 008C5454 | 0x18 | 008C5484 |
| TQuestShop | 008C54A0 | 0x18 | 008C54D0 |
| TQuestVoice | 008C5584 | 0x18 | 008C55B4 |
| TQuestParty | 008C5328 | 0x18 | 008C5358 |

TQuestSequence task offset is supported by primary hierarchy record listing TTask +24; all other live vtables have direct matching COL offset records in retrieved slices. Evidence source line anchors: VM 92633–92720; quest function classes 92905–94730; manager 95093–95140. Primary hierarchy entries:
- TQuestManager (+0 TQuestInterface, +4 TTask).
- TQuestScriptVM -> TQuestScriptVMBase; TQuestScriptVMBase contains TScriptVM and TTask at +0x2B8. TScriptVM -> TScriptVMBase; TScriptVMBase contains TScriptStack +4 and TScriptWork +0x10. This hierarchy comes from flattened base-descriptor preorder and contained_bases counts; not a source declaration or complete object layout.
- TQuestEvent contains TQuestFunctionBase +0, TQuestEventCallback +0x18 (itself derived from TYPDEventCallback), TTask +0x28. Separate callback vtable 008C4E80. This is a concrete inheritance connection between quest and YPD systems, not proof of a particular event invocation or payload format.
- TQuestMovie and TQuestSequence each contain TQuestFunctionBase +0, TTask +0x18.
- TQuestCamera -> TQuestCameraBase, which contains TQuestFunctionBase +0, TTask +0x18 and TQuestCameraGetter +0x38.
- TQuestDialogWindow contains TQuestFunctionBase +0, TTask +0x18 and TWindowEventCallback +0x38 (secondary vtable 008C4DD8).
- TQuestWork -> TQuestPacketBase, which contains TTask +0 and TQuestFunctionBase +0x20 (secondary vtable 008C55CC). It is an exception to the ordinary quest function +0 / task +0x18 layout. The word Packet is an RTTI name, not evidence of a specific network protocol or actual transmitted packet.

Additional static quest types (not observed as task instances in the field census): TQuestContractConditionCalcClient, TQuestJudgeClient, TQuestCollisionTask, TQuestTriggerBase and TQuestTrigger_Flag, _Vehicle, _EnterUnit, _Goal, _EnterZone, _MemberDied, _Npc, _Mission, _Object. See catalogue rows at lines 95050 and 95169–95493 for the vtable records. Do not infer trigger predicates, evaluation cadence or opcode meanings from names. The archive permits a more coherent VM/trigger research plan. The [mission source-reader evidence](../../research/compatibility/MISSION-RESOURCE-LAYOUTS.md#script-execution-and-thread-acquisition-leads) separately identifies the documented thread.create / work.qstwork_get example and 98-entry external opcode-label array; no native instruction dispatch, stack or event ABI is established here.

## Shared actor hierarchy and placement interfaces

Complete-object offset zero chain for seven verified archived object records (TObjDoor, TObjColliChair, TObjColliEvent, TObjColliGoalWithEvent, TObjColliStartWithEvent, TObjNpc, TObjLODModelPlayer):
`TObjBase -> TActor3D -> TActor -> TTaskInfo -> TTask`. TObjColliStartWithEvent adds TObjColliStartBase between derived type and TObjBase. All seven share the same base-offset set below. TActor3D additionally contains TSituation3D at +0x50; TObjBase contains TSetterInterface and TOwnObjInterface. TSetterInterface -> TSetterBaseInterface, which contains ISetterManage and ISetterEditor.

| Base/interface | Complete-object offset | Qualification |
|---|---:|---|
| TTask / TTaskInfo / TActor / TActor3D / TObjBase | 0x000 | Same primary chain |
| TSituation3D | 0x050 | TActor3D secondary base |
| TSetterInterface / TSetterBaseInterface / ISetterManage | 0x140 | Shared base start |
| ISetterEditor | 0x144 | Distinct interface base |
| TOwnObjInterface | 0x19C | Distinct secondary base |

Archived primary vtables: TObjDoor 00898EBC; TObjColliChair 0089B2EC; TObjColliEvent 0089B8A4; TObjColliGoalWithEvent 0089BA8C; TObjColliStartWithEvent 0089C804; TObjNpc 0089CFB4; TObjLODModelPlayer 0089E264. Primary record line anchors 7689, 20064, 22059, 22724, 27429, 30145, 36063. This explains why NPC and LOD share portions of the implementation without requiring a direct derived relationship between them. Inheritance is distinct from runtime task parentage (setter groups own placed object tasks but are not their C++ bases).

Playable and partner actor branch:
`TPlayerPad / TApc -> TPlayerSender -> TPlayer -> TPlayerDraw -> TActor3D -> TActor -> TTaskInfo -> TTask`.
All inspected TPlayer, TPlayerPad and TApc records share TSituation3D +0x50, TPlyCombo +0x1E0, TPlyMotionSet +0x1E8. The two latter bases belong to TPlayer, not TActor3D. No combat combo implementation or animation resource format inferred. Primary vtables TPlayer 008B365C, TPlayerPad 008B3BDC, TApc 008C65D4 (source lines 67407, 67899, 97562). The actor classes share the same TActor3D foundation as placed objects but not the latter's TSetterInterface layout. Do not reinterpret an NPC object as a TPlayer just because it displays a character model.

Other managers: TActorDamageManager derives from TTask (008A3BEC); TItemManage derives from TTask (008AFED8); TItemParamManagerClient derives from TItemParamManager (008AFF94), no TTask in inspected hierarchy; TSetterGlid@TSetterDatabase and TSetterGroup derive from TTask (008B4F5C / 008B4F98); TStageManager derives from TTask +0 and TStageInterface +0x20 (008B509C); TFlagManager derives from TTask +0 and TFlagManagerInterface +0x20 (008AE31C), while TFlagManagerNull derives only from TFlagManagerInterface +0 (008AE34C). These indicate distinct interface ownership, not recovered method semantics. In particular no flag storage or lifetime inferred from the null implementation name.

## Resource filename corpus (index only)

2024 nonempty distinct lines, including one UNKNOWN??? placeholder; 2023 named files. Extensions normalized: 1484 NBL, 375 AFS (373 lowercase, 2 uppercase), 164 ADX. Counts are entries, not file contents or installed files. Prefix groups are lexical, non-overlapping by first two underscore-separated components.

| Prefix | Entries |
|---|---:|
| xf_sn | 948 |
| xf_qe | 333 |
| su_en | 311 |
| ss_pa | 45 |
| su_boss | 21 |
| fa_qe | 18 |
| xf_ob | 16 |
| ga_apc | 16 |

Of 948 xf_sn entries, 946 match pattern xf_sn_<letter code><digits>_<suffix>.<ext>; two numeric-only stems xf_sn_000100_00.nbl and xf_sn_000000_00.nbl. 22 letter codes with counts: bs19 cg38 cm103 cx29 cy28 cz30 mc16 mf12 sb54 sc28 sd62 sf44 si48 sk63 sl24 sm49 sn48 sp36 sr87 ss56 st46 sv26. These are filename families, not counts of maps or stage block semantics.

Quest families:
- 246 xf_qe_off02_fm_<three-digit-id>_<a>_<b>.afs names across 22 IDs. Nineteen IDs have full Cartesian 3x4 suffix sets (a=0,1,2; b=0,1,2,3). Three (011,020,150) have exactly 3x2 with b=2,3. IDs: 001,010,011,020,103,110,111,120,130,140,150,203,204,220,230,240,260,271,301,311,321,331. No semantic meaning for axes (difficulty, route, language etc.) established; do not guess.
- 70 story archives, chapters 13–22, each prefix contributes seven. Example story16: a_0,a_1,a_2,b_0,b_1,b_2,l_0. Only this example suffix distribution explicitly inspected.
- Ten boss archive names, IDs 012–016, suffixes 0 and 1 each.
- 18 fa_qe_table archives (0000–0005, 0110,0115,0121,0123,0125,0127,0129,0131,0133,0135,0137,0139). Their table schema/content unverified.
- Other names include xf_qe_blank.afs, xf_qe_off_lobby family, tutorial names. No claim of complete quest coverage or count of unique playable missions.

Exact resource candidates by game subsystem (filename evidence only):
- Quest/script: ga_QuestCommon.nbl, quest families above.
- Actor/partner: ga_PlyCommon.nbl, ga_PlyMakeCommon.nbl, ga_PlyMakeCommonPal.nbl, ga_apc_param.nbl, ga_apc_chara.nbl, ga_apc_EneInfo.nbl, ga_apc_itempack.nbl, ga_apc_text.nbl, ga_apc_result.nbl; xf_playerlod_01/02/03/online.nbl.
- Item/commerce: ga_ItemParam.nbl, de_ItemPack.nbl, xf_ItemShopData.afs, xf_ItemWeaponAll.afs, xf_ItemTechAll.afs, su_ItemAreaDrop.afs.
- Enemy: su_EnemyLevelBaseParam.nbl, su_en and su_boss families.
- Game state: de_saveworkflag.nbl, ga_statuschange_table.nbl, ga_tbl.nbl, xf_BoardParam.nbl.
- Audio: xa_SoundAdx.afs, xa_SoundData.afs, de_SoundData.nbl; 164 ADX file entries (not count of all audio tracks).
- Effects: ga_ypdEvent.nbl, xf_ypdEvent.afs, ga_ParticleCommonGa.nbl, su_ParticleCommonSu.nbl.

PR #170 ORIGINAL-ASSET-CORPUS.md already establishes actual extracted contents of the latter effects resources, so do not duplicate or downgrade that payload evidence to index-only. Its text validation also calls for mission/dialogue samples; the quest families above supply concrete names for that follow-up, not decoded samples. Existing AUDIO-TOPOLOGY.md, SPATIAL-AUDIO.md and AUDIO-REFRESH.md contain substantial native sound owners and coordinates/stream findings; no unverified audio claims imported.


## Named APC character, inventory, parameter and dialogue cohorts

Joined the recovered [AOTI archive identities](archive-aoti-resource-identities.tsv) to the independently pinned Archive Explorer filename index (ZIP SHA-256 9edbb0c99614b920f7a37c9d79021233b953a9ee8ba9ca4e67dbee012fe0ff77; gzip SHA-256 49f4dc9d76e05eb4c879a8eaf8792ff4b4edf79ff701db9ab16783f99f027254). The native TApc and TQuestApc class identities above are independent evidence; the following is a member-name join, not proof of their resource dispatch or actor behavior.

| Named archive | Indexed members | Lexical ID set |
|---|---:|---|
| ga_apc_chara.nbl | 72 XNR | a00..a41, p01..p30 |
| ga_apc_itempack.nbl | 72 XNR | Same 72 IDs |
| ga_apc_param.nbl | 72 XNR | Same 72 IDs |
| ga_apc_result.nbl | 42 XNR | a00..a41 only |
| ga_apc_EneInfo.nbl | 1 XNR | ga_apc_EneInfo.xnr |
| ga_apc_text.nbl | 10 BIN | ApcText_<locale>.bin |
| ga_apc_words_<locale>.nbl (10 archives) | 714 BIN total | See below |

Join by the explicit letter and two-digit number following Chara_, Item_, Param_, Result_ or Words_, not by the entire descriptive suffix or row order. In each of the three other XNR families the a34/a35 names omit the MysteryBoy/MysteryGirl suffix found in Chara_a34_MysteryBoy.xnr and Chara_a35_MysteryGirl.xnr; all other matching suffixes agree. The p01..p30 group is absent from Result filenames. Do not infer that its actors have no result processing.

AE/F/G/J words archives contain all 72 IDs, while BE/CS/CT/I/K/S each contain 71 and omit exactly p28. No extra IDs occur. This identifies a real localization filename gap: do not densify the table, shift p29/p30, or invent a fallback. Actual binary string IDs, text contents, relationship to partner card/party state and native fallback are unverified. The two native APC classes are not interchangeable merely because the source archive uses the same acronym.

The supplied Archive Explorer PsuFiles.cs uses a broad case-sensitive regex ^Param.*.[xsu]nr to try EnemyParamFile, with a PointeredFile fallback on exception. It therefore also matches the 72 Param_aNN/Param_pNN APC filenames. There is no dedicated APC parameter reader in that source tree. A successful enemy-parameter preview is **not** evidence of a shared APC/enemy layout; acquire matched original payloads and trace the native actor loader before assigning fields. Text BIN readers likewise require their actual length/signature and encoding checks.

The [named actor index verifier](../../research/compatibility/verify_named_actor_index.py) checks these joins, room and vehicle cohorts and a source skeleton parent table. Its local run used the actual supplied ZIP and a 79-row filename/ID subset transcribed from the committed manifest; the default invocation reads the complete repository manifest. The expanded verifier also checks 44 partner-model archives, Evo_param.xnr and four player LOD archive sets; see [character resource reference](../../research/compatibility/CHARACTER-RESOURCE-LAYOUTS.md#partner-model-evolution-and-player-lod-families). The exact locally tested script has Git blob a658963bb43badc26378a894f96ed82859551597. The existing gameplay-index verifier was rerun successfully. No original payload, native execution or full-manifest/index-wide join was available in this pass.

## Disposition and limitations

The full class census and filename list are still indexed and readable even where raw-byte export is denied. No original assets, executable bytes, raw census or raw logs added. No fresh native execution, new binary reverse-engineering, build, script interpreter or save modification. This pass derives structural relationships from historical RTTI records matched to verified earlier task census, plus lexical filename statistics. DEBUG-MENU-CASE-STUDY.md was checked and concerns FFXIV ARR, not PSU; excluded. Review Gems Architecture export mostly concerns mod architecture and cross-project design, not additional native game facts. The standalone settings.tsv was inaccessible in the original pass; the supplied handoff subsequently provided all 74 rows, byte-identical to the retained settings/settings.tsv (see [native-control reference](archive-native-control-ui-reference.md)). Native catalog E19 is an address/source index, not necessarily a standalone new system finding. Keep original hierarchy records and source distinctions in subsequent work.

## Pass 9: preserved filename inventory

The complete named-resource index is now in [archive-resource-filenames.txt](archive-resource-filenames.txt). Recovered by indexed reads of all 2032 rendered source lines, removing blank lines and the single UNKNOWN??? placeholder, trimming whitespace and sorting names with original case preserved. Verified 2023 distinct entries after GitHub readback. This derived text inventory is not a raw-byte reproduction of filelist.txt and contains no original archive payloads.
