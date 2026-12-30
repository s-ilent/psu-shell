# Native settings across offline AOTI, online-named AOTI and PSUC

Refs #44/#82. This supplements the historical offline-only [configuration alias census](../aoti-offline/SETTINGS-CONFIG-ALIASES.md) and [network storage investigation](../aoti-offline/SETTINGS-NETWORK-STORAGE.md). The new PSUC.exe is a distinct binary (SHA-256 e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda). The two online-named files in the ZIP remain identical, SHA-256 7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd. Offline hash remains 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Addresses are preferred-image VAs specific to each file. No retail provenance or runtime compatibility is inferred.

## CALC_MOTION: eligible software deformation, not software rendering

The native defaults and labels (0 CPU, 1 Hardware, default 1) agree with the offline investigation. Across all three images the runtime +0x28 copy is normalized to 0/1 and the 20-byte predicate tests runtime byte +7 and DWORD +0x28, returning true only when both are zero. The additional model deformation allocation tests these fields and the independent software-VP usage bit, then tests model +0x38/+0x3C records for flag 0x200. A descriptor of size 0x1C and aligned secondary resource are allocated conditionally. This is not a general switch for all animated models or all CPU animation work.

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Configuration getter | 758530 | 7439F0 | 771530 |
| Runtime base | 9A3AEC | 992F84 | 9CAA54 |
| Copy begins | 5CB6F7 | 5CC197 | 5DE3E7 |
| Motion predicate | 4F52B0 | 4F4F20 | 4FF800 |
| Direct caller | 4F6B21 | 4F6791 | 501071 |
| CPU builder | 4F5700 | 4F5370 | 4FFC50 |
| Eligibility | 4F5E60 | 4F5AD0 | 5003B0 |
| Scratch allocation reference operand | 555729 | 5562D9 | 5622C9 |

In offline AOTI the ordinary model resource creation call 0x4F6B32 -> 0x726020 uses flags 0 or 0x10 depending on the motion predicate, or 0x20000 on the independent device software-processing route. At 0x4F3F1E/0x497211 eligible models additionally get the CPU builder. All three direct 0x4F57C0 update call candidates (0x497888, 0x4F4570, 0x4F461B) occur in model/record update paths. The latter two pass owner +0xE0, +0xE4 and matrix/data pointer +0xDC; the call at 0x4F45FB -> 0x721D90 precedes the extra update even when the extra resource is absent. Therefore Hardware does not eliminate CPU animation/matrix generation. The CPU update calls 0x732F70 via 0x733100, and with internal flag 0x10 locks/unlocks the shared dynamic vertex buffer. In that loop record type 0x10000 and subtypes 0x401/403/1001/1003 select distinct math kernels (0x732370/0x732920/0x7325C0/0x732BC0). Weighted matrix math is explicit in the original x87 code. Normal resource creation is still required in CPU mode; both use D3D rendering.

Additional supporting resource evidence (offline): 0x725E53 tests 0x10000 and 0x725E7C..0x725E97 subtracts 12 or 16 bytes from eligible source strides; 0x7262B8..0x7262E8 uses that flag in the vertex declaration creation path (IDirect3DDevice9 slot 86, +0x158); 0x7262FD..0x726306 skips copying records with flag 0xF00 on this extra resource route. Do not change the vertex declaration or overwrite native CPU-updated vertices with an independent shader deformation pass. Existing native shader assembly independently establishes GPU skinning capability (e.g. ShadowPlayerBone_vso reads vertex weight input and weighted matrix constants c67..c82). This is not a complete proof that every CALC_MOTION hardware draw uses that shader or that CPU/GPU results are bit-identical.

Practical policy: retain Hardware as default and recommend it for modern GPUs; no benchmarked speedup, universal visual equivalence or claim of no CPU work. Keep restart-required since the extra resources are chosen during model setup. Candidate short help: "Choose how animated model vertices are calculated." Track C owns rendering, B owns simulation, I owns the UI; no implementation change here.

## SERVERSAVE: positive PSUC consumer found

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Config DWORD | A6AAC0 | A4F168 | A87570 |
| Runtime byte +6 | 9A3AF2 | 992F8A | 9CAA5A |
| Storage selector | D5E9B5 | B64BD5 | B9E5CD |
| Runtime byte absolute operands | 0 | 0 | 6 |
| Selector absolute operands | 24 | 24 | 29 |

In PSUC, reader pushes default zero/key at 0x771AA7/AA9, calls EBP at 0x771AB8 and stores the returned value at 0x771AC7 (the preceding A3 at 0x771AB3 stores the previous setting, not SERVERSAVE). Normalization uses the 0/1 branch near 0x77169F; initialization at 0x5DE442..0x5DE44F copies config +8 to byte +6. Unlike the earlier pair, the following six decoded runtime-byte reads exist:

| Instruction | Immediate behavior |
|---|---|
| 465540 | if nonzero, sets selector to 1 at 465549 and calls 4786D0; common task scheduling follows |
| 465600 | conditional 478810 call, then common teardown |
| 465686 | clears selector; nonzero gates an additional event/callback scheduling path; zero takes common task scheduling |
| 469540 | if nonzero, stores AL=1 to selector at 46954C |
| 477630 | conditional 478810 call before owner release/reference count handling |
| 5DDA2C | if nonzero, sets selector to 1 at 5DDA35 and calls 4786D0; common continuation follows |

Raw literal census of selector includes 29 reviewed operands: two direct immediate-zero stores, one BL store, two immediate one stores, one AL store from the explicit AL=1 branch, and 23 reads/compares. The BL store at 475E30 needs its local register context confirmed; do not assume its value based on encoding alone. The link to storage is direct: 0x5EDF83 compares the selector, SETNE at 0x5EDF89, saves DL in the local byte at 0x5EDF8E, reloads as EDX at 0x5EDFD7 and pushes at 0x5EDFE0 as second stack argument of 0x5EB1D0 (call 0x5EDFE6). The callee tests the corresponding byte at 0x5EB24F, nonzero allocates TMemoryCardNetworkStorageEvent at 0x5EB260 with vtable 0x8DECE4 (COL 0x93D3A0, type descriptor 0x9D39B8). Slots +0/+4 resolve to 0x5EBC90/0x5EBDF0. Network branch 0x5EB2B2 -> 0x77F4F0 requests 1 MiB intermediate storage and sets backend mode 0 (network); zero branch 0x5EB2C5 -> 0x77F580 initializes mode 1 (local). Constructor has EDX destination, ECX resource parameter, four stack args, RET 0x10. Backend wrappers are thiscall RET 8. These correspond to the offline and online-named storage branch structure. Setting 1 can therefore select network storage through original lifecycle/task paths in this particular PSUC image; it is not an unconditional global switch. Setting zero does not prove the network subsystem is inactive for every purpose. No live server, account, connection or save operation tested. Do not expose or force this setting, or assume these task paths are reachable under present server conditions.

## Other unresolved settings

The bounded direct getter census increases from 89 offline to 95 in each other build. All three have a single matching immediate MOV EAX,[EAX+0x6BC/0x6C0/0x6C4] after the getter for each player clipping/motion/AA copy. Runtime +0x24 and +0x2C have zero absolute operand occurrences in all three first file-backed code ranges. There is still no positive CLIPPING_PLAYER or ANTIALIASING consumer beyond the copy. A raw byte/call census is not exhaustive pointer analysis. In particular no inferred global relocation delta is safe.

Manual checks of COLOR_MODE/WORDWRAP reader/normalizer destinations:

| Key | Offline destination / raw literal count | Online-named | PSUC |
|---|---|---|---|
| COLOR_MODE | A6B0F0 / 3 | A4F798 / 3 | A87BA0 / 3 |
| WORDWRAP | A6B0F8 / 6 | A4F7A0 / 4 | A87BA8 / 4 |

No additional positive use in these direct destination references. Shadow object/target destinations have one absolute reader-store operand each per build; in PSUC 0x5E327D/3289 explicitly copy config +0x6E4/+0x6E8 to owner +0x8C/+0x90. No final consumer proven. The offline apparent extra SHADOW_TARGET string-address match at 0x5AFA16 straddles PUSH 0x10 and LEA [EBP+0x100]; it is not a decoded pointer. This illustrates why raw occurrence counts are not semantic evidence by themselves.

## Verification

Run from repository root: python3 research/compatibility/verify_settings_cross_build.py /path/to/reference.zip /path/to/PSUC.exe

Locally passed 279 direct getter candidates (89+95+95), nine motion operands, six PSUC SERVERSAVE operands vs zero in the other two, 29 PSUC selector operands, 20 pinned spans, nine explicit PSUC call edges, RTTI and paired online-file identity. Git blob cfb4308ae1288051a4fc2126fc847b30049e95d6 matches the executed script. Other manually reviewed opcode/reader/vertex-declaration observations above are not all independent verifier assertions. No native executable execution or gameplay acceptance. No binary, game config, save, plugin or runtime gate changes. Keep offline ledger's historical partial status and use this separate cross-profile supplement when evaluating settings.
