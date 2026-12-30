# Track C: precision-preserving scene texture family

Part of #3. Supersedes the initial A-only candidate in this PR. Native AOTI allocates four full-resolution textures and one half-resolution texture in a loop at 0x49B214, using global texture/surface pairs at 0xD51034 + 8*i. Static references in the native post-process code use all five pairs (e.g. 0x49BF04, 0x49C709, 0x49DC0F, 0x49E33B–0x49E37B). Upgrading only A leaves 8-bit intermediate quantization and creates a mixed-format chain.

The native allocation loop now runs unchanged. A guarded cdecl hook at 0x49B2D0 executes after all five textures have been created but before the resource consumer setup at 0x49B2E2. The original state setter at 0x71FE60 still executes once with both original arguments; EAX is discarded by the caller, stack cleanup remains ADD ESP,8. The former 0x49B24D write becomes a read-only guard. Existing scene bind and exit calls remain the two other graphics writes.

With HighPrecisionScene=1 and the shared final-device ready outside BeginScene:
1. Validate all native pairs' actual descriptions, owner device, level-zero surface identity, and dimensions; reject if any pair is current RT0. Original format must be A8R8G8B8.
2. Check actual adapter render-target blending/filtering and native depth compatibility.
3. Allocate five candidate A16B16G16R16 (36) textures and acquire their level-zero surfaces. Validate descriptions and ownership of every pair.
4. Publish all five pairs only after every check succeeds. Release exactly the original two game-owned references per pair. If any check fails, release candidates only and leave all original pointers unchanged. No extra references retained across reset.

UNORM16 retains the normalized SDR clamp and exact representability of all original 8-bit UNORM levels; no changes to native blend modes or clear values, shader math or UI. The alpha capability byte at 0xD5CFD8 is used by effect eligibility checks (0x49BA50, 0x49F149, 0x5CF5E1); leave the original value because all effects supported with 8 alpha bits are still supported. No claim of identical final pixels or native HDR. Driver support for all effect paths still requires Windows testing.

At 3840x2160, four full-size and one quarter-area UNORM16 target total approximately 269 MiB versus 134.5 MiB original (excluding metadata/padding). Transaction peak is approximately 403.4 MiB plus other native resources. Low-memory or missing native pair: entire family remains native. Physical presentation and depth/shadows remain native. No new proxy or shortcuts, no global resolution override, no colour treatment.

## Validation
Run python test_scene_precision.py --exe <PsuIlluminusOff.exe> from repository root. Host test: 28 transactions, 27 rejected without mutation, one five-pair commit, 65 allocation calls, balanced refs, under ASan/UBSan. Tested odd dimensions (1921x1081 -> 960x540). All 13 instruction spans match the supplied offline reference. Targeted x86 module compiled with clang-cl and objdump confirms cdecl native setter call at 0x71FE60 and caller cleanup; no CRT imports beyond shared logging symbols. Mapped framework suite extended to check all 13 guards; combined build and mapped suite not yet executed. Windows/GPU validation outstanding.

## Acceptance for Track E
Integrate the existing PR #9 rather than a new branch. Feature ID 12 unchanged, config default off. Set HighPrecisionScene=1 in the single test INI. Require the log family_allocated_5 requested=36 actual=36 hr=0 and subsequent bind target=36 scene_a=1 is_backbuffer=0, then exit is_backbuffer=1. family_unchanged is safe fallback, not successful promotion. Exercise native/overridden resolution, windowed/fullscreen, alt-tab/reset, UI and combat effects including DOF/glare. Compare against disabled native path. For reset or later reallocation, require renewed family success and bound formats. This only promotes the offscreen family: physical backbuffer precision and complete effect/presentation path validation are still open. If initialization runs while the scene is open, promotion intentionally skips; no forced fallback is counted as success.
