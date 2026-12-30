# Public preview release status

This is the integrated development preview, not a Windows-accepted binary release. Unmerged research remains separate from this baseline.

## Startup policy

The shipped INI uses the original resolution table, normal camera FOV, original detail/effect/model limits, native post effects, forced mesh AF and scene MSAA with alpha-to-coverage. UI fixes, F9 turbo, SDL3 direct controller support (with native fallback), forced mesh anisotropy, scene MSAA and alpha-to-coverage are core preview features. MSAA defaults to 8x, subject to capability checks. They still require Windows acceptance. Controller axial response matches the editor/runtime defaults; radial modes are optional. Experimental controls are labelled in the Settings App and graphics developer workspace; audio startup-only controls are in the INI (the editor deliberately does not expose these yet). Backend implementation status is distinct from release packaging and Windows acceptance. All experimental startup toggles are off; dependent sample counts/rates are dormant. The missing-INI feature mask already requests UI, Turbo, SDL3, mesh AF, MSAA and cutout AA. Existing user INIs are not silently rewritten. The developer overlay and automatic diagnostics/captures are off.

| Area | Feature | Status |
|---|---|---|
| Display | Six original resolution modes; custom landscape raster | Integrated; native by default; custom aspect needs runtime checks |
| UI | Uniform-fit scaling, radar/maps, dialogue, clipping, status, icons, fonts, hit testing | Core preview; profile/resolution coverage incomplete |
| Camera | Ordinary offline aspect/FOV correction | Integrated; native FOV default; test custom aspect |
| Timing | F9 turbo | Core preview |
| Timing | Field high-refresh render replay; camera, LOD, pose, material and particle smoothing | Experimental off; 60 Hz simulation retained |
| Input | SDL3 action bindings, controller fusion, GUID/serial profiles, dead zones, sensitivity, inversion, rumble | Core preview; physical controller/hotplug/focus testing required; native fallback |
| Graphics | Mesh AF, scene MSAA, alpha-to-coverage | Core, on by default; capability-gated |
| Graphics | 16-bit scene, 10-bit presentation | Experimental off |
| Graphics | Per-pixel lighting, bloom, material GTAO, soft particles, SDR grading | Experimental off; performance and visual acceptance incomplete |
| Graphics | SDF font pack | Experimental off; native fallback; no font asset included |
| Graphics | Extended distance, DoF passes, effect and model capacities | Experimental; original values |
| Graphics | Ordered forward, candidate material lighting, replacement DoF (360/disk/HQ) | Experimental session controls; developer workspace off |
| Audio | Original audio, speaker compatibility, effects gain | Implemented; native behavior by default; optional gain/speaker changes |
| Audio | Modern DSOAL / OpenAL Soft backend | Complete backend (maintainer-confirmed); app-local matched pair is separate from PSU Shell; Settings App deployment service #174 not merged |
| Audio | World elevation/persistent sound positioning | Integrated; separate from modern backend; optional; off in this preview until explicitly selected |
| Tools | Settings App, original INI, binding editor, profiles, search, calibration, monitor preview, transfer, change review, undo/redo | Core preview; Windows UI/save/device acceptance pending |
| Tools | Developer workspace, debug socket, lifecycle observers, capture and audio diagnostics | Developer/experimental; off by default |
| Compatibility | AOTI offline | Primary preview target; pinned native profile |
| Compatibility | PSUC/Clementine | Limited checked lifecycle/presentation only |
| Compatibility | AOTI online, original PSU | Not admitted in normal build |

## Not in this snapshot

Unmerged follow-on work on character materials, dynamic receiver shadows, temporal and spatial GTAO, motion blur, HDR output, particle lighting, optical bloom and replacement renderer research remains in private development. These planned changes are not part of this public source snapshot. Native variable-rate simulation is separate from the integrated high-refresh rendering feature. Wind and full renderer replacement remain research.

## Release gate

1. Build x86 lean/ImGui proxy and Settings GUI using existing build scripts; run host suite, mapped executable verification and package verification with the pinned reference executable.
2. On Windows test a clean install and a missing INI; check startup log, native resolution, UI, save/load, combat/mission transitions and F9 turbo.
3. Test keyboard/native controller and SDL3 gamepads, reconnect/focus, profiles, rumble, fallback with SDL3 absent. Test Settings save/reset/launch and monitor modes.
4. Test custom resolutions, ultrawide fit, mouse hit tests and camera; independently opt into each experimental family and verify disable/restart and no unexpected activation.
5. Verify package contents: one dinput8.dll, one psu-fix.ini, PSUSettings.exe, pinned x86 SDL3.dll and license, applicable upstream notices. The single release ZIP includes the baked SDF runtime pack at its root (opt-in) and the optional DSOAL/OpenAL Soft pair under a clearly marked optional directory, with their respective provenance and acceptance checks. No game binaries/assets, private captures, debug packages or toolchains. Review source tree, dependency/provenance notices, project license and history before exporting a clean snapshot to the public repository.

The old all-active INI remains solely as tests/fixtures/combined-testing.ini to preserve combined native signature and rollback coverage; it is not a package input.

Historical E47 and subsequent renderer integration evidence is not a current release-branch pass. See evidence/g-baseline-integration.md, evidence/e47-integration.md, evidence/forward-e43-acceptance.md and docs/research/executable-admission.md.

## Current release configuration validation (December 24)

Recovered the December 16 source archive at `4797b386` and reconstructed the configuration/parser/schema source and tests from the release Git blobs at `d8b3dff8`. All 23 input blob hashes matched exactly (including transitive headers, INI and x86 configuration-boundary inputs). Clang ASan/UBSan: native startup config and INI rollback, Settings schema (58 keys), Settings/parser contract (1,120 choices, 401 canonical resolutions, 6,401 rounded raster pairs and adjacent valid/invalid cases) passed. Windows i686 clang-cl/lld-link configuration boundary compiled and linked to PE32 with parse_test/load_test exports. This does not test the full proxy or Settings GUI, the newer rendering source, mapped executable installation, native Windows gameplay, or audio playback. The recovered archive is not the complete current release tree.
