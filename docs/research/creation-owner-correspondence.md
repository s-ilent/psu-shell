# F12 — Character-editor owner, CSD anchor and input geometry

Part of #82 / #129. Read-only investigation of the pinned AOTI Offline and supplied PSUC revision images. This does not install any native hook.

The RTTI hierarchy of TWindowCharaMakeEdit adds TWindowEventCallback at +40h; TTask and TWindowCharaMakeCore remain at zero, TCSDCtrl at +20h. The original project pointer at +28h is retained (native draw accesses). Fields above the additional base have shifted by four bytes in the reviewed constructor/destructor and text method; do not apply that shift to unrelated classes or pre-existing CSD fields.

| Role | Offline | PSUC |
|---|---|---|
| Owner primary vtable | 8BC838 | 8D8460 |
| CSD wrapper vtable | 8BC830 | 8D8458 |
| Additional callback vtable | absent | 8D8430 |
| Owner global | D5E898 | B9E4A8 |
| Owner constructor | 5A8E70 | 5BA260 |
| Owner publication | 5A9035 | 5BA437 |
| Owner destructor | 5A9090 | 5BA490 |
| Owner retirement | 5A910B | 5BA514 |
| Anchor call | 5A9018 | 5BA419 |
| Anchor setter | 785A40 | 794050 |
| Update return | 5A93B8 | 5BA828 |
| Text slot (+8) | 8BC840 | 8D8468 |
| Text method | 5A9400 | 5BA870 |
| Draw method (+10h) | 64DD00 | 5BAC70 |
| Editor draw call | 64DD20 | 5BAC90 |
| Option text shared draw call | 64DD20 | 6654D0 |
| Input owner global | D5D880 | B9D480 |
| Accept callback | 5A8160 | 5B9520 |
| Cancel callback | 5A8600 | 5B99F0 |
| Accept setter | 4BD330 | 4C1450 |
| Cancel setter | 4BD350 | 4C1470 |
| Text dispatcher | 4C09A0 | 4C4C60 |
| Rectangle dispatcher | 4C0A20 | 4C4CE0 |
| Rectangle helper | 4B6070 | 4B9340 |

Constructor verifies all native vtable assignments, owner publication after anchor call; destructor clears the same global. Anchor wrapper is byte-identical (42 bytes), ECX object and two stack floats, RET 8. The input callback stores retain +648h and +64Ch, and both render dispatchers test +0Eh, +682h and state +8 in the range 1..2, following the separate +0Dh path check. All twelve rectangle calls correspond within the ordered region; the rectangle helper retains its vertex structure and caller-cleaned convention. The original draw function was shared by the editor and TOptionTextDraw. The optimized editor has a distinct draw method with a conditional additional rendering call after the original project draw; TOptionTextDraw retains the old body shape. The +0Ch slot is empty in both builds, NOT the actual +10h draw slot. Do not replace both owner roles with one address or discard the additional draw behavior.

Run:

    python research/compatibility/verify_creation_owner.py --offline /local/PsuIlluminusOff.exe --psuc /local/PSUC.exe

Local execution of the receipt module against both actual supplied files through a minimal PE reader: 12 paired code spans plus optimized editor draw body, 6197 bytes; 12 rectangle call pairs; five RTTI locators, base identities/offsets and text/draw slots; checked anchor, callback, update and draw call targets. Mutated read-only view: all 6197 individual code-span byte mutations rejected; clean rerun passed. No claim that all RTTI bytes were mutation-tested.

This is source evidence for a future shared owner adapter, not runtime support. Character-editor draw claims are one-to-many and must be tracked accordingly; the broader claim/classifier audits are not rerun or automatically promoted. The full installer harness and Windows build remain outstanding. No native execution or binary modification performed.
