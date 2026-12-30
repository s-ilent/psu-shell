# PSU Shell development rules

Paths in this guide are relative to the repository root unless linked. Read README.md, docs/agents/WORKSTREAMS.md and FRAMEWORK.md before editing. Check current main, open issues and PRs. Work from current main on a short-lived feature branch, named track-a/..., track-b/..., track-c/..., track-d/... track-e/..., track-f/..., track-g/..., track-h/... or track-i/.... Track E integrates reviewed changes. Do not fork the shared framework into independent proxies.

- Deliver game improvements. New framework abstractions must solve a demonstrated integration requirement.
- One x86 dinput8.dll, one psu-fix.ini, one executable-profile system and checked installation transaction. Each test archive has exactly one owned proxy DLL (dinput8.dll) and one INI configured for that test. Include pinned x86 SDL3.dll and its license in the game root for modern controller support; do not use psu-deps or require a separate install.
- Preserve original behaviour when a feature is disabled. Use shared native lifecycle owners, no duplicate patches to their sites. Verify signatures, calling conventions, preserved registers, stack cleanup and object layouts. Check both write/write and read/write conflicts.
- Keep physical scene/presentation resolution distinct from logical UI dimensions and simulation timing. Select any of the six native resolution entries or configure a custom raster through the Settings App. Derive UI eligibility and layout from actual engine dimensions and native owner/profile guards. Evaluate each feature through its own configuration, lifecycle and capability checks. See [display configuration and feature eligibility](../../FRAMEWORK.md#resolution-slot-versus-feature-eligibility).
- AOTI offline is the current reference, but AOTI offline, AOTI online and original PSU are required support targets (Track F, #82). Do not assume original PSU or online builds share addresses. Keep game binaries, assets, raw captures, logs, saves and downloaded toolchains outside Git. Preserve upstream dependency licenses.
- Use the existing offline Zig 0.15.2 + clang-cl build and host tests. Include the relevant signature/mapped-executable checks when reference binaries are available. State clearly what was not tested. Windows gameplay validation is distinct from host mocks.
- Track G (#46) improves integrated code quality downstream of E. Follow quality/README.md and the verified split formatting migration; preserve native ABI, test coverage, generated files and vendor code. Keep mechanical formatting, directory moves and functional changes in separate reviewable PRs. Do not auto-fix unrelated active work; send verified batches back to E.
- Track H (#49) may investigate optional third-party audio backends; preserve the original sound engine and one audio root, and keep the one-proxy/one-INI test contract until Track E agrees a separately managed optional dependency package. No system-wide changes or hot-switching live audio devices.
- Feature-specific ImGui controls should serve actual game testing. Do not spend a release on speculative panel infrastructure. No competing input capture or COM wrappers.
- Track E coordinates one combined release with a concise manual test checklist. Track owners provide reproducible tests, patch claims, limitations and runtime evidence in their PRs.

- Track I (#60) owns the standalone Settings App on short-lived `track-i/*` branches. Keep the user-facing interface simple and responsive; only expose settings with actual runtime consumers. Coordinate runtime semantics with the relevant feature owner and release packaging with E. Native settings research remains #44.

## Shared stewardship — the communal garden

The repository is our collective memory and shared working environment. Workstreams steward areas of the same project; they are not competing teams. Measure success by the improvement to the whole game and project, not by the amount of code, research or attention attributed to a track.

- Before starting work, consult existing repository research, open PRs and related workstream issues. Reuse established findings and working implementations rather than rediscovering them or building competing infrastructure.
- Leave reusable findings, source references, native semantics, experiments, negative results and limitations in the appropriate shared research or evidence records. Cross-link relevant discoveries to other workstreams so they can use them without needing the original conversation.
- Coordinate overlapping work early. Improve the shared owner or contract instead of introducing another implementation; respect active changes and do not overwrite unintegrated work. A track's stewardship does not imply exclusive ownership.
- Keep work small enough to integrate promptly, and help Track E maintain a healthy main. Share reproducible evidence and actionable handoffs rather than accumulating private branches, redundant tests or process for its own sake.
- Prefer demonstrated benefit, simplicity and existing prior art over architectural novelty. If another track has already solved the problem, reuse its solution; enabling that track or avoiding unnecessary work is a successful contribution.

## Integration policy

- Track E merges reviewed, reconciled changes into main as soon as the applicable build, host, signature and combined patch-plan gates pass. Do not accumulate separate integration PRs or long-lived staging branches as substitutes for merging. For maintainer test packages, enable all integrated gameplay and visual improvements by default, including SDL3, and retain runtime A/B disable controls. Keep captures, diagnostic audits and unsafe research-only candidates off. Native capability gates and fallback remain mandatory; test configuration is not a claim of Windows acceptance.
- Reconcile the latest unique changes, preserve prior tested functionality, and close PRs whose heads are already ancestors of main or whose changes are demonstrably superseded. Do not close a PR with unintegrated unique work. Track owners should base subsequent changes on current main and avoid resubmitting already integrated code.
- Produce test packages from identified main commits (a temporary test branch is acceptable only for a specific unresolved integration blocker). Record runtime regressions and their fixes in the workstream issue. Do not claim a native runtime pass from static or mock tests.

## Native research record

- Track C: before graphics/shader work, read [the established renderer design](../../graphics/research/RENDERER-DESIGN.md) and [the maintainer-authored native shader archive](../../graphics/research/native-shaders/README.md). The original shader reconstruction is preserved by explicit maintainer request; use it rather than rediscovering it. GTAO belongs in the ambient material term for both world and characters, not a final scene-colour multiply.

- Keep `docs/research/` current as part of each reverse-engineering change. Document original function identity, calling convention or known registers/stack cleanup, call edges, object-relative fields and lifetime, static/runtime evidence and unresolved boundaries separately from the injected implementation. Add/update semantic ledger entries where known; label candidates and unresolved names explicitly. Never treat a hook name or heuristic caller-owner match as a recovered original symbol. Consolidate recovered evidence into the current authoritative topic and ledger. Correct or remove superseded conclusions and instructions in the working tree; Git history preserves obsolete versions. Keep source provenance and genuinely useful dated negative or validation evidence, clearly scoped to its original build/profile.

- Extend the detailed `research/aoti-offline/` call, slot and field tables when new binary-verifiable topology is established. Run its read-only verifier against the pinned executable; retain the broader `docs/research/` semantic catalog and cross-link the two rather than discarding evidence.

## Runtime testing priority

- Treat in-game A/B testing as a first-class integration gate. Prefer installing checked dormant adapters once, then applying bounded session-only policy commands at the relevant native lifecycle boundary. Expose requested state, capability/faults and actual application counters in the existing shared ImGui frontend.
- Do not write native code pages live, reset fault latches, mutate resource ownership mid-draw, or independently install competing command/input owners. Where a restart remains necessary, document the native resource/lifetime blocker and the intended transaction. Preserve user-controlled session overrides even when automatic smoothing defaults change.

- Settings saves must never create persistent INI backups or numbered copies. Preserve temporary candidate validation, atomic replacement and stale-file guards, and clean up temporary candidates. Do not delete existing user files automatically.

## Repository hygiene

- Keep current guidance in README.md, FRAMEWORK.md and docs/agents/WORKSTREAMS.md. Record dated claims in evidence and native research; link old guidance through docs/HISTORY.md instead of appending release histories to the root README.
- Keep tests, build/verification tools and research in their designated directories. Keep unique native facts, reproducible evidence, necessary licensed source and user data. Remove redundant, stale or superseded documentation after transferring any still-valid unique facts to their current topic and repairing references. Historical implementation instructions and milestone backlogs belong in Git history, not in the active research tree. Check current main and actual source before updating a claim; do not relabel an old test as a current pass. Use separate reviewable changes for structural moves.
