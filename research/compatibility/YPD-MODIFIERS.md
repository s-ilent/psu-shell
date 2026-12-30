# YPD modifier dispatch and timed evaluation

Refs #44/#2/#3/#82. Extends PARTICLE-CAPACITY.md and YPD-RESOURCE-LAYOUT.md. Three exact supplied images, duplicate online alias equality. Static reverse engineering, not recovered original symbols or a validated asset decoder. The resource payloads remain unavailable.

## Dispatch inventory

Ordinary emitter constructor reads descriptor+9Ch records of stride 7Ch at descriptor+B8h, with DWORD type at +0, float timestamp at +4. It uses a 15-entry table at 863C68 offline, sets owner+30h group bits and creates index lists for types 11,4,12,13, plus first type-0 index at owner+50h. The update's separate jump table at 7C6C64 covers types 1..14, with normalized targets and group mapping identical across profiles. Type 0 falls outside this switch. The records contain both discrete timed events and specialized evaluators; it is not a uniform per-record function invocation.

| Type | Group bit index | Offline chronological event target | Verified operation |
|---:|---:|---|---|
| 0 | -1 | outside switch | first index used by four-component curve evaluator |
| 1 | 0 | 7C65D2 | randomize particle+BC/C0/C4 (local motion velocity) |
| 2 | 0 | 7C65E6 | randomize particle+C8/CC/D0 (acceleration) |
| 3 | 0 | 7C65F8 | randomize same acceleration vector, then multiply componentwise by +BC/C0/C4 |
| 4 | 1 | 7C66FB (skip) | specialized attenuation evaluator |
| 5 | 2 | 7C6638 | randomize particle+5C/60/64 (secondary state) |
| 6 | 2 | 7C6649 | randomize particle+E0/E4/E8 (secondary velocity) |
| 7 | 2 | 7C665D | randomize particle+EC/F0/F4 (secondary acceleration) |
| 8 | 2 | 7C666F | randomize same acceleration, multiply componentwise by +E0/E4/E8 |
| 9 | 3 | 7C66AC | randomize particle+68/6C/70 |
| 10 | 3 | 7C66BA | randomize particle+D4/D8/DC (rate for type 9) |
| 11 | 4 | 7C66FB (skip) | specialized rotation evaluator |
| 12 | 5 | 7C66FB (skip) | specialized displacement evaluator |
| 13 | -1 | 7C66FB (skip) | specialized integer resource selection |
| 14 | 3 | 7C66C9 | randomize same type-10 rate, multiply by +68/6C/70 |

Labels are analyst descriptions. Type 5/6/7/8 and type 9/10/14 artistic channel meanings are not fully resolved (type-5 vector's third component is passed to an auxiliary geometry draw; type-9 vector is consumed by rendering). Type 3 is relative acceleration, not a separate force integration algorithm. Group -1 means no group bit from constructor, NOT unsupported. Group zero always starts enabled. The four skip targets do not imply no effect. Offset receipts apply to these functions only.

## Time and randomization

Update 7C6380 (online 7A7B40, PSUC 7D49A0) advances particle age +80h against lifetime +84h, with retirement or descriptor bit 80h wrap branch; wrap resets event cursor +A0h and curve cursor +A4h. It walks 7Ch records from cursor, compares +4 time to current age and uses small epsilon thresholds. At crossed timestamps it integrates the active group states up to the boundary before applying the event. It then integrates the remaining interval, and writes the event cursor. This assumes the source ordering expected by the original code; no arbitrary-order resource support claimed. No native execution or malformed inputs tested.

7C4440 / 7A5C00 / 7D2A60 (ECX emitter, stack destination vector and record, RET 8) reads modifier +8/+C, +10/+14, +18/+1C as base/span pairs. Interface +1Ch produces a scalar; when record+78h is nonzero it obtains one scalar times +Ch and adds it to all three bases. Otherwise independently obtains a scalar for each component and computes base + scalar*span (the original uses addition/subtraction sequence before multiplication). Randomization helper body is byte-identical in all three images. No claim all dynamic implementations yield uniform [0,1]. Do not re-dispatch these events during render replay or randomize twice.

7C4510 / 7A5CD0 / 7D2B30 (four stack args, RET 10h) integrates group 0: P at +B0/B4/B8, V +BC/C0/C4, A +C8/CC/D0; for positive interval beyond epsilon, P += V*dt + A*dt^2*0.5, V += A*dt. Group 2 uses equivalent formula on +5C/60/64 and +E0/E4/E8 with acceleration +EC/F0/F4. Group 3 integrates +68/6C/70 using +D4/D8/DC linearly. Other group indices return without this integrator changing those fields. Group-0 local P is transformed through the existing matrix path and stored to final position +50/54/58; difference from old position stored +74/78/7C. This is native elapsed-time math, not a proposal to change simulation cadence or assume fixed world units.

## Specialized evaluators

| Boundary | Offline | Earlier online | PSUC |
|---|---|---|---|
| Type-0 curve | 7C4990 | 7A6150 | 7D2FB0 |
| Type-11 rotation | 7C4C80 | 7A6440 | 7D32A0 |
| Type-4 attenuation | 7C4EA0 | 7A6660 | 7D34C0 |
| Type-12 displacement | 7C5130 | 7A68F0 | 7D3750 |
| Type-13 selection | 7C54D0 | 7A6C90 | 7D3AF0 |

All five receive ECX emitter and respective stack arguments; curve/attenuation/selection RET Ch, rotation RET 4 with ST0 result, displacement RET 8. Curve output is particle start, normalized age +80/+84 passed at update 7C6A80, cursor pointer particle+A4. When no type-0 index exists, writes four float ones per owner+44h output count. Otherwise starts from cursor, walks records by 7Ch using +4 time, data starts +20h (four floats per output element); before first key blends from one, between keys uses linear interpolation, after final key copies data. Some components are clamped to one on interpolation; not a blanket clamp of all four. Note the loop itself does not re-filter by type: actual resource ordering/grouping needs payload confirmation. These four-component factors feed later render arithmetic (e.g. 7C602D..7C6078), so preserve them as authored values rather than conflate with packed color conversion. Exact per-vertex channel meanings for all modes remain open.

Type 11 uses owner+54 count, +64 list, record time +4 and scalar +70. Accumulates scalar times duration for the elapsed intervals, returning ST0. 7C67FB calls evaluator then interface +24h returns two values used at 7C680D..7C6835 for a planar XY rotation. Do not infer degrees/radians without mapping the interface. Type 4 uses +58 count/+68 list; selects latest time-keyed record (within epsilon), computes a factor from current time divided by lifetime, bounded through the branches at 7C4FDB..7C5027, then repeated multiplication for each positive component count at +8/+10/+18. At 7C5089/50D5/511B multiplies an existing vector. Update calls it before the final transform. This is not established as a conventional drag differential equation or a velocity damper. Type 12 uses +5C count/+6C list, time and vector at +8/+10/+18, accumulates interval-squared * 0.5 weighted components into output vector. 7C69AD adds the result to the position being assembled. Treat as an authored displacement curve; do not conflate with the event acceleration integrator.

Type 13 uses +60 count/+70 list, walks timestamp +4 in order, latest reached record+74 DWORD replaces particle+98, age minus that timestamp writes +9C (then adds particle+AC). If no matching record, retains selector and uses current age. At rendering 7C600A, helper 7CBF90 (online 7AD750, PSUC 7DA620, ECX resource, nine stack args RET 24h) consumes selector, elapsed and normalized age, accesses 16-byte sequence records containing first/last frame and period, wraps positive period, computes clamped frame index, copies five pairs of DWORDs from 40-byte frame record to outputs. This strongly supports animated coordinate/frame selection, but exact atlas coordinates and resource type identity remain unvalidated. Not a child-effect spawn command.

## Child effects are separate from modifier event types

At particle creation 7C4333 initializes +A8 null. Descriptor+38 float is tested against epsilon, conditional 7C4364 requests 38h-byte object, 7C43B3 calls 7CCF90 with descriptor+38/+3C/+B4, flag mask 20000h, existing resource/interface references and position. 7C43C7 stores result to particle+A8. The update at 7C6A61 passes child, elapsed interval and assembled position to 7CC1E0; retirement calls cleanup/free at 7C6B7C/82 as already documented in PARTICLE-CAPACITY.md. This is an additional particle-owned object allocation/update/destruction path, not proof of every child effect subtype or of a specific probability interpretation for +38. The 38h allocation/constructor span is pinned for all three; deeper constructor not independently mapped in this increment. Density changes must account for child lifetimes and their resource costs as well as the primary record and render buffers.

## Reproduction

Run python3 research/compatibility/verify_ypd_modifiers.py /path/to/reference.zip /path/to/PSUC.exe. Local PASS on three exact profiles, prerequisite capacity verifier (30 spans, 21 edges), plus 39 modifier-related spans (128-bit SHA-256 prefixes backed by full file identity), 99 table entries, 54 direct edges. Exact locally executed Git blob 283c620f9f18dd9e8aebb0938051e1a51ae2c1d1 matches committed file. Manual interpretation of pinned bytes is not native execution. No actual YPD resource payload, Windows/gameplay, emitter stress or visual test, no runtime patches or schema changes. Do not extrapolate source-file layout into a resource writer until real assets can be validated.

## Atlas and secondary-object follow-up

[YPD-ATLAS-TRAILS.md](YPD-ATLAS-TRAILS.md) resolves the specific 38h-byte child as a per-particle circular trail history with emitter-owned 3D draw storage. It identifies the atlas cell/sequence layout, half-texel UV conversion, shared last-frame cache, trail clock and capacity coupling. Three-profile static verification PASS; no runtime or resource changes.
