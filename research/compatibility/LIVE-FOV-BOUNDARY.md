# Live FOV: native camera-manager refresh boundary

Baseline E39 (65b1abdb). Follow-up to [startup FOV](../../evidence/scene-aspect-fov.md) and [scene camera correspondence](SCENE-CAMERA-ASPECT.md). This receipt establishes the native scheduling boundary; it does not install a runtime adapter or claim live FOV is implemented.

| Role | AOTI offline | AOTI online |
|---|---:|---:|
| TCameraManager primary vtable | 8ACBA4 | 8958E4 |
| Virtual slot 2 (zero-based) | 8ACBAC | 8958EC |
| Manager refresh/apply method | 489E90 | 489F80 |
| Refresh all ten slot lists | 488670 | 4887A0 |
| Rebuild dirty camera core | 489AE0 | 489C10 |
| Active-core apply | 489B50 | 489C80 |
| No-active-core fallback | 489C00 | 489D30 |
| Projection builder | 489720 | 489850 |

RTTI confirms the complete-object class .?AVTCameraManager@@ in both profiles. Offline factory writes vtable at 489D49 and publishes manager pointer at D5CF60; destructor at 489DA0 clears that global. Manager method is reached through virtual slot 2 (a raw rel32 scan found no direct call to the method). It does not consume the incoming ECX object in the verified body.

The first instruction in the 48-byte manager method is CALL refresh-all. Refresh-all saves EBX/ESI/EDI and walks ten slot lists (offline D50F30..D50F58, exclusive end). Wrapper+4 points to the core, wrapper+8 is next. With EBX=core, it calls the native rebuild routine. Core+130h bit 0 selects view rebuild, bit 1 selects projection rebuild; projection input at +E8h, normalized transform +120h, outputs +90h/+118h/+11Ch. Rebuild clears dirty flags after the native calls. The manager then reads the selected slot (offline D5CF5C, -1 is none), applies its core via ESI, or tail-jumps to native fallback. Offline apply passes the cached +90h projection to 7211D0; culling and world projection also read the core cache, so changing only a setting or final GPU transform is not coherent.

## Live implementation boundary

Candidate is the existing CALL at 489E90 (5 bytes E8 DB E7 FF FF), before the refresh walk, not an additional renderer owner or an arbitrary D3D call from the overlay. Nine checked-in patch-claim CSVs (945 rows in total, some duplicated by aggregate manifests) have no write intersecting 489E90..489E95 on E39; this is only a write-site census, not combined read/write plan validation. The existing Track B publication call at 489EB4 must remain intact; any new native dependency guard covering it must coordinate the checked plan with B.

Prepare the existing three scene adapters plus the proposed refresh adapter only at startup with the existing live testing policy. Session request must be bounded to 75..150, device generation and game-thread ownership checked, rejected during capture/replay or an outstanding B camera lease, and never saved to INI. At the verified manager boundary validate the slot-zero list and all eligible core storage before changing anything, bound traversal, preserve original dirty bits, set bit 1 only on eligible TJointCamera/exact scripted TCamera cores, never retain native object pointers across frames. Use native rebuild and apply rather than writing matrices, preserve native authored angles and the current specialized-camera exclusions. Clear B replay warmup and projection snapshots on a successful transition. A reset, fault or stale request must not change policy. No extra native patch, settings schema, or feature bit is admitted by this research.

Open boundaries: actual ordinary-frame invocation ordering relative to world culling, game-thread identity, B restore/replay ordering, the exact combined plan guard ownership and dormant-neutral install tests. Verify these before enabling the fourth call. Runtime acceptance needs A/B 100 -> 120 -> 75 -> 100 on stock and custom aspect, camera swaps/cutscenes, culling, markers, radar, replay warmup, capture/reset cancellation, unchanged INI, and no per-frame work while no request is pending.

## Reproduction

    python research/compatibility/verify_live_fov_boundary.py --offline /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe --mutate

Local PASS: two SHA-256-pinned executables, 206 exact native code bytes per build, five explicit call/jump edges and RTTI slot identity each. All 412 individual code-byte mutations rejected; clean retry accepted. The core rebuild bodies are byte-identical (108 bytes). The archive's PsuIlluminus_Clementine.exe is byte-identical to PsuIlluminus.exe and is not a third reference. The distinct PSUC.exe could be located in the Library but not materialized for this session; its earlier refresh/rebuild evidence remains in SCENE-CAMERA-ASPECT.md and its manager method is not claimed verified here. Original PSU not supplied. No native machine code executed, DLL rebuilt, or Windows gameplay validated.
