# Combat, enemy, item and save-system class topology

2026-12-16 archive recovery pass 6. Continuation of [quest/actor/resource topology](archive-quest-actor-resource-topology.md) and [live task tree](archive-field-task-tree.md). Source is the owner Library PSU-AOTI-RTTI-Census.json (3,390,456 bytes, schema 1, 130633 rendered lines, declares offline PE SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32). Recovered indexed text, parsed complete individual base-descriptor records. All offsets in selected records are nonvirtual base displacements, not arbitrary field offsets. VAs are preferred image addresses. No fresh native execution or binary extraction in this pass. RTTI identifies compiled classes/inheritance, not instantiated objects, transition graphs, or behavioral semantics. All line anchors refer to the indexed representation, not raw-byte offsets.

Main tree 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54 checked: selected coverage catalogue evidence/coverage/rtti-vtables.json (219 classes) contains only TItemExchangeSubWindowEvCb, TItemExchangeWindowMessage, TItemPutWindowCallback, TStatusDispMainMenuRight among the relevant enemy/boss/item/status/damage/combo/motion prefixes. Existing STATUS-PROFILES.md is UI status rendering, not combat status flags. Existing timing/YPD/character references remain authoritative for decoded behavior. Open feature branches may overlap; this is a shared reference, not new feature work.

Independent authored-resource leads: [enemy action, damage-reaction and sound layouts](../../research/compatibility/ARCHIVE-EXPLORER-REFERENCE.md#enemy-action-damage-reaction-and-sound-resource-layouts), [enemy statistics and boss decision graphs](../../research/compatibility/ARCHIVE-EXPLORER-REFERENCE.md#enemy-statistics-hit-volumes-and-boss-decision-resource-layouts), [item, weapon, Photon Art and drop layouts](../../research/compatibility/ITEM-RESOURCE-LAYOUTS.md). The parser's field names and serialized IDs do not establish native object offsets or game formulas. The later [enemy stat-order and acquisition cross-check](../../research/compatibility/ARCHIVE-EXPLORER-REFERENCE.md#enemy-level-stat-labels-and-raw-indices) establishes source-editor stat labels and 136 coherent six-family enemy filename cohorts. The [item cohort](../../research/compatibility/ITEM-RESOURCE-LAYOUTS.md#verified-complete-item-filename-cohorts) independently identifies the 91 shared item-resource names. These support acquisition of matched samples, not verified combat formulas.

## Enemy control modes

The contiguous records at lines 98524–99174 contain 21 primary vtables, one base and twenty derived classes. All twenty complete hierarchy records parsed and each directly inherits TEnemyCtrlModeBase at offset zero, without TTask in its hierarchy. This is a polymorphic mode family, not evidence of a specific mode enum, state transition graph, owner field or update frequency.

| TEnemyCtrlMode suffix | Primary vtable |
|---|---|
| Base | 008E2EDC |
| Appear | 008E2EBC |
| Battle | 008E2EFC |
| Charm | 008E2F1C |
| Damage | 008E2F3C |
| Dead | 008E2F5C |
| End | 008E2F7C |
| Escape | 008E2F9C |
| EscapeGate | 008E2FBC |
| Free | 008E2FDC |
| Freeze | 008E2FFC |
| Gather | 008E301C |
| Guard | 008E303C |
| Hide | 008E305C |
| None | 008E307C |
| PreBattle | 008E309C |
| Return | 008E30BC |
| ReturnGate | 008E30DC |
| ReturnHide | 008E30FC |
| Sleep | 008E311C |
| Stan | 008E313C |

Stan is the literal RTTI spelling. Do not normalize symbols or assign numeric IDs based on vtable ordering.

Other related hierarchies:
- TEnemyComponent 008C8E3C -> TActor -> TTaskInfo -> TTask (all +0). Unlike player-derived classes, this record does not derive from TActor3D. No claim of how the component obtains spatial transforms.
- TEnemyManager 008E1DC4 and TEnemyNBLLoader 008E1E04 each derive from TTask. Separate management and loading identities, but no decoded ownership field or asynchronous I/O behavior.
- TEnemyGateway 008E3198 contains TTask +0 and TSetterInterface +0x20, the latter via TSetterBaseInterface contains ISetterManage +0x20 and ISetterEditor +0x24. This differs from TObjBase setter offsets +0x140/+0x144; generic setter code must respect the actual interface pointer. Do not infer spawn or gate logic from name.
- TApcActionBase 008C6988 and TApcManager 008C69C8 each have only self in the inspected hierarchy. TApc actor hierarchy is documented in the preceding pass; no specific partner AI state implementation decoded here.
- TActorDamageManager 008A3BEC -> TTask; TDamageCollision 008B2CC0 -> TSearchCollision 008B3044, without a task base. These are separate class families, not verified direct caller/callee relationships.

Source record ends: 98369/98402/98435, 99393, 97618/97641, 64635/65789, 53014.

## Boss actor, part and action hierarchies

The archived primary records establish several different layers, not one universal TActor3D boss implementation.

| Class | Primary vtable | Direct base / secondary base evidence |
|---|---|---|
| TBossInterface | 008A3C9C | TActor +0, TStatusAttribute +0x50 |
| TBossForm1 | 0089E414 | TBossInterface +0, TAction +0x90 |
| TBossDragonBase | 0089E55C | TBossForm1 |
| TBossDualHeadDragon | 0089E9DC | TBossDragonBase |
| TBossParmDragon | 0089EC24 | TBossDragonBase |
| TBossForm1Parts | 0089E4F4 | TSituation3D +0, TAction +0xEC |
| TBossDragonBody | 0089E6F0 | TBossForm1Parts |
| TBossDragonHead | 0089E7B4 | TBossForm1Parts |
| TBossDragonTail | 0089E830 | TBossForm1Parts |
| TBossDragonCtrlBase | 0089E72C | TAction |
| TBossDualHeadDragonCtrl | 0089EB94 | TBossDragonCtrlBase |
| TBossParmDragonCtrl | 0089EDB4 | TBossDragonCtrlBase |
| TBossComponent | 008A3FEC | TBossInterface |
| TBossComponentPtclSnd | 008A4108 | TTask |
| TAction | 008B5124 | Self only |
| TBossActionInterface | 008A3FD0 | Self only |

TBossInterface primary chain is TActor -> TTaskInfo -> TTask, not TActor3D. TBossForm1Parts and its three inspected dragon subclasses have no TTask base; their situation and action subobjects are separate from the main actor's status and action bases. Controller classes derive from TAction, not from the boss actor class. TBossComponentPtclSnd is a separate task type; its name suggests particle/sound responsibilities but no implementation or link to particular bosses verified. Source lines 36312–37736, 53226/53945/54091/54223/70342.

Dulk Fakis illustrates another hierarchy:
- TBossDulkFakis1 (0089FC6C) and TBossDulkFakis2 (008A0AA4) each derive from TBossComponent -> TBossInterface. Both preserve TStatusAttribute +0x50; neither has the TBossForm1 TAction +0x90 base.
- Each has On and Off subclasses: phase 1 0089FD34 / 0089FDFC; phase 2 008A0B74 / 008A0C44. Names do not prove an online/offline interpretation, activation condition or actual phase selection.
- Separate Ctrl classes 0089FF34 / 008A0D90 derive from TAction.
- Phase-1 TentacleManager 008A0004 and Tentacle 008A000C are self-only records, not task subclasses.
- Six inspected phase-2 action classes each directly derive from TBossActionInterface: BodyNear 008A0FC4, ChangeAirraid 008A101C, AirraidToMelee 008A1030, MeleeForward 008A1164, Missile 008A118C, SonicBoom 008A130C. These class names expose a modular action architecture but not move rules, sequence, targeting or selection probabilities.
- Source record ends 40141–40592, 43595–44495.

## Items: inventory objects vs indirect processing

All selected item/equipment base chains are at offset zero. The complete records make a critical distinction between equipped items, action items, indirect processors and separate manager interfaces.

- TTask -> TItem (008AFA54) -> TItemEquipBase (008AFD6C) -> TItemActionBase (008AFBAC) -> TItemWeapon (008B0BA4), read from base to derived.
- TItemCostume 008B02E4, TItemLineUnit 008B0454, TItemShield 008B05C4 directly derive from TItemEquipBase.
- TItemConsume 008B016C and TItemTrap 008B0A34 directly derive from TItemActionBase.
- TItemWpnKnock 008B1354, TItemWpnSubGun 008B15A4, TItemWpnTech 008B172C and TItemWpnMagAuto 008B202C directly derive from TItemWeapon.
- TItemWpnKnockSpecial 008B156C is a self-only base; TItemWpnWhip 008B18B0 and TItemWpnSlicer 008B1550 derive from it and do not contain TItemWeapon or TTask in those records. TItemWpnWhipNode 008B18F4 is self-only. Do not presume these are complete inventory weapon tasks; actual composition/ownership remains open.

Indirect processor hierarchy:
- TItemIndirectProcBase 008AFD50 is self-only.
- TItemBulletBase 008AFD20 and TItemTechBase 008B0110 directly derive from it.
- Arrow 008B1910, Card 008B1940, Grenade 008B1970, Machine 008B19A0 and Normal 008B19D0 (TItemBullet prefix) derive from TItemBulletBase.
- TItemBulletSlicer 008B1A08 instead directly derives from TTask, not TItemBulletBase.
- TItemTechChase 008B1A54, Front 008B1C30, Point 008B1C60, Round 008B1C94, Straight 008B1D44 directly derive from TItemTechBase.
- TEnemyTechBase 008B1AB8 also derives from TItemTechBase; TItemTechDelayPoint 008B1A84, Emit 008B1AEC, EnemyStraight 008B1B58, Shoot 008B1CC4, SteeringBehavior 008B1CF8 derive from TEnemyTechBase.
- No TTask in the ordinary bullet/technique indirect processing chains. These may be operated through other owners; no actual creation, lifetime, motion or damage dispatch recovered. Do not equate TItemWpnTech (weapon) with TItemTechBase (indirect processing).

Management layer:
- TItemManage 008AFED8 -> TTask.
- TItemParamManagerClient 008AFF94 -> TItemParamManager 008F01F4; neither hierarchy includes TTask.
- TItemDrawManage 008B1DE4, TItemDrawResourceManager 008B1E40 and TItemTechManage 008B1EA4 each directly derive from TItemManageHead 008AFFF4, not from TItemManage.
- TPlyCombo 008B4490 and TPlyMotionSet 008B4554 are self-only bases whose position in TPlayer was established in the preceding note (+0x1E0, +0x1E8).

Source record ends 60116–62383, 62651, 68589/68816, 130416. No parameter formats, damage formulas or combat timings inferred from these class names. Prior resource filename census lists ga_ItemParam.nbl, xf_ItemWeaponAll.afs and xf_ItemTechAll.afs as candidate data sources.

## Status and persistent game state

| Class | Primary vtable | Hierarchy |
|---|---|---|
| TStatusFlag | 008EE948 | Self only |
| TStatusFlagClient | 008AE3BC | TStatusFlag |
| TStatusFlagServer | 008EE90C | TStatusFlag |
| TStatusUnitFlagServer | 008EE8FC | TStatusFlagServer -> TStatusFlag |
| TStatusAttribute | 008EE958 | Self only |
| TStatusEffect | 008E31D8 | TTask |
| TFlagSetter | 008AE3DC | TTask |
| TFlagSetterServer | 008EE92C | TObject |

These are compiled client/server-named types within the offline reference. Their names do not demonstrate external networking, shared storage or any particular replication policy. TStatusAttribute is a secondary base in the inspected boss actor family; TStatusEffect is a distinct task. Do not confuse these with TStatusDisp* UI classes. Existing status rendering compatibility documentation concerns the latter. No decoded flag bits, duration logic, immunity, stack rules or save serialization. Source ends 58553/58586, 99426, 126955–127110.

## Save/load architecture

| Class | Primary vtable | Base |
|---|---|---|
| TSaveLoadSequenceBase | 008A390C | TTask +0, TWindowEventCallback +0x20 |
| TSaveSequence | 008A3994 | TSaveLoadSequenceBase |
| TMemoryCardTask | 008C30D4 | TTask |
| TMemoryCardLoadScanTask | 008C2E04 | TMemoryCardTask |
| TMemoryCardLoadTask | 008C2E94 | TMemoryCardTask |
| TMemoryCardSaveScanTask | 008C2F2C | TMemoryCardTask |
| TMemoryCardSaveTask | 008C2FBC | TMemoryCardTask |
| TMemoryCardStartUpLoadTask | 008C3044 | TMemoryCardTask |
| TMemoryCardResource | 008C320C | IMemoryCardResource |
| TMemoryCardNetworkStorageEvent | 008C2F1C | stMemoryCardRAMDriveEventInterface |

The UI sequence and five operation-specific task classes are distinct from the resource and storage-event interfaces. Existence of the network-named storage class in the offline PE does not establish active server storage, profile compatibility or a save format. No storage read/write, modifications, migration or validation performed. Source record ends 52706/52812, 92107–92507.

## Disposition

These are restored class relationships and navigation anchors, not a reconstructed game engine. The previous live field census lacks observed ordinary enemy actors; do not present this static catalogue as live combat evidence. Keep runtime task ownership, C++ inheritance, resource association and actual call behavior separate. This pass did not recover the missing raw archives or any concrete historic combat algorithm notes. The best next archive targets are original enemy/item format research and actual combat captures, rather than extrapolating behavior from RTTI. No code, raw census, retail assets, or executable bytes committed. No build or gameplay test required for this docs-only change.
