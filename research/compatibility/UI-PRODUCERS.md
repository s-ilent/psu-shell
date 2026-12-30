# AOTI UI producer-site correspondence

Track A/F #82/#1; extends #83. Inventory snapshot is generated from main e96a5a3, modules/profile_config.inc blob 643db093fcac1860b4590e0243cadd2ed0a05dd2 and its profile macros. Five previously verified common sinks; all 313 selected offline call edges checked independently. The inventory deliberately excludes the two lookup sites, three glyph queue sites, 276 text-wrapper returns and other specialized patches. No automatic profile generation or runtime writes.

## Method and evidence grades

Run from repository root (GNU objdump with i386 PE support required):

    python research/compatibility/map_ui_producers.py --offline /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe --output /local/ui-producers.json

The tool first checks the pinned PE identities, previous sink receipts and RTTI correspondence. Decode each pinned code range linearly, retain all decoded rel32 calls to each known sink, and compare up to 64 immediately preceding and following decoded instructions, stopping at padding/discontinuities. For candidate discovery only, normalize rel32 call/jump operands and uniquely encoded absolute-address-like operands in data ranges. Require mutual best match, at least 16 equal neighboring instructions with at least four on either side, and margin of at least four over the next best match in each direction. Every chosen call must actually reach its verified target. Reject duplicate online destinations within a group. This is a conservative candidate ranking, not an exhaustive control-flow or field/ABI proof. Retain the order-only and best-context alternatives separately; unresolved rows have no selected address. Never admit a patch solely on a context candidate.

| Inventory | Body receipts | Strong context candidates | Unresolved |
|---|---:|---:|---:|
| Screen getter | 1 | 16 | 1 |
| Screen wrapper | 0 | 93 | 17 |
| Safe-area | 0 | 39 | 3 |
| Project draw | 21 | 22 | 0 |
| Raw vertex | 0 | 90 | 10 |
| Total | 22 | 260 | 31 |

Linear disassembly finds equal direct-call counts to each of the five destinations in both pinned binaries (18,110,42,43,101); one raw call per build belongs to the separately verified CSD vertex wrapper, outside the 100 raw sites. Equality does not imply preserved order.

## Independent body receipts

The shared update/draw and screen wrapper receipts already establish 493707 -> 493807 and 753BEC -> 7407CE. In addition, 19 owner methods are independently anchored by exact matched RTTI vtables and slot +10; verify both slot pointers, all 1,182 body bytes per build, final RET and next INT3, and explicitly validate all 60 rel32 call destinations before masking only their displacement fields. These establish 20 project draw calls, including two calls in TSaveWindowCtrl. The 10-byte depth setter is independently checked: offline 7855F0 writes 941308; online 766E80 writes 92C250; cdecl stack argument and plain RET. These are exact local body receipts; other fields, transitive ownership and overall feature patch safety still require verification.

Examples: generic window 5737B0 -> 574040; independent cursor 574F79 -> 575819; list/status dispatcher 5AEBA5 -> 5AF715; ranking 5C7345 -> 5C7E05; save window 5CA4E5/5CA518 -> 5CAFA5/5CAFD8. Crucially TWindowCharaMakeEdit and TOptionTextDraw share the offline method 64DD00 (root call 64DD20), but its online counterpart is 5AA370 (root call 5AA390), far earlier in the image. The same offset or ordered-call mapping would misassociate a number of root owners. Explicit RTTI and complete body evidence resolves this. Full JSON remains local and reproducible from the supplied binaries.

## Validation

Local pinned run passed with 22 body-level site receipts, 260 strong context candidates, 31 unresolved. Additional in-memory mutation exercise rejected 1,277 individual byte corruptions of online owner methods, following INT3 and vtable slots (19 methods). Previous sink and RTTI checks rerun as part of the command. Online aliases have identical verified SHA256; no extra execution of the producer tool on the alias required. No native code executed, no runtime admission, full installer or DLL build. Next work: disambiguate remaining short/recompiled screen/offset/raw producers and verify the deferred text/glyph sinks; derive shared profile fields only after complete native semantics and integration gates. Original PSU game binary remains missing.
