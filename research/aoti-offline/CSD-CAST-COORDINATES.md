# Native CSD cast coordinates and subtitle text

Pinned AOTI offline SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Native function addresses are preferred-image VAs. Follow-up to the TSubTitle identification in PR #27; this page is independent of the rendering adapter.

## Native conversion and canvas state

0x785690 is an ECX cast wrapper, one stack output vec2 pointer, RET 4, EAX=output. It follows cast +0x2C and calls 0x789190, which takes ECX=inner cast and one stack output vec2 pointer, RET 4. 0x789190 takes the matrix pointer at inner +8, transforms (0,0) by the 2x3 affine matrix via cdecl 0x78AB40 (dst,matrix,src; RET), divides inner +0x14 by the float at 0xA71630 returned via x87 by 0x785570, multiplies the transformed Y by that quotient, and calls cdecl 0x7855C0 to add the current canvas offset. This is not the world-camera projection routine.

0x7855C0 obtains offsets through 0x7855A0 -> 0x785530 (get canvas origin using 0x7853B0) and 0x785550 (multiply by current canvas dimensions). The canvas records at 0xA715FC and 0xA71618 each contain width,height, inverse width,height, origin x,y, and aspect ratio at offsets 0,4,8,0xC,0x10,0x14,0x18 respectively. 0x785350 sets dimensions, reciprocals and aspect; 0x785390 reads dimensions; 0x7853B0 reads origin. 0x785410 and 0x785440 map normalized coordinates to canvas pixels; 0x785470 and 0x7854B0 invert their respective record's mapping. 0x785580 sets both records, through 0x7853D0/0x7853F0. All these shared wrappers use caller cleanup; inner 0x785350, 0x785390, 0x7853B0 use ECX record, two stack words, RET 8. The contents and runtime update order of the records matter; do not infer that a cast is in the 720p reference domain solely from the getter.

CSD common update 0x493660 receives ESI wrapper and one stack float, RET 4. Wrapper +8 holds project pointer and +4 bit 3 chooses the physical screen dimensions rather than default 640x480. It calls screen-size query at 0x493699 if bit 3 is set, sets both canvases at 0x4936B8, updates project at 0x4936C8, restores 640x480 at 0x4936D7. 0x784170 is project draw, ECX project, RET; it iterates the list at +0x20 and dispatches each member's +0x0C method with pointer to project +0x28.

## Subtitle evidence and original stack layout

Historical v0.18 coverage run-02.csv records the exact subtitle CSD draw site 0x557298, update return 0x55703F, flags 0x18 (physical canvas), a 3840x2160 full-screen primitive and other geometry (example 1125,468 to 1257,660). The same trace records text origin 0x5672EF, outer return 0x557209, 17-pixel glyph height at 4K. The latest historical ledger still records unscaled glyphs in v0.34. This supports separating the text size from the native CSD graphics; it does not prove what every asset layer represents.

TSubTitle::text calls 0x785690 at 0x557140, measures width via 0x4B9FE0 at 0x557159 (18.0 native size), and computes cast_x - width*0.5 before copying the original cast Y. 0x55717F removes 12 bytes of temporary arguments; 0x5571C4 restores EDI; 0x557204 calls wrapper 0x5672A0 with EDX pointing at the 64-byte layout block. At the return-address word 0x557209, the native caller stack contains:

| Offset relative to return word | Meaning |
|---|---|
| +0x18 | measured width |
| +0x20 / +0x24 | original cast X / Y |
| +0x28 / +0x2C | layout X / Y |

The wrapper allocates 0x48 bytes and saves two registers, then passes 0x48 bytes to 0x4B8090 at 0x5672EA. From the inner return word 0x5672EF the original outer return is +0x9C; a verified single layout-recursion frame adds 0x140. The observed glyph path enters at 0x4B874E. Exact owner identity, frame relation and x=cast_x-width/2, y=cast_y are independently checked before consuming those locals. No inference from first-glyph position. The related 0x4B8B78/0x4B8D82 enqueue paths do not have this recovered outer-frame offset and are not extended speculatively.

Native original rendering, alpha, camera depth, background and project update/draw remain separate. The original CSD asset archive is not present in the supplied executable ZIP; a Library title search for the resource did not locate it. No new gameplay trace or proof of the exact subtitle visual appearance. See evidence/subtitle-cast-scale.md for the narrowly guarded adapter and validation.
