# Native graphics settings and original launcher (AOTI offline)

Reference: owner-supplied PHANTASY STAR UNIVERSE Illuminus.zip. Offline executable SHA-256 `97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32`; online.exe SHA-256 `571f3ca2780d10561cb787b4a74dc610114e5167b310c2fc9474044acd32e8dc`. All addresses below are mapped VAs for the exact reference, not RVAs or original symbols. No executable bytes are distributed. Reproduce with `python3 verify_settings_native.py /path/to/reference.zip`.

## Native performance INI read

At 0x758D4B through 0x758F2D the reader passes section string at 0x858DE4 (performance), key string, immediate integer default and caller filename to GetPrivateProfileIntA (IAT 0x8531DC), then stores EAX into a global DWORD. API stdcall stack cleanup; the native function's overall ABI/name remains unclassified. Defaults below are missing-key defaults, not quality presets written by option.exe. The read is followed by clamps at 0x759333 onward. Source labels/choice mappings come from the supplied settings.tsv; deeper semantics are not established merely by the reader.

| Key | Default (stored) | Default push VA | Global VA | Known domain / interpretation |
|---|---:|---|---|---|
| RATE | 0 | 758D4B | A6B158 | 0..2; High/Medium/Low effect detail |
| INT | 2 | 758D66 | A6B15C | 1..4; frame skip displayed 0..3 |
| LOW_TEX | 0 | 758D81 | A6B164 | 0..2; Normal/Reduced/Compressed |
| CLIPPING_SCENE | 2 | 758D9C | A6B168 | 0..2; Near/Medium/Far |
| CLIPPING_OBJECT | 2 | 758DB7 | A6B16C | same choice encoding |
| CLIPPING_ENEMY | 2 | 758DD2 | A6B170 | same choice encoding |
| CLIPPING_PLAYER | 2 | 758DED | A6B174 | same choice encoding |
| CALC_MOTION | 1 | 758E08 | A6B178 | 0..1; CPU/Hardware |
| POSTEFFECT | 1 | 758E3E | A6B180 | 0..1; Off/On |
| LOD0 | 16 | 758E59 | A6B184 | 6..64; high-LOD count |
| LOD1 | 20 | 758E74 | A6B188 | 0..32; low-LOD count |
| LODBUF | 8 | 758E8F | A6B18C | 0..32; model display buffer |
| MIPMAP | 1 | 758EAA | A6B190 | 0..1; Off/On |
| ANISOTROPIC_FILTER | 1 | 758EC5 | A6B194 | 0..1; Off/On |
| SHADOW_LEVEL | 0 | 758EE0 | A6B198 | 0..5 in supplied option schema; no clamp in this block |

Examples: RATE clamp 0x759333..0x759381, INT clamp 0x759387..0x7593D4, CLIPPING_SCENE clamp 0x75942C..0x759483, LOD0 clamp 0x75971D..0x759785, LODBUF clamp 0x7597F8..0x759861. Additional keys found in the same block: ANTIALIASING (default 0, site 758E23, A6B17C), SHADOW_OBJ (default 0, site 758EFB, A6B19C) and SHADOW_TARGET (default 0, site 758F16, A6B1A0). Not exposed by the supplied schema; do not invent quality labels or enable them without tracing their downstream uses. Native AA is not established as MSAA or equivalent to the plugin's feature.

The initial reader-only investigation did not establish downstream behavior. The subsequent consumer investigation below resolves part of that boundary; the earlier defaults and clamp evidence remain valid.

## Original launch path

In online.exe, conditional branch at 0x4021A9 selects online vs offline path. Online path references `\\PsuIlluminus.exe` at 0x47F70F and `-PSU` at 0x47F721; offline path at 0x402222 references `\\PsuIlluminusOff.exe` at 0x47F726 and at 0x402276 references `-PSU -OFF` at 0x47F73B. Both converge on call to wrapper 0x40289C (call site 0x40229C); wrapper invokes ShellExecuteA thunk 0x47E2C8 / IAT 0x48C71C. Wrapper receives EAX (object), EDX (path), ECX (parameters) and returns EAX; original symbol not recovered. There is a separate ending path at 0x402534 using a formatted command line and CreateProcessA (call 0x4025A0). No need to replicate either path. Editor opens the original online.exe and leaves mode selection and required arguments to it. Verified statically, not a runtime launch pass.

## Downstream configuration consumers

Reference identity remains the pinned offline executable above. See [settings-consumers.tsv](settings-consumers.tsv) for 18 input fields and their first runtime destinations and [settings-calls.tsv](settings-calls.tsv) for 28 observed direct call edges. The supplemental verifier is read-only:

```sh
python3 research/aoti-offline/verify_settings_consumers.py /path/to/reference.zip
```

### Configuration lifetime and translation

0x758510 zeroes 0x90C bytes at 0xA6AAB8; 0x758530 is a no-argument getter returning that address in EAX. This is why raw absolute references to the individual INI globals stop at the reader/clamps. Startup at 0x476E0C passes ESI = 0x9A3AEC to 0x5CB560, which initializes a runtime graphics settings record. The configuration source offsets are relative to 0xA6AAB8. The runtime offsets in the table are relative to the owner specified, not to the getter result. These are researcher labels, not recovered names. 0x5CB560 preserves ESI as an input, saves EBX/EBP/EDI and returns with plain RET. No inferred whole record size.

- RATE at 0x6A0 is reversed in the runtime record (+0x0C): stored 0/1/2 -> runtime 2/1/0. 0x49AF50 (EAX record pointer, ST0 result, plain RET) reads that field and returns 1.0 / 0.66 / 0.33 for High / Medium / Low. 0x49B30E calls the helper. This is a scalar, not a measured percentage of particles, polygons or GPU cost.
- INT at 0x6A4 copies to runtime +0x10 (zero fallback 2). At 0x76EE72..0x76EE81 a native object receives integer 60 / INT at +0x5E0. At 0x5ED71C the four-way dispatch at 0x5ED7B8 selects 60, conditional 30 or 25, 20, or 15. The second case calls 0x75B490 and subtracts five from 30 if AL is nonzero. The result is stored at 0x9A3830 and used in subsequent timing calculations. Do not equate every rate choice with only a visual render-skip operation, or infer the cause of the 25 branch without further analysis.
- LOW_TEX, CLIPPING_SCENE, CLIPPING_OBJECT, CLIPPING_ENEMY, CLIPPING_PLAYER and ANTIALIASING map allowed 0/1/2 values unchanged to runtime +0x14/+0x18/+0x1C/+0x20/+0x24/+0x2C. CALC_MOTION copies 0/1 to +0x28. POSTEFFECT, MIPMAP, ANISOTROPIC_FILTER convert nonzero to bytes at +0x03/+0x08/+0x09.

### Distance thresholds

Scene distance at 0x534E7C reads runtime 0x9A3B04; Near/Medium/Far select floats 0.7/0.85/1.0 at 0x9099B0/0x909AA4/0x909994, multiplied by 1500 (0x909A8C) and stored at 0x96D018. Thus one initialized threshold is 1050/1275/1500 game units. 0x54D6F7 reads the same option but has additional object-ID and context-dependent overrides, so this is not a universal hard cutoff. Object path 0x514512 selects those same factors as immediate float values and multiplies the ST0 result of virtual slot +0x158 (EDI object; native identity unresolved). Enemy path 0x61FFF0 multiplies the same factors by 400 at 0x96EE5C and two table values 0.875/0.125 at 0x96EE60, giving base thresholds 350 and 50; it stores scaled values at object EBP+0xA78/+0xA7C. The owner class and exact usage of each threshold are not yet mapped. Player clipping's copied runtime field (+0x24, 0x9A3B10) is known, but its downstream distance calculation is not. The verifier explicitly ties each absolute read to runtime record base + named field offset. This corrects the initial consumer attribution, which was displaced by one DWORD.

### Model list and allocation limits

0x4770A2..0x4770DB reads LOD0 into ESI, LOD1 into EDI and LODBUF into EDX, computes EDX += ESI, and passes the sum in EAX to 0x542500 and 0x5424D0. The former stores a lower-bounded (6) reserve threshold at 0x96D030, the latter clamps allocation limit to 6..96 and stores 0x96D02C. Both return immediately if global 0xD5DE9C is already nonzero. 0x542879..0x54288C allocates 12 * allocation-limit bytes via 0x7537B0 with alignment 0x20. 0x46C174 subtracts the reserve threshold from the allocation limit and passes the difference to 0x5421A0. This verifies a count contribution, not a count of bytes or VRAM. The full pool record semantics remain incomplete.

0x4F32C0 takes ECX = LOD0 and EAX = LOD1; clamps the former 6..64, floors the latter at zero and caps their sum at 100. Stores 0x96BD5C/0x96BD60 and clears 0xD5D9E8, returns plain RET. 0x4F31A7 and 0x4F31BB load the two limits, and 0x4F31E4 compares the list traversal counter to the selected limit. These are model list limits, not unconditional guarantees of that many visible characters. The native INI's LOD1 upper clamp of 32 remains in force before this helper.

### Texture loading and shadow fields

Runtime LOW_TEX at 0x9A3B00 is pushed as the third stack argument to 0x75CEF0 at 0x4A5FFB. The wrapper passes four arguments to 0x773F10 (ECX object at 0xA6BE88, RET 0x10). Mode 0 leaves a flag word zero at 0x77411C..0x774147; modes 1 and 2 both set 0x8000, then 0x77414E ORs bit 0 and 0x77416B forwards the flags to 0x71EF20. Other code can temporarily substitute modes 3/4/5; these are not selectable INI tiers. This is a verified distinction between Normal and Reduced/Compressed at this boundary, not proof of a specific texture conversion, compression format or memory saving, and not proof that the two reduced modes are identical everywhere.

SHADOW_LEVEL zero bypasses the native setup path at 0x5D020A..0x5D0212. At 0x5D04E9..0x5D050C three source DWORDs are copied to the ESI object's +0x88/+0x8C/+0x90 for SHADOW_LEVEL/SHADOW_OBJ/SHADOW_TARGET. This establishes field destinations but not category masks. Hidden ANTIALIASING is clamped to 0..2 and copied to runtime +0x2C; its actual sampling behavior remains unverified. None of these hidden settings is newly exposed. The exact motion calculation path, player clipping, filter strength, texture flag interpretation, individual effect and shadow behavior require further tracing or native capture. The previous tooltip claims are refined only where downstream evidence exists.

### Verification

On the supplied archive: all 18 first field-consumer reads, 28 direct call edges and explicit branch/constant receipts passed. No native game execution was performed. Addresses and source fields are verified; inferred names, exact owner identities and runtime coverage remain qualified.

## Expanding original quality limits: capacity receipts

Reproduce the new read-only evidence with `python3 research/aoti-offline/verify_settings_capacity.py /path/to/reference.zip`. All addresses below use the same fingerprint as above; no claims of runtime acceptance.

**Effect detail.** The float returned by 0x49AF50 is stored to 0x96A8E4 at 0x49B39C. RTTI vtable 0x8AD758, COL 0x912F18, type descriptor 0x9A8704 identify `TDepthOfField`; virtual slot +0x10 is 0x49D980. At 0x49D9A7 this routine converts the active five-DWORD parameter block's +8 to float, multiplies by 0x96A8E4, and calls the original float-to-integer helper 0x7EB44C (0x49D9B0). Nonpositive counts bypass the passes. The loop at 0x49DF31 adds the parameter +4 to a float offset and decrements its count before jumping back to 0x49DBD0. Increasing the multiplier is therefore an experiment in extra original depth-of-field passes, not a generic geometry/particle detail increase and not necessarily a visual quality improvement. The RATE tier also selects flags at 0x49B313 onward; preserve those native flags. Medium/Low and every shared 1.0 constant should remain unchanged if a higher High multiplier is tested.

**Distance.** The candidate extension should scale the operands in the four known paths separately: scene initial threshold (0x534E94/0x534EA9/0x534EBE), normal scene multiplier (0x54D705/0x54D70D/0x54D715), object immediate tiers (0x514526/0x51452F/0x514538), enemy tiers (0x61FFFD/0x620005/0x62000D). 0x54D72F discards the normal tier and forces stock 1.0 in certain game states; preserve that and the special object-ID early returns. Shared float data at 0x909994, 0x909AA4, 0x9099B0 and 0x909A8C must not be globally edited. No decoded direct absolute reference to the player tier at 0x9A3B10 was found in the current disassembly; indirect use remains possible. Do not advertise player scaling.

**LOD.** The 96-entry limit is not the only relevant bound. 0x53CF26 multiplies the reserve threshold at 0x96D030 by 0x34800 (215040 bytes) and passes that size plus alignment 0x20 to 0x753960 at 0x53CF47. This backing allocation alone is 5,160,960 bytes at the default reserve of 24, or 20,643,840 bytes at 96. It is not the complete cost of a model. 0x5421C3 compares an additional count plus object ESI+0x24 to 96, rejects larger requests, and 0x542213 computes count * 0x190 + 4 before allocator call 0x542222 -> 0x753790. Constructor/destructor identities 0x53D000/0x53D380 are passed to the vector helpers. 0x46D790 saves the allocation limit at 0x968250; 0x46D7AA can temporarily set it to 11. Restore 0x46D853..0x46D892 re-applies the original 96 clamp. 0x46FDBA computes 11 minus reserve before calling 0x5421A0. These are independent lifetime/capacity dependencies, not UI limitations.

The low-detail input LOD1 at 0x4770B2 is read into EDI, separately from LOD0 in ESI and LODBUF in EDX. 0x4770D3 transfers EDI to EAX and ESI to ECX before calling 0x4F32C0. An opt-in override at that single read could request up to 64 low-detail models while retaining the native 100 combined list budget (e.g. high 64 + low 64 is reduced to high 64 + low 36). This does not enlarge the high-detail reserve or either native allocation. The list traversal at 0x4F3180..0x4F32BF uses linked records and limits; actual population and downstream rendering still need Windows validation. Do not raise high LOD 64, pool 96 or total 100 until all writers, capacities and special-mode restore paths are traced. No larger capacities are enabled on main in this research change.

All capacity receipts passed against the supplied archive, including RTTI identity, pass-count loop, native LOD inputs, auxiliary allocation and restore path. The GUI intentionally uses short descriptions; these implementation details belong here.

## Further native consumers: texture formats, model detail, motion, post effects

Reproduce with `python3 research/aoti-offline/verify_settings_remaining.py /path/to/reference.zip`. The verifier runs read-only against the pinned offline executable. These are native research results, not changes to original game behavior.

### LOW_TEX: format selection, not just a quality flag

The earlier 0x774131/0x774140 observation (modes 1 and 2 both set 0x8000) now has a downstream consumer. The call at 0x77416B reaches 0x71EF20, a plain RET routine taking eight stack arguments (caller removes 0x20). When the descriptor at ESI+0x18 is nonzero, its low byte minus 2 indexes the 19-entry byte table at 0x71F134; values 0/1/2 select the three targets at 0x71F128.

- Descriptor types 2, 5, 19 use 0x71F066. Flag bit 0x8000 selects DXT1 (0x31545844).
- Types 4 and 20 use 0x71F075. The same flag selects DXT3 (0x33545844).
- Without the compression flag, those branches test 0x10000 and select format 0x1A if set; otherwise the initially zero format value is retained on this route.
- Other types use 0x71F092, which selects format 0x15 (D3DFMT_A8R8G8B8). The 0x1A format is D3DFMT_A4R4G4B4.
- EBX carries the selected format to 0x71F0B3, then 0x71F0C1 calls 0x73F130. This is a jump thunk through IAT 0x853458, identified from the original PE import directory as d3dx9_33.dll!D3DXCreateTextureFromFileInMemoryEx. The format argument is therefore verified, not inferred solely from the FourCC. If descriptor +0x18 is zero, the alternate path calls the non-Ex D3DXCreateTextureFromFileInMemory thunk at 0x73F136 (IAT 0x853454).
- The Ex call passes the local mip-level request (initialized to -1 and changed to 0 on some earlier mode branches), Usage=0, Pool=1 and the selected format. This call site alone does not establish global MIPMAP or ANISOTROPIC_FILTER behavior. It does not prove every texture is compressed, that any compression ratio is realized, or the difference between the Reduced and Compressed labels elsewhere.

The earlier generic flag wording is superseded by this concrete format selection. No changes to loading, compression or texture dimensions are authorized by this evidence alone.

### RATE: a separate player-model detail consumer

The original rate tier is not just depth-of-field. In the function beginning 0x420770, the object held in ESI receives a subobject vtable 0x89E258 at +0x50 (0x4207B3). Its complete-object locator 0x90D320 and type descriptor 0x9A5D48 identify `TObjLODModelPlayer`. The +0x50 table is a subobject, not the primary table; original constructor name and full ABI are not recovered.

With EBX=0 (0x420793), and nonnull ESI+0x1E8, 0x420807 reads the runtime RATE DWORD at 0x9A3AF8. High (runtime 2) reads a signed WORD from that pointer into ESI+0x1F0; Medium (1) stores half the signed count, rounded toward zero; Low (0) stores zero. The count is initialized to zero at 0x4207E4. Positive counts feed an allocation of 0x2C * count + 4, at 0x420857 -> 0x753790; constructor/destructor callbacks are 0x420450/0x5E9310 at 0x42086C..0x42087F. Thus High already retains the source count in this consumer; allocating more records does not establish the presence of additional source records. The record contents and visual effect remain unresolved.

This is a reason to keep the proposed DoF extension separate from a general RATE override. Do not globally raise the native tier or scale an asset-derived count above its source.

### CALC_MOTION: CPU-mode model storage and loading gates

Native helper 0x4F52B0 (EAX = runtime configuration pointer, result AL, plain RET) returns true only when byte +7 and DWORD +0x28 are both zero. At 0x4F6B1C the caller loads EAX=0x9A3AEC and calls that helper; its result selects a 0x10 or zero flag passed with EDI and ESI to 0x726020 at 0x4F6B32 (caller cleans 12 bytes). The +0x28 field is the verified CALC_MOTION copy.

Related paths 0x4F5710, 0x4F5E69 and 0x555728 read absolute 0x9A3B14 (runtime +0x28); nonzero bypasses the respective allocation/check paths. The first also tests +7, global bit 0x10 at 0xA6C758 and a nonnull ESI; it allocates 0x1C bytes and may call 0x726020 with flag 0x10000. The second scans 0x14-byte entries for flag 0x200 only in the permitted path; the third conditionally allocates 0x258 bytes. These confirm separate paths and resource differences, but not every shader, CPU vertex transform or animation calculation in the mode. Do not infer that choosing Hardware always bypasses CPU work.

### POSTEFFECT: four distinct flag gates

The copied byte at 0x9A3AEF (+3) participates in guarded flag clears:

| Read | Destination DWORD | Clear mask |
|---|---|---|
| 0x49DFB1 | 0xD5CFFC | bit 0 |
| 0x49F15B | 0xD5D004 | bit 4 |
| 0x4A25DD | 0xD5D020 | bit 0 |
| 0x4B2B7D | 0xD5D068 | bit 0 |

Each clear occurs only on a nonzero settings byte and after additional context predicates. The flag destinations are verified; the complete list of original effects and capability dependencies are not. The tooltip remains the short existing description.

### Outstanding settings investigation

- Player distance: runtime +0x24 is mapped; no confirmed distance consumer. Do not include players in the experimental distance multiplier.
- MIPMAP and ANISOTROPIC_FILTER: runtime +8/+9 mapped; sampler-state and mip-level consumers, per-material rules and native anisotropy maximum remain unverified.
- Native ANTIALIASING, SHADOW_OBJ and SHADOW_TARGET: copied/clamped fields only; do not expose options or assume the native AA modes equal the plugin MSAA modes.
- Shadow coverage: existing zero gate and three fields mapped; category selection/masks and pass limits unresolved.
- Model capacity: further indexing, allocation and special-mode lifetime investigation required before raising high-detail caps.

Verifier passed the format table, both original D3DX import names, RTTI player-model identity/count paths, motion gating and four post-effect flag paths. Runtime measurements remain outstanding. No settings UI changes or executable changes in this research-only commit.

## Player capacity follow-up

See [PLAYER-CAPACITY.md](PLAYER-CAPACITY.md) for the verified 100-record embedded bank layout, RTTI-backed drawing resource owners, reserve arena and destruction/special-mode paths. The high-detail option can be extended within the existing 96-resource/100-list capacities; exceeding those capacities is a separate structural change.

## RATE effect/particle follow-up

[Three-build RATE research](../compatibility/SETTINGS-RATE-PROFILES.md) resolves the four direct runtime-tier reads, including TYPDSystem +C0h returning the quality scalar to a conditional particle-generation path. TBlur/TLensflare/TVolumeShadow/TScreenSwing flags select or suppress specific native passes. The TObjLODModelPlayer 44-byte auxiliary allocation retains/halves/zeros a source count, but does not establish polygon detail. A later lens-flare callback has a High-tier branch difference in offline versus the two other images. See pinned verification and limitations in the cross-build document.

## POSTEFFECT owner follow-up

[Cross-build POSTEFFECT evidence](../compatibility/SETTINGS-POSTEFFECT.md) resolves the four flag owners as RTTI TGlare, TLensflare, TScreenSwing and TTransparent and confirms the associated rendering masks. The preceding historical gate table is retained. This is not a universal post-processing switch; RATE and other native effect controls remain separate. The original setting and startup lifecycle are unchanged; Windows A/B remains required.
