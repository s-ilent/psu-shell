# HighFPS native replay pass dependencies

Reference: supplied AOTI offline executable SHA-256 `97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32`. The read-only [verifier](verify_replay_passes.py) reproduces [all 56 statically present ordered bucket call sites](replay-groups.tsv), six body hashes, seven direct-call and thirteen COM-call receipts. This is static topology, not draw counts or Windows timing. No new native patch site.

## Replay transaction

`b_replay_one` uses the existing native Begin, target setup (49B440), camera submission, Draw A (4F3400), Draw B (4F3630), reset, shared scene-post owner and Present. It restores the native camera, verifies LOD/font lifecycle, Present count, tick and device generation. Draw A has 35 static bucket calls (conditional edges included), Draw B 21. EDI contains the bucket number on entry to 553CB0, with no explicit stack argument. Native dispatcher compares signed EDI against 64 and resets global 96D1C0 to FFFF on exit; below 64 it follows the linked list headed at [D5DF38][EDI*8]. Each node +08 is next, +0C owner, +10 callback; bucket +06 and owner +08 flags determine eligibility (null owner instead passes zero). Call at 553CEA pushes the single cdecl argument, caller pops four bytes. These callbacks cannot be inferred pure from their bucket number.

## Shadow pass (bucket 2)

The three adjacent calls at 4F342A, 4F3434, 4F3439 are one conditional sequence after native readiness predicate 5D05D0 and the bucket-2 list's +14 count test, before unconditional group 4. Setup 5D08B0 invokes 5D0630 (light direction candidate) and 5D0740; saves current camera index to shadow owner [D5E8EC]+34 and obtains current D3D depth/target into owner +84/+80. D3D9 device is [A6C760]. Setup uses GetDepthStencilSurface (+A0), SetDepthStencilSurface (+9C), GetRenderTarget (+98), SetRenderTarget (+94), SetViewport (+BC), Clear (+AC). The viewport is 1024x1024 and Clear flags 3 clear colour and depth. Epilogue 5D0A30 includes DrawPrimitiveUP (+14C), restores viewport, render target and depth surface, releases borrowed COM references, calls 489320 (camera restoration), 5540C0 and 5D24F0. See [shadow-filter receipts](SHADOW-FILTER.md) for receiver binding and border geometry.

Therefore merely skipping 553CB0 when EDI=2 is incorrect: the setup has already cleared the shadow attachments, and the finish has device and camera state obligations. Skipping all three calls is also unproved: receiver publication, border, restored device state, generation, shadow texture content and all caster input identities must remain correct. Current fractional model prediction keys include render group and can change casters; predicted camera can change projection. No frozen shadow-map reuse is admitted by this evidence.

## Other passes

| Native buckets | Reuse requirement |
| --- | --- |
| 4 | Preserve unconditional ordinary camera lease boundary and native shadow receiver setup. |
| 5, 12, 13 | Opaque world/model geometry, including changed camera/palette/UV; must not reuse stale depth or normals. |
| 11, 21 | LOD queue rearm/finish observer boundaries; preserve even when a bucket has no callbacks. |
| 14 and later | Material/transparent ordering and graphics opaque boundary depend on current presentation; not proven independently reusable. |
| 39, 40 | Native post processing; current scene texture and authored glare/velocity inputs may differ. |
| 57–59 | UI/font/CSD; current UI raster and queue consumption must be preserved. |

The graphics architecture is defined in [Track C renderer design](../../graphics/research/RENDERER-DESIGN.md). Current E34 graphics code resets depth/normal, AO packet and pending resource state at each successful RENDER_BEGIN. Reusing previous presentation AO or completed scene colour would risk stale camera and moving-geometry results. Coordinate any future pass reduction with C; preserve its ambient-only forward material objective, rather than extending the transitional scene-colour replay.

## Implementation boundary and next evidence

This pass retains the complete native sequence. Safe immediate reductions are the unarmed dispatcher observer bypass and the existing masked word comparison for LOD actor records. Neither skips an original native group or D3D operation. To authorize shadow reuse, first establish a render-only state transaction and prove exact caster inputs (including shader, matrix, alpha and texture resource version), light/camera projection, attachments and receiver binding across replay, with native and graphics-generation invalidation. If a relevant input differs, render the original shadow pass. A runtime capture or GPU event timing comparison is required before claiming useful reuse or choosing a policy. No Windows execution or GPU timings in this audit.
