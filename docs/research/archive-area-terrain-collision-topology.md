# Area, terrain, collision and environmental class topology

Archive recovery pass 10, 2026-12-16. Companion to [full RTTI census](archive-full-rtti-census.md), [quest and placement topology](archive-quest-actor-resource-topology.md), [field task tree](archive-field-task-tree.md), and [task execution](archive-task-execution.md).

Source: read-only census regenerated in pass 8 with the canonical extractor from the pinned offline executable (SHA256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32). Census SHA256 c1a17c94bd5e364649fb6178a9375c231205e89d046e5619d2f2ca9ca70d8c0b. Queried primary RTTI records and base descriptors locally; joined to the first snapshot of recovered tasks-field.json (SHA256 fb036ca753490ea006ad51f9b5479c33a41ee19dc956affbb1f40b11ea5a5743). Main checked at 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54. Existing materials, radar, audio, and timing documentation remain authoritative for behavior. VAs are for the pinned profile only. Names are literal RTTI identities, not recovered source declarations. No new native execution.

## Mode and area boundaries

All examined mode controllers contain TModeCtrlBase -> TTask at complete-object offset zero:

| Type | Primary vtable | Additional inheritance |
|---|---|---|
| TModeCtrlBase | 008B2388 | TTask |
| TMainGameCtrl | 008A312C | Direct |
| TModeSelectCtrl | 008A334C | Direct |
| TCharaMakeCtrl | 008A339C | Direct |
| TOptionCtrl | 008A34B0 | Direct |
| TOfflineSelectCtrl | 008A3528 | Direct |
| TOnlineLoginCtrlEx | 008A2F2C | Direct |
| TOnlineLoginCtrlExPC | 008A2FEC | TOnlineLoginCtrlEx |

Here Direct means directly derived from TModeCtrlBase, not direct runtime task parentage. TMainGameCtrl appears once in the captured field tree, with a TTask parent and no observed children. Presence of login-named types in the offline reference is not evidence of active online operation.

TAreaSequcenceInterface (008B5054) derives from IAreaSequcenceInterface. TAreaObject (008A3834) derives from TAreaSequcenceInterface; TAreaMyRoom (008A3814) derives from TAreaObject. No TTask base in these three primary records. Literal misspelling Sequcence retained. TStageManager (008B509C) has TTask at zero and TStageInterface (primary 008B5074) at +0x20. TStageFade (008C5CE8) and TStageSound (008C29F8) are separate TTask subclasses. All three appear once in the field snapshot, each with a TTask parent and no children. These separate type families identify research boundaries, not a decoded area transition sequence.

## Terrain parameter and request interfaces

| Type | Primary vtable | Direct base |
|---|---|---|
| TLandBlockParameter | 008B4C9C | Self only |
| TLandPartsBlockParameter | 008B4C6C | TLandBlockParameter |
| TLandRouteProbeParameter | 008B4C7C | TLandBlockParameter |
| TLandEffectBlockParameter | 008B4C8C | TLandBlockParameter |
| TLandGeometryBlockParameter | 008B4CAC | TLandBlockParameter |
| TLandSetBlockParameter | 008B4CBC | TLandBlockParameter |
| TLandRadarBlockParameter | 008B4D74 | TLandBlockParameter |
| TLandDatabase | 008B4D84 | ILandDBReq |
| TLandDBReqGetRegistInfo | 008B4DC8 | ICommand |
| TLandEffectParameter | 008B4E2C | Self only |
| TLandLoadGenerator | 008B4EB8 | ILandReq |

All listed inherited bases are at +0, with no TTask in these records. Six parameter subclasses are distinct from the loading and database interfaces. RouteProbe, Geometry, Set and Radar are native class identities; actual block record layouts, request command IDs, asset mapping and route traversal remain unverified. Do not count them as independent game tasks simply because the land system has task objects.

| Terrain task | Primary vtable | Base |
|---|---|---|
| TLandTask | 008B4E4C | TTask |
| TLandParentDisplayer | 008B4EC4 | TTask |
| TLandDisplayerTask | 008B4DD0 | TTask |
| TLandDisplayerHevenTask | 008B4D98 | TLandDisplayerTask |

The first field snapshot contains one TLandParentDisplayer with 22 direct children, all TLandDisplayerTask; none of the 22 has a child. A separate TLandTask has a TTask parent and no children. TLandDisplayerHevenTask is present in the compiled catalogue but not in this snapshot; pass 3 recovered its ordered rendering callback evidence separately. The shared base does not imply a particular sky mesh or rendering order. Heven is the literal spelling.

The [complete stage cohort index](../../research/compatibility/NN-MOTION-AND-COLLISION-LAYOUTS.md#stage-block-route-and-set-acquisition) now identifies exact LndBlock.rel, LndRoute.rel, LndSet.rel, and scene/object list filenames in addition to the previously documented environment formats. In 981 complete resource cohorts, all have LndBlock, 858 have LndRoute and 388 have both LndRoute/LndSet. These are acquisition relationships, not decoded bindings to TLandBlockParameter or TLandRouteProbeParameter. The prior [filename census](archive-resource-filenames.txt) records 948 xf_sn entries in multiple stage-code families; the recovered archive-explorer/UnityNN roadmap names LndCommon, LndEffect, LndEnemyLight, FogBank, Set, Collision and StageBlockRoute as resource-format research targets. These are leads from two different sources, not verified bindings to any of the six parameter subclasses.

The [UnityNN motion and collision resource reference](../../research/compatibility/NN-MOTION-AND-COLLISION-LAYOUTS.md) records candidate serialized collision mesh and triangle structures from an independent importer. Native collision queries, material response, acceleration structures and stage-route connectivity are not established by that reader.

## Collision and environment

The catalogue has a concrete Sonicteam quadtree detector class distinct from gameplay collision tasks:

| Type (namespace elided where indicated) | Primary vtable | Base |
|---|---|---|
| CollisionDetector (Sonicteam::System::Geometry::Collision) | 0085A56C | Self only |
| QuadTreeDetector (same namespace) | 0085A588 | CollisionDetector |
| CollisionDetectorCreator<QuadTreeDetector> (same namespace) | 008AF524 | ICollisionDetectorCreator +0; Singleton specialization +4 |
| TGeoCollisionTree | 008AF534 | IGeoCollision |
| TGeoCollisionNull | 008B4E34 | IGeoCollision |
| TSearchCollision | 008B3044 | Self only |
| TDamageCollision | 008B2CC0 | TSearchCollision |
| TPlyCharaColli | 008B4488 | Self only |
| TQuestCollisionTask | 008C5664 | TTask +0; TSupplementMove3D +0x20 |

Literal decorated names can be regenerated using the canonical extractor; the long creator template name is abbreviated here. The original names establish a quadtree-detector implementation and creator class, not the tree's branching rules, collision primitive representation, or direct relationship between TGeoCollisionTree and that detector. The null/tree implementations share IGeoCollision, and damage search is a different inheritance branch. TQuestCollision itself is the displaced task subobject 008C4D8C at complete-object +0x18 documented in pass 5; the independent TQuestCollisionTask is not that same type. One TQuestCollision occurs as a child of TQuestScriptVM in the field snapshot. No TQuestCollisionTask instance was observed there.

| Environmental type | Primary vtable | Base |
|---|---|---|
| TFogInterface | 008AEE2C | TTask |
| TFogManager | 008AEE68 | TFogInterface |
| TFogNull | 008AEEB0 | TFogInterface |
| TScreenFog | 008AD844 | TTask |
| TLightInterface | 008B226C | Self only |
| TLight | 008B2224 | TLightInterface |
| TNullLight | 008B22F4 | TLightInterface |
| TLightManager | 008B22B0 | TTask |
| TPlyEffFlareLight | 008B4498 | TTask |
| TPlyLightSetting | 008B44FC | Self only |

TFogManager and TFogNull are both task-derived via the same interface; TLight and TNullLight are not task-derived in their primary hierarchy, but TLightManager is. TScreenFog is an independent task family. The first field snapshot records exactly one TLightManager, TScreenFog and TFogManager, each with a TTask parent and no observed children. This complements the existing YPD ambient, point/spot light and screen-fog parameter research; inheritance does not prove a specific effect-to-light-object dispatch or lighting formula.

No inferred collision algorithms, stage-load ordering, map coordinate system, resource schema, memory patch, or runtime change is asserted. No original asset bytes committed.
