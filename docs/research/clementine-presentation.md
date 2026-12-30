# F03 — Shared presentation precision on the supplied PSUC

Part of #82 / #89. This is a general executable-profile port, not a new graphics implementation. Pinned PSUC SHA-256 e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda. Original PSU Offline remains a primary target; original PSU Online and AOTI Online are secondary references only.

## Static native evidence

| Contract | AOTI Offline | Supplied PSUC |
|---|---|---|
| D3DPRESENT_PARAMETERS (56 bytes) | A6BEF8 | A888C8 |
| Renderer state initialization | 7213D0 | 74AF80 |
| Renderer parameter copy destination | D6EB20 | BA9D80 |
| Scene format negotiation | 49B0E0 | 49E070 |

- PSUC 776638 publishes A888C8 to reset pointer A89144, 77664F clears 14 DWORDs, 77666F onwards selects windowed/fullscreen mode and fills fields. Probe and final device creation pass the same native block (F01).
- 774C2C passes that pointer plus final device to 74AF80. 74AF91 copies exactly 14 DWORDs into BA9D80.
- 78534B reads A89144 for native Reset. The existing typed Reset hook forwards it unchanged. No speculative second reset.
- 49DF91 retrieves backbuffer and description; 49E070 queries device creation parameters (slot 9) and D3D interface (slot 6); 49E0A2 and 49E0D1 check native render-target/depth formats using the actual backbuffer description's format as AdapterFormat, not the desktop display format; 49E104–49E159 preserves the original preference for format 21 (RGBA8) if both checks succeed.
- 49E163–49E19F / 49E348 dispatch scene-format class. 49E1A4–49E22B allocate four full-size scene textures and one half-size texture with the selected format. This is static correspondence, not evidence that all shaders/effects or UI blending are compatible.
- AOTI Online counterpart at 49B060 was located by unique 16-byte windows; it remains reference-only and is not admitted.

## Implementation

The existing shared render owner, precision_create and reset reporting remain the only policy implementation. Static comparison also exposed a shared preflight gap: native scene negotiation uses actual backbuffer format as AdapterFormat even in windowed mode. Keep the existing display-format checks and add the six scene capability checks for RGB10 when the desktop is XRGB8. Fullscreen checks remain unchanged; no further device creation is attempted if a check fails. Admit FEATURE_PRESENT_PRECISION for the supplied PSUC profile only in a precision-enabled build, using 29 additional checked read dependencies (621 bytes). Validate these before staging the renderer's six existing patches; no new executable writes. With precision disabled the original 24 lifecycle guards/sites suffice. Failed precision dependency validation rejects the requested transaction, rather than silently installing it. Driver runtime rejection still follows the existing native-format fallback. No admission of scene precision, MSAA, display grade, shader replacement, overlay or other offline consumers.

## Executed validation

From repository root, build both variants of the F02 tests (same argument lists as executable-admission.md), with and without -DPSU_PRESENT_PRECISION=1.

Both variants passed the six supplied file identities, 42 header mutations, truncation and 32 capability-bit checks; the mapped-image transaction test passed six actual shared plan writes, six byte-exact rollback injections, forwarding-only rejection, disabled-renderer no-op and offline dispatch with stubbed offline callbacks. The precision build additionally passed all 621 per-byte mutations of the 29 new guard spans, and confirmed that a changed precision-only guard does not block lifecycle-only installation. The successful precision-enabled plan has 53 verified spans, six writes (same patch count). Local harness included the installer portion of core/feature_install.inc, omitting diagnostics; the guard header and updated test sources match uploaded blob IDs. These are host-side mapped-image tests, not GPU or game execution. Existing common presentation policy has its prior 45-mock-scenario evidence (evidence/presentation-precision.md); that full suite was not rerun in this batch. It was extended for the six extra windowed checks and counts both format families; the suite now runs 51 scenarios and passed on current main. A focused locally copied preflight harness (ASan/UBSan) passed both valid mode paths and all 26 individual injected capability failures (9 fullscreen + 17 windowed), including actual-format checks.

Static verification on current main against the actual supplied PSUC.exe (SHA-256 e20cd540...) reran the F01 renderer host verifier (6 adapters, 18 guards, 291 byte mutations, 6 stage failures PASS), the F03 suite (51 scenarios PASS), the identity fixture (6 file identities, 42 header mutations, truncation and 32 feature bits PASS) and the profile-install fixture in both lean and precision builds (six renderer writes, six rollback injections, 291 lifecycle dependency mutations, 621 presentation guard mutations PASS). This is mapped-file static verification only. PSUC was not executed.

## Remaining acceptance

PR #89 is reconciled with current main. Offline mapped test_framework.py and lean, ImGui and Settings x86 builds pass. Windows/local game acceptance must show requested=35 actual=35 in windowed/fullscreen where supported, correct fallback, device-reset format, UI and effect blending, scene allocation and screenshot behaviour. A native fallback is not proof of 10-bit output. This is 10-bit SDR backbuffer negotiation, not HDR, UNORM16 scene targets or a guarantee of physical 10-bit scanout. No server connection or policy change. Original PSU Offline needs its own reference executable and separately validated native dependencies.
