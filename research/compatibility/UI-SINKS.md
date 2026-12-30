# AOTI shared UI sink correspondence

Track A/F #82 and #1. Pinned offline/online identities from the initial compatibility census. The following is native evidence, not a runtime profile or a claim that every UI producer is compatible.

## Screen dimensions and initialization

| Component | Offline | Online |
|---|---|---|
| Width global | A6C750 | A50D18 |
| Height global | A6C754 | A50D1C |
| Getter | 761150 | 749590 |
| Two-pointer wrapper | 753BD0 | 7407B0 |
| Initialization prefix | 75F0F0 | 7489C0 |
| Six-pair mode table | 859D2C | 841DCC |

The getter writes width and height at out+0/+4; one stack pointer, caller cleanup, EAX returns output pointer. Offline uses EBP frame, online uses ESP. The two-pointer cdecl wrapper initializes 640x480, invokes getter through a local pair (calls 753BEC/7407CE), copies into the two caller pointers, returns AL=1. The initialization prefixes read configuration +630, check index <6, load a pair from the six-entry table and publish both physical globals. The offline out-of-range branch reads table entry zero, while online writes literal 640x480. The supplied offline reference is modified: indices 0,3,5 are 3840x2160. Online table remains 640x480,800x600,1024x768,1280x960,1280x1024,1280x720. Do not infer a common resolution patch from the table contents. Recover each complete initialization/consumer chain before staging resolution changes.

## CSD update and draw

| Component | Offline | Online |
|---|---|---|
| Wrapper update | 493660 | 493760 |
| Canvas call | 4936B8 | 4937B8 |
| Project update callee | 784F50 | 7667E0 |
| Wrapper draw | 4936F0 | 4937F0 |
| Project draw call | 493707 | 493807 |
| Project draw method | 784170 | 765A00 |
| Canvas setter | 785580 | 766E10 |
| Canvas field setter | 785350 | 766BE0 |
| CSD vertex wrapper | 785650 | 766EC0 |
| Vertex submission call | 785662 | 766ED2 |
| Raw vertex renderer | 71D160 | 719450 |
| Vertex format setter | 71D100 | 7193F0 |
| Vertex format global | 9AFFD0 | 99F890 |
| Safe-area helper | 5645C0 | 564EE0 |
| Safe-area extent helper | 564510 | 564E30 |

Both update wrappers receive ESI=control, one stack argument, RET 4. Control +8 is project pointer; flags byte +4 bit 3 selects actual display extent via wrapper. Canvas setter is cdecl two floats, stack order as observed, native default 640x480; called again to restore 640x480 after project update. Both 1.0 and 60.0 operand values checked. Canvas subhelpers write fields +0/+4/+8/+C/+18 of two native canvas objects. Draw wrapper uses ESI control+8, one stack argument and RET 4; sets depth, calls ECX project draw (plain RET), restores -10 depth. Project draw uses +8/+20/+28 fields and virtual slot +0C. Two native helper callees for canvas fields share exact arithmetic. Complete vertex wrapper pushes depth/count/pointer/primitive=1 and calls cdecl four-argument raw renderer; wrapper RET 16. Entire raw renderer matches after explicitly checking and normalizing call and absolute operands, including both native format branches (format 1 uses 12-byte source, other branch 20-byte source). Format setter explicitly writes the matching global in both branches. Preserve the existing plugin's stricter format 1/2 admission. Safe-area helper checks configuration +644 and uses the same 0.15*extent minus reference contribution, halved by original vector scaling; EDI output, EAX return, plain RET. No changed anchor policy inferred.

## Verification

Run:

    python research/compatibility/verify_ui_sinks.py --offline /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe --output /local/ui-sinks.json

This compares 12 complete paired instruction bodies (2,852 bytes per build) with 35 explicitly checked rel32 calls and 24 explicitly checked absolute operands. Independent exact receipts for both screen getters, both wrappers and both initialization prefixes. All remaining bytes must match, not a wildcard signature. The online aliases give identical JSON; a separate in-memory mutation exercise rejected every one of the 2,852 individual online body-byte corruptions. The direct call destinations and absolute operands are verified as addresses; semantics of all transitive callees and referenced data are not established by this check. No full build/installer or Windows game run, no new native patches, no online feature admission. The resolution classifier, individual raw/root call sites, glyph queues, field provenance and specialized owners still require porting. Original PSU binary remains unavailable. This work extends #83 rather than adding a competing profile implementation.
