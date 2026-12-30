# Configuration alias census and motion-calculation paths

#44, pinned AOTI offline executable only. This supplements SETTINGS-FINAL-CONSUMERS.md and SETTINGS-NETWORK-STORAGE.md. No patch, settings application change, or game execution.

## Bounded alias investigation

Rather than just searching for the final absolute field addresses, inspect the direct callers of the shared getter 0x758530 and every literal of runtime-record base 0x9A3AEC in the file-backed .text section. The verifier scans raw E8 rel32 candidates and compares the complete set with 89 manually reviewed disassembly sites. No absolute literal of the getter itself was found in .text; three literals of config base 0xA6AAB8 are reader/init/getter operands. The groups in the verifier preserve the reviewed sites and their immediate use; they are not a general interprocedural pointer-analysis engine.

| Getter call group | Count | Known use |
|---|---:|---|
| Aspect / widescreen | 35 | +0x644 (derived slot flag) |
| Runtime config initialization | 19 | 0x5CB560 block, including +0x8 SERVERSAVE, +0x6BC player and +0x6C4 AA |
| LOD | 3 | +0x6CC/+0x6D0/+0x6D4 |
| Log | 2 | +0xC gate, +0x220 path |
| Window/mouse | 7 | +0x634, one also +0x14 |
| Screenshot | 2 | +0x428 |
| Keyboard | 1 | +0x52C |
| Shadow | 2 | +0x6E0 and constructor copies |
| Resolution | 2 | +0x630 |
| Account | 2 | +0x4 |
| Path copy | 1 | five path fields |
| VSync | 1 | +0x63C |
| Audio | 9 | INT and audio configuration |
| Gamepad | 2 | +0x648 table, +0x698/+0x69C axes |
| Discarded result | 1 | 0x564513, EAX immediately replaced by stack LEA |

All 18 runtime base operands are accounted for at their immediate boundaries:

- 13 MOV EAX,base sites pass the pointer to 0x46D910, which reads only DWORD +0x10 (INT); the timing helper returns FPS, not an alias. Its dispatch includes 60, 30/25, 20 and 15.
- 0x476E0C loads ESI and calls 0x5CB560, the initializer. This routine initializes individual fields, not a broad memcpy. The 0x5CB6D5..0x5CB760 block explicitly copies player clipping, motion, antialiasing, post effects, PASSWORD and SERVERSAVE.
- 0x49B303 -> 0x49AF50 uses only +0xC (effect quality scalar).
- 0x4F6B1C -> 0x4F52B0 tests byte +7 and DWORD +0x28 (motion).
- 0x5CCF75 and 0x6C9C60 read the first runtime byte directly.

No additional positive consumer of SERVERSAVE, CLIPPING_PLAYER or ANTIALIASING emerged from these known base-pointer flows; neither a direct configuration getter access outside initialization nor an absolute runtime-field operand was found for them. COLOR_MODE and WORDWRAP likewise have no new identified getter consumer. This improves the bounded evidence substantially, but does not establish that every alias, address arithmetic, relocation, data pointer, or runtime-generated access has been excluded. Keep unresolved settings marked partial. Do not equate their status with proven inert behavior.

## CALC_MOTION: original CPU deformation resource policy

0x5CB6F7 reads config +0x6C0 and assigns runtime +0x28 to 1 for stored 1, 0 otherwise (normalized 0/1). ESI is runtime owner, EBX=0, EBP=1, EDI=2 established by 0x5CB560. Runtime 0x9A3AF3 is the separate +7 special-mode gate. 0x4F52B0 (EAX runtime pointer, AL result, plain RET) returns true only when both +7 and +0x28 are zero.

Do not conflate this option with D3D9 device creation. 0x75F421 initializes native usage DWORD 0xA6C758 to 0x208. Device routine 0x75FA90 attempts behavior flags 0x40, 0x80, then 0x20, unless input record +0x18 bit 4 excludes the first two; it may retry with depth format 80. Existing-device guard is in 0x75FC10. Successful 0x20 attempt at 0x75FB01 or 0x75FB6A sets 0xA6C75C=2 and adds bit 0x10 to 0xA6C758. That is a separate device fallback (D3DCREATE_SOFTWARE_VERTEXPROCESSING); the configuration choice is a per-model calculation policy.

### Native allocation and update boundaries

0x4F5E60 (EDX model pointer, AL, RET) rejects when special-mode byte, CALC_MOTION runtime DWORD or usage bit 0x10 is nonzero. It also requires model +0x3C array and positive count +0x38, scanning 0x14-byte records for flag 0x200. This is an eligibility gate, not a blanket switch for all geometry. Both 0x4F3F1E and 0x497211 call it before the conditional resource builder.

0x4F5700 (EAX flags, ESI model, EDI output pointer, one stack output pointer, RET 4) repeats the runtime and device gates. When eligible it allocates a zeroed 0x1C-byte descriptor at *EDI, calls 0x726020(descriptor,model,0x10000), and ORs internal flag 0x10 into flags. It computes secondary allocation size via 0x7331E0(model,flags), allocates aligned 32 via 0x7537B0, and constructs it through 0x730B50. Failure of the aligned allocation releases the first resource via 0x726480 and frees the descriptor. First descriptor allocation failure can continue without that descriptor/flag; do not claim all allocation failure paths are safe.

The two observed callers store the resource pointers in distinct owners: +0xE0/+0xE4 in the 0x4F3F1C path and +0x10/+0x14 of a 0x1C-stride per-model record in the 0x49720F path. When the extra type predicate 0x4F5EB0 sees flag 0x100, the caller sets its additional state (+0x18 high bit 0x40000000 or record byte +0x18).

0x4F57C0 (ESI pointer-to-resource, EAX optional descriptor, ECX flags, stack matrix/input pointer, RET 4) requires nonnull resource and input. If descriptor exists it calls 0x726430 and adds 0x10 to internal flags, then 0x733100 -> 0x732F70. The latter consumes the original model's arrays and resource records; when internal flag 0x10 is present it locks a shared vertex buffer using interface slot +0x2C and unlocks with +0x30. It dispatches record-specific CPU routines, including 0x732370 and 0x7325C0. The former uses x87 weight and complement arithmetic with two 0x40-byte matrices; the latter explicitly multiplies and accumulates weighted matrix components. These are concrete CPU deformation calculations, not just a label or a timing setting.

The associated 0x725E10 and 0x7308C0 allocation paths use IDirect3DDevice9::CreateVertexBuffer (+0x68) with 0x208 or 0x218 usage (dynamic/write-only, optionally software processing), and a default-pool request. The CPU path still uses GPU resources. A separate model-construction path 0x4F6B0C chooses flags 0x20000 if device usage bit 0x10 is set, otherwise 0x10 or zero based on 0x4F52B0, then calls 0x726020. Thus hardware/software device fallback and CPU/hardware deformation option do not have a one-to-one mapping. Do not change a global D3D behavior flag to implement the option.

A second path at 0x55571F conditionally allocates a 600-byte scratch block at 0xD5DF94 when +7 and motion DWORD are zero. The 0x555CD0 helper uses it with aligned per-object resource allocation, 0x733160 and 0x7331A0 -> 0x732F70. This corroborates that switching calculation modes changes resource setup, not just the per-frame update routine. No live toggle proposed. Full vertex formats, shader alternatives and every eligible model family remain unclassified. Runtime performance or correctness difference has not been measured.

## Verification

Run: `python3 research/aoti-offline/verify_config_aliases.py /path/to/reference.zip`.

Local PASS: 89 direct getter candidates, 18 runtime base operands, 13 timing edges, 20 pinned spans and 24 additional direct calls. The script Git blob is 0753d3d7164ae7615b7b445292c12d3db76b0c4a. The grouping and semantic interpretation are reviewed disassembly, not an automated proof of arbitrary alias absence. No Windows run. Preserve existing settings behavior and ownership boundaries; communicate the CPU resource-lifetime findings to B/C.
