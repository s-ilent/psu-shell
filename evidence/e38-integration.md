# E38 — Camera aspect/FOV, reference-axis landscape UI and Settings App workflow

Base E37 `76140298c8a6455fa3faca05ed63de562402ad6d`. Integrate exact #124 `d30db5eed96922ac599c5cc383942cc40fa3d1b6`, #145 `e75228ef619a9eb4f2a3a4b09cc2a866333af87b` and #115 `2f72f9bd340fe5ab76390864d166ae493de42e4e`. Multi-parent reconciliation `d233fa1b6a22db72349dcca56a90874ebd2d387f`; 62 changed paths retained exact topic blobs, seven overlapping paths reconciled. Tested source `039b20e6eb54263caf7178c8c7f1352c314dd454`, tree `3402c9255c61523f4463523fe3cff0a2341ab0ed` verified identical to local Git index tree. Final integration adds only documentation and this receipt.

## Integrated behavior

- Inclusive reference-axis landscape overrides: 1280x768 and 2560x720 examples, bounds still reject sub-reference, portrait and reserved native 1280x960/1024 custom overrides. Retain exact rounded 16:9 and native-slot behavior. Align UI and radar fit policies.
- Ordinary offline scene cameras: correct non-16:9 aspect and expose `[Graphics] FOVPercent=75..150`, 100 neutral, startup-only, vertical native angle. Three optional checked patch sites, no global camera replacement or new executable admission.
- Settings: graphical controller calibration, search, monitor-aware mode selection, paired undo/redo, binding conflicts, modified and graphics-dependency indicators, portable configuration import/export and change review. Preserve staged edits, native fallback and no persistent backup policy.
- No E37 graphics/audio/HighFPS implementation rollback; new Track C, B, F and H topic heads are separate work.

## Verification

Private original AOTI offline executable SHA-256 `97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32`. Supplied Zig 0.15.2; clang-cl/lld-link. Source retrieved via a temporary private Actions source artifact; local Git tree verified before modifications. No game binaries or downloaded dependencies committed or uploaded to Actions.

Correct stale test-only expectations: avoid self-aliasing duplicate portable-entry fixture; accept reference-axis modes in actual parser contract and mapped plans; test FOV slider range/default and update numeric-field count. Hosted preliminary validation had missing tool paths and a GCC warning/stale fixture failures; do not interpret the hosted run as green. Final gates were executed locally against the reconciled source.

- `test_ui_aspect.py`: 1,632,023 cases per compiler; `test_scene_camera.c`: 4,531,575 per compiler, including ASan/UBSan runs. Radar/cache/frame-owner/font/dialogue/refinement/owner/menu/map/world/glyph/marker regressions passed.
- `test_scene_camera_preflight.py`: mapped real PE, 59 dependency spans (58 raw spans covering 1,530 bytes plus call target), 3 writes/18 bytes, 1,530 preflight and 1,530 commit-time mutations, nine rollback failures, owner dependencies. GCC and Clang sanitizer runs passed.
- `python3 test_framework.py --exe <offline.exe> --manifest <default.csv> --all-manifest <all.csv>`: full 65,536 mixed configurations, 1,152 HighFPS combinations, 64 additional camera/aspect plans across graphics, timing, controller and frontend combinations. Default/all claim manifests byte-identical to the prior receipts; enabled/disabled, late mismatch and rollback passed.
- Settings contract: 58 keys, 1,120 choices, 6,401 rounded/adjacent landscape cases, 401 canonical resolutions. Full actual ImGui field UI: 132 fields, 792 frames, 48 segmented fields and 42 clicks. Controller shared editor 24 frames; stick plots and change review each 24 real ImGui frames at two widths/three scales. Native helper, search, monitor catalog, config snapshot, history/transfer, calibration, controller and package suites passed; sanitizer helper suite passed. x86 bridge, probe/UI/catalog compiled. 327,680 radial cases, 2,020,101 force cases, 1,000 leases, 6,000 COM calls.
- Five x86 targets built: lean proxy, normal ImGui proxy, developer ImGui proxy, GUI Settings and development-only console self-test. PE32 export/import and exact 46,980-byte Settings schema resource verification passed. Native Windows execution is not established.

## Package

Single normal combined test ZIP, `psu-shell-e38-combined.zip`. SHA-256 `799ff085e18b5f43e12d50c9a326d2e2fdee6c5d5580cfb326a5ebc5941e5c29`.
- dinput8.dll: `1a2fb057155dd5b5a54baa6719791768b8bf2502300e09d8f4f4318fd45a8ca5`
- PSUSettings.exe: `764dbff3930d0fde4547a03b88438b96f7e702e85e0c8852d4f9889168f93820`
- Pinned SDL3 3.4.22 x86 archive: `e6b549abf20568a9c841fe75bc8a44452620ce1d464707de344a9a7de1d9828b`; root DLL: `2aee8bc9b9dc4fdb00890013ab872dbdd4f04c2c474f9d6f96c116835d0d6ef8`.
- Exactly one proxy, one INI, one external root SDL3 runtime, Settings App, notices and instructions. Final SDL package and exact Settings App checks passed. Default 3840x2160/120 Hz/UI 100/FOV 100, integrated feature policy retained. No console self-test, game/font assets or optional audio backend.

## Windows acceptance outstanding

Check ordinary field and scene composition at ultrawide and reference-axis resolutions, UI/radar/map/hit testing, FOV 75/100/125/150 after restart, Settings workflow/actual monitor modes/physical input and existing E37 rendering and audio behavior. No new online or PSUC admission; no live driver, visual quality, FPS improvement or audio playback claim. Nonordinary cameras remain native. Next integration: reviewed Track C correctness/performance batch, not concurrent unverified compatibility/audio replacements.
