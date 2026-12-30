# E43 — Repository structure and hygiene

Base E42 `4679c834b73c3b5c5569568a046779c1bdbb61a0`. Exact tested source tree `3398ce8d9740fb72d75d4acc8928ed9427bf5535`, published as `0d4f86eddd2d5a105177686556c2677804e57578` on the staging branch by private workflow 48922868558. Final integration commit changes only current guidance and the receipt.

## Integrated changes

- #128 (7f86b4ca) and stacked #134 (4b8bb5dc): relocate root test harnesses, fixtures and development tools. All 175 original tests plus six later fixtures moved to tests/ (181 total), all 27 root Python development tools moved to tools/. Reconcile 32 C/C++ fixture conflicts by verifying incoming changes were exclusively relative include-path changes and applying those changes to the current formatted fixtures. Shared PE inspection replaces its duplicate in graphics/. Preserve the current ABI verifier, shared source-extraction helper and all newer assertions. Update new test paths and callers, including Settings console build, LOD predictor, scene camera, UI aspect and keyboard fixture.
- #135 (cbc5f007): organize 23 track notes under their owning directories and retain historical Track B ledger and Settings notes; current Settings guide includes E38 workflows and E41 theme. Preserve later E41 research and receipts rather than replace with stale E37 documentation.
- #137 (8e0715c9): move 32 versioned receipts, byte-identical, into evidence/historical/, refresh the index. Native claims and original shader research stay in place.
- #136 (5b385eed): strict read-only repository hygiene. Reject root clutter, forbidden artifacts and broken links in active guidance; explicit original shader archive exception retained. Duplicate blobs are reported only, never deleted. Optional historical baseline mode is not used for current checks.

Root files: 238 -> 15. Strict gate passes on 1,242 tracked paths before documentation-only receipt commit, zero inherited root/link exceptions. Production C/C++ and headers under trace.c, core, modules, features, settings, graphics/modules, audio and profiles are unchanged. INI unchanged. No new feature admission or native code modifications. Supplemental formatting #156–160 intentionally not mixed into structural changes; rebase their moved fixture paths independently.

## Combined validation

Pinned supplied AOTI offline reference, local Zig 0.15.2 and clang-cl/lld-link. Source obtained through private workflow 48922292880, bundle SHA verified, remote reconstructed tree equals local exact tested tree. No proprietary binaries committed/uploaded.

- Full relocated mapped installer `python3 tests/test_framework.py --exe ... --manifest ... --all-manifest ...`: exit 0, 65,536 mixed configurations, 1,152 HighFPS combinations, 64 camera plans, rollback and late signature failure. Both claim manifests byte-identical to E42: SHA256 `80c66b74ac0d77d3b1bc67e1e13b7e94a6c3bfbe99ad0847512bbebb572a992b` / `37a469ea73ee83d11ec62d3f0fa7c4d850f6be2152fe5402dca57e6762152651`.
- Graphics real PE plan: 4,096 combinations, 2,854 mutations, 143 unique writes; shader-name table and 120 offset/negative checks pass; 40 x86 trampoline checks pass.
- Moved host runners pass: components, profile reader, source slice, LOD (348,160 comparisons / 16,660 exact accepted outputs), full native pipeline and 1,005 log batches, UI aspect (1,632,023 checks per compiler), scene camera preflight (59 checked spans, 3 writes, 1,530 preflight and 1,530 late mutations per compiler, nine rollback cases), Settings native helpers and workflows including 118 keyboard tokens, environment depth (132,000 fog/material and 2,000 reconstruction checks), five actual build capture tests and nine hygiene unit tests. Strict hygiene passes without baseline.
- Fresh five x86 targets built. Normal and developer proxy and GUI Settings have identical PE section layouts and bytes to E42 except .buildid. GUI and console resource 46,980 exact bytes. Existing Microsoft include warning unchanged.
- Not a fresh run of every relocated test. Earlier G migration comparisons are historical evidence; baseline-only failures are not claimed fixed. No native Windows execution or performance claim.

## Package

`psu-shell-e43-combined.zip`, 3,082,583 bytes; SHA256 `0c09830c3661f403562276fc0267913ae2f3a4c944c850a0234341d4bd8b6ff4`.
- Normal proxy `42366fa072157103ca80d7c7bb78ad4ae5528b662dc9fca902e90f5a2f5e90eb`.
- GUI Settings `152ad13dcdf5acb09370ab0dd56670803f65cd0f66d524651dd2a76faf95f999`.
- Developer proxy (not packaged) `ac978973e1555e234ac462601374c03985a7777c68e177cb42b8f3b56b20c3b0`.
- Pinned SDL3 3.4.22 x86 `2aee8bc9b9dc4fdb00890013ab872dbdd4f04c2c474f9d6f96c116835d0d6ef8`, unchanged INI and licenses. Eight ZIP members, CRC and exact Settings package identity pass.

Next: reconcile the supplemental formatting and active feature branches with relocated paths. Continue feature acceptance independently of repository cleanup.