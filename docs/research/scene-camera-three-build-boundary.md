# Three-build scene-camera publication boundary (F15)

Track A/F #1/#82. Extends the current main's scene-camera/FOV work independently of the older consolidated runtime PR #129. The new evidence is read-only and does not enable additional hooks.

| Role | Offline | Historical online | Supplied PSUC revision |
|---|---|---|---|
| TCameraManager method | 489E90 | 489F80 | 48CF00 |
| TCameraManager primary vtable | 8ACBA4 | 8958E4 | 8C76CC |
| List refresh | 488670 | 4887A0 | 48B720 |
| Cache rebuild | 489AE0 | 489C10 | 48CB90 |
| Projection builder call | 489B37 | 489C67 | 48CBE7 |
| Copy dirty store | 488BB4 | 488CE4 | 48BC64 |
| Slot publication | 48855E | 48868E | 48B60E |
| Slot list | D50F30 | B564C0 | B8EAD8 |

All three write boundaries in the current scene-camera patch-claim manifest are located. The complete 364-byte camera-copy body and 108-byte cache-rebuild body match exactly across the three builds. The manager/refresh and publication bodies have individually pinned hashes, including their relocated operands; the five control-transfer edges, common slot-list base, native dirty-state store, slot publication store and RTTI-backed virtual slot 2 are checked separately.

Run:

    python research/compatibility/verify_live_fov_boundary.py --offline /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe --psuc /local/PSUC.exe --mutate

Actual local execution against the supplied pinned files: 602 bytes per build across five spans, 1806/1806 individual byte mutations rejected, clean retry passed. The local test used the existing PE reader class copied from current main (not a full checkout). Exact extended verifier blob: 2dd9c83a14d988e23683c3959d01ead0ed9719f1. The existing two-build invocation remains supported and explicitly reports PSUC skipped; the three-build invocation above is the complete gate. Both forms tested.

Not a full runtime FOV port: owner-specific joint/script camera identity, native settings flag, remaining scene-camera guards and actual rendering are distinct gates. The complete current installer suite and Windows build have not been run. This change does not modify feature admission or native executables.

## Integration handoff

Compared current main 694db58a with PR #129 head c3d5bf4 and their previously recorded base 76140298. The two original UI manifests remain unchanged (384 ordinary + one optional large-map claim). The separate scene-camera manifest adds three writes outside that inventory. PR #129 currently conflicts with main: 21 overlapping paths, including newer spatial/audio, graphics/SDF, controller, proxy, scene-camera installer and relocated framework tests. Do not resolve by selecting the old branch wholesale. This focused evidence update can be reviewed independently of that reconciliation.
