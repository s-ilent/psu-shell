# E36 graphics hot-path audit, second batch

The maintainer's report exposes a missing runtime performance acceptance gate. Earlier correctness tests do not establish driver CPU cost or GPU time.

Implemented:
- Lit auxiliary geometry previously used the full lighting shader with geometry return after the light loop. Separate LitGeometryPS entry contains only texture alpha, normal encoding and eye depth. Ordinary and geometry variants share alpha calculation including third-stage operations; geometry skips colour-only texture reads. Diagnostic branches also return before lighting. Material shader restored before retained packet capture. Compiler/bind failure uses existing diagnostic path if restoration succeeds. Lit AO replacement checks final alpha before the expensive AO/lighting and character-mask evaluation. No visual quality cuts.
- AF rejects unsuitable sampler states before texture level/descriptor queries and avoids setting/restoring MAXANISOTROPY when already at the requested cap.
- Cutout SSAA rejects no-alpha-test draws before attachment/texture queries; skips blend-factor reads when blending is off.
- Lit material setup skips seven fog-only state reads when fog is disabled.
- Stop geometry and retained packet work when all consumers are faulted. Preserve soft-particle geometry and diagnostic capture independently.

Local CPU reference passed 1,032,192 alpha/cutout comparisons for all supported combiner/third-stage modes, including exact source requirement for geometry-only sampling. The uploaded test blob matches local hash. Updated existing host AF/cutout/fog fixtures; these full tests, HLSL compilation and combined x86/Windows performance remain pending. Shader compiler may already eliminate some diagnostic work on some drivers, so no measured FPS improvement is claimed. No new settings.

Further cost centres identified but not yet resolved: per-draw depth-target switching and full retained-state allocation, whole-buffer mirrors when AO is prepared but not used (cannot just drop static geometry needed for re-enable), repeated world/AO/bloom/grade MSAA resolves, full-resolution receiver bilateral upsampling per shaded pixel, redundant full state block capture in soft particle and fullscreen scopes, per-glyph native state validation, character provenance upload/ReadProcessMemory work. Need an ordinary-frame CPU/GPU stage timing gate before treating this audit as complete; no forced GPU synchronization in normal rendering. Prioritize shared depth/normal prepass plus one forward colour pass and remove retained replay. Preserve user quality settings.
