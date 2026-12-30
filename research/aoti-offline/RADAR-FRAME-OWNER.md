# Native radar frame ownership and direction triangles

AOTI offline PE SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Static native evidence, not an observed Windows lifetime trace.

## Frame object identity

TRadarMap complete-object vtable 8BB5EC (RTTI descriptor 9ABAAC, first method 59D570). Constructor 59D3F0 receives stack object and RET 4. It publishes manager global D5E848 at 59D43E, allocates C0 bytes and calls 59DE40 at 59D45F (EDX parent, stack object; RET 4). Returned frame is stored at manager +88 at 59D477. TRadarMapFrame complete-object vtable 8BB904 (RTTI descriptor 9ABB08, first method 59DFF0); constructor publishes the frame independently at 59DEE6 into D5E850. Thus there is a construction interval in which the globals can exist without the manager-owned pointer being installed. Do not assume the globals are always interchangeable. The manager destructor 59D5A0 invokes the child virtual deleting destructor via +88 at 59D5C7..59D5D8; the frame destructor 59E020 clears D5E850 at 59E061; manager destructor clears D5E848 at 59D60B. This is lifecycle evidence, not proof of a runtime race.

Marker projection 5D5450 and offscreen clamp 5D2CB0 both read D5E848->+88->+AC/B0/B4/B8. Mask renderer 5D6100 reads D5E850 directly, and depth-clear path 5D52C0 also starts from D5E850. Manager mode is +94 &5. The native frame updater 59E190 writes both copies of the opening rectangle. The viewport replacement and camera synchronization must not operate on separate frame objects. The original game owns creation, destruction, animation and frame order.

## Direction triangles are already projected

5D5450 loops two pointer groups. At 5D54E6 and 5D54EE its destination pointer slots are 96DD90 and 96DDA0 (original PE data points at D5E920 and D5E968). It projects three vertices per record using the radar camera, subtracts the current frame centre and writes XY offsets at 5D5624/5D563B. These are precisely the two buffer pointer slots read at 5D57F0 and 5D5788 by 5D56D0, which copies six vertices from each into its 12-vertex local triangle list, rotates them using the direction angle and adds the clamped marker position. 5D59C7 submits primitive 0, count 12, depth -10 to 71D160. Do not apply a second UI size transform at this raw draw site: offsets already depend on the radar camera projection.

5D2C86 calls native clamp 5D2CB0 (ESI float XY, two stack output pointers, RET 8); after successful clipping, 5D2CA4 calls 5D5680 (EAX camera state, EDX position, three stack arguments, RET 12) to append one of six 24-byte direction records starting +3C, count at +38. 5D56D0 consumes and clears the count, draws only in small-map mode with native map state ready, and is reached by tail JMP 5D5AE9. Alpha/angle/weight computations and native clipping remain unchanged. This documents the direction-indicator path, not every marker sprite or atlas entry.

## Injection changes and validation

See evidence/radar-frame-owner.md. Native dependencies are checked by the existing UI installer; no new patch spans or new mode admission. The standalone root test verifies twelve profile signature spans, both RTTI/vtable identities and six direction buffer/draw receipts against the pinned executable. Existing canonical tables also include the named anchors, direct edges and slots.
