# Native radar camera ownership and cached projection

Pinned PsuIlluminusOff.exe SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Analyst labels, static disassembly, not a gameplay observation.

## Registration and cache ownership

0x5D49A0 takes EDI radar state, returns EAX state, RET. Initializes mode byte +0x40=0 and position vectors +0x20/+0x2C. 0x5D49C1 sets ESI=7 and 0x5D49D7 calls 0x488470 to allocate a TCamera. Returned wrapper is stored at state +0x00. 0x488470 allocates 16 bytes and calls 0x4884E0 (EBX wrapper, ECX slot). That constructor writes TCamera vtable 0x8ACB94, allocates 0x140-byte TCameraCore (vtable 0x8ACB9C, initialized by 0x489A60), sets wrapper +4 core, +8 next, +C slot and pushes it into the slot list 0xD50F30[slot] at 0x48855E. Slot 7 head = 0xD50F4C. Both RTTI names and destructor slots verified. The state-owned wrapper is not necessarily the current slot head: nested registrations can shadow it.

0x489AE0 accepts EBX=core, plain RET, no stack arguments. It tests +0x130 bit 0 and calls 0x4896D0 at 0x489B05 (EAX=parameters +E8, ESI/EDI outputs +DC/+D0, two stack matrix pointers +10/+50, caller cleanup). These are cached view and inverse view matrices. Bit 1 calls 0x489720 at 0x489B37 (ESI=normalized transform +120, EDI=parameter block +E8, three stack pointers +90/+118/+11C, caller cleanup). Projection is cached at +90; rebuild clears the entire dirty word at 0x489B40. ESI and EDI saved/restored, EBX retained; the injection adapter preserves its caller EBX around the native receiver ABI. 0x488670 iterates all ten slot lists, following +8 and calling 0x489AE0 on each nonnull core. 0x489E90 calls that global refresh before submitting the selected camera. Other native callers also use the dirty rebuild directly.

## Marker consumption and sequencing

0x5D45C7 calls 0x5D4B80 (one stack argument, RET 4) before tail JMP 0x5D5450. The native update may change small/large camera preset at 0x5D50B1/0x5D50BA and view parameters; setters mark dirty bits, not the matrix itself. In the marker function, 0x5D54AF sets EAX=7 and 0x5D54BB calls 0x489040 (EAX slot, ECX destination, RET), which copies the slot-head core +10 cached view matrix (or native fallback). At 0x5D55BC the marker reads slot 7 head, follows +4 and uses +90 cached projection as an argument of 0x489350 at 0x5D560D. Neither access rebuilds the cache. Deferring a freshly modified normalized projection to the global scheduler leaves a stale-matrix window. This is a statically established ordering hazard; the exact visual symptoms and frame at which native scheduler executes remain to be verified on Windows.

The scoped mod invokes the original dirty rebuild only after successful fresh-preset correction at the existing 0x5D45C7 owner, only if state-owned wrapper is also the active slot-7 head with expected wrapper/core identities, index 7, and known dirty bits. It never modifies a scene-camera slot, global mode, or previously corrected projection. See evidence/radar-camera-cache.md.

## Aspect and native preset data

The radar constructor explicitly overrides its perspective aspect at core +F0 (0x5D4A17): config +644 enabled => bits 0x3FAAAAAA (approximately 4/3), otherwise 1.0. This is NOT a query of physical display aspect. 0x489720 calls 0x71F620 (two stack arguments) at 0x489750, which reads projection parameters and calls 0x71BAF0; that routine converts native angular units to radians and calls import thunk 0x73F118 at 0x71BB12. IAT 0x85346C resolves to D3DXMatrixPerspectiveFovRH. Then the original builder postmultiplies by the existing normalized scale/translation (Y negated in matrix construction). Translation data for modes 23..28 at 0x88F89C (small), 0x88F8CC (large), scale data at 0x88F8FC.

| Mode | Small translation x/y | Large translation x/y | Scale x/y |
|---|---|---|---|
| 23 | .65 / -.5833333 | 0 / -.2583333 | 1 / 1 |
| 24 | .72 / -.6666667 | -.2 / -.4066667 | .8 / .8 |
| 25 | .78125 / -.7395833 | -.375 / -.5364583 | .625 / .625 |
| 26 | .825 / -.7916667 | -.5 / -.6291667 | .5 / .5 |
| 27 | .825 / -.8046875 | -.5 / -.65234375 | .5 / .46875 |
| 28 | .75 / -.6722222 | -.425 / -.4555556 | .5 / .6666667 |

For perspective aspect A, the ratio of physical-pixel X and Y magnitudes for equal camera-space transverse displacements at the same depth is (W/H)*(scaleX/scaleY)/A. Mode 28 on 16:9 with safe-area aspect near 4/3 yields approximately 1. Reusing it unchanged at 3440x1440 yields approximately 1.344, not a square map. For a future uniform UI scale S relative to 1280x720, one candidate is scaleX = .5*S*1280/W, scaleY = (2/3)*S*720/H, and translation from the verified physical mask anchor/center. This is a derivation, NOT implemented widescreen policy: need parent UI anchors, clear/mask and marker parity and actual native camera lifetime testing. No-safe-area aspect 1 needs its own validation. Non-radar mode consumers and scene perspective remain separate.

Reproduce native call/slot/data verification with research/aoti-offline/verify_map.py on the pinned PE. New 16 named anchors, 17 direct calls, two RTTI slots and ten field notes are included in the canonical tables.

## Native mode transition with unchanged UI scale

Follow-up to frame-owner validation: 5D50A0..5D50BE dispatches the original small/large setter whenever native mode byte +40 changes, independently of UI scale. Those setters publish the mode-28 parameters and set dirty bit 2, without refreshing the matrix. The original 489AE0 rebuild tests bit 1 for view and bit 2 for projection, then clears the dirty word. The existing marker tail can therefore see a stale projection even when the parameters already equal the requested scale (particularly 100%). Under the existing optional hook, publish a recognized projection when either the scale changes or native bit 2 is pending; leave unchanged view-only dirty state to the original scheduler. The ordinary update at 5D5166..5D5177 or 5D518E..5D51A1 sets view bit 1, so unconditional refresh would add work to regular frames. This change does not resolve or claim an observed native view-cache ordering defect. All existing slot, frame, flags, safe-area, mode, domain and preset guards remain. No new patch sites or activation condition.
