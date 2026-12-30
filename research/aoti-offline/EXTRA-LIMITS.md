# Further native graphics capacity opportunities

Reference: pinned AOTI offline SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. All addresses are preferred-image VAs. This is the limit-expansion track, independent of the ongoing native settings census and new renderer effects. Read-only verifier: `python3 research/aoti-offline/verify_extra_limits.py /path/to/reference.zip`. No runtime behavior changes, new settings or DLL release in this investigation.

## Candidate order

| Candidate | Established original boundary | Proposed experiment | Gate |
|---|---|---|---|
| Shadow map | 1024 square | 2048, then 4096 | paired allocation, viewport, coordinate/texel scale, caps, failures, reset |
| Object particle tracking | 128 records | 256, then 512 | native manager exhaustion telemetry, effect engine capacity and lifetime |
| Vehicle particle tracking | 48 records and embedded handle table | 96 | relocate embedded fields and verify consumers |
| High-level lighting | three selected slots in two banks; lower-level renderer accepts eight | additional slots | manager layout, shader ABI and material accumulation |
| Player resources | 96 ordinal slots; fixed IDs collide above | independent namespace relocation | see PLAYER-CAPACITY.md and PR #40 |

Do not claim that increasing effect-tracking capacity increases particle emitter density or that the three-slot light-manager path is a global lighting maximum. These are specific native boundaries.

## Shadow map

TShadowMap RTTI vtable 0x8C2AEC, COL 0x91C2C0, TD 0x9AC390. 0x5D0470 constructs the 0xA0-byte owner, publishes 0xD5E8EC, and copies original SHADOW_LEVEL/OBJ/TARGET into +0x88/+0x8C/+0x90. Startup 0x477021 -> 0x5D01E0; teardown 0x47725E -> 0x5D0390. The setup routine first checks the native shadow level; zero bypasses allocation. It obtains the device and checks native interfaces/format support. At 0x5D02B3 the format list at 0x8C2B18 is 111, 114, 21 (D3DFMT_R16F, R32F, A8R8G8B8). The first two candidates are checked via IDirect3D9 COM calls; reaching 21 takes a branch around the creation path. Do not describe 21 as a confirmed successful fallback.

| Native site | Boundary |
|---|---|
| 0x5D0321, 0x5D0326 | 1024 height/width, CreateTexture device slot +0x5C at 0x5D032C; Levels=1, Usage=RENDERTARGET, Pool=DEFAULT; result global 0xD5E900 |
| 0x5D035C, 0x5D0361 | 1024 height/width, CreateDepthStencilSurface slot +0x74 at 0x5D0367; current depth format, multisample none, discard true; result 0xD5E8F4 |
| 0x5D0375..0x5D0382 | texture GetSurfaceLevel(0), output 0xD5E8FC; publish texture at 0xD5DA40 |
| 0x5D09B4 | 1024 copied to both viewport dimensions; SetViewport +0xBC at 0x5D09DE |
| 0x5D0390..0x5D03EF | native Release and clear texture, depth, surface and owner |
| 0x4FD177, 0x4FE39D | read published shadow texture, bind via 0x720060 with stage 3 |

Availability helper 0x5D05D0 requires native VS/PS capability floors, nonnull targets and shadow owner, additional flags and state conditions, then returns owner +0x88. At 0x4F342A -> 0x5D08B0 render begin, 0x4F3434 -> 0x553CB0 scene pass, 0x4F3439 -> 0x5D0A30 post-shadow path. 0x5D08B0 saves prior attachments, binds native depth and texture surface and initializes the viewport. 0x5D0A30 resets rendering state, constructs screen-space vertex data with 18 immediate float 1024 values and a shared 1024.0 load at 0x5D0AE2 (0x909E30). The subsequent indirect call at 0x5D0F66 uses vtable byte offset +0x14C (IDirect3DDevice9 slot 83 would be DrawPrimitiveUP). The receiver and complete argument setup are not established at this site, so its actual interface, reachability and the purpose of the auxiliary vertices remain unverified; do not call them a debug-only preview. The later viewport and attachment restore calls are separately recognizable. The float at 0x909E30 also feeds 0x7298F5/0x729924, which multiply and round into signed 16-bit values. Do not globally edit this shared constant.

A separate material state helper 0x734A20 writes 0xD6CD8C according to material flags & 0x300000: 0x200000 -> 1/1024 at 0x734AA9, 0x100000 -> 1/256 at 0x734AB5, zero -> 1.0 at 0x734AC1. 0x727282/0x728E50 and other render paths pass the 0xD6CD80 block onward. This looks like a texture-size-dependent scale but the correspondence between the material flag, shadow texture and consuming shader is not proven. Verify actual binding/constant register before changing it. Preserve the independent 256 case. Inspect original ShadowPlayerRigid/Bone and receiving shaders from the graphics track, capture size and texture-binding evidence, and check projection/half-texel behavior.

Suggested control: Shadow map resolution (Original / 2048 / 4096), only after matching color/depth creation and viewport changes can be installed as one policy under the existing graphics owner. Check MaxTextureWidth/Height, both format support and depth match; on failure retain original complete pair. Do not install an unconditional larger immediate independent of actual device allocation results. Include native recreation/reset and disabled-mode equivalence. For two 4-byte surfaces the nominal pair costs 8/32/128 MiB at 1024/2048/4096 respectively; actual formats and driver padding vary. No native shadow rendering tested here.

## Object particle manager

TObjParticleManager primary vtable 0x8B2EF4, COL 0x916634, TD 0x9AA1EC. Its base TObjParticleManagerBase vtable 0x8B2F2C, COL 0x91669C, TD 0x9AA210. At 0x50C830 the global 0xD5DDF4 owner is destroyed if present. New complete object allocation is 0x34 bytes (0x50C867 -> 0x762820). At 0x50C893 the explicit constructor count is 128 (PUSH imm32), passed at 0x50C899 -> 0x50C420 with object and source. Base constructor stores count at +0x20 (0x50C44E), allocates 16*count bytes via 0x753790, initializes records via 0x4025B0 with callback 0x50C3A0, stores pointer at +0x24. Global published at 0x50C8BE.

0x50C7F0 searches for an empty record (first two DWORDs both -1) with stride 16 and dynamic count +0x20; if table is full it returns null. 0x50C680 invokes this helper at 0x50C6A6 and on failure returns the two -1 handle words without creating the effect. On success it calls effect creation through 0x639090 or 0x4A5E00 and 0x4A63D0, then stores returned handle words and resource pointer. This is an effect-instance tracking limit, not a particle vertex count. Periodic reclamation 0x50C5E0 traverses the same count/stride and clears dead handles, releasing referenced effects through 0x4A6A70. Destructor 0x50C4F0 traverses count/stride, releases occupied entries then frees the array via 0x762640; derived destructor 0x50C9E0 clears global and jumps to base. Current code uses full integer counts, not a seven-bit array index.

A bounded 256/512 extension can start by replacing only the immediate at 0x50C894, with guards on constructor, free-slot selection, update/destruction and derived owner. Preserve the original base API and allocation/lifetime. The tracking storage alone increases from 2 KiB to 4/8 KiB. It says nothing about total effect memory, shared object IDs, vertex buffers or rendering budgets. 0x4A63D0 allocates individual 0xC0 effect objects and passes them to 0x4A3D30, which registers handles via 0x555030. Trace that global registry and subordinate particle allocation limits, then measure saturation and repeated scene teardown before enabling the larger table. No new effects, generation rates or fixed update intervals should be created by a capacity change.

## Vehicle particles: separate structural boundary

TVehicleParticleManager primary vtable 0x8B5B9C, COL 0x9185B4, TD 0x9AAF08. Constructor 0x55F750 invokes the shared particle base with count 48 at 0x55F752. It additionally initializes 96 DWORDs (including the two seed DWORDs and 94 copied DWORDs) starting at complete object +0x38; 48*8 bytes end at +0x1B8, immediately before fields +0x1B8/+0x1BC. Thus increasing only the shared base allocation is not an adequate vehicle extension. Trace all indexed handle accesses, complete object allocation and trailing fields separately. Leave vehicle path unchanged during the object particle experiment.

## Native light slots

TLightManager primary vtable 0x8B22B0, COL 0x915898, TD 0x9A9C7C. Allocated size 0x44 at 0x4F23EF. Constructor initializes pointer fields +0x20..+0x3C and state bytes +0x40..+0x42. 0x4F2470 selects three entries at +0x30/+0x34/+0x38 and loops three times; 0x4F2520 selects +0x20/+0x24/+0x28 and uses another three-iteration loop and count at +0x2C. These are two three-slot paths; do not equate them to six simultaneously enabled independent lights. Both call virtual methods and update lower-level slots via 0x72FB70. That function and 0x72FC10 reject indices >=8 and use 0xC8 stride in the native renderer light record table. The three-slot limit is not merely a configurable number, and the lower renderer's eight slots do not prove shader support for eight simultaneous arbitrary lights. Expanding this manager requires allocation/field/lifecycle tracing and checking native and replacement shader light packing with the graphics track. Leave it unchanged until that is done.

## Verification and handoff

Read-only verifier executed against the supplied original archive: all five RTTI identities, shadow allocations/viewport and 18 auxiliary immediates, material scale branches, two particle-owner capacity paths, allocation/reclamation/destruction receipts, and three/eight light slot boundaries PASS. No game launch, new setting, patch or binary build. These are first-class candidates, not accepted changes. Prior PR #40 remains a separate draft with its own outstanding full DLL/Windows and original-instruction gates.

## Shadow resolution follow-up

See [SHADOW-CAPACITY.md](SHADOW-CAPACITY.md) for the verified border layout, matched-pair allocation prototype, mock failure tests and remaining sampling/lifetime blockers. No runtime feature installed.

## Vehicle and registry follow-up

[REGISTRY-VEHICLE.md](REGISTRY-VEHICLE.md) establishes the semantic 6x8 vehicle handle grid, both sorted object-registry indices, 116 direct global operand references and the native full-count lookup/removal gates. The vehicle and shared-registry expansions remain deferred; no new setting is justified by increasing allocation alone.

## Object-effect follow-up: shared registry and bounded candidate

0x4A3D30 constructs the 0xC0 effect object (ECX this), passing it at 0x4A3D7C to 0x555030. The latter returns the handle as EDX:EAX, plain RET; its caller records the two words at +0x48/+0x4C. This registry is shared with non-effect objects, not a dedicated effect pool. Native initialization 0x554F50 allocates a 2-byte count at 0xD5DF78, 0xC000 bytes at 0xD5DF7C, and 0x1004 bytes at 0xD5DF84. The first table holds 2048 24-byte nodes. 0x554D50 initializes the linked free list (next at +0, object at +4, invalid handle/metadata at +8/+0xC/+0x10, index WORD at +0x14), publishes head at 0xD5DF80 and ends with index 0x7FF. The second allocation is 2048 WORD indices followed by a DWORD sequence field at +0x1000; initialization fills the index table with 0x800. Registration 0x555030 checks live count and index against 2048; lookup 0x5551A0 searches and validates the full handle; 0x554DD0 checks index 0..2047, returns the node to the free list, and decrements the count. Other owners share the same registry. Do not increase 2048 independently of its layout and sentinel values.

Base effect tracking ctor 0x50C420 takes stack object and count (RET 8); ctor allocates count*16, record initializer 0x50C3A0 (ECX record) sets first two words -1 and resource pointer +8 zero, plain RET. Allocation failure leaves +0x24 null. Free-slot helper 0x50C7F0 uses ECX owner and returns pointer or null in EAX, plain RET, and explicitly handles null storage. 0x50C680 receives EAX owner, returns invalid handle EDX:EAX on no available slot, RET 0x14; no effect created on that branch. Reclamation 0x50C5E0 uses EDI owner, reads both handle words and calls 0x5551A0 before clearing dead handles; destructor 0x50C4F0 traverses the stored full-width count and releases the backing array. The same base supports vehicle count 48, which is not altered.

Prototype branch adds [Graphics] ObjectEffectCapacity=128/256/512, default 128, one checked immediate at 0x50C894 under existing graphics owner. No registry edits, timing edits, added effects, or increase in per-emitter particle count. Local tracking storage is 2/4/8 KiB; additional actual effects consume their own resources and share the 2048 global budget. User-facing label: Object effect limit. No live changes because the array is allocated at construction. With nonstock values, feature ID 30 is derived and requests only the existing graphics patch owner. No separate DLL or config file.

Verification: pinned executable host staging passed three presets, 205 individual mutated guard bytes (23 spans), exact changed-byte parity, no stock writes/claims, stale dependency and cross-owner guard, isolated Windows x86 compilation. Parser contract 49 keys/922 choices/401 resolutions PASS with current SDL3/default smoothing policy intact. Full combined framework test and DLL build not run; added combined and standalone plan cases are pending. No runtime effect-saturation telemetry or leak test yet; keep draft and original defaults until tested. Windows acceptance: log occupancy and full-table returns at 128/256/512, distinguish registry/asset failures, compare the same effect-heavy field/cutscene and repeated scene exit/reentry, verify unchanged simulation rate and acceptable CPU/memory cost.


### Reconciliation with integrated main

PR #40 is now integrated. This branch is based on 14469f4 and preserves its LOD, SDL3 and high-FPS policies. ObjectEffectCapacity now enters the current ConfigDraft/inih parser and publishes only on successful parse; the original 128 remains the missing-key and shipped value for this experiment. Existing feature ID 30 is available, no competing render owner. Native preparation module and mapped host fixture are unchanged. Re-run on pinned PE: three presets, 205 byte mutations, stock parity, stale and cross-owner checks, isolated x86 compile PASS. See REGISTRY-VEHICLE.md for two shared indices and full-count saturation behavior; no global registry or vehicle patch. New configuration/combined plan tests added for failed-parse isolation and coexistence with ModelCapacity=120. These latest integration tests and full DLL builds are NOT run locally. Previous parser result above applies to prior branch revision only. No runtime acceptance or release claimed.
