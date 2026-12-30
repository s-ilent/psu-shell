# NinjaNext motion, collision and stage-route reader evidence

Scope: direct inspection of [UnityNN c0a9785](https://github.com/s-ilent/UnityNN/tree/c0a9785ed5fafea01a6b21b41f8b7ab2106c4959) (also current UnityNN main at this review). This is the source revision named in the original UnityNN-ROADMAP.md. The roadmap is a proposed backlog, not a report of completed decoders. Here we preserve what the actual reader source establishes, separate from native AOTI execution. The original assets supplied in Track I do not include representative collision files; the subsequent [original NN corpus check](ORIGINAL-NN-RESOURCE-CORPUS.md) covers 235 motion chunks, including object, material, camera and light variants. The source-reader descriptions below are retained separately from those byte-level checks. No code copied, no Unity import or native game execution.

## Collision resource layout

Source: [CollisionParser.cs](https://github.com/s-ilent/UnityNN/blob/c0a9785ed5fafea01a6b21b41f8b7ab2106c4959/Marathon/Editor/Rel/Parsers/CollisionParser.cs), blob cc3f7040e938fb68948b99d004a4f5b9d37558e6. The reader looks for NXR magic at +0x60, +0, or aligned offsets in first 0x100 bytes; seeks a qua NUL marker in payload; tries descriptor offset from payload+8 minus four. If out of range, attempts relocation rebasing and then guesses descriptor near the marker. Treat these as heuristics, not validated general offsets.

Descriptor consumes five DWORDs: qua pointer, vertex count, vertex pointer, face count, face pointer. Optional bounding extents read as two float3 at descriptor+20 when at least 48 bytes remain. Reader uses difference between qua pointer and actual marker offset as a candidate pointer bias; falls back to vertex array at marker+8 and face array after vertexCount*12. The marker's own structure, any spatial acceleration data and unexplained descriptor words are not decoded. Do not invent a quadtree layout from the name.

Vertex records are float32 XYZ, 12 bytes each. Face records are 16 bytes:

| Offset | Reader interpretation |
|---|---|
| 0, 2, 4 | Three unsigned-short vertex indices |
| 6 | Reserved ushort, read but not retained in projection |
| 8 | Adjacency0 ushort |
| A | Surface/material bitmask ushort |
| C, E | Adjacency1 and Adjacency2 ushorts |

Reader stops at the first invalid/degenerate triangle or implausible vertex. Do not treat a partial decoded mesh as proof that declared counts are valid. It caps counts at 500000 and position magnitude at 1e6, which are defensive tool policies, not native limits. Adjacency index domains, sentinels, winding and edge direction still require actual asset and native-consumer evidence.

[CollisionSurfaceComponent.cs](https://github.com/s-ilent/UnityNN/blob/c0a9785ed5fafea01a6b21b41f8b7ab2106c4959/Marathon/Rel/Components/CollisionSurfaceComponent.cs), blob 0175061d917cae619ed4f2da9df82d7d6785ac99, labels raw mask 0 default (several distinct surface names), 1 Grass, 2 Water, 4 Sand, 8 Footprint, 0x10 Metal; labels 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, 0x2000, 0x4000 as R8Y/R9Y/R10Y/R11Y/R13Y/R14Y/R15Y/R16Y. These labels are not native collision response, material sound or particle bindings. Preserve unknown bits and combinations. Unity projection mirrors X, reverses triangle winding, groups triangles by full material mask and produces flattened per-triangle mask array in sorted submesh order. That reordered Unity triangle identity is not original face ordinal; retain original face order and adjacency separately for engine research.

## StageBlockRoute and relocation

[StageBlockRouteParser.cs](https://github.com/s-ilent/UnityNN/blob/c0a9785ed5fafea01a6b21b41f8b7ab2106c4959/Marathon/Editor/Rel/Parsers/StageBlockRouteParser.cs), blob 3ed4153615e1c5cef29d8bb1b612e6de4d2a4dcb, walks DWORDs from the supplied root header location to member end; count = floor((fileSize-headerLoc)/4). Each word is tentatively resolved as an offset; only nonzero in-range offsets are retained. The reader does not decode a block record, link, route edge, spawn node, navigation graph or pathfinding operation. [RelResolver.cs](https://github.com/s-ilent/UnityNN/blob/c0a9785ed5fafea01a6b21b41f8b7ab2106c4959/Marathon/Editor/Rel/RelResolver.cs), blob 687a792304a02221a403b845c37ed918e5734dd6, resolves positive signed pointers by trying base subtraction first, direct member offset second. It also identifies formats from ordered filename substring rules, and otherwise treats NXR magic or qua marker as collision candidates before trying parsers. This is not a disjoint signature grammar; e.g. enemy-light names can match generic earlier substrings, and NXR is shared by many unrelated families. Never equate a nonempty parse with a verified format. Stage-route layout remains open, not marked decoded. The actual index names are LndBlock.rel and LndRoute.rel, now identified by the [stage resource cohort check](#stage-block-route-and-set-acquisition).

Native context: [area, terrain and collision topology](../../docs/research/archive-area-terrain-collision-topology.md), [mission placements](MISSION-RESOURCE-LAYOUTS.md), [vehicle registry](../aoti-offline/REGISTRY-VEHICLE.md). The native collision query/response algorithm, spatial acceleration, pathfinding and movement constraints are still distinct research questions.

## Generic NN motion versus NOM

Sources: [NinjaMotion.cs](https://github.com/s-ilent/UnityNN/blob/c0a9785ed5fafea01a6b21b41f8b7ab2106c4959/Marathon/Ninja/NinjaMotion.cs), blob 1c06bab359eedd35ef816407e0248b9166a912d6; [NinjaSubMotion.cs](https://github.com/s-ilent/UnityNN/blob/c0a9785ed5fafea01a6b21b41f8b7ab2106c4959/Marathon/Ninja/NinjaSubMotion.cs), blob d98ffdab0f362ee797078e8e1586044456ba8456; [NinjaKeyframe.cs](https://github.com/s-ilent/UnityNN/blob/c0a9785ed5fafea01a6b21b41f8b7ab2106c4959/Marathon/Ninja/NinjaKeyframe.cs), blob 60d2f2d4f88beb42f7cb52e5fb0a7a86637b3360. Reader uses relative jumps through its NN reader context. The motion record is 32 bytes: type DWORD, start/end float frames, submotion count/offset DWORDs, framerate float, two reserved DWORDs. Submotion record is 40 bytes:

| Offset | Field |
|---|---|
| 00, 04 | Type and interpolation flags DWORDs |
| 08 | Signed node/channel selector |
| 0C, 10 | Start and end frame float |
| 14, 18 | Start and end keyframe float |
| 1C, 20, 24 | Key count, record byte stride, relative key table offset |

Key representations selected by reader:
- Stride 16: float frame and float3 value.
- Stride 8 with all three rotation-axis bits: signed-short frame and three signed-short values.
- Stride 8 with ANGLE32 flag: float frame, signed DWORD value.
- Other stride 8: float frame and float value.
- Stride 4: two signed shorts (frame/value).
- Other positive strides: skipped rather than retained. Zero stride is not a supported representation.

Parent motion category is passed to the submotion reader but not used by its width/flag dispatch. Numeric flags overlap across categories; do not assume every 8-byte record with those bit patterns is rotation. Writer has separate node/material category checks but does not provide all reader representations, including a distinct signed-32 key path. No full variant roundtrip claimed.

[NinjaMotionResolver.cs](https://github.com/s-ilent/UnityNN/blob/c0a9785ed5fafea01a6b21b41f8b7ab2106c4959/Marathon/Editor/UnityParsers/NinjaMotionResolver.cs), blob f58285a863166eed60af40b9a5d3be7e953fe7d5, projects BAMS to degrees at 360/65536 per unit for both 16- and 32-bit representations. It unwraps consecutive 16-bit values and treats 32-bit values as already unwrapped, flips Y/Z Euler signs for Unity coordinate conversion, defaults nonpositive frame rate to 60 and applies 60/framerate time scale in conversion. Looping and tiled segment generation are importer policies; do not import those as proof of native interpolation, repeat semantics or clock units. Existing native [material animation](../aoti-offline/MATERIALS.md), [palette pipeline](../aoti-offline/CHARACTER-PALETTE-PIPELINE.md), [native rates](../aoti-offline/NATIVE-UPDATE-RATES.md) and [NOM resource format](CHARACTER-RESOURCE-LAYOUTS.md) remain distinct. The generic NN record is not the player's compressed NOM track format.

## Camera/light chunks

[NinjaCamera.cs](https://github.com/s-ilent/UnityNN/blob/c0a9785ed5fafea01a6b21b41f8b7ab2106c4959/Marathon/Ninja/NinjaCamera.cs), blob a4cf03a76df73416860be2d10ed8ae8e928c8c1a, reads NXCA data through an offset to a type and data offset; leaf reads two DWORDs, two float3s and four floats (48 bytes). [NinjaLight.cs](https://github.com/s-ilent/UnityNN/blob/c0a9785ed5fafea01a6b21b41f8b7ab2106c4959/Marathon/Ninja/NinjaLight.cs), blob 7a5e1149d74badfd4206a65b05050c5d8e135733, has analogous NXLI type/data offset and 44-byte leaf (DWORD, three float3s, float). Both source classes explicitly label fields as unknown and warn of speculative interpretation. Neither proves position/direction, projection, color or attenuation semantics. [Actual PC camera and light assets](ORIGINAL-NN-RESOURCE-CORPUS.md#cinematic-cameralight-resources) establish 72 NXCA, 61 NXMC, two NXLI and two NXML chunks, including compound members. NXLI's observed leaf-to-root span is 64 bytes, rather than only the 44 consumed by the reader. Camera/light motion-track semantics and actual native consumers remain unresolved.

## Indexed acquisition

Recounted original Archive Explorer index (same snapshot as [source provenance](ARCHIVE-EXPLORER-REFERENCE.md)): leaf pattern colli.* with xnr/rel/nxr suffix matched 1148 paths in 1148 outer IDs. Leaf suffix .xnm matched 32875 paths in 1320 IDs. No .xnc or .xnl suffix. The earlier pattern block.*route, route.*block or stageblockroute missed the **separate** actual LndBlock.rel and LndRoute.rel families; see the stage acquisition section below. The actual camera and light member suffixes are .xnd and .xni (72 and four index paths respectively); .xnv names material motion. See the verified [original NN corpus](ORIGINAL-NN-RESOURCE-CORPUS.md#corrected-acquisition-leads). Narrow filename patterns do not establish resource absence or chunk types.

Outer ID 00155ad761345a0eb8fc6460f1d04b0a includes collision.xnr, environmental/object resources and motions including ob_bxx_sr0_torch.xnm, ob_dxx_sr0_door01_close.xnm and ob_dxx_sr0_door01_open.xnm. This is a coherent stage/animation acquisition lead, not verified game version or proof of object association. Use matched payloads to establish triangle count/indices, relocation and keyframe domains, then join native owners. No new implementation or game behavior asserted.


## Stage, block, route and set acquisition

Recounted all 650,082 indexed paths from the pinned source archive (gzip SHA-256 49f4dc9d76e05eb4c879a8eaf8792ff4b4edf79ff701db9ab16783f99f027254). Grouped by exact outer archive ID and containing directory, case-folding only leaf filenames. These are lexical dependencies for acquisition, not decoded payload links.

| Exact leaf | Indexed paths / outer IDs |
|---|---:|
| LndBlock.rel | 1150 / 1150 |
| LndRoute.rel | 993 / 993 |
| LndSet.rel | 388 / 388 |
| nbl_scene_filelist.rel | 1150 / 1150 |
| nbl_obj_unit_filelist.rel | 1150 / 1150 |
| collision.xnr | 1148 / 1148 |

There are **981** distinct outer IDs whose root directory contains all six of collision.xnr, LndCommon.rel, LndEffect.rel, LndEnemyLight.rel, obj_param.xnr, obj_particle_info.xnr. Every one also contains LndBlock.rel, nbl_scene_filelist.rel and nbl_obj_unit_filelist.rel and at least one member of each .xnj, .xna, .xnt, .xnm, .xnv family. Among these 981 cohorts, 470 have LndRoute without LndSet, 388 have both, and 123 have neither. No LndSet-only case in this subset. The restored [AOTI identity manifest](../../docs/research/archive-aoti-resource-identities.tsv) names example 00155ad761345a0eb8fc6460f1d04b0a as xf_sn_sr2110_00.nbl, containing all core families plus LndRoute; 00f070db1b36675881f1ef93f2875d67 is xf_sn_mf4803_00.nbl, with both LndRoute and LndSet. Neither filename is marked a literal in the archived offline scan. These joins identify concrete source archives for the stage samples, not the native generation or mapping of stage names. Do not infer traversability, block count, route absence or content/version equivalence from lexical cooccurrence.

The UnityNN snapshot's RelResolver.cs (blob 687a792304a02221a403b845c37ed918e5734dd6) explicitly classifies filename substrings "block" and "route" into StageRouteBlock, which invokes the generic tentative pointer scanner described above. It has no hierarchy builder for that type. Its earlier "set"/"layout" match would classify LndSet as SetLayout, but that does not establish the same serialized format as mission set_rN.rel. Its first "filelist.rel" substring rule can also admit nbl_scene_filelist.rel or nbl_obj_unit_filelist.rel as QuestList before the more specific FileList rule is reached. The Archive Explorer instead distinguishes exact filelist.rel from names ending filelist.rel. Neither classifier is an authoritative native loader dispatch.

RelFolderResolver.cs (blob 18d1423353286927500bb52738b744cc2d8dd277) selects adjacent object parameter, particle-info and scene-list files for Unity import. Its model and motion lookup first strips extensions and tries local files, then falls back to Unity's global AssetDatabase name search. This is an importer policy, not verified original game lookup precedence. Maintain the outer ID and exact directory when joining assets; global basename equivalence cannot preserve differing resource definitions. The FileListParser (blob bb4df93d31d871482355378607d08bc47a7363ab) preserves category index but omits unresolved/empty names and empty categories, with a 5000-entry cap. Its output is a lossy projection of the original tables, not an index-preserving archive serialization.

Native [terrain class and parameter topology](../../docs/research/archive-area-terrain-collision-topology.md) remains separate: TLandBlockParameter and TLandRouteProbeParameter identify compiled owner families, not a verified mapping of each Lnd resource to an individual constructor or a decoded route graph. Actual matching stage payloads are still required to establish root offsets, count/stride, typed edges and native consumers. The [gameplay index verifier](verify_gameplay_index.py) reproduces all of the cohort counts above using the pinned ZIP.
