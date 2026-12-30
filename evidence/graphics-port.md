# Track C — consolidated graphics port

Part of #3. One batch from current main 5980fa2, reusing the actual independent v0.8.15 source and shaders plus the precision/AF changes from #9 and #14. Supersedes those two branches for future integration; do not independently merge them on top of this port. Track E's already-pinned E03 runtime candidate is not changed.

## What is in this implementation

- Atomic five-target RGBA16 UNORM scene promotion and guarded native RGB10 presentation negotiation. Preserve native SDR blending and original presentation parameters on fallback; no HDR or colour treatment.
- Scoped up-to-16x mesh AF, native offscreen 2/4/8x MSAA, NVIDIA transparency supersampling (the previously tested cutout path, not general alpha-to-coverage), fixed-function per-pixel material replacement, and environmental bloom pyramid.
- MSAA colour allocations and bloom scratch textures use the actual scene format (21 or 36); check multisample/depth capability, exact descriptors, and same-format resolves. Do not silently demote precision. Native shadow maps and half-size post target are not multisampled. MSAA support can differ by format and driver. At 4K 8x, four full-size UNORM16 multisample colour surfaces could consume approximately 2.0 GiB, plus depth, the resolved scene family and other resources.
- Preserve the actual depth/normal reconstruction, four-phase GTAO evaluation, material ambient-visibility shader, guarded retained-packet experiment, CPU reference, comparison tooling and corrected screen coordinates. **GTAO remains a capture experiment, not live AO.** The native write-only dynamic vertex buffers still block retained material replay; the prior 148 rejected packets were real failures, not successful ambient shading. Soft particles, production pre-lighting depth pass, TAA, colour grading and GI are not implemented by this port.
- One native indexed-draw owner runs AF, cutout and lighting with scoped restore. One graphics owner (ID 15) stages the entire native patch family through the common checked transaction. Precision, AF and other feature bits select policy, not competing patch owners. The shared final device and reset hooks remain the sole device lifecycle owner; no new proxy/COM interception. GPU resources are released before observed reset/release and recreated lazily. Preserve original device/argument paths when features are disabled.
- Lossless compressed capture bundle; no shader binary dumps. Shader hashes remain available in diagnostic capture. Logs and captures go to psu-graphics/ beside the DLL. File trigger avoids F9/F10 conflicts. No second config, generated DLL, raw captures or original game files committed.

## Single INI

Under [Features] independently enable HighPrecisionScene, HighPrecisionPresentation, AnisotropicFiltering, SceneMSAA, CutoutAA, PerPixelLighting, Bloom, GraphicsCapture. Defaults are all 0. CutoutAA also requests SceneMSAA; presentation alone needs the shared render lifecycle but no graphics-site patches. [Graphics] MSAASamples=2,4,8 (default 8). Keep the shared UI/timing settings. E owns the one test INI and combined release.

GraphicsCapture=1 enables capture instrumentation, not continuous GTAO evaluation. After startup create an empty psu-graphics/capture.request file; it is consumed on a successful Present poll and requests the four-frame comparison. The compressed ZIP contains original/per-pixel images, full-precision depthnormals.dds, AO maps when available, capture/session logs, and the single INI. Debug normal/depth-preview PNGs omitted by default. A capture comparison intentionally toggles lighting/bloom for its duration and restores prior mode. Capture requests and Windows ANSI path limitations need live testing.

## Verification performed in Track C

- 18 imported graphics regression scripts passed; 19 including the new graphics-site suite. MSAA and live bloom mocks run both format 21 and format 36.
- Three precision/AF tests re-run: 28 scene resource transactions, 45 presentation scenarios and 20 AF draw scenarios; reference balance, fallback, and x86 AF ABI verified.
- 93 detail argument/call spans plus 16 precision/scene-end/dispatcher spans verified on the supplied offline reference. 97 unique graphics writes. Actual shared patch-plan implementation (blob 74466e0e829f99d6d928fa734d2a79fff82cbd65) exercised 128 policy combinations and 1,846 unique guard-byte mutations with an in-memory native write sink. No writes on guard failure.
- New graphics writes and read guards do not intersect current main's 393 published all-feature+resolution write claims. This is not a substitute for the combined read/write checker against the latest A/B/E integration.
- Consolidated graphics x86 object compiled with clang-cl using shared lifecycle and mock installer/log boundary; this is not a complete combined DLL link. Imported files compared by Git blob SHA against tested local copies. Added 256 combined all-graphics mapped plan cases to test_framework.py; whole shared build, integrated mapped suite and Windows rendering still pending. Preserve and run the existing shared UI/FPS/input suites.

Commands (from repo root):
```sh
python test_scene_precision.py --exe /path/to/PsuIlluminusOff.exe
python test_presentation_precision.py
python test_mesh_filter.py --exe /path/to/PsuIlluminusOff.exe
python graphics/test_graphics_sites.py /path/to/PsuIlluminusOff.exe
python graphics/test_shader_names.py /path/to/PsuIlluminusOff.exe
# Run other graphics/test_*.py scripts; NumPy/Pillow needed for reference tools.
python test_framework.py --exe /path/to/PsuIlluminusOff.exe
```
The shader sources and generated embeds are retained; regenerate using python graphics/tools/embed_bloom.py.

## Runtime gate for E

Combine this single port with latest A/B/D work via E, not #9 and #14 independently. Confirm all features off leaves the same baseline patches and rendering. Test actual render target/depth descriptors, precision success or explicit fallback, same-format MSAA active/resolve logs, native scene/UI transitions (MSAA bind may refer to the substituted attachment), AF, cutout edges, per-pixel characters, bloom and DOF/glare/additive effects. Test resolution override, native modes, focus/reset and device-loss recovery; verify high-FPS and UI remain functional. Start 4K with 4x or 8x based on actual driver support, and retain independent switches to isolate any regression. Test a single compressed capture and inspect AO against the actual FP16 depth/normal buffer. No claims of 10-bit display output, HDR, full material coverage, or live AO until verified. Physical backbuffer fallback is not success. No large automatic capture or shader dump.
