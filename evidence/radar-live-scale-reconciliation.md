# Rounded widescreen and live radar scale reconciliation

Combines existing #42 (9ebc3330) and #45 (628ea435) with main 8d2aed60; preserves main's live UI scale transition policy rather than reverting to the earlier startup-only exact-preset correction. Main d5a2c1d5 adds only Option utility research/documentation, retained in the combined tree. All original source and evidence from both PRs retained with overlapping canonical tables reconciled.

The same slot-7 guarded native dirty rebuild publishes matrices after every successful rescale, including restoration to native 100% from any known previous scale. Already-correct values don't rebuild. An unrecognized projection, foreign camera or unknown dirty bits remains untouched. Both startup non-default scaling and live-testing preparation at 100% verify the additional native dependencies. Rounded 16:9 raster admission uses independent X/Y scales in the radar mask/frame/clear path; true non-16:9 aspect support is not enabled.

Validation on main 8d2aed60 plus reconciled code:
- 187272 ordered scale transitions across nine rasters, both map modes, all 51 x 51 scale pairs and four dirty states; 670626 total camera identity/publication/transition/guard assertions with ASan/UBSan. Emitted x86 adapter ABI PASS.
- 2097 radar geometry checks, 104713 large-map and 96452 small-map projection checks, 26010 cached scale transitions; 19 native setter/projection/table signatures. 453 live UI scale tests, 2393 command checks and related debug tests PASS.
- 6401 rounded raster pairs, settings contract 55 keys/933 choices; 19 additional UI/debug host suites PASS.
- Pinned PE full 65536 mixed plans, 1024 combined HighFPS plans, 1008 radar camera dependency byte mutations (504 startup at 75%, 504 live prepared at 100%) and rollback PASS. Default/all-feature patch manifests byte-identical to previous accepted manifests.
- Lean and complete Zig 0.15.2 ImGui x86 cross-builds PASS. Lean SHA256 7f45e5111b73f122b8d62eb49eebbe46bf1b9709a30d861109cbe725c9eb18fd; full SHA256 fa1711d7351e75e4591767fa44843ad04cf2ad7e6db645893d8ad9b974863f26, 1785344 bytes. Existing include-path warning only.
- Combined native verifier PASS: 194 anchors, 160 direct edges, 29 RTTI slots, 108 field notes, 439 prior coverage entries, 1885 RTTI candidates / 1168 types. Original executable only used locally.

Windows rendering and actual live slider behavior remain pending. Test small/full map while changing 100 -> 75 -> 50 -> 100 at 4K and rounded 1366x768, checking frame/compass/mask/markers and clipping. No additional DLL release, INI, font asset, patch sites or global camera/aspect changes. Use existing Track E integration.
