# A-R2 — Status and detail dispatch boundary decision

Refs #1, #202 and [existing UI semantics](UI.md). Main 5762cc7f; independent of the A-R1 diagnostic isolation PR. This is a read-only research batch, not an interception or a new runtime admission.

## Verified native topology

| Method | Offline | Earlier online | Contract | Existing scope sites |
|---|---|---|---|---:|
| Status text | 5AEB70 | 5AF6E0 | ECX owner, state +21 != 3, tail-dispatch +154, otherwise RET | 8 |
| Status graphics | 5AEB80 | 5AF6F0 | ECX owner; state gate, optional CSD panel under depth setup/restore, then tail-dispatch +158 | 6 |
| Detail text | 596940 | 597380 | ECX owner; state gate, four stack arguments from cast X/Y, alpha and depth + .01, call +148, RET | 3 |
| Detail graphics | 596980 | 5973C0 | State gate, optional CSD panel, same four arguments, call +14C, restore ESI/RET | 2 |

Both pinned profiles have identical full dispatcher bodies after checking and normalizing relocated operands, including the .01 constant. 15 status text classes, 14 common graphics slots, four detail classes. Mission has its own graphics slot and calls the common graphics method before additional conditional work: offline 5B8D20 -> 5AEB80 and online 5B9820 -> 5AF6F0. Thus 14 graphics slots does not mean only 14 possible owners. Status text has 14 distinct leaves and graphics nine including the shared no-op and Mission/Probo. Detail Base/Player share a graphics no-op. No-op methods are not suitable shared hooks.

Existing admitted status text owners: Ability, Equip, Item, MainMenuRight, Job, Pcard, ShopSearch, Terminal. Graphics excludes Pcard and Terminal. Detail text admits Item/Player/Product; graphics admits Item/Product only. All 19 existing offline pointer claims match original bytes and exact slots; no changes to them. Player status, Mission, Probo, ItemBase, base classes, RateDisp and JobChangeCompParam must not acquire new policy merely from common dispatch membership.

The read-only rel32 candidate scan of the code section finds only the Mission base edge among the selected common and currently hooked status leaf targets in either reference. This is not proof of instruction boundaries for arbitrary bytes, indirect target completeness, scheduler reachability, or the absence of other runtime callers. The Mission instruction is independently checked at its known entry. Do not equate absence of a raw direct edge with a proof that a shared interception is safe.

## Boundary decision

- Status text is the first candidate: no panel draw, so the shared method's native conditional dispatch provides a natural logical scope. Preserve inherited scope for unadmitted classes; do not clear it just because the common method is used. Preserve state-disabled behavior, exact owner/project receipt, native target and return semantics.
- Status graphics: reject a wholesale move to entry as an equivalence-preserving change. The six current specialized graphics scopes start *after* CSD drawing; entry wrapping expands both owner transform and queue batch to earlier operations. The existing project-based panel policy remains authoritative. The shared specialized pass is the relevant candidate, subject to native ABI and actual forwarding evidence.
- Detail methods differ from ordinary status: they already wrap the common method through the selected class slots, and the graphics scope already includes the panel. Specialized detail methods take four stack arguments, not the status leaf ABI. Do not merge the two families by treating both specialized methods alike.
- Universal geometry sink rejected as an owner boundary: the current raw and deferred paths have different coordinate and producer contracts. Scheduler/task root remains unproven. No production change until the existing narrow coverage and fallback are maintained and the candidate forwarding/nested scope behavior is tested.

## Newly reproduced sidecar limitation

The actual production low-atlas sidecar captures an appended slot range. End of batch clears every tag in that range before applying its own whitelist. A nested child range can therefore lose its ownership when the parent closes, even when the queue, buffer, epoch and record are unchanged. With overlapping icon domains, the child transform can instead be overwritten. The probe uses a nonzero initial queue count, distinct owner transforms, two slots and either ordinary rating versus Ability ID or the same rating ID. Both GCC -O2 and Clang ASan/UBSan print child tag lost / child transform overwritten or lost.

This is a host reproduction of the range algorithm, not evidence that the native game's current admitted leaf methods actually nest. The probe deliberately reports the observed result instead of treating the incorrect behavior as an acceptance invariant. Do not broaden the graphics scope until nested ownership and rejection/untagged slot disposition are defined, with queue reuse/flush and epoch behavior preserved. The parent must not claim a child-owned slot simply because its ID happens to satisfy the parent whitelist. Retain narrow current scopes until a replacement is proved. No changes to native queue contents.

## Reproduction and scope

Run from repo root:

- python research/aoti-offline/verify_ui_dispatch_boundaries.py --exe /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe
- python research/aoti-offline/probe_ui_batch_nesting.py

Both binary receipts and both compiler probes executed locally and passed their characterization checks. Local source blobs confirmed on main: icon_queue.inc 10ff55421ac88565d855c90a9d704cd453782dd5, geometry_policy.inc 96c6de891d32ded546cff82f5301bbfa170bd63a, owner_scope.inc 58ee310df37710e30c509b84e8f1d413c2fe6767. The local manifest includes A-R1 diagnostic removal, which does not affect the 19 checked pointer rows; those rows match main. No production code, build scripts or claims changed. No game execution, native scheduler proof, x86 forwarding prototype, performance measurement, Windows testing or online admission. This is A-R2 boundary selection and a concrete prerequisite for consolidation, not completion of A-R2.
