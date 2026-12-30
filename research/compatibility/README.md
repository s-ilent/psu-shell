# Executable compatibility — initial AOTI map

Track F #82, cross-track coordination with E #5 and A #1. All three target families are required. The current runtime is still offline-only. No runtime gate or patch installation has been broadened by this change.

## Local reference identities

| File | SHA-256 | Image base | SizeOfImage | Code census range |
|---|---|---|---|---|
| PsuIlluminusOff.exe | 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32 | 00400000 | 00AB0000 | 00401000..00850000 |
| PsuIlluminus.exe | 7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd | 00400000 | 008BE000 | 00401000..0083D000 |

The online receipts apply to this exact modified reference, not all online builds. Use PSUC.exe as the Clementine reference; its independent identity and controller ABI are documented in [CONTROLLERS.md](CONTROLLERS.md). The separate online.exe is a launcher (SHA256 571f3ca2780d10561cb787b4a74dc610114e5167b310c2fc9474044acd32e8dc, image size 0009C000), not a game executable. No original PSU game binary was found in the current archive or Library title search. The online section names/characteristics differ from the offline image; the code census range here is an explicit pinned research range, not a generic executable-section detector.

## Reproducible correspondence

Run from repository root:

    python research/compatibility/compare_ui_profiles.py --offline /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe --output /local/ui-profile-map.json

The existing RTTI census accepts explicit code bounds; its original offline defaults and pinned CLI remain intact. Pair by exact decorated type, subobject offset and constructor-displacement offset only when unique. Compare ordered base descriptors' names, contained-base counts, PMD displacements, attributes and hierarchy attributes. The pinned run yields 1885 offline and 1886 online candidate vtables, 1884 unambiguous matches with identical recorded hierarchy layout, zero ambiguous keys. Offline-only stFileReqClient; online-only TApcParamManager and TApcParamManagerClient. This does not establish full object-field equality, virtual slot extent or method ABI.

Resolve every existing canonical offline slot receipt (33 at base 96156be) through its matched vtable, verify original slot value, read online candidate at same offset, require in-range code target. Store the candidates and all RTTI pairs in a local generated JSON. All 33 existing receipts resolve; no proposed runtime writes are generated. Same-slot roles remain candidates until native body/call/layout verification. In particular there is no single global relocation delta.

Representative addresses (preferred-image VA):

| Native class / slot | Offline table / method | Online table / candidate method |
|---|---|---|
| TWindowSelectSirent +10 | 008B85F4 / 0057DF30 | 008A1394 / 0057E8A0 |
| TWindowCursor +10 | 008B733C / 00574F50 | 008A0094 / 005757F0 |
| TStatusDispItem +158 | 008BDCFC / 005B3320 | 008A6AB4 / 005B3E20 |
| TStatusDispEquip +158 | 008BDB54 / 005B0EE0 | 008A690C / 005B19E0 |
| TRadarMapFrame +04 | 008BB904 / 0059E190 | 008A46BC / 0059EC80 |
| TWindowNumber +10 | 008BABF4 / 00595CB0 | 008A39AC / 005966F0 |
| TQuestUnitTelop +10 | 008E8388 / 00648410 | 008D1248 / 00649440 |

### CProject lifetime first native receipt

Chao::CSD::CProject primary vtable 008AD2B8 offline / 00895FF8 online. Deleting destructor 004933D0 / 004934F0. The complete-destructor call at 004933D3 / 004934F3 reaches 00784D70 / 00766600; same 34-byte deleting wrapper shape excluding the two checked rel32 operands, deletion flag at stack+8, optional allocator free dispatch, original this returned in EAX, RET 4. Both direct call destinations validated. This is useful for #72 but does not prove that the complete destructor body, all references or thread context match; no online hook installed.

The original getter signature did not match online due to its different prologue. The follow-up [shared UI sink correspondence](UI-SINKS.md) independently verifies both screen-global maps and the complete CSD/render sink bodies; initialization presets differ. No runtime admission.

## Validation and remaining work

Local comparison passes on the pinned online reference; launcher rejected by pinned hash. Canonical slots input verified at git blob b3ccc37c29cab3fc21ecc4eb4243b252c14ad871. Existing offline census reproduces its historical counts. Full offline verifier, DLL, combined installer and Windows gameplay not run in this research batch. No binary or raw generated full census committed.

Coordinate with E/F on profile identity/capability dispatch, then port shared UI sinks (screen globals/getter, CSD canvas/update/root, raw vertex and deferred text paths) before specialized owners. Map every enabled hook's native ABI, signatures, call/field relationships and transaction conflicts for each build, then run per-profile native and gameplay acceptance. Acquire original PSU reference(s) before attempting its map. No claim of online or original PSU runtime support yet.

Follow-up: [UI producer correspondence](UI-PRODUCERS.md) classifies the current 313-site common-sink inventory, with exact RTTI/body receipts for 20 additional project draw calls. Context-only candidates are not runtime patch receipts.

Follow-up: [deferred font rendering](FONT-PROFILES.md) verifies all three enqueue sites, the glyph draw and layout frames, the subtitle owner and text wrapper; the input helper has a distinct ABI. Includes a separate producer census and corruption tests; no online patches admitted.

Required additional reference: [supplied PSUC.exe](PSUC.md). Include this exact distinct client in subsequent comparisons; original PSU remains required. Independent slot/layout verification is necessary.

Follow-up: [three-build status-window and icon queue map](STATUS-PROFILES.md) verifies shared queue/geometry/update code, different queue register at the online/PSUC geometry call, and a PSUC-only high-atlas rating decoration. Runtime admission remains outstanding.
