# Track G — startup installation acceptance and failure containment

The compiler is not an ABI ownership checker. Every normal proxy build (lean and ImGui, native and cross) now invokes `quality/verify_install_plan.py` before compiling/linking a new DLL. Command capture is not a build and does not execute the gate. A gate failure is a build failure, not a warning. Never distribute the old DLL left by a failed build.

## Required build inputs

- Python 3 and a host C compiler (default `cc` on Linux, `clang` on Windows; override with `PSU_HOST_CC`). Windows host tests are 64-bit so the private image mapping at 0x400000 can be reserved. Native proxy stays x86.
- An actual local admitted AOTI Offline reference executable. Set `PSU_PLAN_EXE` to its path, or place it at the checkout's PsuIlluminusOff.exe. The reference is read-only; no native code is executed and no proprietary bytes are uploaded or committed.
- Optional `PSU_PLAN_PSUC_EXE` for actual Clementine reference validation. Without it, the supported PSUC render/presentation profile is checked against an explicitly synthetic signature fixture. Actual PSUC admission remains a separate release acceptance requirement.

Example on Windows:

```bat
set "PSU_PLAN_EXE=M:\path\to\PsuIlluminusOff.exe"
set "PSU_PLAN_PSUC_EXE=M:\path\to\PSUC.exe"
build-imgui.cmd
```

On Linux set those environment variables before invoking build-cross.sh or build-imgui-cross.sh. The gate also runs standalone with `python quality/verify_install_plan.py`. Do not bypass it by invoking the compiler directly for a distributable build. CI without the private references may run host fixtures or capture commands, but must not publish a normal proxy build as accepted.

## Strict gate

The real installer and planner run against a private mapped copy with mocked write/protection APIs. Run the actual checkout INI under both frontends, then every singleton and pair of the 29 known request/owner bits, all-on, all-off, all-on minus each bit, and an all-on aspect/FOV case with valid non-neutral settings. The gate never calls runtime recovery. Any profile, signature, range, conflict, prepare, or write failure rejects the build. This is a finite coverage matrix, not exhaustive testing of every possible config or native instruction execution. Full mapped regression suite remains available via tests/test_framework.py --exe. PSUC uses its own strict profile fixture; the online reference has no native consumers in ordinary builds. New feature IDs must extend the gate inventory and dependency declarations in the same change.

## Runtime failure containment

Profile admission is independent of feature signatures. One structured diagnostic per failed attempt includes reason, recognised profile, owner/range, other owner/range, rejected owner mask, and remaining effective mask. The first report distinguishes unknown profile, unsupported profile, invalid config, native signature mismatch, plugin signature/write/dependency conflicts, invalid range, planner capacity, unverified write, stale bytes, preparation failure, recovered write failure and incomplete rollback.

There is still exactly one successful atomic startup transaction. A failure before commit leaves the original image unchanged; a write failure may retry only after complete journal rollback. Retry from a newly prepared reduced mask, not a subset of the old records. For write/dependency overlap, retain the valid writer and reject the consumer whose required bytes would be overwritten. Conflicting original declarations or overlapping writes reject both owners. Hard dependencies share the same table for expansion and pruning; optional debug graphics controls do not disable the overlay. Timing is owned by Turbo even when Turbo policy is off. Rejecting the UI owner also suppresses independent scene-camera preparation; aspect-dependent resolution is removed. Rejected owners cannot be reintroduced by config expansion. Incomplete rollback is fatal to further installation; the DLL remains loaded (unloading while a partial hook might reference it is unsafe). Do not claim that no bytes were installed after incomplete rollback. This does not make a failed native restore safe to continue playing.

Ordinary `match` declares a live native dependency; `match_original` is an explicitly reviewed pre-install-only identity check. Both verify original bytes and participate in signature consistency. Never use the latter to silence a real dependency or replace a shared hook owner/dispatcher. Every staged write still requires verified original bytes. Preserve the canonical runtime planner as the registry of actual resolved ranges and owners; avoid parallel hand-written address lists.

## Integration

The current main grade dependency is preserved in the shared table; when #238's independent colour grading lands, remove the grade-to-precision row as part of that merge. Rebase/reconcile the Track G commits with all current feature tracks, including Codex's local DoF correction. Never use degraded runtime success as acceptance. Verify the exact merged head with both native builds, full host tests, actual reference files and gameplay. Existing build scripts refuse to emit new DLLs unless the strict gate succeeds. No branch protection settings were changed.

The strict gate derives its known request inventory directly from `core/feature_ids.h`, excluding the derived-only live UI bit. The runtime requires the same owner to verify a staged write; another owner's read-only guard is not sufficient ownership evidence. Patch-only graphics quality policies can survive render lifecycle rejection; the orphaned graphics registration is removed if none survive.

## Local implementation receipt (2026-12-17)

Clang C11 ASan/UBSan focused host harness compiled the exact Git-blob-matched planner (4e5585db), journal (73f604b9), diagnostic header (13880003), dependency table (a376b0dc) and feature IDs (fff5a128). Passed: dependent read/write overlap in both declaration orders, typed owners and both ranges, zero native writes on conflict, reduced UI/input-only plan commit, original-only admission, conflicting original declarations, overlapping writes, native mismatch, invalid range, unverified write, stale bytes, successful journal rollback and incomplete-rollback classification. The dependency table passed 59,582 request-pair/rejected-bit/frontend cases (no missing surviving prerequisites and idempotent pruning), 1,922 pair and 200,000 deterministic random-mask admission comparisons against the previous expansion policy; patch-only native graphics survives render rejection. Exact gate orchestration source (65343271) and three mocked subprocess tests (7b83aaf7) passed: absent reference stops before host execution, strict test failure stops subsequent commands, successful orchestration calls all required fixtures. These are focused host results, not the full installer fixture, actual mapped executable matrix, Windows host mapping, linked native DLL or gameplay. No accessible original reference or full checkout was located in this session's Library; the strict gate is intentionally not reported as passing. Native acceptance and integration with #238 remain open.

## Second corrective pass

Structural declaration errors are latched for the whole plan. Even if a preparation function ignores a failed stage or another owner resets the current diagnostic, strict validation and production preparation reject the attempt before any native writes. Native signature mismatch remains a non-latched result to allow deliberate variant probes; their final preparation result still must be checked. PSUC presentation-only guards now belong to the presentation policy, rather than the renderer owner; the strict gate applies normal dependency expansion and verifies that a rejected presentation guard preserves render lifecycle. The host-only invocation `python quality/verify_install_plan.py --host-only` and Linux/Windows CI workflow run the real framework unit and synthetic profile fixtures without proprietary data. They never emit a build-acceptance receipt. Normal build scripts still require an actual AOTI reference.

## Combined post-processing acceptance branch

This source reconciliation has two parents: #238 b5938ae29f4424f45df37dd10ee4dfe9ecaf6245 and #243 4d62d888358af35290ea6f27407a3de1066076ae. Neither source PR nor main was changed by the reconciliation. Grade no longer derives precision. The explicit PSU_DOF_TEST_STARTUP acceptance variant retains its live-graphics request without Debug; the same macro is passed to the host gate. The build gate also checks the DoF wrapper with UI both enabled and disabled and rejects each of its 37 byte mutations in each case. Codex's corrected native guard ownership is preserved. Run on the local reference executable and validate both lean/ImGui builds, including the explicit startup variant as appropriate. No actual executable-backed acceptance or native build has been performed on this merge commit in this environment. This is a review/acceptance branch, not a request to merge #238 or #243 separately without verification.
