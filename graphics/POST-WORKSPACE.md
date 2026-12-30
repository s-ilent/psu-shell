# Track C: transient post-processing workspace

The Sprint 1 integration candidate shares exact-size, exact-format colour render-target pairs between DoF, environmental bloom, display grading and optional optical bloom. Native scene attachments and the INTZ depth snapshot remain independently owned.

## Contract

Call `pw_begin(device, PW_DOF/PW_GLARE/...)` before acquisition. Each pair is borrowed, distinct from every other active lease, and has undefined contents. No native game targets, depth, MSAA or feedback. Do not release borrowed COM references or retain them after `pw_end`. Different owners may overlap but may not alias physical pairs. Release after native bindings/state restoration, or on allocation failure before any state change. Failed restoration quarantines the workspace until device retirement/reset. Render thread only.

The graphics lifecycle calls `pw_free` in `gp_release`; shader initialization must not free the workspace. Cache capacity is 32 pairs; evict least-recent-frame idle pairs when full and trim entries unused for 120 frames after successful effects. This is a slot bound, not a byte budget. Counters `pw_allocations`, `pw_reuses`, `pw_evictions`, `pw_failures` are available for diagnostics.

## Ordering and reuse

DoF and bloom are independently dispatched; bloom follows DoF at the pre-UI boundary, not inside DoF. The optional authored-glow snapshot holds a distinct lease from native emitter capture through bloom consumption or the next frame. Only matching idle pairs may be reused: signed FP16 enhanced DoF and optical scratch can match, while UNORM legacy bloom cannot alias FP16. Actual savings depend on dimensions, lifetimes and capabilities.

Live mock and native build validation remain required. Next: instrument peak live/cached bytes, measure per-stage timings, then implement a byte budget and lifetime-aware intra-effect reuse. Atlas packing is deferred pending measured benefit.

## Sprint 2 diagnostics

The workspace now accounts for estimated logical colour texture KiB (RGBA8=4 bytes/pixel; RGBA16 UNORM/FP16=8 bytes/pixel). The receipt exposes current and peak cached/live sizes, excluding depth, native and MSAA targets and driver alignment/metadata. Failed restoration preserves active reservations and prohibits new acquisitions until lifecycle retirement, including subsequent successful-looking scope ends. No new byte budget or lifetime allocator is introduced in this sprint.

## Sprint 3: lifetime allocation

`post_lifetime.h` builds conservative whole-logical-resource intervals from the actual pass graph, including repeated writes and in-place blend preservation. Equal-size/equal-format allocations can alias only when the previous last use is strictly before the next first use. All physical pairs are acquired before native state changes and held through successful restoration (or quarantine). No mid-pass COM churn, atlas, format conversion, shader arithmetic or new passes. DoF reduces its half-resolution preparation before the horizontal convolution, allowing both vertical outputs to reuse their dead preparation surfaces. At 3840x2160, HQ multiscale DoF reserves 10 rather than 12 colour textures: 101250 rather than 121500 logical KiB (16.7% reduction), excluding INTZ and any active authored glow. One-harmonic uses 6 rather than 8. Legacy/optical graphs use the same planner; normal pyramid dimensions still require distinct physical pairs where their lifetimes overlap. Repeated writes are deliberately conservative; no per-version aliasing claim.

A provisional 192 MiB soft retained-cache budget is enforced at scene end via idle-only oldest-first eviction (larger allocation breaks age ties). It does not cap active working set or driver VRAM. Age and slot caps remain. The receipt includes graph logical/reserved KiB and budget eviction counters. Assess churn and adjust the budget against actual runtime receipts before shipping. No measured GPU speedup is claimed.

Host graph and allocator validation: see the Sprint 3 receipt in POST-PROCESSING-INTEGRATION.md. The retained-cache cap is a policy choice, not a hardware limit; an 8K or unusually large combined working set can exceed it and incur reallocation next scene. Review actual churn before choosing a shipping policy. The baseline comparison is against Sprint 2's one physical allocation per logical resource, not the original Xbox renderer.

PR #239 preview reconciliation: the product optical graph remains lifetime planned. A requested final bloom or shaped level extends the chosen logical interval through a synthetic read, and its physical lease persists until the synchronous debug overlay returns (or next scene/reset). The same-frame glow lease is held only for a requested raw glow preview; no retained pointer after release. No extra preview copies; ordinary frames retain the original lifetime mapping. Preview retention may temporarily increase live bytes or limit cross-effect reuse.
