# Native font SDF reconstruction

Track C, extends live material effects without modifying Track A's font layout hooks.

## Native source
The reference offline executable's 0x4B6600 atlas constructor creates four 256x256 pages; the glyph writer at 0x4B6720..0x4B68A0 expands packed two-bit coverage to 0,85,170,255 in white ARGB texels. 0x4B7259..0x4B729D uses 20x20 cells and 1/256 UV scaling. The source archive is not required for runtime reconstruction: the game already decompresses glyphs. Preserve its character mapping, positions, metrics, shadow passes, clipping, and native atlas. The method cannot recover outlines or details lost in the original raster glyphs.

Four guarded native lock/unlock spans (0x4B68EB,0x4B6934,0x4B77CA,0x4B7CE1) observe the full CPU lock and successful native unlock; no extra source lock, GPU readback, or COM vtable modification. Retain up to eight page identities, invalidate only changed cells, release before device loss/reset. Reject unobserved/failed unlocks and unsupported source formats. The existing indexed UI-independent DrawPrimitiveUP owner at 0x71D582 handles eligible glyph quads; Track A's 0x4B73DA/0x4B75E5 font raw layout hooks are untouched.

## Implementation
20x20 cell -> 80x80 signed-distance tile. Marching squares at half coverage with asymptotic saddle decider, signed nearest-segment distance, four-source-texel range, 8-bit quantization. A 1024x1024 managed RGBA8 atlas preserves normalized UVs. Generate lazily, max 32 new tiles/frame, cache and dirty-cell updates. Shader uses clamped UVs and screen-space distance derivatives to reconstruct coverage. Preserve native diffuse RGB/alpha, blend, depth, alpha test and vertex data. Scoped shader, texture, sampler and constant restore; original draw once. Unsupported states, degenerate screen quads, nonwhite cells, faint-only glyphs, cross-cell/non-axis-aligned quads and unavailable shader/atlas fall back to native. Native depth-writing edge coverage may differ. No font file replacement, SDF font archive, shader dump or generic UI upscale.

`[Features] SDFFont=1` opts in at startup; default off. Dependency: shared graphics/render lifecycle. A first active glyph emits a bounded log message. Capture comparisons use native font rendering. Performance, actual coverage and visual quality require eventual combined Windows validation; not an intermediate test request.

## Local verification
26 local scripts passed, including ASan/UBSan (fatal errors enabled) on contour reconstruction, all 144 cells, clipping, pitched source lock, cache invalidation, 9 injected binding failures and balanced mock references. 2048 graphics policies, 2228 unique corrupted guard bytes rejected, 155 native spans and 143 unique graphics writes. Focused mapped capture build 143 writes, all graphics+resolution+render 150; focused x86 DLL linked, 26 imports normalized. This is not a full current integrated DLL build or Windows GPU verification; shader compilation occurs at runtime. No claim of genuine vector font recovery or universal glyph coverage. Main's combined suite must be rerun by integration owner.

## Superseding asset direction

The maintainer rejected the size-based bitmap fallback. The quad gate now accepts nondegenerate eligible glyphs at any size, including below native resolution. The original derivative shader remains, pending minification quality validation. Runtime contour reconstruction from native two-bit coverage is a fallback/prototype, not the intended primary source. See `evidence/sdf-bake-handoff.md` for the offline font extraction and baking contract. The existing SDF prototype was not included in main's integration commit 194ca62; this correction is on the source branch only, pending the prebaked renderer integration. Added small-quad regression cases; full font suite has not been rerun for this correction.

## Prebaked runtime successor

The bitmap-derived contour generator is no longer included in the proposed production path. See [SDF runtime pack](sdf-runtime-pack.md). The original prototype and tests remain in its historical source branch; current integration uses only outline-baked assets.
