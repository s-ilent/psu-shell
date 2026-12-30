# YPD effect system — shared native reference

Scope: original AOTI offline PsuIlluminusOff.exe, SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Preferred-image VAs; byte offsets. This is the shared entry point for all tracks, not a particle-lighting implementation specification. Do not transpose to other builds.

## Existing research — consult before starting another YPD investigation

| Source | Established scope |
|---|---|
| [Track B historical ledger](../../docs/agents/track-b/HISTORY.md), sections "Particle draw provenance" and "Particle clock receipt correction" | Native effect clock, attachment and draw dispatch ABI, same-tick provenance, ordinary/replay distinction and transient vertex channels. |
| [Velocity, depth of field and particle lighting](../../docs/research/particle-lighting-and-velocity.md), especially pass 14 | Persistent particle array, readiness, matrix and update/draw separation; historical findings outside revalidated subset explicitly provisional. |
| [Particle lighting PR #205](https://github.com/s-ilent/psu-shell-dev/pull/205), sprints 15–18 | Packed/list storage, renderer families, color and additive/subtractive modes, texture resolution, draft collector/receiver. The implementation and gameplay remain unaccepted. |
| [Xbox 360 screen-effect research PR #208](https://github.com/s-ilent/psu-shell-dev/pull/208) | Separate 2006 console executable: authored YPD parameter effects and post-processing; not the same address space or necessarily the same runtime semantics. |
| [Native field timing](TIMING.md), [replay passes](HIGHFPS-REPLAY-PASSES.md) | Global scheduling and replay ownership; particle update is not a render-only pass. |

## Shared object and callback map

RTTI directly identifies TYPDSystem vtable 0x008AE04C (COL 0x00913924, type descriptor 0x009A8B8C), TYPDItemTask 0x008AD964, TYPDDrawPrimitive3DPCT 0x008AD950. Atlas 0x00863CEC and examined concrete implementation 0x00863CB4 are constructor/vtable anchors, **not RTTI-recovered class names**. Unknown slots are not assigned names merely because they are adjacent.

- TYPDItemTask update slot +0x08 = 0x004A4AA0, preparation +0x0C = 0x004A4EC0, draw +0x10 = 0x004A4F10. Direct update call 0x004A4BDE -> 0x007C9D50; ECX effect, EBP emitter at caller, one stack argument, RET 4. Clock at effect+0x104 advances by pending +0xF8 at 0x007C9D87, may clamp, and pending is cleared at 0x007CA2C6. A zero pending value during rendering does not imply no update. Track B already owns the pre/post observation.
- 0x004A4F10 dispatches six calls to 0x007CA350 (thiscall, RET 8; ECX effect, attachment and pass stack arguments; ESI emitter, EDI optional attachment in ordinary caller). 0x007CA35C -> 0x007CA2F0 recursively tests attachment eligibility. Nested route 0x004A4FE3 obtains effect through emitter+0x54 rather than direct emitter+0x20. The attachment argument is not a matrix.
- Effect+0x108 concrete implementation, +0x10C runtime state. Native virtual update +0x14 and draw +0x18 receive temporary six-word callback context: effect, attachment (zero for update), runtime, effect first word, pending increment, effect+0xFC. Do not retain the stack context.
- Examined concrete update 0x007C6380 and draw 0x007C95D0; generator 0x007C77A0 populates transient vertex buffers during rendering, not a complete post-update vertex snapshot. Runtime+4 active count, +8 packed array, +0x10 optional parallel 64-byte matrices. Descriptor+0x2C bit 0x40 chooses linked traversal via runtime+0x0C / record+0x90; do not interpret it as the packed array. Packed stride 0x110; expiry compacts array and corresponding matrices. Ordinals/addresses are not permanent identity.
- Record+0x50 position, +0x68 scale, +0x74 displacement (not velocity), +0x88 signed readiness >=2 for examined draw. First four float components A,R,G,B in uniform-color path, not RGBA. Five color groups exist, not all used by every primitive. World-space position, full/half extent and complete color modulation remain family-dependent; see pass 14 and PR #205.
- Factory anchor 0x004AECE0: type pairs 0–1 2DPC (12-byte vertices), 2–3 2DPCT (20), 4–5 3DPC (16), 6–7 3DPCT (24). 3DPCT setup 0x004A3B40, submission 0x004A3A00 -> native immediate renderer 0x0071DD40. Distinguish actual geometry layout and full blend equation; mode 2 additive candidate, mode 3 reverse-subtractive. Preserve intentional darkening effects.
- These lifecycle/storage findings are inherited from the linked Track B and C evidence; this PR's fresh verifier specifically covers texture ownership and the three RTTI identities, not all historical particle offsets and timing assumptions.

## TYPDSystem resource/texture contract (freshly rechecked)

The five slots below form one shared resource interface, not separate implementations for particle lights or high-FPS animation. Labels are researcher-assigned. See [slot table](ypd-texture-slots.tsv), [field table](ypd-texture-fields.tsv), [direct call table](ypd-texture-calls.tsv), [verifier](verify_ypd_texture.py).

| Slot | Function | Stack cleanup | Observed semantics |
|---|---|---|---|
| +0x5C | 0x004AEB20 | RET 8 | Allocate eight-byte texture handle from resource context and name; match name in 20-byte records, return null on missing list/name or allocation failure. |
| +0x60 | 0x004A9BC0 | RET 4 | Release handle through registered allocator free callback 0x00A78054, if present. |
| +0x64 | 0x004AEC00 | RET 16 | Handle, float pixel X, float pixel Y, output float2. Computes ((x+0.5)/width,(y+0.5)/height). Default output zero on invalid/missing record or zero dimension. |
| +0x68 | 0x004AEC80 | RET 12 | Handle, width output, height output; reads 16-bit dimensions. Do not infer initialized outputs on invalid handle. |
| +0x6C | 0x004AECC0 | RET 4 | Handle; select list/index via cdecl 0x0071CB40. Does not itself directly call D3D SetTexture. |

ECX is the interface instance at virtual invocation; these particular implementations primarily use stack arguments. Lookup 0x004AEB52 reads first argument+4, then that object's +0x0C texture-list and +0x14 name-list. Name-list +0 count/+4 entries; 20-byte records with name pointer at +4. Comparison is bytewise; allocation failure and missing name release/return null. Handle +0 list, +4 index; list +0 count, +4 array; 96-byte records, dimensions u16 +0x1C/+0x1E and D3D texture pointer +0x20. The record binding path 0x0071EC14 onward selects the record and 0x0071EBD8 onward passes texture pointer to 0x00720060. Distinguish native selected list/record from actual bound D3D state.

Atlas constructor 0x007CB790 sets vtable 0x00863CEC at 0x007CB7CF, interface +8, authored descriptor +0x10, range array +0x14 (descriptor+0x0C). Calls slot +0x5C at 0x007CB809 and stores handle +0x0C; slot +0x68 at 0x007CB821 returns dimensions. Cache index +0x18 initialized -1. Slot +0x64 called at 0x007CB833. UV bias at 0x009099A0 is exactly 0.5f; do not add another half texel to native evaluated coordinates. Per-cell UV entry array +0x24 (40 bytes per entry, separate from 16-byte authored ranges) is allocated by constructor; 0x007CC0CD indexes it. Evaluator 0x007CBF90 may mutate cached index; do not call it from a read-only collector. Destructor 0x007CBB40 frees UV array, calls +0x60 at 0x007CBB8F for handle, and destroys base subobject. No ownership transfer of D3D texture to callers; native record/COM pointers must not be cached as stable resource IDs.

## Coordination and outstanding boundaries

Use this page for common semantics, with feature-specific experiments in the owning track's notes. B owns native timing/replay observation; C consumes effect data through shared owners and preserves original blending; E reconciles build/lifecycle; F independently checks other profiles. Screen-effect parameters and particle simulation can both be YPD without sharing renderer/layout. Do not equate native authoring records with disk format or Xbox 360 equivalents without additional evidence.

No gameplay or full plugin test in this documentation PR. Rechecked supplied offline fingerprint, RTTI identities, five slots, UV bias and 12 instruction ranges via read-only verifier. No new native hooks or runtime code. Pending: coordinate-space and atlas-cell pre-draw validation, actual texture lifetime/asset identity, resource formats and other YPD families, cross-profile parity. Any new findings should extend this common reference rather than add another isolated YPD discovery report.

Reproduce: python research/aoti-offline/verify_ypd_texture.py /path/to/PsuIlluminusOff.exe

## Authored event and atlas corpus

[Original asset validation](../compatibility/ORIGINAL-ASSET-CORPUS.md#verified-event-lookup-and-nested-resource-association) now establishes all 49 named event-table rows against their nested AFS/NMLL YPD members, all 1667 cue selector/link domains and 462 atlas descriptor/texture dimension associations. See the [14 authored DoF controls](../compatibility/ORIGINAL-ASSET-CORPUS.md#authored-ypd-depth-of-field-and-lens-flare-controls) and the explicit zero-grid exception in the same corpus. The subsequent [cue graph and resource dependency check](../compatibility/ORIGINAL-ASSET-CORPUS.md#cue-graph-and-resource-dependency-closure) establishes 172 rooted binary trees under zero-as-null, all 1260 second-collection records referenced, 579 local model references and all 89 type -2 local associations. Type -6 ADX control selects the first string table rather than the second. The stored cue integers, native update time, runtime resource lookup precedence and actual activation remain distinct. No change to native resource ownership or feature policy.
