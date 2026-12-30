# AOTI offline native reference

This directory describes the **original game**, not our injected replacement functions. It is a living reverse-engineering reference for every track. Initial census and curated map, December 11 2026; source baseline `26bd427`.

## Executable identity

- File: `PsuIlluminusOff.exe` from the supplied offline archive.
- SHA-256: `97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32`.
- PE32 / machine 0x14c; preferred image base 0x00400000; profile code domain 0x00401000..0x00850000 (exclusive).
- All addresses are **preferred-image virtual addresses**, not raw file offsets, RVAs, relocated runtime pointers, or offsets into the injection DLL. Vtable offsets and member offsets are bytes, not slot numbers. Other original or modified executables require their own fingerprint and validation.

## Research artifacts

| File | Meaning |
|---|---|
| [symbols.tsv](symbols.tsv) | 171 named native anchors. Functions, call sites, data and globals are explicitly distinguished. Labels are researcher-assigned descriptions, not recovered original function symbols. ABI statements are partial unless fully established. |
| [calls.tsv](calls.tsv) | 121 observed direct CALL/JMP edges, with original instruction addresses and target addresses. Indirect dispatch is in slots.tsv and prose, not represented as a direct edge. |
| [slots.tsv](slots.tsv) | 27 class-specific virtual slots whose pointers and RTTI identities match the executable. |
| [fields.tsv](fields.tsv) | 97 native object-layout notes; incomplete, not declarations of full class sizes. Complete object versus base subobject is explicit. |
| [UI.md](UI.md) | CSD, glyph and icon queues, coordinate systems, radar, item UI, numeric labels, and prior research references. |
| [INPUT.md](INPUT.md) | Native joystick setup, action state, external COM dispatch and lifetime. |
| [input-com-slots.tsv](input-com-slots.tsv) | 16 indirect COM call encodings; distinct from game RTTI vtables. |
| [TIMING.md](TIMING.md) | Native field update/draw order, counter phase and camera submission side effects. |
| [EXTRA-LIMITS.md](EXTRA-LIMITS.md) | Native shadow, object/vehicle effect tracking and light-slot capacity; verify_extra_limits.py. |
| [PLAYER-CAPACITY.md](PLAYER-CAPACITY.md) | RTTI-backed fixed model-list layout, dynamic drawing resources and capacity/lifetime evidence; verify_player_capacity.py. |
| [SETTINGS.md](SETTINGS.md) | Original graphics settings, defaults, runtime consumer mappings and launcher invocation. |
| [settings-consumers.tsv](settings-consumers.tsv) | 18 native settings consumers, source offsets, destinations and translations. |
| [settings-calls.tsv](settings-calls.tsv) | 28 direct settings consumer call edges. |
| [verify_settings_consumers.py](verify_settings_consumers.py) | Read-only verifier for consumer offsets, call edges, tier constants, allocation and cadence. |
| [verify_settings_capacity.py](verify_settings_capacity.py) | Depth-of-field RTTI/pass-count and model reserve/allocation/restore receipts. |
| [verify_settings_remaining.py](verify_settings_remaining.py) | Original texture formats/imports, player-model RATE counts, motion and post-effect consumers. |
| [MATERIALS.md](MATERIALS.md) | Native nested material data, UV tracks and curve evaluator. |
| [SUBTITLE.md](SUBTITLE.md) | Historical native subtitle CSD and text wrapper research. |
| [CSD-CAST-COORDINATES.md](CSD-CAST-COORDINATES.md) | Paired canvas records, affine cast conversion and original subtitle caller-frame layout. |
| [input-subtitle-symbols.tsv](input-subtitle-symbols.tsv) | Supplemental 33 anchors, 44 direct edges, 6 virtual slots and 31 field notes in corresponding input-subtitle tables. |
| [verify_input_subtitle.py](verify_input_subtitle.py) | Independent binary verification of supplemental topology. |
| [FONT.md](FONT.md) | Native font archive, bitmap/metric formats and cache/queue lifetimes; four supplemental font tables and independent verifier in tools/font_bake. |
| [CHARACTER-PALETTES.md](CHARACTER-PALETTES.md) | Native palette resource IDs and group descriptors; no recovered draw-time skin classifier. |
| [RADAR-CAMERA.md](RADAR-CAMERA.md) | Native camera slot lifetime, dirty cache rebuild, marker consumers and aspect/preset derivation. |
| [TELOP.md](TELOP.md) | Mission-title layout, text group, animation and underline. |
| [DIALOGUE.md](DIALOGUE.md) | Newly traced script-to-selector path, original positional semantics and outstanding tutorial issue. |
| [extract_rtti.py](extract_rtti.py) | Read-only, standard-library-only reproducible RTTI census. |
| [verify_map.py](verify_map.py) | Checks direct relative instruction targets, slot values, class identities, prior census agreement and selected script/radar signatures. |

The existing [UI coverage ledger](../../evidence/coverage/coverage-ledger.csv), [UI RTTI subset](../../evidence/coverage/rtti-vtables.json), [static caller inventory](../../evidence/coverage/static-callers.csv), [native profile](../../profiles/aoti_offline.h) and original per-fix evidence remain useful. They are not replaced or claimed to be runtime validated. Profile macro names are anchors, not a function-boundary database.

## Reproduce

From the repository root, using an original local executable matching the fingerprint:

```sh
python research/aoti-offline/extract_rtti.py /path/to/PsuIlluminusOff.exe /tmp/aoti-rtti.json
python research/aoti-offline/verify_map.py /path/to/PsuIlluminusOff.exe --previous-rtti evidence/coverage/rtti-vtables.json
```

Expected: 1,885 distinct RTTI-backed vtable candidates, 1,168 distinct type descriptors, all 439 pre-existing coverage entries matching their address/locator/first-method/offset; 121 direct edges, 27 virtual slots and 16 external COM dispatch sites pass. This is an extraction census, **not** proof of complete class recovery, object layouts, full vtable lengths, every function's boundaries, calling conventions or runtime behaviour.

The generator retains raw MSVC type names, type descriptors, complete-object locators, hierarchy descriptors/attributes, base-class array order, member/virtual displacements and constructor-displacement offsets. It accepts only consistent self-describing hierarchies and an in-range first function pointer. Candidate tables are not blindly walked to infer lengths. JSON output is generated locally rather than committing multi-megabyte repeated hierarchy data. The executable, raw disassembly, assets and captures must remain outside Git. The census can be regenerated without the injection source or game execution.

## Evidence conventions

1. Record the exact executable fingerprint and address type. Never transpose the AOTI addresses to PSU or online.
2. Separate RTTI-recovered names from researcher labels; mark unknown ABI/field meanings rather than filling them in.
3. Record native direct edges, vtable slots, register and stack argument evidence, object-relative fields, and native ownership/lifetime independently of mod policy. State how a claim was established (disassembly, RTTI, observed trace, or inference). A signature guard verifies bytes, not semantics.
4. Link the relevant per-fix evidence and host/runtime tests. Track open questions and negative findings. A host test is not an in-game pass.
5. Extend this reference during feature work; use topic pages for larger analyses. Keep static and runtime claims distinct. Prefer verified native semantics to position-based guesses.

## Cross-track starting points

- Track B: [native scheduler, motion, palette and draw research](../../docs/agents/track-b/INTEGRATION.md); migrate its native facts into dedicated timing/animation pages as those systems are revisited.
- Track C: [renderer notes](../../graphics/research/renderer-notes.md), [renderer anchors](../../graphics/research/native-renderer-anchors.json), [shader manager](../../graphics/research/shader-manager-table.json), [skin palette](../../graphics/research/skin-palette-anchors.json), and [graphics port](../../evidence/graphics-port.md). Shader names and shader assembly are distinct from CPU functions; preserve the distinction.
- Track D/E: [native joystick research](INPUT.md), [shared framework](../../FRAMEWORK.md), profile, and native render/input ABI verification scripts. Physical presentation, UI and simulation remain separate domains.

This first pass is strongest in UI and shared lifecycle anchors. Full gameplay, script VM instruction decoding, file formats, audio, networking, and broader rendering remain open. No runtime patch is introduced by this documentation change.

- [CSD timing and channel sampling](CSD-TIMING.md): native animation clocks, channel records, evaluator ownership and private sampling boundaries.

- [Native display lifecycle](DISPLAY-LIFECYCLE.md): presentation/reset receipts and unresolved mode-change ownership.

## Native settings inventory

- [SETTINGS-CENSUS.md](SETTINGS-CENSUS.md) — complete identified offline reader census, display/audio/system first consumers and remaining boundaries.
- [settings-coverage.tsv](settings-coverage.tsv) — 95 keys including all 74 editor entries and 21 unexposed entries.
- [verify_settings_census.py](verify_settings_census.py) — read-only census verifier.

- [OPTION-UTILITY.md](OPTION-UTILITY.md) — separately fingerprinted option.exe reader/writer and preset research.
- [option-presets.tsv](option-presets.tsv) — 15 graphics and 17 gamepad keys, three preset values each.
- [verify_option_presets.py](verify_option_presets.py) — read-only preset and dispatch extraction.

- [verify_settings_presentation.py](verify_settings_presentation.py) — 24 native D3D9 presentation initialization and format receipts.

- [SETTINGS-AUDIO-LANGUAGE.md](SETTINGS-AUDIO-LANGUAGE.md) — DirectSound buffer descriptors, native locale selection and texture-load mode consumers.
- [settings-audio-language-calls.tsv](settings-audio-language-calls.tsv) and [settings-audio-language-fields.tsv](settings-audio-language-fields.tsv) — supplemental topology.
- [verify_settings_audio_language.py](verify_settings_audio_language.py) — read-only executable receipts.

- [SPATIAL-AUDIO.md](SPATIAL-AUDIO.md) — native DirectSound8 import, 3D buffer ABI, speaker mapping, scheduler and optional backend evaluation.
- [verify_settings_spatial_audio.py](verify_settings_spatial_audio.py) — pinned executable receipts.

- [AUDIO-TOPOLOGY.md](AUDIO-TOPOLOGY.md) — game-side voice requests, camera-relative polar encoding, gain and focus timing.
- [audio-topology-calls.tsv](audio-topology-calls.tsv) and [audio-topology-fields.tsv](audio-topology-fields.tsv) — semantic topology.
- [verify_audio_topology.py](verify_audio_topology.py) — pinned executable receipts.

- [AUDIO-GAIN.md](AUDIO-GAIN.md) — SNDF native voice volume, refresh dispatch, ADX envelope and output gain boundaries.
- [audio-gain-calls.tsv](audio-gain-calls.tsv), [audio-gain-sinks.tsv](audio-gain-sinks.tsv), [audio-gain-fields.tsv](audio-gain-fields.tsv) — gain topology.
- [verify_audio_gain.py](verify_audio_gain.py) — pinned executable receipts.

- [SETTINGS-SAMPLER-SHADOW.md](SETTINGS-SAMPLER-SHADOW.md) — original INI-to-sampler policy, state cache, effective shadow-level gates and language lifetime.
- [sampler-presets.tsv](sampler-presets.tsv) — nine original D3D9 filter tuples.
- [settings-sampler-shadow-fields.tsv](settings-sampler-shadow-fields.tsv), [settings-sampler-shadow-calls.tsv](settings-sampler-shadow-calls.tsv) and [verify_settings_sampler_shadow.py](verify_settings_sampler_shadow.py) — static receipts and topology.

- [SETTINGS-SHADOW-OWNERS.md](SETTINGS-SHADOW-OWNERS.md) — original TShadowMap resources, category ownership and pass lifetime; [owner inventory](settings-shadow-owners.tsv), [fields](settings-shadow-fields.tsv), [calls](settings-shadow-calls.tsv), [verifier](verify_settings_shadow.py).

- [SETTINGS-SHADOW-OWNERS.md](SETTINGS-SHADOW-OWNERS.md) — RTTI-backed shadow category owners, native 1024-square render target and lifetime.
- [shadow-owners.tsv](shadow-owners.tsv), [shadow-owner-fields.tsv](shadow-owner-fields.tsv), [verify_settings_shadow_owners.py](verify_settings_shadow_owners.py) — 57 owner receipts and reproduction.

Shadow expansion follow-up: [SHADOW-CAPACITY.md](SHADOW-CAPACITY.md), [verify_shadow_capacity.py](verify_shadow_capacity.py), and [shadow_capacity.h](shadow_capacity.h) (unregistered prototype).

- [AUDIO-REFRESH.md](AUDIO-REFRESH.md) — native audio command queues, stream identity and PCM mixer consumers; [fields](audio-refresh-fields.tsv), [calls](audio-refresh-calls.tsv), [verifier](verify_audio_refresh.py).

- [SHADOW-FILTER.md](SHADOW-FILTER.md) — original shader text, native stage-3 bindings, projected sample offsets and filtering-first handoff.
- [shadow-filter-inventory.tsv](shadow-filter-inventory.tsv) and [verify_shadow_filter.py](verify_shadow_filter.py) — receiver text receipts and native binding checks.

Vehicle/registry capacity follow-up: [REGISTRY-VEHICLE.md](REGISTRY-VEHICLE.md) and [verify_registry_vehicle.py](verify_registry_vehicle.py).

- [SETTINGS-GENERAL.md](SETTINGS-GENERAL.md) — original keyboard read/write/reset, mouse character-control gates, four log writers, launcher language read.
- [keyboard-settings.tsv](keyboard-settings.tsv) and [verify_settings_general.py](verify_settings_general.py) — comparative utility/game table and read-only receipts.
See [ASPECT.md](ASPECT.md) for original safe-area arithmetic, native mode classifier and physical projection; rounded widescreen admission remains an injection policy.
- [RADAR-FRAME-OWNER.md](RADAR-FRAME-OWNER.md) — TRadarMap/TRadarMapFrame construction, separate publication paths and direction marker coordinate ownership; test_radar_frame_owner.py at repository root.
- [DISPLAY-MODE-CONSUMERS.md](DISPLAY-MODE-CONSUMERS.md) — native resolution-mode operand census, camera-projected extents, TBroadCast row capacity/clipping and indirect timing consumers; verify_display_mode_consumers.py.

- [SETTINGS-LANGUAGE-ASSETS.md](SETTINGS-LANGUAGE-ASSETS.md) — language/widescreen UI asset selection and bounded word-wrap/launcher searches.
- [language-assets.tsv](language-assets.tsv) and [verify_settings_language_assets.py](verify_settings_language_assets.py) — 36 filename entries and read-only checks.

- [SETTINGS-PATHS.md](SETTINGS-PATHS.md) — original INI discovery, Documents defaults, startup copies, file consumers and legacy system settings.
- [verify_settings_paths.py](verify_settings_paths.py) and [settings-path-calls.tsv](settings-path-calls.tsv) — read-only path receipts.

- [SETTINGS-LIFECYCLE.md](SETTINGS-LIFECYCLE.md) — original settings lifecycle, conservative apply policy and Windows acceptance cases.
- [settings-lifecycle.tsv](settings-lifecycle.tsv), [native-gamepad-settings.tsv](native-gamepad-settings.tsv), [verify_settings_lifecycle.py](verify_settings_lifecycle.py) — complete matrix and startup receipts.

- [SETTINGS-FINAL-CONSUMERS.md](SETTINGS-FINAL-CONSUMERS.md) — colour-mode format probe, false-positive text-input owner and independent player-distance selection.
- [verify_settings_final_consumers.py](verify_settings_final_consumers.py), [settings-final-consumer-calls.tsv](settings-final-consumer-calls.tsv) — static receipts and bounded scans.

- [SETTINGS-EDITOR-PARITY.md](SETTINGS-EDITOR-PARITY.md) — missing-key defaults versus original controller presets and editor validation.

- [SETTINGS-LEGACY-VALUES.md](SETTINGS-LEGACY-VALUES.md) — raw vs effective native INI values, hidden controller collisions, sentinel ambiguity and Track I acceptance cases.
- [verify_native_legacy_values.py](verify_native_legacy_values.py) — all 22 native controller reader receipts and numeric mapping model.

- [CSD project lifetime](CSD-PROJECT-LIFETIME.md): exact CProject construction, destruction and registry retirement.

- [SETTINGS-SAVE-STORAGE.md](SETTINGS-SAVE-STORAGE.md) — original local memory-card save/load owners and BACKUP_PATH, with [verify_save_storage.py](verify_save_storage.py).

- [SETTINGS-NETWORK-STORAGE.md](SETTINGS-NETWORK-STORAGE.md) — alternate memory-card storage, network event callbacks and independent SERVERSAVE propagation across supplied executable builds; [verify_network_storage.py](verify_network_storage.py).

- [SETTINGS-CONFIG-ALIASES.md](SETTINGS-CONFIG-ALIASES.md) — complete bounded getter and runtime-base census, original CPU deformation resource/update paths; [verify_config_aliases.py](verify_config_aliases.py).

- [HIGHFPS-REPLAY-PASSES.md](HIGHFPS-REPLAY-PASSES.md) — replay traversal and shadow resource/state dependencies; [56 ordered bucket calls](replay-groups.tsv), [read-only verifier](verify_replay_passes.py). No original pass suppression.

- [YPD-SYSTEM.md](YPD-SYSTEM.md) — shared TYPDSystem/effect lifecycle, texture ownership, atlas/UV semantics and cross-track research index. [Slots](ypd-texture-slots.tsv), [fields](ypd-texture-fields.tsv), [calls](ypd-texture-calls.tsv), [pinned verifier](verify_ypd_texture.py).
- [POSTEFFECT owners and capability gates](../compatibility/SETTINGS-POSTEFFECT.md) — four RTTI effect classes, resource and caps gates and verified render masks across three profiles.

## Historical native-rate and gameplay timing research

The [archive recovery inventory](../../docs/research/archive-native-rate-gameplay.md) restores the original [native update-rate feasibility trace](NATIVE-UPDATE-RATES.md), [integer steps](INTEGER-STEPS.md), [movement recurrences](MOVEMENT-STEPS.md), [actor age](ACTOR-AGE-ENVELOPE.md), [motion scale](MOTION-SCALE-AUDIT.md), and [rate ledger](RATE-LEDGER.md) from pinned Track B research branches. These are historical static/model evidence, not current feature admission. See the inventory for all original blob identities and links to the historical verifier/model sources; no experimental code was merged.
