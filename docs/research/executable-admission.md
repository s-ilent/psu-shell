# F02 — Shared executable admission

Part of #82, extending F01 in #89. Primary targets: AOTI Offline, original PSU Offline and Clementine. Original online builds remain reference-only. Original PSU binaries are not available yet.

- Runtime selection examines the mapped PE32 header, fixed image base and image size. PSUC and the online reference also require the pinned entry RVA, timestamp and section count. Header identity is a layout candidate, not a cryptographic identity. Offline retains its existing size-based layout gate and checked feature signatures to accommodate patched offline builds.
- Mask expanded feature requests before invoking any native preparation callbacks. The existing offline map receives its original mask; E35 initially admitted only FEATURE_RENDER for PSUC. E36 adds capability-gated presentation precision under that shared owner. Reference-only and unknown builds receive no capabilities.
- Dispatch render preparation through the selected native ABI adapter at the shared installer boundary. The normal shared transaction and observer registration remain the sole owners. No offline UI, input, audio, HighFPS or other graphics consumers are activated on PSUC; the checked shared presentation path is the E36 exception.
- Keep original PSU IDs explicit, with no guessed identity or capability mask. Extend the same selector/admission route as further executables are obtained.
- Log the candidate native profile, post-dependency request mask and effective mask. Clear effective features after unsuccessful installation in DllMain. No server or launcher modifications.

## Host validation

    cc -std=c11 -Wall -Wextra -Werror tests/executable_identity_host.c -o /tmp/psu-identity
    /tmp/psu-identity PsuIlluminusOff.exe PsuIlluminus.exe PsuIlluminus_Clementine.exe PSUC.exe online.exe option.exe
    cc -std=c11 -O2 -Wno-int-to-pointer-cast -Wno-pointer-to-int-cast tests/profile_install_host.c -o /tmp/psu-install
    /tmp/psu-install PsuIlluminusOff.exe PsuIlluminus.exe online.exe PSUC.exe

Local results: six identities, 42 header mutations, truncated headers, 32 mask bits; actual mapped-image transaction staged and committed six PSUC writes, rejected altered dependency without writes, rolled back byte-for-byte after each of six injected flush failures, reference/unknown refusal, disabled renderer no-op and offline dispatch PASS. Local integration harness used the installer portion of feature_install.inc (diagnostic function excluded), matching identity/adapter/plan/journal sources. Native hooks, Win32 APIs, and offline prepare callbacks are stubs. No actual game or Windows DLL execution. The complete existing offline test_framework.py matrix and native x86 build still need running against reconciled main; do not merge or package on the basis of this isolated test alone.

Next: migrate individual portable features behind the shared render owner (start with presentation and sampler policies after their native prerequisites are mapped); use feature-specific ABI guards for every build. Generalize other compile-time addresses only as real feature ports require it. Keep settings/launcher work coordinated with Track I.

## E35 combined integration

The shared admission boundary and render-only PSUC capability are now wired into the combined installer, not a separate proxy. This is a narrow lifecycle test capability, not a complete Clementine graphics/UI/controller port. PSUC is the newer supplied Clementine revision (SHA-256 e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda), not an older AOTI-era executable. The actual `PSUC.exe` was not available when E35 was recorded, so E35 used the synthetic header/receipt-mapped fixture described below. The available `PsuIlluminus_Clementine.exe` is byte-identical to the online reference and is correctly refused (zero capabilities), not confused with the supplied PSUC layout. Original PSU remains unavailable and refused. Track F's earlier actual-file receipts are retained; this integration reran five actual header identities and a clearly labelled synthetic Clementine header/receipt-mapped fixture. The fixture is built from the checked-in header constants and guarded bytes, not an independent native executable verification. It exercises all 32 single-bit capability requests, 291 guard mutations, six rollback faults and the actual shared installer/journal. Both host tests still accept the actual PSUC file instead of `--synthetic-clementine` for future verification. No Windows execution or broader native compatibility claim.

## E36 update (current integrated admission)

PSUC may request checked 10-bit SDR presentation precision: 29 additional read-only dependencies, no additional native writes beyond the six renderer lifecycle sites. Validate actual display and candidate backbuffer formats for native scene allocation. The E36 receipt records 621 additional presentation dependency mutations, 291 lifecycle guard mutations, six rollback failure cases and 51 shared presentation scenarios. The actual PSUC executable was unavailable when E36 was recorded; these mapped PSUC checks use the synthetic fixture from earlier contributor receipts. No actual Windows presentation acceptance or broader native admission is claimed. See [E36](../../evidence/e36-integration.md).
