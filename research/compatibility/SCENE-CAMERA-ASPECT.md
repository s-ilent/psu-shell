# Native scene aspect and camera ownership — three pinned builds

Track A/C/B handoff, #1/#3/#2/#82. Static native evidence only: 12 exact corresponding spans, 1772 bytes per build, 82 explicitly checked relocated operands (calls or absolute references), four constant triples and three indirect import thunks. No new native scene patch. Reproduce from root:

    python research/compatibility/verify_scene_camera.py --offline /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe --psuc /local/PSUC.exe --mutate

All 5316 individual code-span byte corruptions rejected and clean retry passed. Constants and thunk bytes checked but not part of mutation sweep. Offline thunk resolves to D3DXMatrixPerspectiveFovRH by PE import table; online/PSUC corresponding instruction bodies and indirect jump thunks are verified, import symbol not independently decoded.

| Native role | Offline | Online | PSUC |
|---|---|---|---|
| Default parameter block | 489800 | 489930 | 48C8B0 |
| Authored aspect setter | 4889B0 | 488AE0 | 48BA60 |
| Blend aspect span | 488D60 | 488E90 | 48BE10 |
| Cache rebuild | 489AE0 | 489C10 | 48CB90 |
| Projection builder | 489720 | 489850 | 48C7D0 |
| Perspective descriptor | 71F620 | 71B800 | 7491D0 |
| Perspective FOV wrapper | 71BAF0 | 717E00 | 745810 |
| Fallback init | 4898B0 | 4899E0 | 48C960 |
| All-camera refresh | 488670 | 4887A0 | 48B720 |
| Apply cached camera | 489B50 | 489C80 | 48CC00 |
| Auxiliary camera slot 4–6 loop | 48A230 | 48A320 | 48D2A0 |
| Radar slot 7 constructor (prefix) | 5D49A0 | 5D5440 | 5E76C0 |

## Native meaning (offline addresses)

Default parameter block ESI points to 48 bytes at core+E8. 489817 obtains configuration, +644 chooses the float constant 4/3 (clear) or 16/9 (set) stored at parameter+8, core+F0. Default angular units 0x1FFF, near 1, far 30000. Both fallback initialization and core construction use the block. Fallback 489A09..489A34 separately chooses immediate 16/9 or 4/3 for another perspective publication. 4889B0 uses ESI wrapper, follows +4 core, one stack authored aspect, RET4. With +644 set, multiplies argument by the approximate 4/3 factor at 909B10, stores core+F0 and marks dirty bit 2. Direct scene-data producers at 4A9246/4A92C6/4A937A pass descriptor+8, following projection type selection at 4A91D7. These are offline call-trace findings, not three-build body receipts. Blend at 488D60..488E2D reads two possible camera aspect values or fixed defaults, combines with blend weights, conditionally multiplies by same factor, writes +F0 and dirty bit 2. Thus changing only the initial default will be overwritten; treating stored and authored values as interchangeable risks applying correction twice.

Cache rebuild consumes EBX core, reads +130 flags; bit1 value (0x2) invokes builder at 489B37, ESI normalized XY/scale block +120, EDI parameter block +E8, stack output matrix +90 and two derived outputs +118/+11C, caller cleanup. Builder calls descriptor at 489750, then postmultiplies by normalized scale and translation, native projected coordinates use full physical viewport. Perspective wrapper converts angular units by 2*pi/65536 and calls offline D3DXMatrixPerspectiveFovRH. Preserve near/far, authored vertical angle and normalized translation/scale. Apply cached projection at 489B7A, sets viewport from native screen wrapper at 489BAC. This is downstream of the cached matrix, so a late GPU-only correction could disagree with native world-label projection, culling and Track B camera interpolation.

## Why not change a shared float or every camera?

909B10 is also used by auxiliary slots 4–6 at 48A26D and the radar constructor at 5D4A02, which explicitly selects 1 or 4/3 rather than the scene aspect. Slot 7 has its own mask/normalized projection policy. Slot 8 and other preview/auxiliary owners need separate evidence; do not infer ordinary scene ownership from slot index or vtable alone. Global constants are not safe replacement sites. The same native factor and users correspond in both online references.

Recommended implementation boundary: correct ordinary full-viewport scene aspect at the verified native parameter producer/cache boundary, with actual physical W/H, before native culling, world projection and Track B's downstream camera snapshot. Preserve authored aspect variation relative to native base and avoid multiplying a previously corrected value; identify default, authored and blend provenance separately. Keep vertical FOV fixed for ordinary perspective and derive horizontal FOV via 2*atan((W/H)*tan(vertical/2)). For 45 degree vertical FOV this gives about 57.8 deg at 4:3, 72.7 at 16:9, 89.4 at 3440x1440 and 111.6 at 5120x1440. This is mathematical illustration, not measured game FOV. No global resolution virtualization, no post-hoc matrix edit at 7211D0 (B owns hook there), no competing patch at B's 489EB4 call. C owns scene projection, B owns timing/interpolation, A owns UI/radar. Need actual ordinary owner identities, descriptor and blend producer verification, then full combined patch-plan and gameplay tests.

## Small radar correction in #124

New non-16:9 safe-off path previously retained the safe-on camera aspect and center. Static right/top anchor and the native 720p safe margin (48,18) imply the no-safe small opening starts at (W-174,38) and has center (W-112,100). Use physical pivot (W,0) and common fit scale S, then normalized center (1-224*S/W, -1+200*S/H); with native camera aspect 1 rather than 4/3 multiply X scale by .75. This makes W*scaleX = H*scaleY for equal transverse camera-space displacements, preserving safe-on world extent. Only new fit-domain small safe-off path changes; safe-on, rounded 16:9 and unsupported large safe-off retain existing behavior. Derived native rectangle assumption requires actual safe-off gameplay confirmation. Expanded exact local geometry/radar kernels pass 1632023 checks per GCC and Clang ASan/UBSan, including every fit raster/scale, matching mask center and projection, square magnitudes, native preset transition, repeated updates, scale transitions and unchanged large safe-off refusal. No new patch sites. Full owner/installer/DLL and Windows tests pending.

See [Live FOV manager boundary](LIVE-FOV-BOUNDARY.md) for the subsequent TCameraManager refresh/publication proof and pending live implementation constraints.
