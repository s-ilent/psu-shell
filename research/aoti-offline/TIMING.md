# Native field timing and drawing boundary

Pinned AOTI offline SHA-256: `97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32`.
Addresses are preferred image VAs; function labels are analyst-assigned.

## Ordinary frame

The upper field frame routine 0x4774A0 begins the scene and prepares
targets, then calls the state callback selected from the state table at
0x4774D2. For field state, the callback 0x4699B0 executes:

| Call instruction | Native target | Role |
|---|---|---|
| 0x4699E2 | 0x5545A0 | Task update traversal, ECX=0xD61C48 |
| 0x469A05 | 0x554600 | Second task traversal, same owner |
| 0x469A2C | 0x4F3400 | First draw traversal |
| 0x469A31 | 0x4F3630 | Second draw traversal |
| 0x469A5D | 0x554080 | Conditional task cleanup |

The adjacent drawing calls have no explicit stack arguments and are
jointly gated by byte 0x96BE38 at 0x469A23. Their callees end with POP EDI
and RET (0x4F3627, 0x4F3703). 0x553CB0 dispatches draw groups through
list entries and indirect callbacks, so a draw traversal is not proof
that all callbacks are pure. The first traversal includes LOD groups
11 and 20; the existing snapshot at group 11 and seal at group 21
identify ordinary queue state. Mutable record fields +0x22/+0x23 and
+0x42 are the verified native animation/pass mutations.

The field callback returns to 0x4774D8. At 0x4774DF, the upper routine
calls maintenance 0x4775D0 with stack argument zero, caller cleanup.
0x477628 reads global 0x9A3824, increments EAX at 0x477633, and writes
it back at 0x477634. Post-processing, Present and native pacing follow
at 0x4774E7/EC/F1. Thus the ordinary drawing boundary sees the entry
tick, while post-draw replay sees entry tick plus one. This distinction
was checked statically against the original PE, not inferred from
render cadence.

## Camera submission is not pure

0x489B50 takes the camera in ESI. At 0x489B57 it calls 0x72FFF0
with camera+0x10, copying the view matrix to global 0xA5DF70.
0x489B5F calls 0x7304B0, which rebuilds view-dependent records using
that global and the block near 0xD6D198 (count at 0xD6D134).
0x489B7A passes camera+0x90 and zero to 0x7211D0; this copies the
projection into global matrices and issues a device vtable call.
Other calls establish near/far and viewport data. These operations
are stateful, not a pure camera-object copy. Before extending
ordinary fractional camera sampling, identify nested shadow/scene/UI
projection owners and preservation of dependent lighting/culling
state. Do not infer that the replay restoration path is safe across
ordinary update and cleanup callbacks.

## Mod boundary

Ordinary phase is a scoped visual-data policy, separate from replay
lifecycle. The first implementation borrows private LOD matrix arrays
only in draw A; it never replaces authoritative animation clocks or
queue contents. Slot zero at 90/144/165 Hz may be nonzero, whereas
integral multiples of 60 have zero ordinary phase. Existing extra
draw slots and shared pacing owner are unchanged. Runtime coverage
and scanout pacing still require Windows testing.

## View ownership and ordinary camera scope

Native draw A optionally calls shadow preparation at 0x4F342A, executes
group 2, and calls the shadow composite at 0x4F3439. That path can
select a camera through 0x5D102B -> 0x489320 -> 0x489B50. Group 4 is
unconditional at 0x4F3443, after the conditional shadow path. Draw A
returns with POP EDI / RET at 0x4F3627/28, before draw B.

0x72FFF0 is the shared view setter: it copies 64 bytes via 0x71BB20 to
0xA5DF70. It is also called by the default camera path (0x489C08) and
the light/view setup at 0x4F233D. 0x7211D0 copies the projection to
0xA5DE70 and 0xA5E900, sends D3D transform 3, sets projection mode
0xD6E138 and tail-calls 0x721650 for derived clipping planes.
0x7218C0 stores the camera near/far values; 0x721840 stores viewport
parameters and also updates clipping planes. The ordinary camera path
must not replace projection or viewport state just to change the view.

0x7304B0 traverses eight 0xC8-byte records, with first cursor 0xD6D198
and exclusive end 0xD6D7D8. The enabled/type fields are cursor-0x34 and
-0x30; the active count at 0xD6D134 is rebuilt. The derived light
position/direction are cursor+0x60/+0x6C. Light state is submitted to
the native device (0xD6D9E0, assigned at 0x7213EB) through vtable +0xCC;
disabled entries use 0x720140. Native camera submit also marks
byte +0x42 of the renderer object pointed to by 0xD5D9E0, if present.

The candidate ordinary camera scope begins once at group 4, only
with matching native view/projection, valid camera and device
identity, consecutive camera samples and a positive ordinary phase.
It temporarily substitutes view/inverse/direction object fields and
the global view; it calls the verified light refresh and marks the
existing renderer dirty byte. It never calls the full camera submit
or changes projection, viewport, native light source records, ticks
or task scheduling. Normal cleanup happens at draw A return. Entry
adapters at the native view/projection setters end the scope before
another owner runs, including pointer loads. Group boundaries also
check camera and projection identity; no rearming on the same tick.
The original camera table entry, not the currently selected index,
identifies storage to restore after a selection change. Restoration
is span-atomic, never overwrites a foreign global view, and latches
failure if identity or ownership cannot be established. Lighting is
recomputed from the current native light sources instead of copying
back stale light records.

This is a bounded candidate: group 2 and draw B are intentionally
unmodified. A later owner can interrupt the scope, and native pixels
already drawn cannot be retracted. Culling, shadow/composite
alignment and actual device light submission require Windows
acceptance; not all indirect renderer paths are statically resolved.
