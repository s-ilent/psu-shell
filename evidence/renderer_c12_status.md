# Integrated renderer C11/C12 status

Branch: track-c/integrated-renderer, PR #227.

- Corrected candidate flags in C++ and the 142-site install fixture. No executable-signature verification has been completed on this revision.
- Deferred native colour withholding is intentionally unavailable: the old executor can lose a pending draw on boundary capture failure. Native colour stays immediate while this invariant is unresolved. This is a safety gate, not a completed forward renderer.
- SceneN/SceneT1N pixel-light geometry and AO use the same transformed view-space normal, including determinant sign for reflections. The vertex RGB lighting calculation is removed; six PS lighting registers replace twelve.
- Compact packets replace full per-packet state blocks only for admitted normal-bearing opaque draws. Other draws retain the previous path. Capture rejects incomplete state/provenance; pass-boundary restoration remains mandatory.
- Fog is retained in immediate and AO replay variants. Fogged forward submission and replay removal remain outstanding.
- Added per-frame sparse capture/bind timing, coverage and state-write counters. These are instrumentation, not measured gameplay performance.

Verification: six committed HLSL embeddings matched their recursively expanded sources exactly at 500eba09b5e2bb8689aef8d0ba446853109fe8c0. Independent double-precision reference calculation exercised 19,930 non-degenerate normal transforms (9,891 reflected); maximum absolute transformed normal/tangent dot product 9.28e-15. The algebraically reduced alpha formula matched the original for the same 19,930 cases. These mathematical checks do not execute the HLSL.

The SM3 probe inventory now includes 16 additional pixel-light configurations (107 total); compilation/device creation has not been run. A separate Windows build-check branch was created; no completed run was available. Full baseline, host fixtures, native scene validation, actual coverage and CPU/GPU timings are unverified. Do not promote to main or claim a measured speedup on this evidence.
