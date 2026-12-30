# Native game research

This directory is the durable native-engine research record. It describes the game independently of the injection DLL. This is a maintained reference to the original engine; individual observations identify their source and executable profile. For current plugin behavior use the [framework contract](../../FRAMEWORK.md), [workstreams](../agents/WORKSTREAMS.md) and applicable source, not historical capture reports.

## Profiles

- [AOTI offline engine map](aoti-offline.md): native execution paths, object layouts and dependencies.
- [Native symbol ledger](aoti-offline-symbols.tsv): address-level semantic annotations and explicit evidence pointers. Names are analyst labels unless RTTI identifies a class.
- [Catalog exporter](../../tools/export_native_catalog.py): combines the existing machine-readable address profile, static caller/owner audit, RTTI, renderer anchors, lifecycle/input/timing records and historical patch inventories into a searchable JSON export. Run from the repository root: `python tools/export_native_catalog.py --out native-catalog.json` (or invoke the script by its full path from another directory). No executable or third-party package required.

The canonical reference is PsuIlluminusOff.exe, SHA-256
`97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32`,
preferred image base 0x400000, x86 PE. The alternate offline reference
`5d75f808f56ca6a50ed9cea3cc537a35cd9def0e08f5f1e79e8c50b3a439250b`
appears in lifecycle evidence; do not infer identical code/data throughout.
AOTI offline, earlier online, PSUC and original PSU profiles are not interchangeable. See the [cross-profile reference](../../research/compatibility/README.md) and [PSUC identity](../../research/compatibility/PSUC.md).

## Evidence discipline

- `static`: original instructions, explicit call targets, object access or RTTI are documented. ABI is stated only where recovered. This is not runtime confirmation.
- `profile`: named address in the executable profile, with meaning constrained by the corresponding adapter/guard. An analyst name is not an original symbol.
- `candidate`: heuristic or proximity-based ownership; never promote to a hook or function boundary without additional evidence.
- Runtime observations must identify build, capture and whether native or patched. Host mocks, static signatures and mapped installers are separate kinds of validation, not gameplay.
- Keep function entry addresses, instruction addresses, return addresses, vtable slots, data addresses, object-relative offsets and raw constants distinct. Do not conflate a replacement name with the original function. Do not mark a function as completely reconstructed merely because a call site was hooked.
- Maintain one authoritative account per topic. Transfer still-valid unique observations into that account, correct superseded conclusions, and remove redundant historical guidance from the working tree. Link immutable Git revisions for obsolete implementations when provenance matters. The patch manifests describe writes, not the function inventory. The generated JSON retains historical manifests separately instead of summing them as simultaneous writes.

For each new reverse-engineering change, update the relevant semantic ledger and narrative: original instruction/function identity and call edges, arguments/registers/return/cleanup, observed object fields and lifetimes, original behavior, evidence path and confidence, unresolved questions, then separately describe injection behavior in the feature note. Record contradictions rather than silently choosing between sources. The native research must remain useful even if the DLL is replaced.

## Verified native topology

The [detailed native reference](../../research/aoti-offline/README.md) supplements this retrospective catalog with a fingerprint-checked RTTI census, explicit CALL/JMP edges, virtual slots and object-relative field records. Use its verifier to check executable-derived facts; the semantic ledger and catalog remain the broader historical index. Neither is a complete recovered symbol table.

The [native joystick and action-state map](../../research/aoti-offline/INPUT.md) documents the original device setup, external COM dispatch, ranges and logical slot lifetimes.

See also the [material animation map](../../research/aoti-offline/MATERIALS.md), [mouse and pointing topology](../../research/aoti-offline/INPUT.md), and [subtitle research](../../research/aoti-offline/SUBTITLE.md). The supplementary input/subtitle verifier checks the original direct edges, virtual slots and selected instruction/data spans.

- [CSD cast coordinates and subtitle native frame](../../research/aoti-offline/CSD-CAST-COORDINATES.md): affine cast getter, paired canvas records, physical-canvas flags and verified subtitle caller locals.
### Font archive and atlas

- [Native font pipeline](../../research/aoti-offline/FONT.md): archive/member identity, bitmap and metric formats, cache/queue lifetime, rendering boundaries and SDF constraints. Supplemental [symbols](../../research/aoti-offline/font-symbols.tsv), [calls](../../research/aoti-offline/font-calls.tsv), [slots](../../research/aoti-offline/font-slots.tsv), [fields](../../research/aoti-offline/font-fields.tsv). Read-only static verifier and local pre-baker in [tools/font_bake](../../tools/font_bake/README.md). Native execution differential and original font payload validation remain pending.

## E19 native font and camera follow-up

The [native font identity](../../evidence/sdf-native-identity.md) and [deferred font rectangle evidence](../../evidence/sdf-rodin-runtime.md) document source metric/bitmap pointers, native glyph record identity, page ownership, source offsets/extents and last-texel UV endpoints. These are separate from the mod's padded geometry. The [native timing map](../../research/aoti-offline/TIMING.md) now documents shadow composite, camera setters and view-dependent native light refresh. The [original settings map](../../research/aoti-offline/SETTINGS.md) records native defaults and launcher invocation verified against the supplied executable archive.

## Original configuration utility

[Original option.exe settings research](../../research/aoti-offline/OPTION-UTILITY.md) documents independently fingerprinted preset initialization, configuration serialization, language selection and controller preset tables. These addresses belong to the utility, not the game engine. [Coverage ledger](../../research/aoti-offline/settings-coverage.tsv) distinguishes utility writer sites from offline game readers.

## Audio, language and original texture controls

[Native audio/language/texture setting consumers](../../research/aoti-offline/SETTINGS-AUDIO-LANGUAGE.md) records actual DirectSound buffer flags, locale fallback and suffix-based resource selection, and texture-load mode evidence (not confirmed sampler policy). The accompanying field/call tables and verifier extend the original settings coverage ledger.

## Native spatial audio

[Spatial audio research and backend evaluation](../../research/aoti-offline/SPATIAL-AUDIO.md) records DirectSound8 creation, 3D buffer interface dispatch, voice bank, speaker-count mapping and audio timer. For current backend integration and release policy, consult the current workstreams and source; this native record does not establish backend deployment or listening acceptance.

## Game-side audio request topology

[Track H audio topology](../../research/aoti-offline/AUDIO-TOPOLOGY.md) traces the game-side 32-record SE owner, camera-relative horizontal spatial encoding, separate SE/BGM gain paths and focus/voice update counters. The native topology is independent of current runtime integration; see the [listener and grouped-voice evidence](archive-listener-and-grouped-audio.md) for additional publication and ownership boundaries.

## Native volume and active voice refresh

[Track H gain investigation](../../research/aoti-offline/AUDIO-GAIN.md) maps nine SNDF SetVolume calls, native queued refresh and CRI ADX stream gain/envelope dispatch including the ordinary DirectSound sink and separate per-channel gain storage. Use current audio implementation and acceptance records for feature status; these are native gain-path findings. Supplemental field, call and sink tables plus executable verifier are preserved in the native catalog.

## Original sampler and shadow consumers

[Sampler and shadow settings research](../../research/aoti-offline/SETTINGS-SAMPLER-SHADOW.md) traces texture modes to the original D3D9 sampler cache (all nine filter presets request max anisotropy 1), effective shadow-level gates, and language resource lifetime. Static receipts and tables accompany the findings. Existing C/E graphics ownership is unchanged.

## Native shadow resource and category owners

[Shadow map research](../../research/aoti-offline/SETTINGS-SHADOW-OWNERS.md) establishes TShadowMap, 1024-square floating-point resources, RTTI-backed player/party/enemy/world-object gates and render-target restoration on the observed success path. No new rendering owner or patches.


## Audio queue and stream identity

[Track H refresh topology](../../research/aoti-offline/AUDIO-REFRESH.md) distinguishes native A0/01 gain from stop dispatch, maps both 128-entry SNDF rings and the primary music/secondary stream owner, and traces per-channel gains to PCM mixing. Secondary content classification and runtime acceptance must be evaluated separately from the original queue topology.

## Native shadow receiver filtering

[Shadow filter research](../../research/aoti-offline/SHADOW-FILTER.md) reconciles the retrieved shader assembly archive with pinned executable binding receipts and documents the filtering-first proposal; see [captured shader identities](archive-early-renderer-capture.md) and [compiler contracts](archive-runtime-shader-ctab.md) for later bytecode evidence. Live values and visual acceptance remain separate.

## Original keyboard and general settings

[General settings research](../../research/aoti-offline/SETTINGS-GENERAL.md) verifies the shared keyboard token/default contract while preserving different native contextual indices, identifies mouse-control consumers and four date-suffixed activity logs, and separates launcher language reads from generic INI write methods. No new input or file owner.
See [native radar camera ownership and projection](../../research/aoti-offline/RADAR-CAMERA.md) for the original slot-7 camera lifecycle, dirty matrix rebuild and mode/aspect arithmetic.
The [native aspect and anchor map](../../research/aoti-offline/ASPECT.md) distinguishes original physical dimensions, safe-area arithmetic and discrete resolution-mode presets from the mod's logical UI scaling policy.
The [mission-title native layout](../../research/aoti-offline/TELOP.md) records the animated title and paired underline.

## Language and widescreen asset selection

[Native language asset research](../../research/aoti-offline/SETTINGS-LANGUAGE-ASSETS.md) records the primary-language and native widescreen flag asset selector, 36 table entries, and bounded WORDWRAP/launcher writer searches. No new patch ownership.

## Original path and legacy system settings

[Native path research](../../research/aoti-offline/SETTINGS-PATHS.md) records original shell-folder discovery, path propagation, screenshot and media file boundaries, legacy account gate and bounded server-setting scans. No change to save behavior or additional UI controls.

## Native settings lifecycle and acceptance

[Lifecycle matrix](../../research/aoti-offline/SETTINGS-LIFECYCLE.md) consolidates all 95 keys, 74 restart-policy editor rows and 21 preserve-only rows, with separate prospective owner boundaries. Startup keyboard/gamepad, device probe/final creation and audio apply receipts are verified; runtime cases remain pending.

## Remaining native setting boundaries

[Final consumer investigation](../../research/aoti-offline/SETTINGS-FINAL-CONSUMERS.md) narrows the remaining colour depth, word wrap and player clipping questions. Actual format selection, TTextInput ownership and player LOD distance tiers are mapped; the corresponding INI-to-behavior links remain unproven. Runtime acceptance remains required.

## Native missing-key defaults in the settings editor

[Editor parity audit](../../research/aoti-offline/SETTINGS-EDITOR-PARITY.md) verifies 28 additional original defaults, separates missing controller bindings from presets, and records regression coverage and pending full-build acceptance.

## Native legacy configuration values

[Legacy values audit](../../research/aoti-offline/SETTINGS-LEGACY-VALUES.md) records the native numeric mapping boundary, hidden button collisions and editor preservation/validation gaps. Track I owns any implementation; Windows alias and round-trip fixtures remain pending.

## Native save-storage path

[BACKUP_PATH consumer](../../research/aoti-offline/SETTINGS-SAVE-STORAGE.md): original local memory-card resource file operations, native length header and backup-before-rewrite path. No changes to user saves or editor policy.

## Alternate memory-card storage

[Native network storage](../../research/aoti-offline/SETTINGS-NETWORK-STORAGE.md) establishes local/network constructor selection, event/callback lifetime and cross-build selector receipts. SERVERSAVE remains partially understood. No network activity or new executable profile.

## Configuration alias and motion calculation

[Native configuration aliases](../../research/aoti-offline/SETTINGS-CONFIG-ALIASES.md): 89 getter candidates, 18 runtime-base operands, and CPU deformation resource/update path. The separate software vertex-processing fallback is not the CALC_MOTION setting. Unknown indirect consumers remain open.

## Native HighFPS replay passes

[Replay pass dependencies](../../research/aoti-offline/HIGHFPS-REPLAY-PASSES.md) records the complete ordered bucket call inventory, shadow setup/clear/composite transaction and device/camera restoration boundaries. Static evidence only; no admission of skipped native rendering passes.

## Graphics research handoffs

- [Velocity, depth of field and particle lighting](particle-lighting-and-velocity.md): retrospective evidence and explicitly bounded pinned-binary revalidation.
- [Shader contract census](../../graphics/research/SHADER-CONTRACT-CENSUS.md), [component and producer details](../../graphics/research/SHADER-CONTRACT-DETAILS.md), [native upload topology](../../graphics/research/SHADER-UPLOAD-TOPOLOGY.md): archive contract and direct native upload evidence; runtime reaching values remain open.

- [Shared native YPD system reference](../../research/aoti-offline/YPD-SYSTEM.md): start here for particle clocks, draw callbacks, atlas and texture handles, authored parameter effects and existing Track B/C work. Native facts, implementation and platform-specific evidence are distinguished.

## Recovered project-session research

Use the [game-system evidence map](archive-game-systems.md) for the recovered initial exploration: task tree and execution, quest and actor topology, combat and item state, resource lifetime, terrain and collision, vehicles and rooms, camera/media/effects, RTTI, historical renderer and UI captures, and NinjaNext shader research. These notes preserve evidence that was previously confined to sessions or historical packages; use the linked native topic references for the current authoritative semantics. Historical observations and unresolved leads are labelled separately from fresh verification.

The [cross-version game-system evidence inventory](archive-cross-version-game-systems.md) links the recovered original PSU, AOTI and PSUC RTTI/renderer, character editor, camera and radar/UI correspondence receipts. These are historical research snapshots, not new profile admission.
