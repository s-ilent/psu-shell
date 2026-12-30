# B-R batch 01/20 — generalized timing contract and reciprocal consumers

Maintainer has set a 20-turn analysis budget. Track analysis separately from delivery/runtime closure; complete whole batches, not one function per turn. No CI, no delivery code changes. Baseline #172 c7f79cb, #130 638719a. The offline pinned PE is unchanged.

## G01/F03: candidate shared simulated time

Use Q32.32 **logical 60 Hz frames**, not Q32.32 seconds (the frame unit makes original 60 Hz steps exact). Time is elapsed qualified simulation visits, not wall-clock/QPC, Present count or native visit identity. Preserve the latter separately. Each integer rate r has step quotient floor((60*2^32)/r) and remainder. At fixed r distribute remainder by integer carry; after k visits time=floor(k*60*2^32/r), remainder exact. At transition rescale remainder floor(old_rem*new_rate/old_rate), which preserves phase to within less than one new-denominator quantum; loss <1/new_rate LSB per transition. Quantized published time differs from exact time by <1 LSB plus accumulated transition error. 1 LSB is 1/(60*2^32) seconds. At constant rate no cumulative drift. 32 integer frame bits give about 828.5 days from zero; reject overflow, never wrap absolute time silently. Session origin, resume/serialization and full overflow-fault handling remain required before adoption. Tested arithmetic envelope 1..10000 integer Hz is deliberately not engine admission; native configured rate stays integer, presentation refresh may be fractional independently. A higher or fractional native rate requires its own checked ABI/arithmetic bounds, not a list of hardcoded refresh rates.

Keep separate projections for native seconds, short bounded deadlines, visit identity and event cadence; do not blindly replace 600-unit native record encodings with Q32.32. Duration conversion and sentinel/wrap proofs remain per owner. For eligible discrete work, accumulate fractional logical frames and return number of complete logical operations; do not count skipped/ineligible visits or globally alternate update parity. The sample cadence helper covers 60 Hz logical work from a known origin with valid input deltas, bounded <=60 operations/visit in the arithmetic envelope. Where an owner is not visited every global tick, use a local accumulator with its own rate residual and reset semantics if exact fixed-rate boundary parity is required; consuming rounded global deltas on noncontiguous eligible visits can be one LSB short at a boundary. No claim that the example alone closes that contract, nor that all subsystems use 60 Hz logical cadence. Continuous work uses elapsed fractional units; discrete operations preserve ordering and captured mode. Legacy forced modes may intentionally use original quantization rather than exact 60/r; preserve this as an explicit consumer policy, never silently change legacy behaviour.

Pacing is a separate rational QPC clock; it must use actual rate, carry quotient/remainder, handle frequency/lease discontinuities, and keep native platform mode semantics distinct. Input timing uses elapsed hold/gap durations plus bounded history; native history size and integer threshold scaling cannot be assumed arbitrary-rate safe. Script budget must preserve deliberate zero mode separately from positive mode with no work due. No broad activation until these contracts and safety rows pass. The prototype header uses host uint64 arithmetic; x86 freestanding integration must verify generated division helpers and ABI, particularly at rate transition. No global rate change, native adapter or DLL in this batch.

Tests: test_rate_foundation.py builds actual rate_foundation.h and model_rate_foundation.c with Clang ASan/UBSan, Clang O2 and GCC O2; each 50,005,000 fixed-rate visits (all integer rates 1..10000, each first full second; exact quotient, remainder and 60-Hz cadence from zero), refusal and overflow. Independent Python Fraction oracle 100,000 mixed visits, 94,308 rate transitions; accumulated representation error 633.102677 LSB, conservative bound 1601.997399 LSB (~6.22 ns). This checks a mathematically explicit transition contract, not actual native scheduler behaviour. G01 remains open.

## U05 discovery complete: all reciprocal-second reads assigned

Native 9A383C is 1/rate. Pinned census 30 direct refs = two writers in F01 plus 28 readers. Fresh actual PE verifier identifies all 28 as float add/subtract and store of the same field, never integer truncation at the examined operation. 27 refs belong to 18 callback entries with exact rdata function pointer slots; one direct entry 470470 has sole direct caller 46DEFE. This is local arithmetic and ownership-anchor evidence, not full proof of allocation/lifetime or once-per-visit cadence. Treat these as likely retain-native paths pending callback/reset/threshold review. The verifier prints every store and field. Local table:

| Entry | Callback slot | Reference sites |
|---|---|---|
| 455a20 | 8a1724 | 455a60 |
| 456100 | 8a18f4 | 4562f2 |
| 456520 | 8a189c | 456581 |
| 456c50 | 8a17f4 | 456c7b |
| 457e50 | 8a1858 | 458412 |
| 4587a0 | 8a1808 | 458bb4 |
| 458e20 | 8a17cc | 45927e,4593ab |
| 459810 | 8a170c | 45991f,459955 |
| 459ca0 | 8a16a4 | 45a1bf |
| 45a7e0 | 8a181c | 45a84e,45a89c |
| 45aa20 | 8a17e0 | 45aa47 |
| 45ade0 | 8a17a4 | 45ade0 |
| 45afb0 | 8a1790 | 45afc8,45b1ba,45b1e4 |
| 45b3f0 | 8a16dc | 45b4c8 |
| 45ba70 | 8a1904 | 45bbcc,45bdb5 |
| 45c220 | 8a1748 | 45c466 |
| 45c6c0 | 8a1868 | 45c6c0,45c6e8,45c96e |
| 45cce0 | 8a18ac | 45ccfc,45ce84 |
| 470470 | direct 46DEFE | 4706dd |

Examples: 455A60 subtracts from [EBP+3C] and compares zero; 4562F2 adds to [EBP+2C] and compares 0.40000000596 before allocation path; 456581 compares accumulated [EBP+2C] to reciprocal result from 482A80; 45927E and 4593AB share entry 458E20 and field +5C with thresholds .25/1.5; 45991F and 459955 are different fields +28 countdown and +30 elapsed in 459810; 45B4C8 compares [ESI+70] to dynamic [ESI+74]; 45C6C0 increments +30, 45C6E8 increments +3C, 45C96E increments per-record +0C; 4706DD increments [EBP+A74], compares .5 and may call 5A81C0. Constant thresholds and reset behavior may differ in floating point near exact crossing, so no blanket "safe" classification. R01/R02 remain partial; U05 closes only the raw discovery queue. No extra timing hook.

Run `python3 research/aoti-offline/audit_reciprocal.py 'PHANTASY STAR UNIVERSE Illuminus.zip'` and `python3 research/aoti-offline/test_rate_foundation.py`. Exact tested source hashes: header 0f0ec51230083d96d7824c58a6eaf43376e3c1a3, C 27d47fca8aa6c271b29bc846a49076242a26134f, oracle fa884916eff1fdc8d65a666ef900ade7850278b2, audit e00b4cedb0ee2e2980f0adf53bf9b887b908465d. Direct queue 950 -> 922; task queue unchanged 258. Next batch prioritize U03 relative timestep and U04 motion scale, plus concrete P0 S11; continue larger groups rather than individual reports. The budget applies to static analysis and design; runtime acceptance may require real captures and Track E integration, which cannot be fabricated.