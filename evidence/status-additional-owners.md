# Additional status owners — ability and main-menu right

The existing status panel is scaled through its verified CSD update and project ownership. Two additional RTTI classes use that same update, but specialized +154/+158 slots were not scoped. Extend the existing owner-kind 30 text and icon-batch policy to TStatusDispAbility and TStatusDispMainMenuRight. Four checked pointer claims only; no new global renderer, queue or setting. The ability-only icon domain is derived from the actual two enqueue sites: 52, 160, a 13-entry table (166..176,338,339), or 152 + unsigned byte. This bounds the possible IDs to 52 or 152..407, not an assertion that every ID occurs. Exclude the 2000 sentinel. Clear the ability bit on every batch begin, and require the exact ability method and class to set it. Preserve existing item/equip rating whitelist, other owner scopes, high-atlas policy, native records, explicit clip and default clip sentinel.

| Role | AOTI offline | Earlier online reference |
|---|---|---|
| Ability primary vtable | 8BD52C | 8A62E4 |
| Main-menu right primary vtable | 8BD9DC | 8A6794 |
| Shared update | 5B3CC0 | 5B47C0 |
| Text / graphics dispatcher | 5AEB70 / 5AEB80 | 5AF6E0 / 5AF6F0 |
| Ability text / graphics | 5AFC10 / 5AFED0 | 5B0780 / 5B0A30 |
| Right text / graphics | 5B28D0 / 5B29E0 | 5B33D0 / 5B34E0 |
| Ability ID table | 8BF528 | 8A82E0 |

Both profiles verify primary and +88h secondary RTTI, ten virtual slots, 13 table IDs, eight call edges and native icon arithmetic via tests/test_extra_status.py. Offline 56 guard spans / 1632 bytes cover specialized native method bodies and data/slot dependencies. Earlier online topology is not byte-identical (ability text local stack 84h vs 88h); no online runtime admission. TWindowCompareItem uses different update and graphics methods, and is outside this correction.

## Tests (2026-12-12)

- Expanded actual owner-scope harness: 33,672 item/equipment/ability/main-menu text-panel parity and scope-guard checks across four classes, eleven resolutions, 50–100% scale and multiple text returns; original scope tests pass.
- Actual status icon sidecar: 64,012,959 assertions each with GCC and Clang ASan/UBSan, including all IDs 0..2001, both clip policies, unchanged neighboring records and batch reuse without leaked ability ownership. Existing 43 native spans/two slots/14 edges pass.
- Sampled actual combined planner: 340 mixed, 1,152 HighFPS, 64 FOV/aspect camera combinations, 1,632 preflight plus 1,632 late mutations, 12 rollback faults (all bytes and protections restored), earlier row guards pass. Shipped active profile 554 lean / 595 frontend writes; 1,759 / 1,861 guarded spans. Default/all manifests 392/409 total claims, 391 UI. Exactly four added 4-byte vtable writes. SHA256 default 5e1d0f928c91180ba4cf15ef7f9dd03e2e03d34a4a04f6bdca254c9924cc1422; all 08a08ec40116710b79c053d6acce2a4620f541a978be23dd5f735f9751cd38b0. Claim overlap tests pass.
- Lean and normal ImGui DLL cross-build and binary checks pass (equivalent E42 production layout; pinned Zig 0.15.2). Lean 981,504 bytes SHA256 711b49e2c585a4f8afcb141ee3e3a1ce9d7aae101d17e87882e8572a3237e622; normal 2,228,224 bytes SHA256 c981ebce07d7917639dbce831fbd3e06946c34a26fead457bbf584dadcc51e09. Original Microsoft include warning remains. All eleven changed production/test/claim blobs match the tested files.
- Full 65,536 mixed matrix last ran on the preceding inline-row revision; no full final E43 relink/matrix, developer/settings rebuild, optional historical baseline comparison, Windows gameplay or distinct PSUC/original PSU admission. Track E owns combined integration and packaging.

Native map: research/aoti-offline/UI.md, slots.tsv, calls.tsv, symbols.tsv. Visual acceptance should check ability and right status text/icons versus panel at 720p, 4K, 16:10 and ultrawide across scale settings, including empty/invalid ability selections, ordinary ratings and transitions between owners.
