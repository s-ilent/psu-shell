# Cached status-window text origin and ownership

Archive recovery pass 28 (2026-12-16). Recovered missing CSD consumer analysis from the [historical cached status glyphs branch](https://github.com/s-ilent/psu-shell-dev/blob/3117874ccdd74b648ad4a480faf421aa3767be2e/research/aoti-offline/CSD-TIMING.md), source blob 97e11c5ccbc0acb8873369b237f620c5da4f8bde. Existing main CSD document supersedes the branch's earlier clock and private-channel discussion. Only the unique status-text finding is restored, with separate verification below. This is not an instruction to activate the historical private text replay candidate.

## Cached status text consumer stack identity

5B3CC0's shared update saves EDI=owner, calls the CSD project at 5B3D77, queries origin at 5B3DBB -> 785690, then stores the returned float words at owner+CC/+D0 (5B3DD4/DA). The status item/equipment vtables 8BDCFC/8BDB54 share this update. In 5B47E0, ESI remains owner and the local origin is copied from ESI+CC/D0 before the three direct 5672A0 calls at 5B4816/484E/489B. 5672A0 subtracts 48h and pushes ESI then EDI: the saved ESI is at wrapper return slot-4Ch. In 5B55A0, the original owner argument is loaded into EBP after pushing EBP; ESI/EDI are then saved. The three direct calls at 5B55CB/5689/56AE have the owner argument at wrapper return slot+14h. The first reads EBP+CC/D0, later calls increment the same Y and the third reloads X from EBP+CC. This proves the source of the six text origins and the owner stack word; nested helper calls (including 5AF230) are not classified by this subset. The existing direct glyph wrapper decoder supplies the return slot; require the exact six returns and native enqueue site 4B874E. The live bridge checks owner alignment/readability, vtable/project, unique getter receipt, cached words, frame/root/device/tick and glyph pool snapshot; rejects duplicate owner receipts, stale values, unsupported transforms and mismatched producer. Private quad generation remains observation-only, at unscaled cached routes only. No native queue writes. Eight dependency spans/332 bytes and six direct call targets checked against pinned executable; no additional patch sites.

## Fresh static follow-up

The original offline reference was available locally, SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Both recorded vtables 8BDCFC and 8BDB54 have the shared 5B3CC0 update at +4 (slot 1). Re-decoded seven exact relative calls: the six direct text wrappers and 5B3DBB -> 785690. All match. Reviewed disassembly for cache stores, owner access, origin arithmetic and wrapper prologue. 5B3D77 -> 493660 also confirmed in disassembly. The update can exit before the project update/cache path (owner state +21 == 3, or missing +A8); a live status-window object is not evidence that the cache was refreshed in this frame.

The four static float constants used by the two text producers were also read directly from the image: 909A64 = 54, 909BD8 = 36, 909A4C = 18, 909AC0 = 108. In the reviewed direct producer paths the positions constructed before each 5672A0 call are:

| Producer | Call site | Wrapper return | Origin offset |
|---|---|---|---|
| 5B47E0 (ESI owner) | 5B4816 | 5B481B | (+54, 0) |
| same | 5B484E | 5B4853 | (+36, +18) |
| same | 5B489B | 5B48A0 | (+18, +108) |
| 5B55A0 (argument/EBP owner) | 5B55CB | 5B55D0 | (+36, 0) |
| same | 5B5689 | 5B568E | (+36, +18) |
| same | 5B56AE | 5B56B3 | (0, +36) |

The second producer advances Y incrementally, rather than reconstructing it from the owner on each call; the listed offsets describe the straight-line origin construction, not proof that every intervening callee preserves the local record or that all final pixels have these offsets. The first producer reloads the cached origin from local copies. Units are native cached CSD origin units, not asserted physical pixels. No runtime window sample, final transform, glyph packet or nested helper verified. The original source's eight-span/332-byte receipt is historical; the fresh check above is not a rerun of that historical full guard suite. No native modifications.
