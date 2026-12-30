# Actor age: ownership and displacement kernel

Delivery #130; B-R #169 at fc00d4d. Pinned AOTI offline reference; see [verifier](verify_actor_age.py). Research-only implementation, not part of the proxy.

## New findings

The direct +222 offset census is 74 references: 55 in the actor code range (21 writes, 34 reads), four direct record imports, 15 unrelated/stack candidates. This is a syntactic census with reviewed local roles, not complete alias or reachability proof.

- The common update saturates at 32767; 20 other local writes are construction/reset candidates. Existing native visit identity, zero/one entry checks, exact equality and low-nibble cadence must not be converted indiscriminately into elapsed age.
- +224 captures the age in one callback and is subtracted from age in two branches. The threshold comes from a virtual +D0 call; its units must be resolved with both branches.
- Four record handlers copy the age from source record +36 (three handlers) or +48 (one), along with neighboring state. All call virtual +E0 on the state block. Dispatch initialization contains all four handler pointers. Additionally 7064C0..C6 clears the whole block beginning at +220; 706C88..98 copies 40 bytes from source +34 into that block. These two writers are invisible to the direct +222 search. Do not infer the transport, persistence or source-rate units of these records from the copy alone. Trace producers and virtual consumers before choosing persistent age storage.
- 30-second and one-second modulo paths exclude zero and saturation; the angular target refresh has different zero behavior. Treat them as separate event contracts. A repeated raw age or current rate cannot recover elapsed time after a skipped visit, reset, import or rate transition. A parity gate stalls at saturation.

## Displacement kernel

The existing fixed-120 displacement proposal pairs samples based on raw age; this is not sufficient across transitions. The new [portable kernel](actor_age_envelope.h) integrates the original 60-Hz sample-and-hold envelope over an explicit interval of qualified elapsed age, in Q32.32 logical frames. Both 15- and 60-frame envelopes are supported. The weighted prefix sum is closed-form: for integer age k and fraction f, it is n*k-k*(k-1)/2 + (n-k)*f, clamped at n. Subtract prefix values at interval endpoints. This preserves the original sample at 60 and paired half contributions at 120, and does not require a rate table, per-visit loop, allocation or global parity. The actual scalar is weighted area divided by n and 2^32, then multiplied by the original amplitude. This models a constant-heading scalar envelope, not the native low-rate inner recurrence, vector rounding, state eligibility, collisions or RNG. Leave original legacy paths intact. Explicit time endpoints are a prerequisite, not a claim that the runtime already supplies them.

## Evidence

Run the Python verifier with the original archive and compile test_actor_age_envelope.c with clang or GCC. The supplied PE matched its pinned SHA-256; 74 direct references, four record imports and two additional whole-record writers verified. Python oracle: 2,341,066 interval comparisons. Compiled C kernel: 62,707,690 comparisons per compiler across every integer rate 61..10000 (arithmetic envelope, not engine admission), 200,000 mixed intervals included; Clang O2, GCC O2, Clang ASan/UBSan all passed. i686 clang-cl /O2 /GS- /Zl /WX kernel object compiled with no undefined symbols. Exact tested source blobs: afe045e3f0fb4e525310506f66fba25b3bc821e1, 987d5859881e1c513004185bc9996e3076657fd0, 2f6d7cc63228f1a742205550d50e37d973bc03a1.

Next: resolve record producers, +E0 consumers and qualified state lifetime, then connect the elapsed interval to native displacement. Keep raw age, copied records and angular recurrence unchanged until the owner contract is established. No new hooks, native runtime testing, full DLL build, admission expansion or ledger closure.
