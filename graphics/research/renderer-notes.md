# Track A renderer evidence — initial pass

Source: supplied offline AOTI executable and [maintainer's original `decompiled.zip`](native-shaders/decompiled/decompiled.zip), with [all extracted originals and checksums](native-shaders/README.md). Follow the [established renderer design](RENDERER-DESIGN.md) for implementation. Inventory hashes are of assembly text, not the runtime bytecode; don't compare SHA-256 text hashes to FNV-1a shader hashes. Runtime dumps must be disassembled or compared with assembled originals (including possible comment-token differences).

* `Direct3DCreate9` IAT VA `0x00453444`, `D3DXCreateEffect` IAT VA `0x00453450`, from offline PE imports. Do not transfer these addresses to online or original PSU.
* `GlareFirstStage` PS samples eight positions `t0-c0..c7`, componentwise max with zero. Not itself threshold extraction. Original source target and mask generation need live evidence.
* `GlareSecondStage` PS samples a vector map at s0, subtracts 0.5 from xy, samples s1 at offsets 0, 1/3, 2/3, 1 times vector, averages four taps. Preserve as distinct streak path rather than confusing it with general bloom.
* `SceneN`/`SceneT1N` use normals in VS for lighting. The original combiner variants and fog must be preserved. Character material paths are not established by shadow/velocity shader names.
* No HDR scene format change. New bloom intermediates can be higher precision, but the composition contract must retain original SDR blending and alpha.
* MSAA gate: compare original presentation parameters, RT and depth allocations, target bindings and resolves with native AA disabled and enabled. Don't force multisampled backbuffer in isolation. Match depth samples/quality, ensure correct resolves, and check original effects. Alpha-to-coverage needs verified vendor extension or translation-layer support; don't set undocumented state unconditionally.
* TAA gate: exact shader motion vectors, previous camera, current/previous skinned transforms, reset on cuts, reactive handling for additive effects. Track B owns timing/interpolation.
* Font gate: trace actual game font archive and atlas. LangAE/J are launcher resources, not glyphs. No ordinary UI texture upscale.
