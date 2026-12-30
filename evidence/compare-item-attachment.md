# Attached comparison-window scaling

Refs #1. TWindowCompareItem is not an independent status panel: native update computes its position from the actual attached item's right edge, including a two-pixel gap. Reuse the existing status transform, not a new coordinate system.

At the original CSD update return, verify exact comparison primary/wrapper vtables, project identity, zero flags/nonlogical canvas, anchor 1 and no offset bypass. Require a TStatusDispItem or TStatusDispEquip parent from the native +14h link, exact +ECh child backlink, a matching parent project receipt from the common status update, and finite matching actual position (parent right edge +2, same Y). The child receipt stores only its own owner identity in existing project tracking, reset by normal project update/retirement; neither render pass retains or dereferences the parent pointer. The generic CSD draw uses the same parent safe-area map as the comparison text scope. Preserve the native parent link, source records, visibility/close state, item selection, glyph ordering and native gap. Unknown or unmatched owners stay unmodified. Only new write: checked child virtual +8 pointer at 8BE004; no new update/draw patch, setting, queue or dependency.

| Native role | Offline | Earlier online |
|---|---|---|
| Compare primary / CSD | 8BDFFC / 8BDFF4 | 8A6DB4 / 8A6DAC |
| Item / equip parent | 8BDCFC / 8BDB54 | 8A6AB4 / 8A690C |
| Factory | 5B5CA0 | 5B67A0 |
| Compare update / return | 5B5EF0 / 5B5F53 | 5B69F0 / 5B6A53 |
| Compare text / wrapper return | 5B6100 / 5B62C9 | 5B6C00 / 5B6DC9 |
| Parent edge getter | 563B60 | 564480 |
| Child position setter | 572B20 | 5733B0 |
| Generic CSD graphics | 573780 | 574010 |

Both pinned reference executables pass tests/test_compare_item.py: three RTTI primary/secondary pairs, 12 virtual slots, four direct and two virtual edges, seven direct factory callers. Offline additionally checks 36 exact dependency spans / 698 bytes. The earlier online is reference only, not an admitted profile; distinct PSUC/original PSU not tested. Initial verifier had a 28-vs-29-byte length typo, corrected and rerun against both files.

## Local gates

- Actual relocated owner-scope fixture compiled and run under GCC -O2 and Clang ASan/UBSan: 1,138 comparison attachment, paired glyph/CSD, parent gap and negative receipt cases per compiler. Eleven resolutions, both parents and every ScalePercent 50–100; 15 explicit rejection cases and no subsequent parent pointer read. Old status/choice/map/subtitle and other owner cases pass. Mock project objects and renderer, not native Windows execution. Non-PIE host fixture ensures simulated x86 pointer values fit.
- Actual relocated sampled mapped installer: 340 mixed, 1,152 HighFPS, 64 camera configurations, 698 preflight + 698 late guard mutations, three rollback faults restore bytes/protections. Existing row and status gates pass. Shipped all-active profile 555 lean / 596 frontend writes, 1,796 / 1,898 checked spans. Claim overlap checks pass; 393/410 default/all, 392 UI. Regenerated manifests match checked-in bytes: SHA256 8ae342b13faa1d75030fb4f0d1be6fb2905b9b6f40fdcde7cab5da127d003b21 / 241b6157d0ec92f2ba59135427a2f9e0e1ad40480a5fba96d70e126b8ada0a45.
- Lean / normal ImGui cross-builds pass using equivalent E42 production layout, pinned Zig 0.15.2 and clang-cl/lld-link. Lean 984,576 bytes SHA256 237f683fbb995500a0622766061b6d7ab9d1cdd576690a926826101c707cf03c; normal 2,231,296 bytes SHA256 e37311211041f4be089f247cec383e7a6c59af7c9145e784f1ecab5c05e89aab. PE checks pass; pre-existing include warning remains. All eleven modified code/test/claim blobs verified against the tested files. Full E43 relink not done; full final matrix completed (below).
- Windows acceptance remains open: compare actual attached panel against parent at native 720p, 4K and non-16:9, 50/75/100%; change selections, equip/shop comparisons, close/reopen parent and compare; check gap, text, panel, animation, no position drift. Track E owns integration with #154 and the combined package.

## Final exhaustive receipt

Exact implementation commit `c71f2c2bcca0e569565dafa6818a8a06dc4d3ecd`. Relocated `python tests/test_framework.py --exe /local/PsuIlluminusOff.exe --manifest ... --all-manifest ...` exit 0: 65,536 mixed configurations, 1,152 HighFPS, 64 FOV/aspect combinations, all prior row/status guards, all 698 comparison preflight and late corruptions, all rollback cases. Both full manifests are byte-identical to the sampled and checked-in manifests above. Also reran the focused scene-camera preflight in equivalent E42 source layout: GCC and Clang ASan/UBSan PASS (59 checked spans, three writes, 1,530 preflight + 1,530 late mutations, nine rollback faults per compiler). No new feature admission, no Windows execution. The full relocated E43 build-script relink is still pending; the final native source has already passed both linked x86 targets in equivalent E42 layout.
