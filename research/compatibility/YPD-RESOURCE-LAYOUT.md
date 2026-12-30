# YPD resource structure, emitter factory and primitive modes

Refs #44/#3/#2/#82. Follow-up to [PARTICLE-CAPACITY.md](PARTICLE-CAPACITY.md). Exact three supplied executable SHA-256 identities, earlier online-named aliases equal. Preferred-image VAs. Static read-only evidence, not a validated asset decoder. The earlier static pass lacked original assets. The supplied original corpus has since been extracted: see [verified event table, cue associations and authored parameters](ORIGINAL-ASSET-CORPUS.md#verified-event-lookup-and-nested-resource-association). The actual 49-entry PC event table maps by ordinal to the sole YPD0 member in each nested AFS/NMLL. This supplements, not replaces, the native instruction receipts below.

| Boundary | Offline | Earlier online | PSUC |
|---|---|---|---|
| Resource constructor | 7CB130 | 7AC8F0 | 7D97C0 |
| Loader call | 4A6061 | 4A5FC5 | 4A9145 |
| First typed-object factory | 7CA950 | 7AC110 | 7D8FE0 |
| Emitter factory | 7CAA50 | 7AC210 | 7D90E0 |
| Ordinary emitter ctor | 7C3770 | 7A4F30 | 7D1D90 |
| Render-buffer factory TYPDSystem +70h | 4AECE0 | 4AEC50 | 4B1E80 |

The constructor takes ECX=this, four stack DWORDs, RET 10h; returns this. Offline caller allocates 4Ch bytes. The parser tests four bytes against YPD0 via 7E8310; if equal, consumes the magic and a version DWORD. If signed version >=27, reads an extra DWORD into owner+34h (otherwise -1). Version >=20 reads a timing-base DWORD into +38h (otherwise 300). Without matching magic it leaves version=0 and does not advance past magic/version. This is not a rejection of other data, nor evidence every historical version works. The timing interpretation is supported by 7CAC33..7CAC6F, which scales three source fields by a runtime rate and divides by owner+38h. Do not call it milliseconds without further evidence.

After the version fields, the constructor derives two nested offset-table bases. For each, reads count n, then uses n+1 DWORDs at the immediately following table T, with data base D=T+4*(n+1). The first table's terminal offset T[n] locates the second table count relative to D; the second terminal offset locates a counted typed-record section. In this section the native code reads a count and loops over records with signed type DWORD and signed byte-length DWORD, advances over header 8 bytes and payload by 4*trunc(length/4). First collection creates objects through 7CA950 and publishes pointer array owner+1Ch, count +18h; next collection uses 7CAA50 with array +24h, count +20h. A nonzero fourth constructor argument bypasses the factory calls but still locates records. The final count and following pointer become owner+28h/+2Ch. The constructor retains source pointers rather than copying all payloads. No explicit file-length argument or comprehensive malformed-data validation established. This description is recovered pointer arithmetic for well-formed data, not a safe parser contract; actual bytes needed to confirm section meanings, offset conventions, alignment, and version coverage.

Emitter factory 7CAA50 takes ECX=resource owner and four stack DWORDs (interface, type, size, payload), RET 10h. Nonpositive size or type -1 leads to 8-byte placeholder path. Type 0 allocates 74h bytes and invokes ordinary emitter constructor, type 1 allocates 1Ch bytes and invokes 7C33B0. Type -2 calls the interface +B8h route after resolving first payload DWORD; other types outside -2..1 dispatch interface +BCh with transformed type (-3-type). These are dispatch relationships, not complete named effect categories. No assumptions about arbitrary input validity or plugin admission.

## Ordinary emitter's typed records

The constructor saves the descriptor pointer at +8h, sets +0Ch=descriptor+B8h, and reads descriptor+9Ch as count of 7Ch-byte records. Each record starts with a DWORD type; direct lookup at 7C3802 has the following 15 observed mapping values (not a proven upper bound on accepted input):

    type   0  1  2  3  4  5  6  7  8  9 10 11 12 13 14
    group -1  0  0  0  1  2  2  2  2  3  3  4  5 -1  3

For nonnegative table result, sets the corresponding bit of owner+30h; initial bitmask=1. Counts types 11,4,12,13 separately at owner+54h,+58h,+5Ch,+60h, then allocates DWORD index lists at +64h..+70h, fills indices in original order. First type-zero record index saved at +50h (initial -1). Counts reset when filling index lists. No type-bound check shown in this constructor. Meaning of each modifier group remains unresolved. Existing emitter flags/capacity fields from PARTICLE-CAPACITY.md are independent of this list.

## Rendering mode dispatch

TYPDSystem +70h accepts four stack DWORDs, RET 10h. First index bounded unsigned 0..7. Two indices per constructor; four original RTTI classes verified, not invented abbreviations. The allocated draw object sizes are 24/20/24/20 bytes, with separate CPU element buffers sized by count.

| Index | Original RTTI class | Bytes/element | Offline constructor | Earlier online | PSUC |
|---|---|---:|---|---|---|
| 0,1 | TYPDDrawPrimitive2DPC | 12 | 4A3370 | 4A32D0 | 4A6380 |
| 2,3 | TYPDDrawPrimitive2DPCT | 20 | 4A3560 | 4A34D0 | 4A6580 |
| 4,5 | TYPDDrawPrimitive3DPC | 16 | 4A3780 | 4A36E0 | 4A67A0 |
| 6,7 | TYPDDrawPrimitive3DPCT | 24 | 4A3A40 | 4A39A0 | 4A6A70 |

The names and strides correspond to 2D/3D, position+color and position+color+texture-coordinate data; exact per-field packing should be verified from pointer-descriptor methods. Offline 2DPC init 4A3470 writes 36-byte per-element channel-pointer descriptors; two float position pointers, four byte addresses in reverse order within packed color DWORD and shared pointers into object+10h/+14h. PSUC 4A6490 preserves this structure, but its 2DPC and 2DPCT constructors explicitly zero scratch fields +10h/+14h and +10h respectively where earlier constructors do not. This is a verified initialization difference, not an enlarged class or claim of visible fix. The existing particle count still determines allocation size. Textured mode requires independent treatment from untextured; do not generalize shader replacements or soft-particle handling across all modes without stage/vertex contracts.

Emitter descriptor+18h selects geometry branches (0/1/2 and fallback). A resolved resource can take a separate path avoiding the ordinary buffer factory. Otherwise owner+48h is chosen from 1, 3 or 4 on the observed paths depending on geometry and flag 20h; +44h records another selection. Descriptor flag 20h and resource presence select mode indices, with independent predicates on flags 2h/8h/10h and optional +74h factory path. Capacity-dependent requests pass owner+28h * owner+48h; a separate auxiliary request uses mode 5 or 7. Preserve the source-dependent branches rather than assume every particle is a four-vertex textured billboard. Actual render topology and complete dynamic factory types require further inspection.

## Verification

Run python3 research/compatibility/verify_ypd_layout.py /path/to/reference.zip /path/to/PSUC.exe.

Local PASS for all three full executable SHA-256 identities and duplicate alias equality: 27 instruction-span digests (128-bit SHA-256 prefixes backed by full file hashes), three magic strings, 81 table entries (15+4+8 per profile), 21 direct call checks, 12 RTTI class identities and allocation-stride signatures. Exact tested Git blob fa7a568a8bfed5c051746a15b818a0d9e0e2c4f8 matches committed file. Initially attempted the earlier PSUC emitter relocation delta for the resource constructor; corrected to separately verified +E690h for that family, +E620h only for emitter family. A post-commit metadata fetch had an extra unsupported argument; corrected and confirmed blob equality. No original YPD payload, runtime execution, resource allocation stress, shader or gameplay tests. No new runtime, INI or asset changes.

## Follow-up: channel descriptor and primitive submission contracts

The first typed-object factory (7CA950/7AC110/7D8FE0) is now separately pinned: type 0 allocates 50h and calls constructor 7CB790 (offline), type 1 allocates 24h and calls 7CA3F0, other values allocate 8 and initialize through 7CD180 with -1. The parser's first factory edge is checked as well as the second. Modifier list type table is now independently checked, ordered 11,4,12,13 across all three images. No actual source resource supplied; don't infer first collection's complete object semantics.

All four primitive classes expose virtual +4 initialization (ECX=this, one stack pointer to caller-supplied descriptor array, RET 4, AL success), +8 draw (ECX=this, plain RET) and +Ch post-draw handling. All initialize from buffer owner+4 and element count owner+8; null buffer fails. Each element gets nine DWORD pointers (stride 24h, 36 bytes). Source storage layout and pointer assignment are:

| Class | Source X,Y,Z | Source U,V | Packed color offset | Descriptor shared destinations |
|---|---|---|---|---|
| 2DPC | 0,4 | none | 8 | Z -> owner+14h, U/V -> owner+10h |
| 2DPCT | 0,4 | Ch,10h | 8 | Z -> owner+10h |
| 3DPC | 0,4,8 | none | Ch | U/V -> owner+10h |
| 3DPCT | 0,4,8 | 10h,14h | Ch | none |

Positions, UV and shared destinations correspond to descriptor+0/+4/+8/+Ch/+10h. The four remaining pointers at descriptor+14h..+20h address packed color bytes in reverse order (+3,+2,+1,+0 relative to the color DWORD). Thus even an untextured/2D class presents all nine pointer slots to the producer; unused channels share owner scratch addresses instead of having actual per-vertex storage. Do not interpret those addresses as independent channels or as real 3D depth for screen-space draws. Offline 2DPC/2DPCT constructor scratch initialization differs from PSUC as previously noted.

| Boundary | Offline | Earlier online | PSUC |
|---|---|---|---|
| 2DPC descriptor builder | 4A3470 | 4A33D0 | 4A6490 |
| 2DPCT descriptor builder | 4A3660 | 4A35D0 | 4A6680 |
| 3DPC descriptor builder | 4A3880 | 4A37E0 | 4A68B0 |
| 3DPCT descriptor builder | 4A3B40 | 4A3AA0 | 4A6B70 |
| 2DPC draw | 4A3540 | 4A34A0 | 4A6560 |
| 2DPCT draw | 4A3750 | 4A36C0 | 4A6770 |
| Shared 3D draw | 4A3A00 | 4A3960 | 4A6A30 |
| 2D primitive sink | 71D160 | 719450 | 746E20 |
| 3D primitive sink | 71DD40 | 71A030 | 747A00 |

2D draw forwards (1,buffer,count,shared depth) to its sink, caller removes 10h bytes. The 3D classes share the same virtual draw body and forward (1,buffer,count) to a different sink, caller removes Ch bytes. Both return without draw when buffer null. The integer first argument is a native mode value, not directly established as D3DPRIMITIVETYPE. 2D sink computes projected Z from the shared depth (offline 71D18A calls 71D0E0) and inserts RHW=1 in one observed path; 3D sink copies actual XYZ. Both observed untextured conversion branches rotate packed color DWORD right eight bits (e.g. native RRGGBBAA -> D3D-style AARRGGBB), before submitting staged vertex data. The corresponding conversion instruction windows are identical across all three profiles. This is not proof that every downstream color path uses that conversion, nor that a general shader replacement should rotate color again.

3D descriptor initialization also saves/restores a matrix/state selection and chooses a context-dependent transform before setting vertex state (offline 4A3899/4A3958/4A3965 and 4A3B59/4A3C1C/4A3C29); exact transform space/handedness at every caller not established. The 2D and 3D paths should remain separate for UI scaling and soft-particle treatment. Only an eligible 3D draw with known depth/alpha/texture state should enter scene-depth softening; 3D class alone does not establish transparency, material contract or actual occlusion. No new hook or policy installed. Renderer C and timing B should preserve original descriptor ownership (pointers into allocated buffers and shared scratch), and not replay the builder as if it were a pure draw operation. Further state/finish and final D3D topology investigation remains useful.

Reproduction: run python3 research/compatibility/verify_ypd_primitives.py /path/to/reference.zip /path/to/PSUC.exe. Local PASS on three profiles, running the updated layout verifier as a prerequisite (30 layout spans, 93 table entries and 24 direct-call checks), then 30 additional span receipts (including duplicated shared 3D draw spans), 12 virtual draw-slot/edge checks, six explicit color-conversion sequences. Exact tested blobs: verify_ypd_layout.py 9a85b4465b98213e64e06f1c1d96c39699f57bd2 and verify_ypd_primitives.py 84e7b28ab77b96fd533db209cd7bafb97b0b2d8d. Earlier committed work was already present at 2bcd368 when this continuation began. Reproduced prior verifier and extended it, not a claim of new asset decoding. Original YPD payloads have subsequently been structurally checked in [the asset corpus](ORIGINAL-ASSET-CORPUS.md); actual shader/topology runtime captures, Windows and native execution remain separate validation requirements.

## Modifier follow-up

[YPD-MODIFIERS.md](YPD-MODIFIERS.md) maps all 15 group entries and 14 chronological dispatch targets, the timed randomization/integration and five specialized evaluators. It identifies the integer sequence selector and separate 38h-byte child allocation. Same normalized dispatch across all three profiles; original asset record counts are now checked in [the corpus](ORIGINAL-ASSET-CORPUS.md), while exact artistic semantics remain unvalidated.
