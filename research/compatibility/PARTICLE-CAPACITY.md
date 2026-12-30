# Native particle capacity and emission-depth attenuation

Refs #44/#3/#43/#2/#82. Follow-up to [SETTINGS-RATE-PROFILES.md](SETTINGS-RATE-PROFILES.md). Three pinned distinct executable identities and earlier online alias equality. Preferred-image VAs. Static analysis only; no emitter assets or gameplay execution.

## Emitter allocation and capacity

| Boundary | Offline | Earlier online | PSUC |
|---|---|---|---|
| Emitter constructor | 7C3770 | 7A4F30 | 7D1D90 |
| Emitter vtable | 863CB4 | 84BB6C | 879B74 |
| Capacity calculation | 7C38E8 | 7A50A8 | 7D1F08 |
| State allocation (vtable +4) | 7C61F0 | 7A79B0 | 7D4810 |
| State release (+8) | 7C6300 | 7A7AC0 | 7D4920 |
| State update (+14) | 7C6380 | 7A7B40 | 7D49A0 |
| Generation | 7C3CB0 | 7A5470 | 7D22D0 |

The emitter constructor (ECX=this, four stack DWORDs, RET 10h) stores descriptor at +8, interface +10h, resource owner +14h. The vtable store and three slots above are verified; this table has no confirmed MSVC RTTI locator, so no invented original class name. Offline descriptor +14h is the emission parameter r; +8Ch and +90h are base particle lifetime and the additional randomization span inferred from generation at 7C3EDC..7C3F0F, which obtains a randomized value between base and base+span through interface +1Ch. Exact time units and asset validity not established. The capacity helper calls the native truncating conversion at 7C38FA, clamps the result to at least 1, and stores owner+28h. For ordinary valid positive descriptor values:

    C = max(1, trunc(r * (base_lifetime + lifetime_span)))

If descriptor +2Ch has bit 4000h, constructor instead stores trunc(r) directly at 7C391F without reapplying the minimum. That matches generation's separate one-shot count path; no positivity/overflow guarantee for malformed input, do not assume a fixed global maximum. Capacity computation is independent of RATE. The subsequent +24h flag is calculated from abs(descriptor+88h - 1.0) >= approximately .001, and selects additional state allocation behavior. Wider descriptor grammar unresolved.

Allocation (ECX owner, plain RET, state pointer or null) asks callback for 20h+110h*C bytes at 7C6209..27, initializes header +0 = 1.0f, +4 active count = 0, +8 = allocation+20h, +0Ch/+10h zero, and zeros 110h*C bytes. If owner+24h == 0, allocates a further 40h*C bytes, initializes 40h-byte elements via vector helper, saves pointer state+10h. On failure frees the primary allocation and returns null. Both allocation paths use 32-bit arithmetic, with no general overflow guard established; no claim safe for arbitrary counts. All these instruction windows pinned across builds. Positive generation checks active count < owner+28h before indexing state+8 + count*110h, increments count only after creation. Base record is 272 bytes; optional parallel record 64 bytes. Allocation footprints exclude allocator metadata and other resources.

| Illustrative C | Primary allocation | Additional parallel storage (if present) |
|---:|---:|---:|
| 100 | 27,232 bytes | 6,400 bytes |
| 1000 | 272,032 bytes | 64,000 bytes |
| 10000 | 2,720,032 bytes | 640,000 bytes |

These examples are arithmetic, not measured scene allocations or suggested safe limits.

## Render-side capacity

Offline 7C3AF1..7C3B2A requests resources via interface +74h/+70h with count = owner+28h * owner+48h. Verified span matches earlier online and PSUC byte-for-byte. +74h path conditional on existing type/flag branches, and null result falls back to +70h. The latter (offline TYPDSystem vslot +70h = 4AECE0, ECX interface, four stack arguments RET 10h) has eight indices mapping to four concrete allocation helpers; manual offline disassembly at 4A3370/4A3560/4A3780/4A3A40 stores requested count at +8 and allocates count*12/20/16/24 bytes respectively, not counting the object itself. These are CPU render-side buffers, not a proven total GPU footprint. Exact count multiplier +48h and all render modes/subclasses not mapped. A separate virtual +70h request follows for another resource at 7C3B6A. Do not change only owner+28h after allocation, or assume expanding the CPU state expands the render-side resources. No proposed live capacity mutation.

## Depth attenuation is more selective than a particle quality percentage

TYPDSystem constructor default field stores +20h=200.0f, +24h=300.0f at 4AE742/4AE6A2/4B18D5, with system vtable identity tied to preceding constructor store. Earlier verified +C0 virtual method returns these fields through two output pointers and RATE scalar as ST0. There may be additional external writers; these are constructor defaults, not absolute immutable limits.

The ordinary generation path transforms emitter origin through a matrix obtained via interface +4Ch and rejects one sign test of matrix output before obtaining absolute transformed Z (7C3DB3..7C3DCC). This is not Euclidean radial distance. No full camera handedness or world-units conversion established. It computes base generation amount = input scalar * descriptor+14h. If descriptor+2Ch bit 40000h set, bypass the complete spatial and RATE branch. Otherwise the depth comparisons use 0.0010000000474974513 (three reads verified per build). For ordinary finite inputs, ignoring the small comparison tolerance and other earlier rejection gates, with near=200, far=300:

    z > far: return without emission
    near < z < far: amount *= (far-z)/(far-near) * RATE_scalar
    z <= near: leave amount unchanged

The far comparison is actually against far+epsilon; an invalid/degenerate threshold span <= epsilon bypasses interpolation, while the earlier far-rejection still applies. At the exact near boundary the quality scalar is bypassed, so Medium/Low have an abrupt drop when entering the attenuation region. High=1, Medium=.66, Low=.33. E.g. at z=250: .50/.33/.165 relative to unattenuated amount, before other gates. At near depths the tier does not reduce this generation amount. The scalar is not a universal emission multiplier. Recommend separating any future depth-range control from density and not multiplying the global quality scalar to enlarge near emission. Actual visibility, threshold writes outside inspected methods, active-particle draw culling and spatial coordinate convention remain separate tasks.

## Capacity exhaustion and retirement

At generation 7C3E45 the amount is multiplied by parent state+11Ch then prior accumulator added. Native integer conversion supplies requested count. The 7C3ED0 bound compares existing active count with emitter capacity, exits when full, and advances record index by 110h only on successful creation. Common tail 7C43F1..7C441B calls fraction-splitting helper and stores only fractional remainder; whole requested births rejected by capacity are not retained as a count backlog. Early spatial/validity returns can bypass that common tail. One-shot flag 4000h substitutes trunc(descriptor+14h) and sets accumulator -1 after common tail; its earlier negative/near-zero accumulator check prevents repeated one-shot generation. Full pool does not create an unbounded queue.

Update loop 7C6B70..7C6C50 retires an active record, releases optional child at record+A8h first, decrements active count, and if removed index is below new count calls 7C4700 to copy last record into hole, plus optional parallel 40h record via 778C70. Iteration adjusts index and pointers so it can revisit moved record; no stable particle-array index identity. This matters for Track B interpolation and replay: index-only matching across updates can interpolate unrelated particles after retirement. State destruction at 7C6300 releases children for all remaining active records, optional parallel array, then primary allocation. No new per-particle identifier is proposed here. Exact count/stride/compaction spans and copy-call edge verified across three builds; deeper offline child destructor and render helpers manually inspected, not full ABI admission.

## Implications and acceptance

Do not raise capacity by changing the bound alone; coordinated initial sizing of CPU and render resources and lifetime checks required. Prefer a read-only capture of per-emitter source capacity, active/peak count, requested/accepted/discarded births, resource type, depth thresholds and CPU/GPU cost before a density enhancement. Start with a narrow opt-in policy respecting original capacity; separate capacity expansion only after proving actual resource sizing, overflow guards and profile identity. Preserve one-shot and existing spatial exceptions; do not alter simulation cadence or repeat births during render replay. No visual, device, allocation-stress or performance acceptance here.

## Verification

python3 research/compatibility/verify_particle_capacity.py /path/to/reference.zip /path/to/PSUC.exe

Local PASS all three pinned images and alias equality, 30 instruction span digests (128-bit SHA-256 prefixes backed by full file hashes), six constructor threshold immediates, nine epsilon reads, three emitter vtable stores and nine slots, three TYPDSystem constructor identity operands, 21 direct edges. Exact tested Git blob 752ba4dc881118437234240fe0e4e797efe71022. No native execution or asset corpus available for emission descriptor limits, no new settings or runtime code. The original PSU and pristine retail online images remain missing. The span/edge receipts guard static interpretation, not a proof of every emitter type or safe expansion.

## Resource-format follow-up

[YPD-RESOURCE-LAYOUT.md](YPD-RESOURCE-LAYOUT.md) identifies the YPD0 versioned parser, nested offset tables, typed emitter factory, 184-byte descriptor and 124-byte typed-record stride, plus four RTTI primitive buffer classes. Render-buffer allocation uses mode-dependent count and element stride rather than a universal billboard format. Three-profile verifier passes; original asset bytes remain required for actual format validation.
