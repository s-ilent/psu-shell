# Track G — Code quality tools (#46)

Track G consumes integrated main and returns reviewed, independently verified changes to E. This configuration establishes the formatting and analysis policy. The preview utility remains restricted; the maintainer-directed formatting migration was executed separately and split into independently reviewable subsystem PRs. G02 migration PR #47 was reconciled and verified in E32 before the first two formatting batches were integrated. See ../evidence/e32-integration.md for the combined validation and remaining limitations.

## Pinned portable tools

Use LLVM 19.1.7 (Debian 1:19.1.7-3+b1) from the shared project library or an equivalent verified installation. The supplied minimal archive `llvm-quality-tools-19.1.7-linux-x86_64.tar.xz` has observed SHA-256:

```
e7fad7fe0eb7abc5049479786c82e3ce303e34b18ac780ceb6fa2cbfa7236af3
```

The archive is not tracked in Git. Extract to a private tools directory; set the tool path explicitly. Debian 13 x86-64, glibc 2.41 and the existing libLLVM.so.19.1 were used for the sandbox verification.

```sh
TOOLS="/path/to/llvm-quality-tools-19.1.7-linux-x86_64"
"$TOOLS/bin/clang-format" --version
"$TOOLS/bin/clang-tidy" --verify-config
python3 quality/format_scope.py
python3 quality/format_scope.py --preview --clang-format "$TOOLS/bin/clang-format"
python3 quality/format_scope.py --check --clang-format "$TOOLS/bin/clang-format"
```

Inventory mode uses tracked Git paths. Preview and check modes write nothing and accept only explicit pilot paths. Check mode is expected to fail on the original unformatted pilot; it is **not a CI gate yet**. Ambiguous .inc files use an explicitly assumed language and original directory for style lookup.

## Scope and preservation

- Exclude vendored ImGui and ShaderWall UI, including settings/imgui. Preserve upstream licensing.
- Exclude generated graphics/modules/*_source.inc; change the source HLSL and generator instead. HLSL has its own deferred policy.
- Hold native profiles, assembly-bearing translation units and all other first-party files until their parser, compilation and native ABI gates are cleared. The initial preview pilot is modules/geometry_policy.inc only. The ignore file is additional protection, not an allowlist.
- Preserve include order and comments, and separate mechanical formatting from semantic fixes. Compare normalized object sections and relevant x86 disassembly under pinned flags before merging formatting changes.
- Never apply automatic clang-tidy fixes wholesale. The initial configuration enables a selected defect-oriented set, not a complete diagnostic baseline or warning-as-error policy. Native ABI constructs are intentional; document any targeted exclusions.
- Analyze the lean and ImGui x86 MSVC C proxy, x86 Windows GNU C++ frontend and Linux host tests independently. Capture real build flags and SDK/resource include paths from the existing clang-cl and Zig build commands. Compilation database generation and complete project analysis remain G03 work.

## Initial verification

On the target sandbox the relocated formatter and analyzer ran from a path containing spaces, resolved their shared libraries, formatted and checked C++, resolved standard/resource headers, detected an intentional null dereference, exported fixes, ran run-clang-tidy, and applied a nullptr fix to disposable test code. An i686 MSVC-target freestanding C fixture with a naked inline assembly function parsed under clang-tidy. These are smoke tests, not a full project cross-build.

The original E24 geometry policy was formatted using the proposed policy: 279 to 554 lines, idempotent output, 36/36 host component checks both before and after, and byte-identical GCC -O2 emitted assembly for the component harness. The verified original source and test files used a reduced header of all 143 referenced profile macros. The result is not a native Windows executable equivalence proof. Full G02/PE/cross-build gates remain pending. No production source is formatted in this configuration PR.

## Build-command capture (G03)

```sh
python3 quality/compile_db.py --output /tmp/psu-quality-db
python3 quality/test_compile_db.py
"$TOOLS/bin/clang-tidy" trace.c modules/controller_direct.c core/config_parse.c core/patch_plan.c modules/input_lifecycle.c -p /tmp/psu-quality-db/lean
"$TOOLS/bin/clang-tidy" trace.c modules/controller_direct.c core/config_parse.c core/patch_plan.c modules/input_lifecycle.c -p /tmp/psu-quality-db/imgui
```

All three existing cross-build scripts accept `--capture-commands`: emit JSONL through the same compiler call sites used for normal builds, but skip compilers, linkers, resource generation, binary verification and packaging. Capture does not require Zig. The generator writes outside the checkout and emits separate `lean`, `imgui` and `settings` directories. Each contains `build_commands.json` with the raw compiler invocations, including transient paths which are not replayable after capture. The lean and ImGui directories additionally contain real MSVC-target `compile_commands.json` entries for `trace.c`, `modules/controller_direct.c` `core/config_parse.c`, `core/patch_plan.c` and `modules/input_lifecycle.c`; only ephemeral /Fo output arguments are removed. Do not combine variants in a single analysis database.

The settings and overlay Zig C++ invocations include link inputs and depend on Zig 0.15.2's SDK/CRT and driver behaviour. They are deliberately not advertised as clang-tidy compilation entries until a verified SDK-aware translation is implemented. Capture coverage with the controller extraction is eleven commands (four lean, five ImGui, two settings); Zig invocations are not individual translation-unit entries. Linux host-test database generation also remains outstanding.

Verification: five capture/conversion tests pass, including all three actual script paths with mock compilers, normal/capture argument parity modulo temporary directories, space-containing paths, and no checkout writes during capture. Both native compilation databases were accepted by clang-tidy 19.1.7 on a disposable i686 fixture asserting 32-bit pointers and containing a naked inline assembly function. Full project compilation and analysis have not yet been run.

## Current migration and hygiene status

The full formatting run processed 354 eligible first-party C/C++ files and changed 313. The output was split into 16 independent PRs, then reconciled with E35; all sixteen whole lean x86 objects matched the baseline, with 94 passing test invocations and zero new failures in the selected matrix. This is evidence for the pinned PR heads, not a claim of full linked DLL or Windows acceptance. E36 introduced further source changes; reconcile with current main before merging. See [verification run](https://github.com/s-ilent/psu-shell-dev/actions/runs/48894258228) and [Track G #46](https://github.com/s-ilent/psu-shell-dev/issues/46). Do not merge the superseded umbrella or reuse stale formatted blobs over new functionality. Keep repository layout changes separate from formatting and semantic refactors.

E42 integrates all sixteen refreshed formatting batches against E41. See [the E42 receipt](../evidence/e42-integration.md) for exact object and PE comparisons, combined native plan and build gates, and the additional environment-depth source-extractor fix. Directory relocation and the 57 additional eligible sources identified by G remain separate batches.

E43 completes the structural relocation and strict hygiene gate. Use `python3 quality/repo_hygiene.py` on the current layout. The supplemental formatting batches remain separate; see [E43](../evidence/e43-integration.md).

E44 integrates the five supplemental formatting PRs and reconciles seven relocated fixtures. The deliberately nonconvergent profile fixture remains excluded. See [E44](../evidence/e44-integration.md). Further formatting/analyzer tooling is independent of gameplay integration.

## Mandatory startup plan acceptance

See [INSTALL-ACCEPTANCE.md](INSTALL-ACCEPTANCE.md) for reference inputs, strict build gating, structured failure diagnostics and dependency-aware runtime recovery.

## Publication review

Before exporting a public repository, check all intended Git refs and all reachable historical objects, not just the current working tree. Run the read-only screen against a complete authenticated mirror:

```sh
python3 quality/publication_audit.py --repo /path/to/private-mirror.git \
  --expected-heads <remote-branch-count> --output /private/path/publication-audit.json
```

Compare the mirror's refs with the current authenticated remote inventory. The branch count is only a lower-bound check, not proof of coverage. Keep the report private; it contains review paths and object IDs, but does not print matched sensitive text. Use an independent secret scanner too. Review the findings, original game-derived evidence and third-party provenance before any history export. The original shader reference is intentionally preserved in the private repo; it is not automatically cleared for public redistribution. Inspect commit identities and messages, versioned assets and archive members, then separately review PR/issue discussions, releases, Actions artifacts and logs, wiki content and other repository metadata. Preserve original history privately and prepare an independently reviewed public mirror rather than rewriting active development refs. A passing script cannot establish distribution permission.
