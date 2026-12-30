# E45 — Live scene-camera FOV

Base E44 `6fae307acaf9ae3c263d8999ddced69b2b3888f9`. Tested code commit `f217dc78b7cdc1d9408f60cdf6ef0c629e9c3cfe`, tree `879635225b288745d85b805e4e3b342f2d30302f`. Integrates #154 at 970dc13e; all 22 locally materialized source/test/config/claim paths match the topic except modules/scene_camera.inc, reconciled to preserve E44 formatting (exact tested blob 3ed2b87c7c6420a81a3c3ba43d02129ee826f7a8). The three additional topic paths are evidence-only documents carried by exact blob. No new hosted workflow runs; applied checked connector deltas locally against E43/E44, compared exact changed Git hashes.

## Behavior

Prepared offline Testing page FOV 75–150%, 100% reset. One new checked manager refresh CALL, preserves HighFPS publication owner; atomic bounded native camera-list validation, game/render thread and generation/focus/capture guards, replay history invalidation. No live executable or INI writes, no new settings, no broadened executable admission. Native startup preference remains FOVPercent. Existing DebugOverlay=1 and LiveGraphicsTesting=1 prepare the test feature; neutral stock camera behavior stays native. E44 AF/SDF/spatial changes retained. No changes from #163 or #153/#178 yet.

## Local validation

- Actual mapped AOTI offline full framework: 65,536 mixed configurations, 1,152 HighFPS plans, 64 combined camera plans, 12,288 profile request pairs; prepared FOV with/without B and UI, neutral/nonneutral parity, lean opt-out, rollback and late signature failures pass. Default/all claim manifests remain byte-identical to E44: 80c66b74ac0d77d3b1bc67e1e13b7e94a6c3bfbe99ad0847512bbebb572a992b / 37a469ea73ee83d11ec62d3f0fa7c4d850f6be2152fe5402dca57e6762152651. Optional scene-camera manifest gains one claim; conflict check passes.
- Native scene preflight GCC/Clang: baseline 59 spans, 3 writes, 1,530 preflight +1,530 commit-time corruptions and 9 rollback failures each; new 4-write prepared route, 97 additional preflight +97 late mutations and 12 rollback failures each. B publication ownership split verified.
- Clang ASan/UBSan 9,879 native-list/dirty-plan cases and owner fixture pass. Debug command bridge 6,586,368 FOV validity cases, 453 UI-scale cases, 2,393 prior command cases and 1,000 held-click/focus cycles pass. Actual ImGui panel fixture 1,512 frames and 66 mouse interactions pass.
- Fresh lean, normal and developer ImGui x86 proxies, GUI and console Settings x86 builds pass; exact 46,980-byte schema, normal proxy single export and relocation/actual panel checks. Strict local hygiene passes. Existing Microsoft include-search warning remains. No Windows gameplay/visual acceptance or native-rate claim.

## Package

`psu-shell-e45-combined.zip` 3,086,579 bytes SHA256 `00d11da0925905b7389dd88c62b6cd8a7ac152223151399ccbb1a4d429af59da`.
Normal proxy SHA256 `6bf10f00cbb229f343b0b2c2a4a565b772dbfbc5d6a8a6dea462e52bf32d4973`; developer not shipped `006f38de2bc579a945aec27a44f09b91ca4a156a9b23b1911f58789831ba6783`; GUI Settings `43f9f8f15e5ea45cdfedaaa989cf805034561cf4cf34daa32d0a82b4e5ffcf31`. Exact pinned SDL3 runtime/license, Settings package identity and eight-member ZIP/CRC checks pass. Single INI updated only in FOV explanatory comments. No extra backend or executable.

Next prioritize #163 and #153/#178, then native-rate safety and remaining functional integration.
