# Native settings lifecycle and acceptance matrix

Scope: #44, original pinned AOTI offline. [settings-lifecycle.tsv](settings-lifecycle.tsv) classifies all 95 known keys, with 74 exposed and 21 preserve-only. Lifecycle categories are research summaries; prospective boundaries are **design candidates**, not shipped live settings or proof of safe runtime writes. Keep the existing settings app's restart/save model and no-backup policy. A change to the file is not itself a change to the already running game. Existing integrated plugin session controls have separate feature owners and are not constrained to restart by this matrix.

## Additional verified startup boundaries

0x761173 -> 0x758510 -> 0x758540 -> 0x7587E0 loads native config. 0x476E11 calls 0x5CB560 (runtime configuration copy). 0x476E9A calls keyboard init 0x4BB1A0 (no arguments, AL status, plain RET), which calls 0x4BB480, clears state, obtains native config at 0x4BB1C0 and adds +0x52C (INI filename), calls 0x4BBD60 at 0x4BB1CB and removes one stack argument. This ties keyboard binding loading to initialization, not periodic file reading. The observed direct calls do not prove that no indirect reload exists.

### Original gamepad mapping

This fills the stale reader-only entries in the census using Track D's INPUT.md and independent binary receipts. 0x773279 -> 0x777BF0 loops native slots 0 and 1. Each calls 0x778740 and 0x778800 (one stack slot argument each, plain RET, caller cleanup) before range initialization and enumeration. Both slots use the same [gamepad1] config record in this path; do not assume two-player gameplay.

0x778740 clears 28 DWORDs at 0xA71448 + slot*0x70, then walks 20 config DWORDs from +0x648 alongside the 20-entry mask table at 0x85A4C0. A zero value skips; nonzero subtracts 1 and unsigned bounds-checks <28. Assignment at 0x7787F3 replaces a DWORD; it does not OR with the old mapping. Later duplicate assignments win, including zero masks in BUTTON_NOT_USE_1 through BUTTON_NOT_USE_4. The hidden BUTTON_SELECT has mask 0x40, so it is not a zero-mask placeholder. The current editor rejects duplicate exposed button numbers, but the four preserved unknown keys could still collide; do not rewrite them silently. This is a native compatibility limitation, not evidence of a current user's misconfiguration. Axis init 0x778800 reads +0x698/+0x69C, normalizes outside signed -8..8 to zero, then writes pair at 0xA712E0 + slot*8. Separate poll helper and native signed selector semantics are in INPUT.md. SDL3 action settings remain independent of the native binding table.

### Presentation: probe vs actual device

The prior VSync note in SETTINGS-CENSUS.md described only the second creation. In 0x75FC10 (two stack arguments, device type and behavior flags, plain RET, AL result) the entry guard returns false if 0xA6C760 is nonnull. First CreateDevice at 0x75FD07 uses the current shared D3DPRESENT_PARAMETERS without assigning the configured interval at this point. Fresh presentation init zeroes the record (0x75F1D1), so initial probe requests DEFAULT; after a failed later attempt, do not assume it was re-zeroed. If first creation fails, returns false before reading VSync; if successful, it queries device caps via slot +0x1C at 0x75FD34, calls Release (+8) at 0x75FD45, clears pointer, then reads native VSync and creates again at 0x75FDAB. Second failure clears pointer and returns false; success returns true. The caller 0x75FA90 tries behavior flags and a depth fallback; no independent game-device owner proposed. The interval setting affects the final creation request, not necessarily the initial probe or measured presentation cadence. Test the final device identity, actual parameters and HRESULTs, not the first observed CreateDevice. Share with E/C. Native windowed utility forcing remains separate from the game's actual interval selection.

### Audio and live-change candidates

0x477045 calls 0x5CCD30 during startup, and the compare/apply block at 0x5CCF75..0x5CCFC3 is inside that routine. The BGM/SE setters are real and potentially useful for owner-coordinated session controls, but this path is not evidence of polling or live INI refresh. H owns their lifecycle and any gain work. MOUSE_OPERATION is a runtime flag read by character-control paths; a scoped session toggle via D's input owner is a potential low-risk candidate, not yet implemented. Do not mutate the original configuration struct wholesale or introduce a second input/audio owner.

## Windows acceptance plan

All cases are **pending**. Start with one known-good integrated build and save, record commit, executable fingerprint, selected original INI values and effective plugin policy. Use the normal editor and one native INI plus one plugin INI, no persistent numbered copies. Keep temporary test fixtures and logs private/outside Git. Native-settings comparisons must either hold interfering enhanced policies constant or disable just those owners via the supported test configuration/session controls; this is an explicit test exception, not a proposal to default integrated features off. Restart only for changed persistent settings, and use the same scene, camera and action sequence. Where several settings change together for initial smoke tests, isolate each suspected regression before asserting causality. Observe actual game effects and native boundaries; no static check substitutes for runtime.

| Case | Acceptance objective |
|---|---|
| D1 | Windowed/fullscreen, native widescreen slot and override as separate cases, VSync on/off; distinguish probe/final device and actual timing. |
| D2 | Color mode actual requested format; word-wrap long identical dialogue/chat under both values. Leave unresolved if no demonstrated effect. |
| G1 | INT at native cadence with high-FPS override controlled; compare simulation/audio pacing with B. |
| G2 | Detail, motion, texture format, mip/AF: compare same assets after restart, log actual texture/sampler policies; distinguish original effects from C enhancements. |
| G3 | Scene/object/enemy thresholds and LOD budgets: same dense scene, resource counts/allocations, no capacity expansion outside C. |
| G4 | Post effects and shadow coverage: compare original passes, preserve C filtering ownership. |
| G5 | Player clipping and hidden AA/shadow flags: research-only, no new visible controls or speculative patch. |
| I1 | Mouse operation on/off, world pointing and held movement, verify menu navigation remains usable. |
| I2 | Keyboard default/reset and remapping, explicit blank vs absent, movement/combat/menu/chat contexts; exercise exposed actions and log conflicts. |
| I3 | Native DirectInput preset/button/axis tests (incl. reverse and zero), focus/disconnect; compare separately with SDL3; never use hidden collision values on a user config. |
| A1 | Music/effects enabled/disabled at startup; if H adds session control, check already-playing vs subsequent sounds and restoring settings. |
| A2 | H's buffer/focus tests with stock/enhanced backend; no guarantee of hardware allocation from legacy label. |
| S1 | Save chat logs off/on using isolated output; verify enabled categories where applicable, no real private chat/mail required. |
| S2 | Launcher/game language defaults and installed translations; title/loading/window resources in wide/standard, record missing assets. |
| P1 | Preserve original media/movie/backup paths; only isolated synthetic resource-path tests, no user saves or resource relocation. |
| P2 | Controlled log/screenshot folders and actual BMP output, no user data deletion. |
| X1 | Round-trip hidden version/account/server fields unchanged in a synthetic fixture. No connection to legacy servers or examination of real credentials. |

Cases G/I/A are handoffs to existing tracks, not new ownership or new requirements to finish unrelated graphics/audio features. Unknown settings remain unknown. The remaining exposed controls lacking a final consumer (COLOR_MODE, WORDWRAP, CLIPPING_PLAYER) are specific investigation targets; no user-visible live/restart badge added.

## Reproduce

```sh
python3 research/aoti-offline/verify_settings_lifecycle.py /path/to/reference.zip > /tmp/settings-lifecycle.tsv
diff -u research/aoti-offline/settings-lifecycle.tsv /tmp/settings-lifecycle.tsv
```

Local pinned binary check passed nine spans, 20 direct edges, 20 mask entries and four mapping examples (model of loop, not emulator). Matrix generation checked all 95 unique keys and exact equality with all 74 exposed reference schema pairs. Git blobs of local script and generated TSV: 49f521b2d048760f1984ae80df97ef5c9d11ff7b / 78f2464555c245e3cb156c22eca02c66670538b6. Current main coverage/schema key identity was also checked before publication. No runtime, settings UI, executable, INI or DLL changes. The matrix is a conservative policy derived from prior research and new receipts, not a proof every native lifecycle is fully understood.
