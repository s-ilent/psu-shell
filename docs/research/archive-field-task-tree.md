# Field task tree — recovered runtime census

2026-12-16 archive recovery, complementing [the archive reconciliation](archive-game-systems.md) and [native timing](../../research/aoti-offline/TIMING.md).

## Source and scope

Recovered owner Library artifact `tasks-field.json`, 665426 bytes, SHA-256 `fb036ca753490ea006ad51f9b5479c33a41ee19dc956affbb1f40b11ea5a5743`. The original capture is retained outside Git. Python standard-library JSON traversal and grouping of existing observations; no fresh game execution. The field callback 0x004699B0 and root parent 0x00D61C48 match the AOTI offline reference in TIMING.md. This file does not itself embed the executable hash, capture build identity or map/mission name. Treat these as archived offline-reference-shaped observations, not a new fingerprint or ABI receipt. Do not transpose to other profiles or infer a task's behavior solely from its RTTI name.

Five snapshots, all state 5, zero reported walker issues. Each has 346 nodes, 136 distinct RTTI strings, 136 distinct vtables. Ordered address, parent, sibling, first-child, RTTI, vtable and recorded slot values are identical across all five snapshots. Flags differ. Tick start/end: 1797/1798, 1829/1830, 1860/1860, 1891/1891, 1921/1921; only the last three satisfy the recorded same-tick/state/root flag. A snapshot is not an atomic global simulation observation. This is one stable task forest over the sampled interval, not proof of universal lifetime or coverage.

## Root-level groups

Ten root children are instances of TTask (vtable 0x008B521C). Ordinals below are the order in this capture only; descriptive names are analyst labels, not recovered engine category identifiers, and are unrelated to the ordered rendering dispatcher's 64 buckets. Counts include each root.

| Root | Nodes | Immediate children | Observed content |
|---:|---:|---:|---|
| 1 | 34 | 13 | Permanent, quest, text/chat, audio loading, vibration, LOD and font tasks |
| 2 | 26 | 24 | Stage/game/item/resource managers, vehicle, flags, motion/NPC loaders |
| 3 | 4 | 2 | Camera manager, play camera, joint camera |
| 4 | 23 | 20 | Light, screen effects, YPD event, fog, radar, sound |
| 5 | 25 | 2 | Terrain display and terrain task |
| 6 | 4 | 1 | Player pad, radar object and vital gauge |
| 7 | 179 | 22 | Object/particle managers, setter hierarchy, inventory items |
| 8 | 1 | 0 | Empty in this capture |
| 9 | 48 | 1 | Window controller and UI subtree |
| 10 | 2 | 1 | Actor damage manager |

Depth distribution (0 through 5): 10, 86, 48, 167, 21, 14. Sum 346.

## Quest and mission scripting

Root 1 contains TQuestManager -> TQuestScriptVM -> 18 direct child instances. Each appears once in the capture. This is concrete runtime parentage, not a decoded script language or proof of direct function calls between tasks.

| RTTI class | Observed vtable |
|---|---|
| TQuestManager | 0x008C57D8 |
| TQuestScriptVM | 0x008C3360 |
| TQuestMovie | 0x008C5268 |
| TQuestEvent | 0x008C4E50 |
| TQuestSubTitle | 0x008C54E8 |
| TQuestRender | 0x008C5408 |
| TQuestFukidasi | 0x008C521C |
| TQuestSystemWindow | 0x008C5534 |
| TQuestDialogWindow | 0x008C4E00 |
| TQuestCamera | 0x008C4D40 |
| TQuestCollision | 0x008C4D8C |
| TQuestPlayer | 0x008C5370 |
| TQuestApc | 0x008C4CF8 |
| TQuestObject | 0x008C52DC |
| TQuestWork | 0x008C55D8 |
| TQuestRealEvent | 0x008C53BC |
| TQuestSequence | 0x008C5454 |
| TQuestShop | 0x008C54A0 |
| TQuestVoice | 0x008C5584 |
| TQuestParty | 0x008C5328 |

TQuestUnitTelop (0x008E8388) is a separate sibling of TQuestManager, not a direct VM child. Other root-1 children: TPermanentTask, TFadeSystem, TFontManager, TTextInputKeyTask (owns TTextInputHardKey), TTextInputKeyAnalyze, TInputMethodTask, TTextInputTask, TChatCtrlTask, TSoundLoadCtrl, TPadVibManager, TPlayerLODCtrl. No opcode table, bytecode ABI or script execution semantics recovered by the census.

## Stage, object placement and collision

Root 2 includes TStageManager, TItemExchangeManager, TShopControl, TMainGameCtrl, TParticleCommonTask, TItemManage, TPlayerDrawingResourceManager (one TPlayerDrawingResourceNbl child), TApcGuildCard, TVehicleManagerClient, TCameraTaskZoomNPC/Goal/Shop, TFlagManager, six TPlyMotLoadTask, TStageFade and four TObjNpcLoadTask. Loader task count is not a count of loaded resources.

Root 5: TLandParentDisplayer owns 22 TLandDisplayerTask children; TLandTask is a separate sibling. The capture does not establish one child per logical stage block.

Root 7: TObjEventSceneChange, TObjPartyWaitManager, TObjModelShader and TObjParticleManager are siblings of TSetterGlid@TSetterDatabase (literal RTTI spelling, not corrected to Grid). The setter task owns 12 TSetterGroup children, which own the following 139 directly placed-object task instances:

| Class | Instances |
|---|---:|
| TObjColliChair | 40 |
| TObjUnbreak | 20 |
| TObjLODModelPlayer | 17 |
| TObjColliEvent | 15 |
| TObjColliStartWithEvent | 12 |
| TObjNameBoard | 11 |
| TObjColliGoalWithEvent | 7 |
| TObjNpc | 7 |
| TObjDoor | 4 |
| TObjColliBlock | 4 |
| TObjSavePoint | 1 |
| TObjCureMachinePP | 1 |

Four doors and the save point each own a TRadarMapObject child. The hierarchy also contains 17 item tasks at root-7 immediate-child level (TItemWpnKnock 2, TItemWpnSubGun 1, TItemWpnTech 1, TItemShield 1, TItemConsume 5, TItemTrap 1, TItemToolGoggle 1, TItem 2, TItemCostume 3). Do not interpret those as an exhaustive inventory or proof of equipped state. No enemy task class appears by name in this particular census; this does not show that enemies are not tasks elsewhere.

Root 6: TPlayerPad owns TRadarMapObject and TVitalGaugeDrawManager. Root 10: TActorDamageManager alone under its own TTask group. This separates the observed placement of player control and damage ownership from item objects and UI; actual damage formulas, hit testing, player capacity, setter activation and placement format are unverified here.

## Camera, rendering and YPD

Root 3 contains TCameraManager (child TCameraTaskPlay) and TJointCamera as siblings. The three NPC/goal/shop zoom-camera tasks are in root 2, not children of TCameraManager in this sample.

Root 4 direct children: TLightManager, TBlur, TDepthOfField, TDynamicEnvMap, TGlare, TLensflare, TScreenFog, TScreenSwing, TShadowMap, TShadowVolumeDraw, TTransparent, TVolumeShadow, TCinemaScope, TYPDEvent, TYPDEventWatcher, TFogManager, TRadarMapManager (TRadarMapMaskDisplayer and TRadarMapPlayerDirection children), TStageSound, TWindowStopWatch, TPlayerLODModelShader. In particular TYPDEvent and TYPDEventWatcher are live sibling objects in the same root as screen effects; TParticleCommonTask and TObjParticleManager are elsewhere. This supports treating event, common-resource and object-particle owners separately. It does not prove ownership of individual emitter instances or that any screen effect executes visibly. See [PR #210](https://github.com/s-ilent/psu-shell-dev/pull/210) for the separate native YPD interface and [PR #170](https://github.com/s-ilent/psu-shell-dev/pull/170) for the resource layout.

## UI subtree

Root 9 contains TWindowCtrl. Its subtree includes TWindowScreen, TShadowBoard, TIconManager, TCutInChatCtrl, TCutInChatSystemTask, TFukidasiCtrl, TWindowPlayerCtrl, TWindowLockOn, TWindowLockOnInfo, TWindowFPS, TBroadCast, TWindowKeyCtrl, TWindowKey (3), TVitalGaugeMain, TStatusIcon (7), TVitalGaugeParty, TVitalGaugeSub (6), TWindowActionPalette, TWindowAP, TWindowAPHelp (7), TWindowAPSmallHelp, TWindowCP, TAPEffect (3), TInfoIcon, TMainMenu. Counts are subtree aggregates, not direct-child assertions.

## Recorded virtual entries — identification only

The raw capture records the first eight vtable entries for each task. Selected anchors below are useful as research starting points, not inferred ABI or hook authorization. In this table +04 and +08 are byte offsets, not slot indices; 0x005E9310 recurs across many classes and its semantics were not checked here.

| Class | Vtable | +00 | +04 | +08 |
|---|---|---|---|---|
| TQuestScriptVM | 008C3360 | 005DF8F0 | 005DF8E0 | 005E9310 |
| TSetterGlid@TSetterDatabase | 008B4F5C | 00550DE0 | 005E9310 | 005E9310 |
| TSetterGroup | 008B4F98 | 00551890 | 00551C60 | 005E9310 |
| TActorDamageManager | 008A3BEC | 00478F70 | 00479000 | 005E9310 |
| TPlayerPad | 008B3BDC | 0052B3F0 | 0051ABA0 | 0051B100 |
| TObjParticleManager | 008B2EF4 | 0050C9B0 | 0050C5B0 | 005E9310 |
| TYPDEvent | 008AE224 | 004B42E0 | 004B43E0 | 005E9310 |
| TYPDEventWatcher | 008AE254 | 004B4A60 | 005E9310 | 004B4AA0 |
| TParticleCommonTask | 008E339C | 006393D0 | 006394B0 | 005E9310 |
| TStageManager | 008B509C | 00552B40 | 00552CA0 | 005E9310 |
| TMainGameCtrl | 008A312C | 0046A430 | 0046A480 | 005E9310 |
| TItemManage | 008AFED8 | 004C97D0 | 004C95C0 | 005E9310 |
| TCameraManager | 008ACBA4 | 00489D70 | 00489DC0 | 00489E90 |

PR [#130](https://github.com/s-ilent/psu-shell-dev/pull/130) NATIVE-UPDATE-RATES.md independently documents field calls through 0x5545A0 -> 0x553FB0 (virtual +4) and 0x554600 -> 0x554030 (virtual +8). This corroborates the old traversal report; it does not establish that every task's update or render behavior is confined to those slots.

## Task flag observations and limits

At the third snapshot, flags distribution is 0x0400:130, 0x0100:98, 0x0000:97, 0x0108:17, 0x0520:4. Fifteen post/overlay-related instances (including TBlur, TDepthOfField, TDynamicEnvMap, TGlare, TLensflare, TScreenFog, TScreenSwing, TShadowVolumeDraw, TTransparent, TVolumeShadow, TCinemaScope, TYPDEvent and three radar tasks) change 0x0100 -> 0 across snapshots one and two and remain zero. Some placed-object tasks transiently acquire bit 0x0100 in snapshot two. The first two samples crossed ticks; none of these observations proves an enable bit, draw bit, pause bit or a particular transition writer. Do not infer that DoF rendered from task presence or flags alone.

## Archive reconciliation receipt

- Older full source snapshot `psu-shell-dev-4797b386da72bbad016be9d2172ed4bd40fc4935.zip`: corresponding Git tree compared with main tree 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54. No tracked blobs in docs/, research/, graphics/research/ or evidence/ removed. Three changed docs/research paths (WORKSTREAMS.md, research README and semantic symbols) are existing updated records, not missing files.
- Reconstructed the six complete markdown/JSON research files from `track-c-source-handoff.txt` and `track-c-live-handoff.txt` (base64 chunk records, ordered by index). Five are byte-identical Git blobs on main: native-renderer-anchors.json, runtime-render-buckets-0812.json, shader-manager-table.json, skin-palette-anchors.json, live-material-effects.md. renderer-notes.md differs; older note is historical source, check later design/notes before duplicating. No old implementation imported.
- `PSU-Codex-handoff.zip` is an early UI v0.9 / settings v0.4 source-and-evidence archive, not a hidden general game-system monograph. Historical shared font wrapper provenance is useful but should be reconciled with existing FONT.md, UI.md and coverage notes before promotion.
- Three materialized older pasted-text files were runtime graphics/UI captures, not prose transcripts. Keep raw logs local; do not commit them. Other archived releases and pasted files remain to be inspected.
- `PSU-AOTI-native-research.zip` and `psu-modernization-handoff.zip` were found in Library metadata but raw-byte materialization failed. No claim about their actual contents. The archived native catalog and architecture export likewise could not be materialized in this pass.

No runtime code, raw capture, retail assets, binary or third-party source added. No fresh game execution, build or native verification. Next: compare the recovered task identities against the pinned RTTI census and static scheduler topology, then use the mission/object/particle manager split as navigation for future native research.

## Third archive pass — verification and execution census recovered

See [native task execution and field rendering](archive-task-execution.md). The original B1.1 verification receipt and exact offline executable were recovered; all 1,088 distinct captured slot entries freshly match the pinned PE. Task flags and dispatch were rechecked statically, and the B1.4/B1.5 audits now map the observed ordered callback classes to rendering groups. This follow-up supersedes the earlier pass's lack of native verification for those slot values only.
