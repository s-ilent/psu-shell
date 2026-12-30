# B-R batch 04/20 — integer-rate reference audit

Baseline #172 532849e. Pinned AOTI offline PE SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. All 154 previously unchecked direct references to 9A3830 examined through local instruction windows and assigned. This completes the raw 203-reference integer-rate discovery queue. It is not semantic closure of all consumers, and does not establish reachable gameplay paths. Some work groups intentionally collect similar local arithmetic in different objects; offset similarity is not owner proof. No game changes.

## New high-priority findings

### I01 — hidden quotient gates

Earlier direct IDIV census only counted IDIV with a global memory operand. At 40421A, 404DD8 and 40585A the integer rate is loaded into ECX, numerator60 then CDQ/IDIV ECX at 404226,404DE4,405866. TEST EAX,EAX then JLE bypasses a store to actor+1F0 at 404242,404E03,405888 respectively. At rates >60 quotient zero, so bypass always taken. First two continue to virtual+174 or 513570; third JLE4058F6 returns directly, bypassing not only the timer store but +1EC=1 and 513570(state5). This is an actual control-flow difference, not simply fractional arithmetic. 404242 duration is floor(60*r/60) = r; 404E03 floor(1800*r/60)=30*r; 405888 floor(10*r/60). 403EAB similarly calculates 30*r without quotient gate, 40AC08 computes r, 40208F writes10*r to +230. These are local receipts, not proof all share same actor lifetime or that bypass is unintended for all modes. Resolve native semantics before making state selection depend on configured rate. Do not just force EAX positive globally.

### I12 — equality-only expiry and narrow ages

603D4B reads WORD actor+8FA. If zero, calls 611280 on +7DC, increments +8FA, returns false. Nonzero 603D71 multiplies stack duration by integer rate, sign-extends age at603D7C, CMP at603D7F and JE603D92 to completion (virtual+2C8 then writes child+84=10*r and +8C8=1). Otherwise increments +8FA and returns false. Earlier state7 and native 4B4010/D5EA88 paths may bypass or trigger completion independently. If a one-second duration has age90 at120 and switches to60, new comparison target60 is below the age; equality cannot be met on subsequent increasing signed ages before wrap or reset. Conditional counterexample, not measured hang. A duration-domain crossing test must preserve age0 entry, completion callback and original eligible visits, not indiscriminately substitute >=. Other signed WORD ages +8F6/+8FE/etc and shared +7DC/+84 timer need coherent lifecycle audit with I13.

I09: 51C7D0 rejects age>=0x7FFF, IDIV at51C7E1 uses 30*r; if rate>=1093 threshold exceeds maximum usable positive signed age and modulo event cannot fire within that domain. 51D6E2 compares WORD actor+222 with AX from 10*r (at6554 wraps threshold to4), 52F8CB compares another WORD with AX from5*r. These are concrete bounds on naive arbitrary-rate admission, not recommended rates. 5273A0..B2 unsigned serial divisor floor(r/4) also becomes zero below4; already in T09. Do not conflate arithmetic-model range 1..10000 with a supported engine range.

### I19 — rate-derived globals initialized via function pointer table

Nine small initializer-like functions have literal addresses in adjacent data pointer arrays (raw 52DB70,52DBE8,52DC30); sole direct writes in text to the corresponding globals, with direct consumer counts below. This is consistent with startup initializer tables, but the invocation sequence and any indirect re-entry/alias is not yet proved. If calculated before configured rate promotion, retained visit counts may not scale with later rates. Resolve every reader and copied value before choosing an elapsed-time representation.

| Initializer | Global | Formula | Direct reader VAs |
|---|---|---|---|
|84F810|D61D1C|300*r|5CE553|
|84F830|D61D20|300*r|5CE7E3,5CE7F6|
|84FC30|D66D4C|5*r|6355DB|
|84FC40|D66D50|trunc(2.5*r)|6355E9,635605|
|84FE80|D6B12C|5*r|6DA357,6DB9B0,6DFFA0,6E10D0|
|84FE90|D6B130|10*r|6E002D|
|84FEA0|D6B134|15*r|6DFFDF|
|84FEB0|D6B138|10*r|6E1172|
|84FEC0|D6B13C|15*r|6E1113|

I05 has another conditional multiply of already rate-scaled global D5CCD4 at43A29D (writer4397D7), potential double scaling, requires all mode/writer/consumer closure; not yet a proven defect. L10 4DA438 skips table-derived +40 store above60; original value/branch policy needs evidence. I08 4E44D0 divides by a converted rate-derived duration, but zero is not shown to be introduced at high rates; establish valid source duration first. I17 and I18 share motion-command setup through 48EE10/48E250; do not patch each call merely because it converts half-second duration into visits.

## Local receipt work groups

| ID | Newly assigned | Role and next criterion |
|---|---:|---|
| I01 | 6 | Actor state countdown initialization and quotient gates. Three register-divisor floor(60/r)>0 gates skip +1F0 stores above60; 40586A branches to return, skipping state transition. Recover +1F0 ownership/units and all callback conditions; distinguish explicit native modes from rate quotient. Other sites create rate*duration counters; inspect separately. |
| I02 | 5 | Register-divided angular increments and limits. 30720/r and ±36864/r limits via register IDIV; signed angle differences, target clamp and wrap. Exact arithmetic at 60/120 alone insufficient; generalize residual/crossing only with owner evidence. |
| I03 | 3 | Timed counters and command duration. +4 compares old age to 10*r or 3*r while incrementing; separate duration argument 2*r. Distinct owners pending trace; preserve strict order, reset/eligibility and captured duration. |
| I04 | 7 | Paired cached durations and repeating callbacks. 5*r stored in +C8/+CC with inverse coefficient, three decrement/reload +B0 paths and 3*r timers +74/+28. Validate separate construction and duration semantics; preserve callback+98/+20 and phase across rate change. |
| I05 | 9 | Rate-scaled task and global duration family. Cached +614/+618 and globals D5CCD0/D5CCD4 multiplied by current rate, +624 compared to 5*r, later multiply D5CCD4 by rate again at43A29D. Trace actual global writers/readers and conditional modes; distinguish intentionally different units from double scaling; +8 counter compared to600*r separately. |
| I06 | 9 | Resource duration offsets and scheduler setup. WORD/BYTE duration*r minus converted offset, stored +30/+3C/+2C/+88/+440; two 2*r command arguments and +8 strict one-second threshold. Distinct owners including S06 scheduler; trace duration data and offsets, clamp/sentinel and transition behavior. |
| I07 | 3 | Cached short timers and quantized WORD step. 2*r timer, float-derived integer duration, separate 1000/r integer quotient in +BA with native +B8 initialized10000. 60 gives16,120 gives8, irregular rates lose precision; other +BA decrement/reset paths may be distinct owners. Trace actual lifetime and usage before correction. |
| I08 | 15 | Progress and motion duration class family. Multiple explicit vtables 8B1B58/8B1CC4/8B1CF8 etc. Cached duration and per-visit count, scaled coefficient paths, converted duration subsequently used as divisor at4E44D0; establish positive source bounds (not asserted new high-rate zero), separate class lifetimes, motion callbacks and phase. |
| I09 | 7 | Actor age tests, periodic random dispatch and narrow thresholds. Raw age compared with rate-scaled resource/constant, modulo30*r and modulo r with saturation guard, WORD threshold 10*r or 5*r truncates at large rates. Trace eligibility, reset, RNG and signed/unsigned widths. Example 30*r exceeds saturated 32767 at1093; 10*r truncated to AX at6554 gives4. Rate admission must account for these bounds. |
| I10 | 3 | Randomized duration and quarter-second age. Two random-derived quantities retain captured rate for duration math; separate +24 age compares against trunc(r/4). Trace actual random duration formula and callback cadence/reset. |
| I11 | 1 | Rate argument to external helper. Rate passed unchanged to 7DBCA0; recover destination contract and whether it accepts arbitrary positive integer rates; retain explicit native modes. |
| I12 | 22 | Actor command/status timing and equality expiry. Dense command/actor family uses rates multiplied by resource/status/constant durations, narrow signed age fields +8F4/+8F6/+8FA/+8FC/+8FE and other counters. Equality-only +8FA at603D81 can miss a reduced threshold across transition; preserve special age0 entry and earlier escape conditions. Trace command branches and shared child +7DC/+84 timer together with I13; distinguish owners at same offsets. |
| I13 | 11 | Shared +84 state timer and status flag lifetimes. Cached +84 initialized10*r and later compared against live10*r or r with strict expiry and flag/callback dispatch. +1C/+18/+8C separate incremented ages, 2/10/4/8*r thresholds. Three state writes10*r at60EF*. Trace relation to I12 actor child; resolve init/reset/serialization and transition migration together. |
| I14 | 3 | Rate-derived WORD transition delay. Three paths store +2BA = max(floor(r/30)-1,0) for positive r; explicit <=30 branch. Reader at621E4F; trace countdown semantics and native skip policy, irregular-rate behavior. |
| I15 | 14 | Rate-scaled parameter math and dynamic target selection. Vector limit/scale and reciprocal calculations, resource threshold comparison, random duration*r, inverse duration and cached parameter math; dynamic angle family D04 nearby but alias not proved. Verify denominator positivity, resource widths, ownership and downstream target crossing. |
| I16 | 1 | Periodic two-second age counter. Compare +20 age to2*r before increment, reset and callback6391D0. Preserve phase and eligibility through rate transition; locate constructor and reset aliases. |
| I17 | 7 | Shared half-second motion command setup. trunc(0.5*r) supplied as command argument; helper computes vector endpoints and dispatches common setup. Trace cached duration/state, command ownership, endpoint and callback semantics through transitions. |
| I18 | 6 | Additional interpolation setup and lifetime thresholds. Three optional half-second/one-visit arguments to common setup paths; 180*r old age threshold, variable (duration+2)*r and signed byte*r cached at +24. Trace actual owner and distinguish immediate one-visit mode from time-based interpolation. |
| I19 | 9 | Startup callback rate-derived global caches. Nine initializer-like functions calculate 300*r,5*r,trunc(2.5*r),5/10/15*r into globals. All direct reader addresses recorded. Prove table invocation order relative to rate authority, reinitialization and copied values; migrate duration domains rather than rewriting live globals without lifetime proof. |
| L06 | 2 | Additional refs assigned to existing timing domain; exact selectors in canonical ledger. |
| F03 | 1 | Additional refs assigned to existing timing domain; exact selectors in canonical ledger. |
| L10 | 1 | Additional refs assigned to existing timing domain; exact selectors in canonical ledger. |
| L11 | 4 | Additional refs assigned to existing timing domain; exact selectors in canonical ledger. |
| M04 | 2 | Additional refs assigned to existing timing domain; exact selectors in canonical ledger. |
| T09 | 1 | Additional refs assigned to existing timing domain; exact selectors in canonical ledger. |
| S13 | 2 | Additional refs assigned to existing timing domain; exact selectors in canonical ledger. |

## Verification and progress

Run python3 research/aoti-offline/audit_integer_rate.py 'PHANTASY STAR UNIVERSE Illuminus.zip'. The exact script was run locally with optional prior unchecked address snapshot. Pinned PE digest, total 203 integer-rate refs, 154 unique local instruction receipts and exact prior set equality, three register-divided quotient gate branches/store targets, equality-only and WORD limit receipts, 9 initializer pointer entries and all direct consumer addresses, constant2.5; mathematical checks over rates1..10000 and signed-age counterexample passed. Tested script blob ec78f04ead9a883423e5860b22c55d7115ac79fd. No native execution, no runtime modifications. All new I rows are partial, not closure; U02 discovery closed. Direct unchecked720 ->566, only U01 float-rate refs remain; U06 258 task constructor queue remains. 115 packages, 4 discovery closures. Next batches tackle float-rate inventory in bounded address groups and then owner/lifecycle audit. 16 turns remain. No CI.
