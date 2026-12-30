# Vehicle effect dimensions and shared object registry

Pinned AOTI offline SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. All addresses are preferred-image VAs. Research-only; no patch, new setting, or native execution. Supplement EXTRA-LIMITS.md and the object-effect candidate PR #53.

## Vehicle effects are a semantic grid, not an arbitrary budget

TVehicleParticleManager allocation at 0x55F6B5 is 0x1C0 bytes; 0x55F6BA calls 0x762820, constructor 0x55F750 at 0x55F6E7 receives EBX=complete object, EDX=0xD5DF48's value and two stack arguments, returns EAX, RET 8. 0x55F6F1 publishes 0xD5DFC0. Constructor calls shared base 0x50C420 with 48 records; installs the secondary vtable at +0x30 and primary 0x8B5B9C; seeds and copies 96 DWORDs of -1 starting +0x38. The 48 embedded 64-bit handles form a 6 by 8 grid, not a free-slot pool. Trailing arguments are stored at +0x1B8/+0x1BC. Deleting destructor 0x55F7B0 takes ECX complete object and flag on stack (RET 4), calls 0x55F7E0 which clears global and tail-jumps to shared base teardown. The secondary interface getter 0x55F710 returns complete object +0x30, or fallback interface if absent.

| Site | Verified role |
|---|---|
| 0x55F800 | ECX complete object; six outer iterations, eight inner; reclaims invalid/dead handles through 0x5551A0, then base 0x50C5E0; plain RET |
| 0x55F920 | ECX secondary interface, RET 0x14; rejects row outside 0..5 and channel outside 0..7, computes row*8+channel; handle at interface+8+8*index; creates via 0x50C680 when needed |
| 0x55FAB0 | ECX secondary interface, RET 8; same bounds/address, calls 0x4A65D0 on occupied handle |
| 0x55FAF0 | ECX secondary interface, RET 0xC; reads descriptor flags, same handle grid bounds, passes transform to 0x4A6650 |
| 0x55FC10 | ECX complete object, RET 4; descriptor pointer +0x1BC, accepts channels 0..7, stride 0x1C |
| 0x55FC40 | ECX complete object, returns +0x1B8, plain RET |

The secondary interface vtable 0x8B5B88 holds 0x55F8A0/0x55F920/0x55FAB0/0x55FAF0. At 0x4604A0 the game looks up identities 0..5 in the shared object registry and obtains vehicle-related transforms, storing through a 64-byte-stride output at +0x28. At 0x460940 it retrieves the secondary interface; 0x460949..0x46096F selects a channel bit from object+0x224 (WORD), passes object+0x1E8 as another argument, and calls virtual slot 0. These are concrete six-identity and eight-channel dependencies; exact owner and all possible identity assignments remain open. Increasing the embedded allocation alone will not increase visual density or generate new channels. Changing row/channel counts requires asset descriptor, identity assignment, mask and caller changes. Do not expose a vehicle count setting for now.

## Global registry: two sorted indices, not one

0x554F50 allocates count WORD (0xD5DF78), 2048*24-byte nodes (0xD5DF7C), initializes the free list (0xD5DF80), calls 0x5549B0 to allocate the auxiliary index, and allocates the primary handle index at 0xD5DF84. All three arrays are heap-allocated. The count and node indices are WORDs, with many signed comparisons; no 11-bit packed-index assumption.

| Global | Stock layout | Direct .text operand references |
|---|---|---:|
| 0xD5DF74 | 2048 WORDs sorted by node metadata/identity at +0x10; count at +0x1000 and next identity field +0x1004 (initialized 0xEF6); allocation 0x1008 | 25 |
| 0xD5DF78 | live count WORD | 10 |
| 0xD5DF7C | 2048 nodes * 24, allocation 0xC000 | 65 |
| 0xD5DF80 | free-list head | 6 |
| 0xD5DF84 | 2048 WORDs sorted by 64-bit handle; sequence at +0x1000; allocation 0x1004 | 10 |

Node: next free +0, object +4, low/high handle +8/+0xC, metadata +0x10, index WORD +0x14. 0x554D50 initializes 2047 nodes in a loop then the final node at +0xBFE8. Both index arrays fill with sentinel 0x800. 0x554A80/0x554CD0 search metadata, 0x555330 searches 64-bit handles; 0x554D30 shifts WORD entries. 0x554DD0 recycles a node; 0x554E20 resets metadata; 0x554FC0 frees both index arrays and node/count backing storage. These are native helper identities by function, not recovered symbols.

Decoded absolute operand census of all five globals finds 116 references, 63 outside 0x5549B0..0x55539F. The raw little-endian operand counts within the pinned .text section agree. This is not an indirect-reference census. Several consumers inline the old bound and trailing count offsets: vehicle transform lookup 0x4604C9, player LOD 0x4F2DE6, and direct index check 0x425496. There are numerous other consumers; do not patch only the allocator/registration functions.

### Full-count edge case

Registration at 0x555091 rejects a count >=2048. The primary lookup at 0x5551CA, removal at 0x55523E and index query at 0x5552EA also reject full count (their prior code clamps values above 2048 to 2048). The last successful insertion can therefore make those paths reject all lookups/removals while count remains exactly 2048. This is static control-flow evidence, not an observed game failure. A future saturation test should distinguish the stock full-count behavior from local tracking exhaustion. Reserve headroom, or correct the lookup/removal bounds consistently after proving their other callers; do not simply double the same comparisons. Auxiliary index consumers independently reject count >=2048.

A hypothetical 4096-slot configuration changes the node allocation to 0x18000, final-node offset to 0x17FE8, index allocations to 0x2008/0x2004 and trailing fields to +0x2000/+0x2004. Sentinel would become 4096, last valid index 4095. The three allocations plus count would rise from 57,358 to 114,702 bytes (excluding objects). The difficulty is the distributed consumer ABI and saturation semantics, not those bytes. Do not install such a patch yet. Existing 128/256/512 object-effect tracking prototype leaves all these globals unchanged; increased local tracking cannot promise actual capacity when the global registry is near full.

## Reproduction

python3 research/aoti-offline/verify_registry_vehicle.py /path/to/reference.zip

Passed on the supplied original archive: vehicle allocation/constructor, secondary vtable, grid and caller receipts; both index initializers; node pool; four full-count gates; direct operand counts. No game runtime, indirect-call coverage or live saturation verified. The earlier object-effect mapped staging test was also rerun: all three presets, 205 byte mutation rejections, stock parity, stale and cross-owner guards, isolated x86 feature compile PASS. No extra feature or settings shipped.

The later [named vehicle resource cohorts](../../docs/research/archive-resource-creation-vehicle-room-topology.md#named-vehicle-resource-families) establish the four distinct vehicle parameter member names in five AOTI archives, and the original same-stem DAT/XNT acquisition pairs. No mapping of their serialized fields to this runtime registry or vehicle physics has been verified.
