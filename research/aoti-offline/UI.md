# Native UI and rendering paths

See [symbols](symbols.tsv), [direct calls](calls.tsv), [slots](slots.tsv), and [fields](fields.tsv). Addresses below are original-game VAs for the pinned executable. Names other than RTTI class names are descriptive research labels.

## Coordinate domains and screen dimensions

Native resolution table 0x859D2C holds six width/height pairs. Window construction and device initialization read the same index at 0x75E7BA and 0x75F114; device initialization publishes 0xA6C750/0xA6C754. The last slot starts at 0x859D54. Screen-size wrapper 0x753BD0 and getter 0x761150 are separately identified. Anchor helper 0x5645C0 supplies offsets; generic window setter 0x572B20 uses +0xAC to select signed offsets and skips adjustment for +0xA4 bit 0x20. Enum 0 applies zero offset; **it does not mean geometric centre**. The TWindowCommon family stores position at +0x38/+0x3C and extent at +0x40/+0x44.

Native CSD update and draw can occur in different scheduler passes. TWindowCSD secondary subobject is at +0x88 in relevant window families. Project identity used at draw is the project pointer, not the parent window or last glyph producer. Original scene coordinates, projected positions, fixed pixel extents, safe-area offsets and full physical-screen normalized positions are different domains. The plugin's affine rebase and its ScalePercent are not engine symbols.

Sources: [resolution slot](../../evidence/resolution-slot.md), [UI scale](../../evidence/ui-scale.md), [geometry policy](../../modules/geometry_policy.inc), [project tracking](../../modules/projects.inc), and the newly traced [dialogue path](DIALOGUE.md).

## CSD, text and deferred queues

- Update 0x493660; draw project 0x784170; cast lookup 0x782420, get position 0x785690, set position 0x785A40; canvas setter 0x785580. Shared geometry submission 0x71D160. Keep native layout and renderer submission separate.
- Text wrapper 0x5672A0 calls 0x4B8090 at 0x5672EA. A recursive call at 0x4B8463 has return 0x4B8468; the verified extra frame is 0x140 bytes. Glyph enqueue target 0x4B6F10 has three call sites (see calls.tsv). Glyph records are 0x3C bytes and pool slots are reused; owner identity needs to survive enqueue until actual draw (0x4B73DA / 0x4B75E5). Exact producer stack offsets differ among the three paths.
- Map text callers 0x5D36A3, 0x5D3744, 0x5D37E6. 0x5563B0 and 0x7154A0 are lookup functions, not glyph atlases. The latter was described as a fallback table in an older note; native calls establish it as a lookup entry, not a data object. Font archive and glyph-quality pipeline are not yet mapped.
- The native icon queue global pointer is 0xD5E8B8; count +0x24, buffer +0x28; capacity 255, stride 48 bytes. Generic enqueue at 0x5C0B60 is not exclusive: owners sometimes append records inline. Low atlas builder 0x5C1A00 has nonstandard register arguments (see symbols.tsv); caller 0x5C19AF, flush 0x5C19D8, count reset 0x5C19EE. Atlas IDs, native geometry, and queue lifetimes must not be conflated.

Sources: [glyph provenance](../../modules/font_queue.inc), [nested prompts](../../evidence/nested-map-prompts.md), [icon sidecar](../../modules/icon_queue.inc), [font policy](../../modules/font_policy.inc), [large map icons](../../evidence/large-map-icons.md). Earlier trace observations and unclassified producers are retained in evidence/coverage, including 0x557209 (now identified as the TSubTitle wrapper return; see [subtitle research](SUBTITLE.md)).

## Item and equipment display

Both TStatusDispItem (vtable 0x8BDCFC) and TStatusDispEquip (0x8BDB54) derive from TStatusDispItemBase -> TStatusDisp -> TWindowPage -> TWindowCommon. RTTI confirms secondary TWindowCSD at +0x88. Shared update 0x5B3CC0 caches cast origin at +0xCC/+0xD0 after CSD return 0x5B3D7C. Text dispatcher 0x5AEB70 tail-calls virtual +0x154 (item 0x5B3020, equipment 0x5B0CC0); graphics dispatcher 0x5AEB80 draws the CSD panel then tail-calls +0x158 (item 0x5B3320, equipment 0x5B0EE0). Shared detail text helpers 0x5B47E0 and 0x5B55A0 are used by both. This is why a graphics-only scope cannot cover all item text.

Source: [item status analysis](../../evidence/item-status-text.md). Other item classes and low-atlas variants remain incompletely characterized.

## Radar and map

| Native role | Address | Evidence |
|---|---|---|
| TRadarMapFrame update | 0x59E190, vtable 0x8BB904 +4 | opening +0xAC..+0xB8; duplicate +0x38..+0x44 |
| Small camera setter | 0x5D4B00 | EAX state; mode load at 0x5D4B09 |
| Large camera setter | 0x5D4A80 | stack state, RET 4; mode load at 0x5D4A83 |
| Camera update | 0x5D4B80 | called at 0x5D45C7, then tail jump to markers |
| Camera matrix builder | 0x489720 | native scale-then-translation; Y negated; dirty bit at camera +0x130 |
| Clip / marker projection | 0x5D2CB0 / 0x5D5450 | opening fields and camera; direction submission 0x5D59C7 is small-only |
| Depth-clear viewport | 0x5D52C0 | SetViewport 0x5D540B; restore 0x5D543E |
| Mask | 0x5D6100 | outer rectangles around opening |
| TRadarMapMainMenu constructor and append | 0x5D3120 / 0x5D3B30 | vtable 0x8C2CB8; seven records at +0x48 + i*48 |
| Map text | 0x5D3510 | invoked after direct icon appends |

Radar manager global 0xD5E848, flags +0x94: &5 == 1 small, == 5 large. Camera state +0x40 is separate mode byte. Native mode 28 translation pairs at 0x88F8C4 (small .75,-.6722222) and 0x88F8F4 (large -.425,-.45555556); scale at 0x88F924 (.5,.6666667). Camera fields +0x120/+0x124 translate, +0x128/+0x12C scale; bit 1 of +0x130 invalidates projection. Small native 128x128 frame / 124x124 opening. Full map outer panel 542x236, opening 514x176; do not assume same native projection or viewport guard. Map icon IDs 1124,1125,1125,1124,1121,1122,1123 include four arrows (mirrored axes) and three prompts. The world projection and camera rebuild timing require further gameplay confirmation.

Sources: [baseline radar](../../evidence/coverage/radar-notes.md), [large map projection](../../evidence/large-map-projection.md), [update ordering](../../evidence/large-map-projection-sync.md), [small map parity](../../evidence/small-map-scale.md), [map icons](../../evidence/large-map-icons.md).

## Numbers and world markers

TWindowNumber (0x8BABF4), draw 0x595CB0, three animation callers of shared 0x5960C0; width measurement 0x5965C0. Native half-width vector multiplication (0x59636B -> 0x779E20) precedes the animated extent multiply and position subtraction (0x779E40). Original projected origin, intrinsic animation and font atlas measurement are independent. Fixed 30-pixel animation displacement is not yet resolved for scaling; coverage of all damage, healing and EXP variants is unknown. World marker quad builder 0x59ACA0 accepts projected x/y, extents and relative texture offset; native clip uses the extent before draw.

Sources: [combat centring](../../evidence/combat-number-centring.md), [marker implementation](../../modules/world_marker.inc). These sources establish native code structure; gameplay appearance is a separate acceptance gate.

## Further native classes

The new census supplies base descriptors for all candidates, including TNextPage, TFukidasiBase/Normal/Object/Question/Surprise, TWindowLevelUp, TWindowCharaMakeEdit, TWindowResultRanking, TLobbyActionMenu, TWindowMessage, TWindowMessage2, TWindowMessageNI, TWindowDialog and TWindowYesNo. Refer to their existing owner scopes and the historical notes in evidence/coverage for observed update sites, CSD projects and text origins. Expand these into per-class pages when next touching the paths. Do not infer a class's full layout from a sibling or from its shared virtual slot.

## Open investigations

- Scripted selectors: position is a native normalized-screen operand converted to physical coordinates; verify the anchor on the actual tutorial path before changing its transform.
- World-attached bubble tail and page indicator: native inverse coordinate path differs from generic choice placement.
- Hit testing: map actual mouse coordinate reads and native local-space conversions; do not globally virtualize input.
- Arbitrary aspect ratios: distinguish native layout-mode and aspect-dependent camera tables from physical output.
- Font quality: actual font asset format, glyph metrics, atlas creation and filtering remain unresolved. Launcher Lang files are not font atlases.

## Selectable row inline queue writes

The row graphics helper `57DF30` (ECX selectable owner, saved ESI) has a direct call at `57E094` to `576C30` (EBX row, seven stack words, RET 1Ch). Within the latter, three optional row IDs at +34h/+36h/+38h and colors at +4Ch/+50h/+54h produce the same 48-byte native record as the first four ordinary row enqueue entries. The inline appends read the queue at `576DB1`, check it for null and count <255, derive destination as buffer + count*48, and copy from ESP+14h at `576E20`, `576E9C`, `576F16`. At this point saved parent ESI is ESP+4 and the return to `57E099` is ESP+44h. Each copy advances ESI and EDI by 48 and sets ECX to zero, without changing flags or x87/SSE state; the following native INC updates count. The third path follows the same layout and has a separate skip target. Earlier AOTI online reference: helper `577530`, parent `57E8A0`, call `57EA04`, inline copies `577720`/`57779C`/`577816`, queue global `B64AD8`. Pinned binaries pass all 15 spans / 185 bytes per build (relocated queue operand and rel32 accounted for). The direct caller census is not an indirect call census. Distinct PSUC and original PSU not validated here. The runtime uses one shared high-atlas copy adapter; low-atlas records are unchanged for the established sidecar. Native immediate draw variants at `576FF3`, `577170`, `577249` are not queue copies and are not changed. See [implementation evidence](../../evidence/selectable-row-native-domain.md).

## Selectable row immediate geometry

The remaining three row sites are direct format-1 XY/colour vertex submissions, not icon copies. `576F23` dispatches on row +8 minus 5, with a five-entry table at `57728C` (branches 576F39, 577024, 5771A1, 576F39, 576F39). Each calls the native setup and format setter (71CB30, 71D100) with format 1, then cdecl draw 71D160 (primitive=1, pointer, count=4, native depth). 576FF3 and 577170 draw once, including the clipped second branch, then caller ADD ESP,1Ch; 577249 draws five groups of four vertices, each ADD ESP,10h, loop count 5. At entry to the draw with return address at S, the first two have three extra setup words: original local 48-byte vertex record is S+34h, saved parent ESI S+24h, parent return S+64h. Third draw: S+28h, S+18h, S+58h respectively. The common parent return is 57E099. Native row animation/cache +9Ch/+A0h, clipping, colour and depth remain unchanged. Earlier online has sites 5778F3/577A70/577B49, format setter 7193F0, draw 719450, format global 99F890; all 12 guarded spans (238 bytes) match with explicit relocations. No proof of exact visible decoration semantics or distinct PSUC/original PSU ABI. These sites already belong to the raw UI patch inventory; retarget them to the owner-aware direct geometry adapter, reuse the selector text transform and the existing compact vertex-copy sink. See [row evidence](../../evidence/selectable-row-native-domain.md).

## Additional status-window owners

TStatusDispAbility (primary 0x8BD52C, CSD secondary 0x8BD524) and TStatusDispMainMenuRight (primary 0x8BD9DC, CSD secondary 0x8BD9D4) share the item-status CSD update 0x5B3CC0 and text/graphics dispatchers 0x5AEB70/0x5AEB80. Cached cast origin +0xCC/+0xD0 is the existing common status domain. Specialized +0x154/+0x158 methods are respectively 0x5AFC10/0x5AFED0 and 0x5B28D0/0x5B29E0 (ECX owner, no stack arguments, RET). Ability graphics contains two enqueue edges 0x5AFFED/0x5B0047 to 0x5C0B60; ID 52 is constant and the other producer uses 160, table 0x8BF528 (166..176, 338, 339), or 152 + an unsigned byte. The verified candidate domain is therefore 52 or 152..407, not an observation of every ID in play. Exclude native sentinel 2000; never extend the ordinary rating-strip allowlist. Main-menu right uses shared rating and text helpers. The earlier online reference preserves the topology and ID table with relocated slots and methods; method bodies differ (ability text local stack 84h rather than 88h). See [status owner evidence](../../evidence/status-additional-owners.md) and the pinned verifier. TWindowCompareItem has a separate update/draw family and is not covered by these changes.

## Attached item comparison panel

TWindowCompareItem has primary vtable 0x8BDFFC and secondary TWindowCSD at +0x88 (0x8BDFF4). Its allocation is 0x178 bytes. The factory 0x5B5CA0 resolves a status window handle, checks its flags, and constructs a comparison task at 0x5B5D0A -> 0x5B5DB0, storing the result in parent +0xEC. The child links to its parent at +0x14; the update's helper 0x5B5F60 reads that field and tests the parent's native visibility/selection. In the success path 0x5B5FCA invokes parent +0x60 and 0x5B5FD6 invokes child +0x54; otherwise it closes the child. For TStatusDispItem/TStatusDispEquip, +0x60 is 0x563B60: result X=parent +0x38 + parent +0x40 + 2, Y=parent +0x3C, then subtract the native safe offset. The child setter 0x572B20 with anchor 1 adds it back and calls the cast setter. Hence the attached panel origin equals the actual parent right edge +2, at the parent's Y. No guessed proximity. Compare update 0x5B5EF0 calls 0x493660 at 0x5B5F4E with wrapper +0x88, return 0x5B5F53. Text method 0x5B6100 (ECX owner, no stack args, RET) queries cast position at 0x5B61D9 -> 0x785690; it prepares five per-row values and submits via 0x5B62C4 -> 0x5672A0. Generic graphics slot +0x10 is 0x573780; CSD submission follows the existing project draw at 0x5737B0. The correction shares the parent status safe-area mapping across the child panel and deferred glyphs. Only one additional pointer claim, child +8. Unknown or unmatched parent receipts retain native behavior. Earlier online topology and seven direct factory callers independently verified; no runtime admission. See [comparison evidence](../../evidence/compare-item-attachment.md).

## Job/class status panel

TStatusDispJob primary vtable 0x8BE20C, secondary +0x88 at 0x8BE204. Common status dispatchers 0x5AEB70/0x5AEB80, but distinct update 0x5B6A90 and CSD return 0x5B6B1F. Constructor establishes anchor 1 and calls 0x572B20; update caches cast origin +0xCC/+0xD0 via 0x785690. Text +0x154 (0x5B6DD0) dispatches by +0xBC page to 0x5B6DF0/0x5B71D0; graphics +0x158 (0x5B78B0) dispatches to 0x5B78D0/0x5B7CD0. Seven inline icon copies (0x5B7B94, 0x5B7CA3, 0x5B7E90, 0x5B7F1E, 0x5B7FB3, 0x5B8048, 0x5B812B) include 27 class IDs 0..24,371,372 in the 28-entry table at 0x88B6B8; -1 sentinel. High-atlas rank overlays 1095..1099. Progress helper 0x575960 at 0x5B7AC7 uses existing raw sites 0x5759E3/0x575A86/0x575B26, format 1, primitive 1, four vertices. Existing project receipt, owner kind 30, deferred glyphs, low atlas sidecar and high atlas menu batch now share the same map. Bar admission is restricted to synchronous Job graphics scope. Earlier online: 0x8A6FC4 primary, methods +0xB00, bar +0x8B0, table at 0x8741F8 byte-identical. Static cross-profile verification only. See [Job status evidence](../../evidence/job-status-scale.md).

## Shop search, terminal, partner-card and detail window families

Six additional concrete owners and their native method contracts are recorded in [auxiliary status evidence](../../evidence/aux-status-scale.md). The complete [offline dispatcher census](../../evidence/ui-window-family-audit.tsv) groups 115 valid RTTI table candidates into 89 distinct update/text/graphics triples; this is an inventory, not a claim of complete leaf-renderer coverage. Earlier online independently matches the family counts, with relocated addresses. Existing shop header transforms are deliberately retained; Probo and other differently positioned status families remain candidates for runtime-driven investigation.

## Shared status/detail dispatch boundaries

See [A-R2 dispatcher receipts and boundary decision](UI-DISPATCH-BOUNDARIES.md), including the Mission base-call exception and reproducible nested icon batch limitation. No new runtime admission or production interception.
