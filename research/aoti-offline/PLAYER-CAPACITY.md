# Native player model capacity and resource lifetime

Pinned AOTI offline identity: SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. This supplements [SETTINGS.md](SETTINGS.md), not a replacement for the existing setting-consumer/capacity receipts. Reproduce using `python3 research/aoti-offline/verify_player_capacity.py /path/to/reference.zip`. Read-only; no game execution.

## Structural 100-record cap: TPlayerLODCtrl

RTTI primary vtable 0x8B2338, COL 0x915928, TD 0x9A9CB4. Global 0xD5D9EC receives the 0x1078-byte complete object at 0x4F2B3B. 0x4F2AD0 allocates via 0x4F2B0B -> 0x762820, constructs via 0x4F2B2C -> 0x4F2B70; 0x4F2B50 calls virtual slot 0 with deleting flag 1, then clears the global. Constructor: EDX argument and stack object pointer, RET 4, returns EAX object; 0x4F2A40 initializes an EAX bank pointer, plain RET.

| Complete-object offset | Meaning |
|---|---|
| +0x48 / +0x4C | two bank indices, initialized to 1/0 |
| +0x50 | bank 0 |
| +0x860 | bank 1 |
| +0x1070 / +0x1074 | trailing fields initialized to zero |

Each bank is 0x810 bytes, with DWORD count at +0 and 100 records of 0x14 bytes beginning +4. Three 0x14-byte list heads begin at +0x7D4/+0x7E8/+0x7FC, initialized with ID -1, field +4 = 4, remaining fields zero. 4 + 100*20 = 0x7D4; three heads end exactly at 0x810. 0x4F306B compares count with 100 and 0x4F307F computes 20*count + 4 for insertion, otherwise searches existing list tails for a replacement. At 0x4F2E68 -> 0x4F3180 native code applies high/low/third list limits, then 0x4F2E6D..0x4F2E85 swaps the indices and resets the new bank; 0x4F2E98 forwards the previous bank to 0x541E00. The 100 cap is therefore structural. Raising just the insertion cap or high+low clamp would collide with the list heads. These banks alternate; they are not a single 200-model list.

A genuine greater-than-100 extension must account for both bank addresses, the bank stride, all list-head offsets, allocation size, trailing fields, external consumers (including 0x541E00) and all index/sentinel code. A separate dynamic bank backing store or expanded complete object are plausible designs, not implemented here.

## Dynamic resource ownership

RTTI primary vtable 0x8B46C0, COL 0x9173FC, TD 0x9AA7AC identifies TPlayerDrawingResourceManager. 0x5413D6 destroys any previous object; 0x5413F0 -> 0x53CE60 and 0x5413F9 -> 0x542750 initialize backing resources first. 0x541419 allocates 0x44 bytes via 0x762820; constructor 0x541490 (EDX input, stack object, RET 4, EAX object result), publish global 0xD5DE9C at 0x541449.

- +0x20 primary array of 0x190-byte records, +0x24 primary count copied from reserve 0x96D030. Allocation 4 + 0x190 * reserve (0x5414BB..0x541501); native vector cookie at array[-4], constructor 0x53D000 and destructor 0x53D380 via vector helper 0x7E81E6. +0x28 is separate dynamically allocated 0x5C-byte TPlayerDrawingResourceNbl.
- +0x3C auxiliary array, +0x40 count, allocated/replaced by 0x5421A0 (ESI manager, stack count, AL result, RET 4). Nonpositive requests skip at 0x5421BD; positive requests with primary+auxiliary >96 reject at 0x5421C8. Allocation uses the same record stride and native vector helpers. 0x5422C0 frees the auxiliary array and zeros count.
- 0x541590 deleting destructor wrapper calls 0x5415C0; the latter clears the published global when it owns it, destroys +0x28, and destroys both arrays using the actual allocation cookies and 0x7E82A6 before freeing their underlying allocations. It does not loop over a compile-time 96-element array. 0x542330/0x5423B0 traverse both primary and auxiliary arrays using their actual counts and 0x190 stride, comparing DWORD +0xA4 to the requested ID. These are positive evidence of dynamic capacity, not proof that every external consumer is dynamic.

TPlayerDrawingResourceNbl: primary vtable 0x8B4710, COL 0x917444, TD 0x9AA7D8. Constructor 0x542820 allocates a 0x10-byte descriptor at +0x24, then 12 * allocation-limit (0x96D02C) bytes aligned to 0x20 at 0x54288C; descriptor +4 is count and +0 pointer (count cleared on backing allocation failure). Destructor 0x542950 frees descriptor backing pointer and descriptor. It also frees other separately owned resources. No claim about untraced external index widths.

## Shared 0x34800-byte arena

0x53CE60 releases previous backing arrays and initializes the arena. 0x53CF26 computes reserve*215040; 0x53CF47 -> 0x753960 takes bytes and alignment 32, with return checked. Global 0xD5355C = base, 0xD53558 = current pointer, 0xD53554 = total bytes, 0xD53550 = used bytes. 0x53CF90 frees base and clears all four globals.

The record constructor 0x53D000 (ECX object) reads the ordinal from 0xD5DE98, stores it at +0xAC, sets bit 0x08000000 of +0x188 when ordinal < reserve, and increments ordinal. At 0x53D2CE..0x53D309, that flag allows taking one 0x34800-byte slice if used+stride <= total; pointer goes to record +0x6C, current pointer and used bytes advance. There is a fallback allocation path at 0x53D30B; special-mode bit 0x10000000 influences it. The arena is a real contiguous reserve, not an estimate of all memory per model.

At reserve 96, the arena alone is 20,643,840 bytes (19.6875 MiB), main record array is 38,404 bytes, Nbl record backing is 1,152 bytes in normal mode. Other allocations and GPU resources are additional. Allocator internals and global heap budgets remain open.

## Special-mode and bounded extension

0x46D790 saves allocation limit and sets the special-mode byte; 0x46D7AA assigns 11 only when the manager is absent. 0x46D853..0x46D8A1 restores the saved value with the original 6..96 clamp when no manager exists, and resets saved value to -1. 0x46FDBA requests 11-reserve from the auxiliary allocation function when a manager exists; a nonpositive difference is a native no-op. 0x46C174 requests normal allocation-limit minus reserve. Neither path is a new 11-entry cap on the primary array. Do not edit this lifecycle until observed and tested in Windows.

The candidate high-detail presets on the expansion branch choose 72/80/88 with effective buffer 24/16/8, i.e. the existing maximum reserve of 96. The 100-record insertion and combined limit, 96-entry normal resource cap, auxiliary cap and special-mode restore remain intact. Original settings remain untouched when disabled. This exploits a previously unused balance of the stock capacities, not a larger allocation limit. At high 88, the native combined list setter leaves at most 12 low-detail entries. The explicit override is documented in the user-facing buffer tooltip. Further extension requires real resource telemetry, native mode-transition acceptance, and a design for the fixed list layout.

## Verification

Pinned executable: three RTTI identities, complete object sizes/offsets, insertion boundary, dynamic primary and Nbl allocation/destruction, shared arena consumption and special-mode receipts PASS. Only the named instruction spans and control flow are established; no runtime population, leak, allocation failure or performance test is claimed. All original addresses are preferred-image VAs.

## Expanded model-list layout and separate resource namespace boundary

The native controller is already heap-allocated. An expanded inline layout is preferable to separate bank allocations for the first prototype: keep the 0x50-byte header, 20-byte record layout, original linked-list algorithm and single native allocation/destructor. At 120 records, each bank requires 4+120*20+3*20 = 0x9A0 bytes. The three list heads move by 400 bytes to +0x964/+0x978/+0x98C; bank 1 moves to complete-object +0x9F0, trailing fields move to +0x1390/+0x1394 and the full allocation becomes 0x1398 (5016 bytes, +800). Native allocation site 0x4F2B06, reset 0x4F2A40, constructor 0x4F2B70, destructor 0x4F2C70, bank swap 0x4F2E6D, category query 0x4F2EB0, insertion 0x4F3030, trimming 0x4F3180, rank query 0x4F3250 and combined limit setter 0x4F32C0 all need consistent operands. The external drawing-resource consumer 0x541E00 receives a bank pointer; both 0x541E79 and 0x541E9B load the first list's forward link, which moves from +0x7E4 to +0x974. Native list insertion and combined budget compare immediates remain signed-byte encodable at 120. The observed external global references at 0x529AB6, 0x52A167/0x52A184 and 0x612E02/0x612E82/0x612F02/0x612F82 call category lookup or insertion wrappers, rather than addressing bank fields directly. Full indirect-call coverage still requires acceptance testing. Prototype uses 43 guarded operand writes and seven call topology guards; no drawing-resource capacity change.

**96 drawing-resource slots have an additional, independent namespace limit.** The per-record ordinal is stored at +0xAC. 0x535C1B and 0x535C53 compute 11*ordinal+9 and +10 for native resource references; 0x540951 and 0x540C31 compute 11*ordinal+9+subindex for the release paths. The latter loop iterates 11 times, indexes the registry reached through 0xD53328, and can decrement references/free entries. Stock slots 0..95 therefore use the contiguous ID range 9..1064 (0x428). Ordinal 96 starts at 1065 (0x429), and the next ID is 0x42A. Both are already fixed resources: table at 0x88A7F8 contains 0x429, 0x42A and 0xBA7; 0x544178..0x5441B5 registers the first two through 0x4F6970 into the same 0xD53328 registry, and 0x534E40/0x534E63 allocate descriptors for these IDs. An unqualified pool expansion could alias or release shared resources. The drawing-resource ceiling remains 96 until model ID generation, registration, lookups, release and other namespaces are fully traced and relocated. Do not simply edit the normal/auxiliary/restore caps. The proposed 120-record selection list is independent of the resource pool, and does not imply 120 simultaneously high-detail models.

Reproduce: `python3 research/aoti-offline/verify_lod_namespace.py /path/to/reference.zip`. All fingerprint, registry, ordinal and release receipts passed on the supplied offline executable; the overlap check proves the arithmetic conflict with fixed IDs. This is static evidence, not a live resource collision reproduction. No native executable is distributed.
