# Resource loading, character creation, vehicles and My Room — recovered class topology

Archive recovery pass 7, 2026-12-16. Companion to [quest/actor/resource topology](archive-quest-actor-resource-topology.md), [combat and state topology](archive-combat-item-state-topology.md), and [field task tree](archive-field-task-tree.md).

Sources: indexed owner Library PSU-AOTI-RTTI-Census.json (3,390,456 bytes; schema 1; 130633 rendered lines; declares reference PE SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32, preferred image VAs), and complete indexed filelist.txt (2032 rendered lines). Raw export was unavailable in earlier passes. Parsed complete individual primary-vtable JSON records, preserving literal names. Offsets below are RTTI base displacements relative to the complete object, not decoded member fields. Source line anchors refer to the indexed text, not file byte offsets. No fresh PE extraction, gameplay execution or decoded asset contents in this pass.

Main checked at 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54. Existing selected RTTI map evidence/coverage/rtti-vtables.json covers five character-creation window names and 46 My Room menu names, but not the resource task, vehicle, or room-object families below. Existing CHARACTER-PALETTES.md, CHARACTER-PALETTE-PIPELINE.md, CHARACTER-TEXTURES.md and REGISTRY-VEHICLE.md remain authoritative for actual decoded behavior. This note adds inheritance/ownership distinctions rather than duplicating UI vtable lists or registry code.

## Resource loading and storage abstractions

| Class | Primary vtable | Recovered base chain |
|---|---|---|
| TNBLManager | 008B2728 | TTask |
| TPlayerDrawingResourceManager | 008B46C0 | TTask |
| TPlayerDrawingResourceNbl | 008B4710 | TTask |
| TObjNpcLoadTask | 008B3050 | TTask |
| TPlyMotLoadTask | 008C64B8 | TTask |
| TEnemyNBLLoader | 008E1E04 | TTask |
| stNBLPressArchive | 008B4C50 | stFileReqClient |
| stFileReqClient | 008B4C60 | Self only |
| TGameMemoryCardResource | 008C31C4 | TMemoryCardResource -> IMemoryCardResource |
| TPatchMemoryCardResource | 008C32F4 | TMemoryCardResource -> IMemoryCardResource |

Source primary record ends 64139, 68872, 68905, 65822, 97004, 98435, 69441, 69464, 92474, 92550. Player drawing manager and per-NBL resource task are siblings in the inheritance sense, not derived from one another. stNBLPressArchive is not a TTask in its recorded hierarchy; neither are the two memory-card resource implementations. Keep file requests, archive objects, task scheduling and resource ownership distinct. No asynchronous I/O protocol, allocator contract, archive decoder or cache lifetime inferred here. The word Patch in the resource type is not evidence that any particular patch mechanism is enabled.

## Character creation

The later [matched player and creation filename cohorts](../../research/compatibility/CHARACTER-RESOURCE-LAYOUTS.md#coherent-player-motion-and-character-creation-filename-sets) identify partsinfo, looks, figure_male/female, selectable, feature .xnf/.xng and associated eye/eyebrow/eyelash resource names. Two creation archives differ only by faceset.xnr at filename level; actual payload/version equality and slider semantics remain unverified. The [NPC cohort](../../research/compatibility/CHARACTER-RESOURCE-LAYOUTS.md#npc-model-and-parameter-resource-cohorts) separately identifies 279 matching parameter/file-list/model groups.

| Class | Primary vtable | Base chain |
|---|---|---|
| TCharaMakeCtrl | 008A339C | TModeCtrlBase -> TTask |
| TCharaMakeCamera | 008A33F0 | TTask |
| TCharaMakeDollCamera | 008A3424 | TCharaMakeCamera -> TTask |
| TCharaMakeDoll | 008A3470 | TTask |
| TWindowCharaMake | 008BC6F0 | TTask |
| TWindowCharaMakeCore | 008BC7E0 | TTask +0, TCSDCtrl +0x20 |
| TWindowCharaMakeBack | 008BC73C | TWindowCharaMakeCore |
| TWindowCharaMakeEdit | 008BC838 | TWindowCharaMakeCore |
| TWindowCharaMakeRace | 008BCF48 | TWindowCharaMakeCore |

All inspected primary chains have displacement zero. Only the three core-derived windows inherit the core's TCSDCtrl at +0x20; TWindowCharaMake itself does not contain that base in its record. Controller, preview doll and camera are independently identifiable task classes; do not confuse them with the UI or assume the preview doll derives from TPlayer. These are type relationships, not proven runtime task parentage. Source record ends 52124–52233 and 85214–85618.

Filename candidates in complete historical index: ga_PlyCommon.nbl, ga_PlyMakeCommon.nbl, ga_PlyMakeCommonPal.nbl, ga_apc_chara.nbl, xf_playerlod_01.nbl, xf_playerlod_02.nbl, xf_playerlod_03.nbl, xf_playerlod_online.nbl, xa_CHARAMAKE.adx. Prior palette/texture notes carry actual decoded material and rendering evidence; these filenames only navigate additional original resources. No mapping from a particular file to a particular class constructor is established.

## Vehicles

TVehicleBase -> TObjBase -> TActor3D -> TActor -> TTaskInfo -> TTask (all at +0); TVehicleNetBase derives from TVehicleBase. All examined complete vehicles preserve the world-object secondary bases: TSituation3D +0x50, TSetterInterface / TSetterBaseInterface / ISetterManage +0x140, ISetterEditor +0x144, TOwnObjInterface +0x19C.

| Class | Primary vtable | Direct base |
|---|---|---|
| TVehicleBase | 008B5504 | TObjBase |
| TVehicleNetBase | 008B59C4 | TVehicleBase |
| TVehicleAirboard | 008A1FF4 | TVehicleNetBase |
| TVehicleBike | 008A226C | TVehicleNetBase |
| TVehicleBikeWater | 008A2504 | TVehicleBike |
| TVehicleBikeLand | 008A2734 | TVehicleBike |
| TVehicleHorse | 008A2A0C | TVehicleNetBase |
| TVehicleTank | 008A2C5C | TVehicleNetBase |
| TVehicleBikeFront | 008A243C | TTaskModel |
| TCameraTaskVehicle | 008ACCA4 | TTask |
| TVehicleBodyCtrl | 008B56DC | Self only |
| TVehicleBodyCtrlHorse | 008B571C | TVehicleBodyCtrl |
| TVehicleBodyCtrlHover | 008B575C | TVehicleBodyCtrl |
| TVehicleTireBase | 008B5BFC | Self only |
| TVehicleTireHover | 008B5C14 | TVehicleTireBase |

TVehicleBikeFront is a separate model task, with TTask +0 and TSituation3D +0x20 inherited through TTaskModel, not a subclass of TVehicleBike. Body and tyre controller records do not contain TTask. No physics or steering equations inferred. Source ends 47640–51671, 54510, 71443–71532, 72485, 72670–72703.

Management and particle interfaces:

| Class | Primary vtable | Base subobjects |
|---|---|---|
| TVehicleManagerClient | 008B58CC | TVehicleManagerInterface +0; TTask +4; TVehicleManagerBase +0x24 |
| TVehicleManagerNull | 008B579C | TVehicleManagerInterface +0 |
| TVehicleManagerServer | 008EFD3C | TVehicleManagerBase +0 |
| TVehicleParticleManager | 008B5B9C | TObjParticleManagerBase -> TTask +0; TVehicleParticleManagerInterface +0x30 |
| TVehicleParticleManagerNull | 008B5BD4 | TVehicleParticleManagerInterface +0 |
| TServerActorVehicle | 008EEFF4 | TServerActorObjBase -> TServerActor +0 |

TVehicleManagerBase 008B5814, TVehicleManagerInterface 008B581C and TVehicleParticleManagerInterface 008B5BE8 are self-only hierarchy records. The client manager's task base is displaced by four bytes, whereas the particle manager's task base is at zero. The particle manager's secondary offset independently agrees with the historical static constructor and interface getter documented in REGISTRY-VEHICLE.md; that document already establishes the 48-handle 6x8 semantic grid and shared registry capacity. Do not duplicate or reinterpret those as an arbitrary vehicle or particle budget. Source ends 71565–71770, 72591–72647, 128083, 129960. Client/server/net/null class names do not prove active networking or a specific fallback dispatch.

Exact filename candidates: ss_vehicle_airboard.nbl, ss_vehicle_bike.nbl, ss_vehicle_bike_w.nbl, ss_vehicle_horse.nbl, ss_vehicle_tank.nbl; xa_VEHICLE_ANIMAL.adx, xa_VEHICLE_BIKE.adx, xa_VEHICLE_CAR.adx. No one-to-one resource mapping or sound-selection rules established.

### Named vehicle resource families

The recovered [AOTI identity manifest](archive-aoti-resource-identities.tsv) identifies five archives whose original indexed members contain distinct parameter tables:

| Archive | Members | Parameter member | DAT/XNT same-stem pairs |
|---|---:|---|---:|
| ss_vehicle_airboard.nbl | 16 | vehicle_airboard_param.xnr | 3 |
| ss_vehicle_bike.nbl | 34 | vehicle_bike_param.xnr | 7 |
| ss_vehicle_bike_w.nbl | 35 | vehicle_bike_param.xnr | 7 |
| ss_vehicle_horse.nbl | 19 | vehicle_horse_param.xnr | 2 |
| ss_vehicle_tank.nbl | 28 | vehicle_tank_param.xnr | 5 |

The bike_w filename set differs from bike solely by eff_en_com_ti04.xvr. This is not evidence of binary equivalence or of selection rules. Both bike archives contain front/rear model/name/texture-list sets and authored backfire, boost, brake, groundfog, ridefog and turn stems. The airboard has air_board, air_board_groundfog and air_board_st pairs; the horse contains six XNM names for Runga breath, damage, run, stay and stayeat, plus breath/run effect pairs. The tank has ob_vtx_all_striker model/name/list and separate brake, bullet, bullet_fog, fog and groundfog effect pairs. All of the indexed vehicle DATs have a same-stem XNT, but their actual signatures and native binding remain unverified. Preserve original archive identity (especially bike variants); the parameter member names do not establish speed, acceleration or steering field offsets. The [native vehicle registry](../../research/aoti-offline/REGISTRY-VEHICLE.md) remains the separate authority for runtime grids.

## My Room: area, objects, effects and interfaces

The separate filename cohort 4259e94eed727de0a84956479153b987 contains 26 pemr NOM members and both MotTbl_pemr00_COMMON_M/W.xnr motion tables; see the [character-resource acquisition reference](../../research/compatibility/CHARACTER-RESOURCE-LAYOUTS.md#coherent-player-motion-and-character-creation-filename-sets). These are concrete asset names, not decoded room-object action bindings.

| Class | Primary vtable | Base topology |
|---|---|---|
| TAreaMyRoom | 008A3814 | TAreaObject -> TAreaSequcenceInterface -> IAreaSequcenceInterface |
| TMyRoom | 008E8C28 | TTask |
| TMyRoom2D | 008E8D14 | TTask +0; TMyRoomSender +0x20 |
| TMyRoomCelestialSphereDisp | 008E8D74 | TTask +0; TSituation3D +0x20 |
| TMyRoomEffect | 008E8DC8 | TTask +0; TSituation3D +0x20 |
| TMyRoomEffectDisp | 008E8E10 | TTask +0; TSituation3D +0x20 |
| TMyRoomEffectModel | 008E8E5C | TTask +0; TSituation3D +0x20 |
| TMyRoomObject | 008E8FD0 | TTask +0; TSituation3D +0x20 |
| TMyRoomObjectDisp | 008E9018 | TTask +0; TSituation3D +0x20 |
| TMyRoomObjectExCtrl | 008E905C | TTask |
| TMyRoomObjectReact | 008E9104 | TObjBase |
| TMyRoomObjectReactChair | 008E9300 | TTask |
| TMyRoomSender | 008E9348 | Self only |
| TMyRoomManageClient | 008E8EBC | TMyRoomManager |
| TMyRoomManager | 008EFE94 | Self only |

Literal spellings Sequcence and ManageClient preserved. Plain room display/object/effect classes share the shorter TTask/TSituation3D layout; interactive React class instead uses the full world-object hierarchy (+0x50 situation, +0x140 setter, +0x144 editor, +0x19C own-object interface). TMyRoomObjectReactChair is not derived from TMyRoomObjectReact in the recovered record. Source ends 52471, 101985–103374, 130175.

Room placement:
- TMyRoomSetter (008E93B4), TMyRoomSetterCamera (008E959C), TMyRoomSetterIlminas (008E980C) each directly derive from TObjBase with the same complete secondary offsets as ordinary placed objects.
- TMyRoomSetterDisp (008E9764) instead contains TTask +0, TSituation3D +0x20 and TSetterInterface / TSetterBaseInterface / ISetterManage +0x10C, ISetterEditor +0x110. Do not reuse the ordinary object's +0x140 setter adjustment here.
- Source ends 104039, 104704, 105036, 105701.

Menu inheritance adds semantic context to the existing coverage vtables. TMyRoomMenuBase 008E99C4 contains TTask +0, TMyRoomSender +0x20 and TWindowEventCallback +0x2C. CommonBox (008E9C6C), Probo (008EA3BC), Product (008EA634), Shop (008EAC3C), Terminal (008EB01C) directly derive from it. JukeBox (008EA014), SetObject (008EAB3C), SetObjectEx (008EABBC) derive via TMyRoomMenuItemListBase -> TMyRoomMenuListBase -> TMyRoomMenuBase; GachaGacha (008E9CEC) adds TMyRoomMenuObjectBase above the item-list base. Names identify classes but not availability of features in offline mode. Source ends 105860–115259.

Interactive furniture:
- TMyRoomObjectGimmick 008EB5C4 contains TTask +0 and TMyRoomSender +0x20.
- TMyRoomObjectActionHolder 008EB284 derives from Gimmick.
- ActionPeriodical 008EB304, ActionWithAP 008EB37C, ChatPerceive 008EB3EC, Clock 008EB51C, HealthMeter 008EB624 (TMyRoomObject prefix) directly derive from ActionHolder.
- AlarmClock 008EB45C and WallClock 008EB4BC derive from Clock. All inspected members inherit the same sender offset. No periodic timing, chat behaviour, object inventory, room network state or feature availability established. Source ends 116361–117369.

The named archive identities have now been joined to the original filename index. xa_MYROOM.adx and su_PlyExtMyRoom.nbl remain separate music and player-motion acquisition targets. The four xf_myroom archives contain distinct data:

| Archive | Indexed members | Containing directories |
|---|---:|---:|
| xf_myroom.afs | 11 BIN | 11 |
| xf_myroom_common.afs | 122 | 22 |
| xf_myroom_effect.afs | 159 | 27 |
| xf_myroom_objpack.afs | 2555 | 289 |

xf_myroom.afs contains ten MyRoomText_<locale>.bin entries in separate locale directories, plus xx_object_info.nbl_ext/x_myroom_obj_info.bin. The latter is a concrete undecoded object-info resource; it must not be treated as a save file or assumed to use the native text table grammar solely from its suffix.

Common archive directories span myroom_c000..c021. They include five base/colour-marker families, console objects, Colony/Parum/Neudaiz/Moatoob sky models, frames, cursors and placement plates. All 22 have XNJ; seven have XNM and six XNV. The object pack has 289 myroom_m-prefixed directories, all with XNJ/XNT/XVR, 126 also with XNM and 103 with XNV. Do not equate those counts with the number of placeable items or mutually exclusive animations.

The effect archive includes 12 myroom_lv directories, feeding/peet/4th effect groups, nine pbox groups and three other object groups. Of its 27 directories, 15 contain DAT, 13 XNJ, one XNM and 12 XNV. All 15 DAT members have a same-directory, same-stem XNT. These are acquisition targets for room UI, furniture models, animation, effect and authored object metadata; native placement restrictions, interaction, synthesis/feed logic, state persistence and item-to-object mapping remain unverified.

Reproduce these cohorts with [verify_named_actor_index.py](../../research/compatibility/verify_named_actor_index.py), using the pinned Archive Explorer ZIP and the restored AOTI manifest. No new native class layout or runtime owner inferred from these names.

## Disposition

The recovered evidence provides distinct resource/load task classes, character creation controller/preview/window classes, vehicle manager and particle interfaces, and room display/interaction/placement/action classes. It does not recover general memory allocator internals, IO queue schemas, actual character construction parameters, vehicle physics, or room save protocols. No game code, raw JSON, proprietary assets or executable bytes committed; no runtime or build test claimed. Keep structural evidence separate from semantic research. Avoid re-importing already documented vehicle registry limits and UI vtables.
