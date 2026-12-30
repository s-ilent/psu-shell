# E41 — Compact Settings App and remaining HighFPS hot paths

Base E40 `7e4c8f9aa797ddd8bd98efa89472890d10b7e8df`. Tested source `ed9f5e6114b89a450c36e931be4e52622c5e0be3`, exact tree `57b732bb6ba677285a2d8653fce07ad92dabfc8e`. All 27 changed paths reconciled; 25 topic entries (including deletion) retained exactly, two reconciled/test-harness blobs. Final receipt changes only documentation.

## Integrated

- #151 `007b830c6b6c04ca1cde984172511ec4e4cb0720`: host-only V4 AOTI-inspired compact theme; charcoal surfaces, cyan sections, yellow headings, muted green navigation and primary save; shallow chrome gradients, icons, smaller spacing, 1120x720 initial logical size. Revert is the single toolbar discard action; Reload files remains in Advanced. Existing shared editing workflows and native/plugin configuration schema unchanged. Vendored ShaderWall UI and in-game overlay unchanged.
- #76 `013dc914add1c7e679d0aa8b0f22c38084c00f7b`: reconcile remaining unique replay-group audit, unarmed group-dispatch fast path and shared 68-byte LOD masked comparison (17 word iterations rather than 68 byte iterations on matching records). Already integrated logging, model/actor lookup hints and pipeline fixtures preserved. Signed original EDI compare, exact two native branch targets and active path preserved. No extra native patch. The replay bucket audit shows shadow bucket 2 is part of a setup/clear/dispatch/composite transaction; do not skip it in isolation.
- #150 `2c8122ce7bcec3b4cb9bbad3049c187e1b9185de`: read-only live-FOV refresh boundary research. Native camera manager vtable slot, refresh walk and projection cache, no fourth CALL or runtime policy. FOV remains restart-only.
- #138 `b0284e62187fdb719c3beaae400adbc2cfc8a396`: remove duplicate speaker-layout header and point prototype/test/tool at shared canonical header.
- Correct the full-tree ABI verifier: GNU objdump misapplied the unrelated global `_psu_online_decode_return` COFF label at offset 0x11 across other COMDAT sections, truncating and even splitting instructions. Parse the actual i386 COFF symbol and section tables and disassemble each target function's own raw section; reject ambiguous/multi-function sections. Retain all original checks, including new unarmed branch checks. No binary change from test-only fix.

Keep #130 experimental native-rate runtime separate from this release (compile-only research boundary, not a replacement for integrated replay). Keep #129's expanded PSUC capability set closed pending current combined owner reconciliation and actual distinct reference. Broad formatting/directory moves remain separate from functional changes.

## Validation

Source/delta snapshot retrieved in private workflow 48918397501; archive and inner checksums verified; actual local Git tree matches candidate. Pinned supplied AOTI offline and online binaries used locally; no native game execution or game executable upload. Supplied online and _Clementine aliases identical; distinct PSUC and original PSU absent.

- Full current mapped `test_framework.py --exe ... --manifest ... --all-manifest ...` exit 0: 65,536 mixed configurations, 1,152 HighFPS plans, 64 camera plans, rollback/late failures and all prior mapped feature checks. All-active 547/588 writes and 1672/1774 verified spans unchanged. Both native claim manifests byte-identical to E40: SHA256 80c66b74ac0d77d3b1bc67e1e13b7e94a6c3bfbe99ad0847512bbebb572a992b / 37a469ea73ee83d11ec62d3f0fa7c4d850f6be2152fe5402dca57e6762152651. 12,288 admission request-pair checks pass.
- Full actual mock native pipeline: 25,604 differential decisions, 8,804 palette and 7,168 LOD palette decisions, 150,860 model lookup decisions, 323,424 clock/actor differential comparisons, 1,005 byte-equivalent log batches. New LOD masked comparison: 348,160 differential cases and 16,660 exact accepted output matrices pass under ASan/UBSan. Full actual i686 object 40 trampoline preservation/branch/cleanup checks pass after verifier correction.
- Replay audit actual pinned PE: 6 native body hashes, 56 ordered group calls, 7 direct and 13 COM call receipts pass. Live FOV actual offline/online: 206 native bytes per build, 5 call/jump edges each, RTTI slot, all 412 individual mutations rejected and clean retry accepted.
- Settings ASan/UBSan: 146 real ImGui theme frames (eight pages, three sizes, three DPI scales and two capture frames), contrast/nonmutation, 132 fields/792 frames, 48 segmented fields/42 actual clicks, controller shared editor and row actions; search, paired editing workflow, change review and stick plots pass (24 real frames each for review and plots). Contract 58 keys/1120 choices/6401 rounded raster pairs. Host-generated preview uses actual ImGui draw data and Noto Sans stand-in font, not Windows screenshot or real user configuration.
- Shared speaker layout 65,536 layout/geometry combinations pass. Five fresh standard x86 targets built (lean, normal ImGui, developer ImGui, GUI Settings and console self-test); exact 46,980-byte schema resource and PE checks pass. Build emits existing nonportable Microsoft include-search warning in highfps_install.inc; not a build failure. Package checks pass.

## Package

`psu-shell-e41-combined.zip`, 3,083,070 bytes, SHA256 `761b299183fd680fb4669a938ac40af2123aa9fb29d4ea9519623732c7224d2e`.
- Normal proxy SHA256 `dd9d0a601c98917a538be0abcf7d153b532de3867740dc5598a64e137a6f855d`.
- GUI Settings SHA256 `ff3eb4c7e63303893685db520bfca2f9d898d417e8ea24e46259fea2d59a006b`.
- Developer proxy (not packaged) SHA256 `d3b1a068d8eb9b88628a1e87da41d36b0a2c876c887f2cbb4fc2904675b321d3`.
- Pinned SDL3 3.4.22 x86 SHA256 `2aee8bc9b9dc4fdb00890013ab872dbdd4f04c2c474f9d6f96c116835d0d6ef8` and license verified against archive. INI byte-identical to E40. One proxy, one INI, Settings App and SDL runtime with notices. No extra test executable or optional audio backend.

## Acceptance outstanding

Real Windows Settings interaction/font/DPI, gameplay audio and graphics, and measured HighFPS benefit remain unverified. No new settings, native write claims, executable admissions or simulation-rate changes in this build. Next: reconcile the mechanical G formatting and hygiene batches against the integrated code without overwriting active work; review experimental native rate and compatibility independently.
