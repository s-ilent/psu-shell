# Native-rate completion ledger (B-R / B / E)

**Standing rule: no unsound foundations.** Maintainer requirement 2026-12-13. A first runtime experiment at 120 Hz is not a license to build the production design around 120. Do not expand an exact-rate prototype into a permanent subsystem. Any new foundation must have explicit units, arithmetic bounds, owner/lifetime, transition semantics, compatibility/fallback and a verification plan before dependent work is accepted. Reuse sound existing native behaviour where proved. A deliberately bounded experiment can remain separate, labelled, disabled by default and never treated as closure. Known crash/memory-safety issues must be repaired or excluded by a proven gate before executing affected paths. Do not broaden the experimental range merely because the rate setter accepts it.

## Single source of truth

- [Current work-package status and next actions](RATE-LEDGER-STATUS.md): generated human-readable view.
- [Canonical work ledger](rate-work-ledger.tsv): stable IDs, priority, state, evidence level, native anchors, exact coverage selectors, evidence paths, responsible track, closure criterion and closure receipt. Edit this file when a finding changes, not just an issue comment.
- [Exact reference index](rate-reference-index.tsv): immutable initial pinned executable census (1,527 keys).
- [Per-reference work assignments](rate-reference-ledger.tsv): generated, one primary work ID per indexed reference. Filter by U01..U06 for unchecked references; the other rows are not necessarily solved.
- [Local verifier](verify_rate_ledger.py): fresh disassembly and raw operand count, exact index equality, no missing/duplicate assignment, mandatory closure receipts and derived-view consistency.

Snapshot: research before ledger d287023 (#172), delivery 638719a (#130), E43 main 694db58. Offline executable SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Preferred-image VAs, not original symbols or RVAs. Function boundaries and roles are only as established in linked receipts. Evidence paths without directory prefixes are relative to research/aoti-offline; tests/, modules/, docs/ are repo-root paths. The ledger conservatively leaves uncertain references in discovery, even where nearby code was examined.

### What the denominator means

The original 1,215 direct references cover ten addresses (rate, fractional scales, update serial, seconds/phase, pacer intervals). Add 20 input-inactivity refs and 292 direct calls (27 rate setter, 7 multiplier getter, 258 base task constructor), giving 1,527 keys. These are not 1,527 distinct functions or 1,527 confirmed bugs. All 52 direct serial refs, 32 identified relative-step conversion sites and 23 IDIV / 10 FIDIV sites have explicit work packages. A call key and a global-reference key can belong to the same function; do not double-count as bugs. All 82 nominal-second MOV readers are recorded as a census, not semantically closed. 950 of the original 1,215 remain in direct-reference discovery queues. The 258 task-constructor candidates remain a separate discovery denominator, not proven callbacks. Initial ledger has 61 work packages, none closed under the generalized requirement. All previous fixed-rate tests retain their evidence; none certify arbitrary-rate support.

No claim of total executable coverage: indirect aliases, propagated operands, fixed per-visit arithmetic with no timing global, task virtual overrides and other profiles are not exhausted by the direct census. G02/U06 explicitly cover that gap. Bound further discovery to the pinned profile's reachable native update graph and documented external callback boundaries, not an indefinite whole-program search. Use existing task-constructor candidate inventory, direct/indirect edges, owner/reset evidence and actual runtime observations; record explicit exclusions with rationale. New findings get stable IDs and evidence, including ones outside the initial index. If additional raw census keys are necessary, version the index and verifier counts together, retain the old denominator/provenance and explain the scope change. Never silently shrink the denominator.

### States

- prototype: wired in opt-in delivery; arbitrary-rate design or runtime proof missing.
- candidate: isolated source/ABI/model, not adopted by delivery.
- traced: meaningful native behaviour recovered, incomplete correction or parity evidence.
- partial: only part of the native dataflow/lifetime understood.
- unreviewed: census/discovery only; raw address is known, semantic owner is not.
- gate: explicit integration, design or acceptance condition.
- closed: closure criterion satisfied with reviewable proof or runtime receipt.
- excluded: explicit approved scope exclusion with evidence and safe refusal where applicable.

Evidence level is orthogonal: census, trace, model, abi-model, transaction are historical evidence, not claims of end-to-end acceptance. To close or exclude, record a concrete commit, test command/results and applicable runtime evidence or reasoned proof/review in closure_receipt. Do not close a row merely because it was handed off, compiled, or passed 120-specific models. Use proof when no-change correctness has been established, runtime for gameplay-dependent fixes, review for approved policy/scope exclusion. A discovery row may close only after its remaining selectors are empty and explicit assignments carry the evidence.

### Work order (finite, dependency-driven)

1. **G01 / F01–F10: foundation first.** Specify a single rate-independent simulated-time representation with bounded error and overflow, and separate native visit identity from elapsed time and discrete logical work. Prove fractional accumulation and phase retention across forced-rate transitions; generalize rate admission, pacer, input, period divisions and diagnostic rate policy. Arbitrary FPS means no hardcoded rate list or integer-multiple-of-60 design assumption; actual admitted range is bounded by measured correctness/performance. Native rate storage is integer today; fractional presentation refresh must not be conflated with it. Any extension to fractional native rates must explicitly resolve that ABI. No blanket truncation-helper change, global parity gate or LCM refresh table. Before implementing dependent fixes, agree their shared timing contract and replace unsound prototype assumptions.
2. **P0 concrete safety/progression blockers.** S03/S02 numeric lookup bounds, F08 divide hazards, S11 float-divisor/table case, D01 script mode, S01 timeout, S12 forced mode cache, T04/T12 copied records, S04/S05 movement. Reuse native proof and correct candidates against G01; preserve original callback and lifetime semantics. The 120 prototype is not the merge target. If an isolated memory-safety fix is needed before a private test, keep it bounded and separately receipted.
3. **Drain U01–U06 in batches while tracing the remaining domains.** Group by actual owner, not adjacent addresses alone. Resolve units, writers, consumers, state/reset/eligibility, aliases and disposition. For each classified site, move its exact selector into the correct work package, adding a new package if necessary. P0 discovery and observed regressions preempt low-priority visual work. Complete T/S/D/F domains, including domains determined correct without modification. Do not pad progress with more isolated arithmetic checks on already known fixed-rate models.
4. **G02 and G03–G05:** close reachable implicit timing and callback graph coverage, full combined local proxy build and native transaction, then runtime regression matrix. Integration with Track E uses one proxy/one INI, exact build hashes and no hosted CI. No actual update-rate claims from Present count or nominal setting alone.
5. **G06:** completion review. Stop when every row is closed or explicitly excluded, unclassified direct and task queues are empty, all reachable update-domain gaps have a disposition, and admitted rates pass the agreed acceptance gates. This is the end condition, not "keep searching until nothing imaginable remains." Unverified rates/profiles remain safely refused. Later discoveries reopen or add a specific row rather than restarting the audit.

Runtime acceptance matrix: legacy 15/20/25/30/60 as applicable, 60 control, 90/100/120/144/165/180/240 plus awkward positive rates (e.g. 73,97,239 within admitted bounds), transition sequences, pause/focus/turbo/device changes, long-run drift, wrapping/overflow/sentinel cases and bounded work at extremes. Measure actual native updates and Presents separately; compare movement/collision/combat, mission progression/timers, scripts/status, input/menu/movies, effects/audio, save and transition safety. A model alone cannot close a runtime-dependent criterion. Any rate that cannot be supported safely must be explicitly rejected rather than accidentally selecting another native mode. Avoid arbitrary test tolerances: tie tolerances to native quantization and observable semantics.

### Operating procedure

Each research/delivery batch starts by selecting open ledger IDs, handles a whole owner/domain or a meaningful block of unchecked addresses, updates evidence and work status in the same commit, and reports what moved from unchecked to assigned and what closed. Do not ask for approval on each small implementation step; stop only for a real dependency, unresolved safety/design decision, unavailable required evidence, or completion. If user input/runtime capture is necessary, identify the exact blocking IDs and work other independent rows before returning. No promise of background work from a chat. Track B-R #169 owns the audit and general design, B #2 owns delivery, E #5 integration, F #82 profile expansion. Keep one shared ledger reconciled with the latest delivery commits; do not maintain divergent progress counters across branches.

Local reproduction (no CI):
```sh
python3 research/aoti-offline/verify_rate_ledger.py 'PHANTASY STAR UNIVERSE Illuminus.zip'
# after intentional edits to the work ledger:
python3 research/aoti-offline/verify_rate_ledger.py 'PHANTASY STAR UNIVERSE Illuminus.zip' --refresh
```
Selectors: R:global@site1,site2 and C:target@call1,call2; @* claims all indexed keys for that operand/target, rest:kind:operand claims only unassigned keys after explicit assignments; '-' is a non-indexed work item. No implicit overlap. Normal verify compares derived TSV and Markdown; refresh writes only derived views, never the game or the canonical work/index inputs. Use the read-only native verifiers for detailed receipts in addition to this coverage gate. Initial raw index hash independently verified against actual supplied PE; current assignment and generated view checked by repository-side construction. The standalone full Python view-consistency check should be run in a checkout with all committed files.

## Analysis budget

Maintainer: complete the analysis within 20 turns, starting with batch 01 in [RATE-FOUNDATION.md](RATE-FOUNDATION.md). Track batch number, exact queue deltas and unresolved domains each time; prioritize broad audited groups. Do not spend turns on approval of each function. If the 20-turn budget cannot close the analysis, provide the exact remaining ledger and branch-ready handoff, not vague continuation. Runtime gates remain distinct and must not be marked passed from static evidence.
