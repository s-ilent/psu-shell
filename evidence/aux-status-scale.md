# Auxiliary shop, terminal and detail status owners

Refs #1. Two dispatch families, six concrete owners, nine additional checked pointer writes. Use the existing owner kind 30, project receipt, deferred glyph policy and icon sidecar. No new settings, runtime subsystem or raw draw patch.

## Native contracts

- TStatusDispPcard / ShopSearch / Terminal use update 5BB0F0 and CSD return 5BB17F. They cache the position returned by 785690 at +CC/+D0 and use common text/graphics dispatchers 5AEB70/5AEB80. Their specialized text slots +154 are 5BB3F0/5BF1F0/5C0130. Shop graphics +158 is 5BF9B0; two calls to 5C0EE0 append rating-strip ID 89. Pcard/Terminal graphics +158 is a no-op. Wrapper vtables are not assumed to have the same offset from the primary vtable: ShopSearch and Terminal are -12, Pcard -8.
- TWindowStatusItem / Player / Product use the shared update 596830 (Item and Product tail-dispatch to it), CSD return 596875, cast position +C8/+CC, alpha +D0. Shared +8 text method 596940 calls +148 with four stack arguments; shared +10 draw 596980 draws CSD at 5969A5 and then calls +14C with the same four arguments. The hooks wrap the no-stack-argument common dispatcher, not the specialized RET 16 methods. Item detail graphics reaches 597D20 via 596D49; three format-1, primitive-1, four-vertex calls 597F45/597F57/597F66 now use the same owner map only in the verified Item graphics scope. Player graphics +14C is a no-op. Product's graphics helpers generate rating ID 89, element IDs 178..184 and category IDs from 5C0C90/5C0CF0 and the tables 8BF3F8..8BF527. The two product sentinels 2000/2002 are excluded; other owners' icon domains unchanged.
- Accept only an exact primary and secondary vtable, matching live project and update receipt, zero native flags, nonlogical canvas, anchor 1 and no safe-offset bypass. Recheck owner at text/graphics entry; reject stale raster snapshots. Safe-offset-disabled/unsupported display paths retain native behavior. Original method arguments/return values preserved, scopes restored on return. Shop/product use separate low-atlas variants; the existing consumer preserves the default clip sentinel and source record. Item bars use the existing raw submission hooks.
- TWindowShopName and TWindowPossessionParam already have distinct left/right header policies (59F380 / 59EC2E; update 59EBA4) and text returns 59F489 / 59ED4A / 59EFEC. Do not apply a blanket status transform to these headers. TStatusDispPlayer is separate from TWindowStatusPlayer; its existing 31 direct text producers were not repatched.

## Native census and next distinct paths

The pinned PE/RTTI audit in tests/test_aux_status.py enumerates primary TWindowCore-derived table candidates with valid code pointers at +4/+8/+10. Both binaries independently yield 115 admitted candidates grouped into 89 unique update/text/graphics triples. Three candidates (TWindowAP, TWindowAPHelp, TWindowCP) have invalid triples at the discovered table address and are excluded rather than assumed to be valid. The dispatcher census does not establish that every leaf draw producer is scaled, or that an online-only class is reachable offline. Run with --audit-dir to regenerate the complete two-profile TSVs; offline snapshot is recorded in ui-window-family-audit.tsv.

| Dispatch family / class | Review |
|---|---|
| Pcard / ShopSearch / Terminal (5BB0F0/5AEB70/5AEB80) | Corrected in this batch. |
| StatusBase/Player, StatusItem, StatusProduct (596830/596C40/599310; shared 596940/596980) | Concrete Player/Item/Product corrected; base class not independently admitted. |
| Item / Equip / Ability / MainMenuRight, Job, Compare | Prior #163 corrections; retained. |
| ShopName / PossessionParam | Existing separate header policies; no redundant patch. |
| Player status (5BBC00), Mission (5B8C80) | Existing text/list or mission policy; preserve; remaining specialized graphics need gameplay evidence. |
| Probo (5BDFA0) | Dynamic position update after CSD, distinct icon helpers and progress paths; not safe to inherit this patch. |
| Counter / Detail / MissionItem / MissionStatus / NetStatus / ResultCommon (5AE730/5AE840/5C5230), Party (5BA9A0), ResultSection/Total | Shared dispatcher candidates; distinct positioning/leaf methods still require review. |
| JobChangeCompParam, chat/log, numeric/clock/star selectors, guild-card and contextual HUD | Distinct native paths in census; no new admission without evidence. |

Do not patch every class just because RTTI is present. Native trace coverage and fresh visual captures are the next acceptance gate.

## Focused local validation

- Both pinned executable digests verified, six primary/secondary pairs and 30 method slots per executable, offline 91 exact spans / 1,766 bytes. Online mapping is reference only; no runtime admission.
- GCC -O2 and Clang ASan/UBSan both pass tests/test_aux_status.py: 3,366 owner/display/scale cases, 4,006 icon ID/variant cases, exhaustive product whitelist comparison over 0..2002, 1,766 preflight and 1,766 late mutations, 27 rollback failures with byte/protection restoration, 2,051-span simulated combined capacity.
- Prior #163 active frontend receipt reported 1,951 verified spans; this patch adds 91 guards and nine pointer checks, so the fixed 2,048-span limit can be exceeded. Increase only the verification array capacity to 4,096 (88 KiB additional static storage); keep patch/journal limits and checks. The focused test exercises the capacity with 1,951 synthetic prior spans, not a new full combined plan.
- Local source was reconstructed from E42 plus the new extracted production helpers; exact Git blob verification for the header (b9c4cffe), capture function (3930d4f5), owner helper group (c5582ecb), icon sidecar (909772ae), installer helper group (dfc24b0b), patch planner (8d3bc6f6), and fixture (31138080). The native wrappers and entire PR translation unit were not linked here. Updated expected claims: 404 default / 421 all / 403 UI; full integrated manifest generation, full 65,536 combined matrix, DLL rebuild and Windows acceptance still required on the current branch. No CI run, native game code execution or PSUC/original admission.
- Test command: python tests/test_aux_status.py --exe /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe --audit-dir /local/ui-audit

Track E owns final integration with #154 and the combined package. Check shop search/terminal/partner card, item/product/player detail, both existing shop headers, ordinary inventory/ratings, native 720p and high resolutions at 50/75/100%, including repeated open/close and changed items.
