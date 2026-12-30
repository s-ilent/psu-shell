# A-R2 — Nested low-atlas batch ownership

Refs #1, #214, #202. Independent runtime change based on main 7ded64f1; the dispatcher-boundary research and diagnostic-isolation PRs need not be merged first.

The low-atlas sidecar previously cleared every tag in the outer append interval, including those produced by a nested child. A child whose ID matched the parent's whitelist was retagged; a child with a different whitelist lost its tag. A consumed or rejected child record could also be reclaimed. This change keeps the existing queue/record/owner admission and transformation policies intact while making the synchronous append intervals exclusive.

- Each root batch starts a generation. A closed slot is reserved in that generation whether admitted, rejected, or consumed. Nested scopes close inside-out and an ancestor skips reserved slots. Different scopes may begin at the same count, including zero.
- Track up to 32 synchronous nesting tokens; never dereference a retained token. Flush, queue/buffer identity changes, count regression, unbalanced close, missing queue and overflow invalidate outstanding scopes. Older epochs cannot modify later scopes. A nested scope with a rejected transform still reserves its own interval without mapping it.
- No new native hook, setting, record mutation, whitelist, render target, or allocation. The same native low-atlas queue has 255 records, 48 bytes each. Added static storage on x86: 255 x 4-byte generation markers + 32 x 4-byte identity tokens + two 4-byte counters = 1,156 bytes. No change to high-atlas in-place mapping or native thread/lifetime assumptions. Generation wrap clears markers without touching valid transforms.

## Evidence

Local source based on the available A-R1 reconciled candidate (main 5762cc7f + #202); its sidecar and owner scope match the original main blobs exactly. The three changed production/test blobs checked against published tree. Main 7ded64f1 adds independent graphics-capture changes not included in those local links; no exact latest-main combined link or full planner rerun claim.

- python tests/test_status_icons.py --exe /local/PsuIlluminusOff.exe: 43 pinned native signature spans, two slots, 14 edges; GCC -O2 and Clang ASan/UBSan each pass 64,055,151 existing checks and 32,372 new nested checks, including same/different/declined domains, slot ranges, consumption, zero count, three levels/siblings, mutation, flush, missing queue, count/identity changes, out-of-order close, capacity, overflow, wrap and recovery. Source records remain unchanged.
- python tests/test_owner_scope.py: existing owner/geometry/glyph/radar/low-atlas suite passes.
- python tests/test_aux_status.py --exe /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe: 3,366 owner and 4,006 icon cases, 1,766 preflight + late guard mutations, 27 rollback faults and capacity gate; both native reference censuses pass.
- bash build-cross.sh and ZIG=/local/zig bash build-imgui-cross.sh pass on available A-R1 source, including PE/export/relocation checks. No changed patch claims. Native gameplay, measured CPU cost, native nesting occurrence and high-atlas nested ownership unverified. Track E should run its exact combined gates. No separate package.

Next: prototype common status text pass with exact class/owner admission and inherited-scope restoration; shared graphics scope still requires high-atlas and native forwarding proof.
