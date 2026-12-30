# Recovered camera, media and model-attached effect class topology

Archive recovery pass 11, 2026-12-16. Sources: locally regenerated pinned AOTI offline [RTTI census](archive-full-rtti-census.md), and first snapshot of historical tasks-field.json (see [field task tree](archive-field-task-tree.md)). Reference executable SHA256 independently rechecked as 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Main 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54 checked against TIMING, RADAR-CAMERA, SPATIAL-AUDIO and AUDIO-TOPOLOGY. This is class hierarchy and captured task parentage, not decoded camera or audio algorithms.

The [original cinematic resource corpus](../../research/compatibility/ORIGINAL-NN-RESOURCE-CORPUS.md#cinematic-cameralight-resources) establishes 72 NXCA cameras, 61 co-resident NXMC motions, and two NXLI/NXML light-motion pairs. All motion roots in the supplied corpus have authored frame rate 30. This does not establish which native task consumes an individual camera or its real-time evaluation clock.

## Camera classes

| Type | Primary vtable | Direct bases |
|---|---|---|
| TCamera | 008ACB94 | Self only |
| TCameraCore | 008ACB9C | Self only |
| TCameraManager | 008ACBA4 | TTask |
| TCameraTaskCutIn | 008ACBE4 | TTask |
| TCameraTaskPlay | 008ACC38 | TTask |
| TCameraTaskVehicle | 008ACCA4 | TTask |
| TCameraTaskZoomShop | 008ACCD4 | TCameraTaskZoom |
| TCameraTaskZoomGoal | 008ACD04 | TCameraTaskZoom |
| TCameraTaskZoomNPC | 008ACD34 | TCameraTaskZoom |
| TCameraTaskZoom | 008ACD64 | TTask |
| TJointCamera | 008ACF3C | TCamera +0; TTask +0x10 |
| TJointCameraQuake | 008ACF54 | TTask |
| TLobbyCounterCamera | 008EC214 | TTask |

TJointCamera's live task vtable is 008ACF0C, not its primary camera vtable. No inheritance relationship between TCamera and TCameraCore established by their own records. The field snapshot contains TCameraManager with one direct TCameraTaskPlay child; TJointCamera and the three Zoom subclasses each occur under a TTask group, with no children. The camera manager is not the C++ base of these tasks. TQuestCamera is a separate child of TQuestScriptVM (see quest topology); it is not derived from TCamera in that record. Camera task timing and matrix ownership observations already documented in archive-task-execution.md remain separate from this structural map.

Native debug camera types:
- TDebugCameraControler (literal spelling, 008ACDE0) derives from IDebugCameraOperation.
- TDebugCameraAllCtrl (008ACE1C), TDebugCameraMouseCtrl (008ACE58), TDebugCameraPadCtrl (008ACE94), TDebugCameraKeyBoardCtrl (008ACED0) directly derive from TDebugCameraControler.
- These are non-task primary inheritance chains. Availability, input semantics and any activation route unverified. No debug feature implemented.

## Model-attached effects and media

| Type | Primary vtable | Direct base |
|---|---|---|
| TModelPtclSndBase | 008B2634 | Self only |
| TModelParticle | 008B2628 | TModelPtclSndBase |
| TModelSound | 008B2640 | TModelPtclSndBase |
| TSoundLoadCtrl | 008C01D0 | TTask |
| TStageSound | 008C29F8 | TTask |
| TMoviePlay | 008C6500 | TTask |
| TMovieText | 008C654C | TTask |

The model sound and particle types have a common non-task base, rather than one deriving from the other or independently inheriting TTask. This is useful to both particle and spatial audio research, but does not establish their owner field, update cadence, emitter transform, sound token mapping, or effect resource binding. The earlier TBossComponentPtclSnd is instead task-derived. Do not equate all model effect types with this boss-specific class.

TSoundLoadCtrl and TStageSound are each observed once under TTask parents in the field snapshot, both without children. Neither TMoviePlay nor TMovieText was observed in that snapshot. TQuestMovie exists as a separate quest task under the VM. No inference of movie decoding, subtitle clock, or audio/video synchronization.

## Archive access and deduplication

Library search located the historical PSU-Audio-H4-ABI-Test.zip, PSU-Audio-H5-Music-Test.zip, PSU-Audio-H6-Music-Scope-Test.zip, PSU-Shell-E30-Audio-Diagnostics.zip and PSU-Shell-E31-Audio-Diagnostics.zip. All five raw export requests explicitly failed for lack of an authorized materialization path. No contents claimed or reconstructed from names. Earlier conversation retrieval surfaced model pose/history and velocity findings, but comparison with docs/research/particle-lighting-and-velocity.md confirms the core observations are already preserved (model +0x2C evaluated matrices, +0x30–0x3C traversal stack, palette producers and TPlayerBlur separation). Do not duplicate these. No fresh game execution or runtime changes.
