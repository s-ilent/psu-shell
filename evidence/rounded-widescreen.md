# Rounded widescreen admission

> Historical implementation receipt: rounded widescreen override admission. The current landscape/reference-axis domain and physical-raster UI policy are documented in the [display contract](../FRAMEWORK.md#resolution-slot-versus-feature-eligibility).

Base 2fd799bcc5ec6d248da67330477ce90fa1dc7113. Shared core/display_domain.h accepts a physical raster with |9*w-16*h| <= 8 after bounds checks (nearest integer height, inclusive tie). Configuration remains 1280x720–7680x4320 or zero pair. Existing above-720p UI gate stays above both reference dimensions. Settings editor and parser share the predicate. Existing startup resolution override uses slot 5; no new writes or sites. Example Width=1366 Height=768, select native slot 5 after startup; restart required. 1360x768 and true non-16:9 modes remain outside this scope. This intentionally preserves the existing near-uniform two-axis scaling rather than introduce a new arbitrary-aspect policy.

Radar frame/mask/clear extents use X and Y pixel scales separately, while scoped normalized camera presets and physical projection remain unchanged. World markers and combat retain their vertical scalar. Exact 16:9 behavior preserved. No font asset changes.

## Validation (local)

- 26 selected host suites pass. Settings contract: 6401 rounded pairs and adjacent invalid heights, 55 keys, 933 options, 401 exact pairs. Radar 2097 checks; 19 native spans, 104713 large-map and 96452 small-map projection checks; 198312 map icon checks; 5520 deferred subtitle checks.
- Pinned original PE mapped installer: 65536 combined configurations, 1024 high-FPS plans, all guards/rollback, three rounded slot-5 writes at 50/75/100 percent, mismatched aspect refusal without writes. Default 379 and all-feature 396 claim manifests byte-identical.
- Lean and ImGui x86 builds pass. ImGui DLL 1778176 bytes, SHA-256 fe88a1681f4ac09d63b9c36078155dbd17f5c871da31dfcf1e732c5bf620265c. Existing include warning only. Settings GUI and console cross-build pass with exact schema resources; GUI SHA-256 56b9981a2dd1ffd6a3348e783a16707b60fceabda04c50842d833df741adf5c0.
- All 30 changed source/test/config blobs compared with tested local versions. Original native findings in research/aoti-offline/ASPECT.md. Windows gameplay, actual display enumeration, rounded-resolution visual acceptance and genuine wider-aspect projection remain unverified. Integrate via Track E, no separate DLL or INI package.
