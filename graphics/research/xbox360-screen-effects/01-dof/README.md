# PSU Xbox 360 screen-effects recovery

Source: user-provided decrypted PSU XEX, SHA-256 `7734e7b159e4771e827fd6571aafa6c5096ff2ea2841937df53127f256482eb4` (7,909,376 bytes). XEX2, PE at file 0x3000, image base 0x82000000, PE timestamp 2006-10-02 UTC. This is the original PSU console build, not a verified AOTI console build. Static evidence only. No native execution, GPU captures, compiler tests, or repository changes.

## 1. Original source, not a decompilation

13 NUL-terminated original HLSL strings (2 VS and 11 PS) occur in .rdata. The pointer table at VA 0x82715e8c corresponds to file 0x710e8c (note different mapping from .rdata/text: file=VA-0x82000000+0x3000 there). `extract.py` validates the exact source hash and all 13 pointer values, exports unmodified bytes excluding NUL, and emits the source/slot manifest. `evidence.json` includes original addresses and hashes. At 0x8219ac34–0x8219af5c, two VS and nine PS are passed to shader creation helpers 0x821b4850 / 0x821b4928 and paired at 0x828f7af0 (12-byte records). The nine slots are colour, modulate, add, DoF 9-tap, 4-tap box, depth composite, texture with vertex alpha, greyscale, alternate modulate. The ordinary 9-tap binomial and four-texture-average sources exist in the pointer table but are not registered in this initializer; use elsewhere is unproven. These sources are separate from the common CSB permutation cache.

## 2. Actual Xbox DoF path

The named TDepthOfField callback at 0x8219d408 chooses either a normal or override 20-byte parameter block, scales its integer count at +8 by the global quality factor and truncates. If positive, it invokes the state-reset helper 0x822e1388. No draw or resolve in this callback. Do not confuse this with the PC implementation. The active depth-based screen effect is a separate global routine at 0x8219d558, called directly at 0x821f310c after draw groups 30–39 (35 is absent and groups 37–39 conditional), before groups 41–42. It checks a valid device, render context value 5, signed mode at 0x828f7b74 > 0 and current RT0 identity with the primary scene surface. Several other scene routines set/reset the mode; full meaning of contexts and mode writers not mapped to named scenes.

Depth resolve occurs earlier at 0x821f3028 (resolve flags 4) if current depth surface equals 0x828f7ae0; destination texture is 0x828f7ae8, allocated in the same initialization region at 0x8219ab0c–0x8219ab68. Exact sampled red channel encoding, precision, and depth MSAA resolve behavior need GPU verification. Use native window depth domain as a hypothesis, not linear view depth. The depth snapshot predates several subsequent render groups; port must honor that boundary rather than sample final post-effect depth blindly.

| Address | Operation |
|---|---|
| 0x8219d670 | Resolve primary colour to texture slot 0 |
| 0x8219d688 | Bind scratch surface slot 2 |
| 0x8219d6c4 | Bind shader pair slot 3; source VA 0x82010338 |
| 0x8219d74c | Upload c0=(2/W, 2/H, 4) |
| 0x8219d7b8 | Draw rectangle floor(W/2) × floor(H/2), sampling texture slot 0 |
| 0x8219d7f0 | Resolve blur to texture slot 4 |
| 0x8219d80c | Restore primary surface |
| 0x8219d810 | Reset state (includes SRC_ALPHA/INV_SRC_ALPHA, ADD at 0x822e13cc) |
| 0x8219d834 | Bind shader pair slot 5; source VA 0x82010940 |
| 0x8219d844 | Bind resolved depth to stage 1 |
| 0x8219d898 | Upload c0=(threshold, 1/(1-threshold), cap) |
| 0x8219d8ac | Fullscreen draw of blurred texture slot 4 |
| 0x8219d8b8 | Clear texture stage 1, restore program/depth state |

The blur shader samples 9 positions spaced two full-resolution pixels, weights centre P, axial P/2, diagonals P/4 and divides by 4P (P=4). Thus it is the normalized separable kernel [1,2,1] outer product [1,2,1] / 16, applied in one pass while downsampling. It blurs RGBA, then the composite overwrites alpha. At a 1280x720 reference render size the blur target is 640x360. It does not sample depth in the blur pass, so foreground bleed is possible. The fixed blend over unblurred scene yields RGB lerp(sharp, blurred, alpha) for ordinary source-alpha blending.

| Mode | Threshold | Reciprocal range | Pre-cube cap | Maximum corrected alpha |
|---|---:|---:|---:|---:|
| 1 | .993 | ~142.85655 | 1 | 1 |
| other positive | .99 | ~100.00010 | .85 | .614125 |

The depth shader computes raw=(depth.r-threshold)*scale; writes max(0,raw) then immediately overwrites with min(cap,raw), then cubes. This is a source bug: values below threshold produce negative alpha before output conversion. Original code is preserved in original_hlsl; portable dof_reference.hlsl corrects the lower clamp intentionally. An actual Xbox blend/cap conversion trace is required to establish equivalence; do not assume negative alpha behavior on an FP16 target. The cap is BEFORE cubing, so .85 is not 85% opacity. No near-field blur in the corrected equation; no focus-object selection or circle-of-confusion calculation in this path. Thresholds are in sampled depth space, not distances in meters. Native projection near/far and depth encoding are needed to convert them to view distance.

## 3. Glare and other effects (partial)

TGlare pre-callback at 0x8219dc08 switches to dedicated surface slot 1 and clears it when the effect and group 34 are active. This supports a separate glow-rendering pass, not a brightness-threshold extraction from the final colour image. Post-callback 0x8219dd00 binds pair slot 6 (+0x48), whose actual source is 0x8200fb88 (texture RGB, vertex alpha). The c0 reciprocal-dimension upload is present, although this source does not consume c0. Do not label it a box filter merely because of the upload. Later +0x0c is slot 1 (modulate). Subsequent render-target copies and SRC_ALPHA/ONE additive draws at 0x8219e138, 0x8219e314, 0x8219e3fc accumulate displaced copies. The first directional loop uses quality-scaled count N, spacing and direction records (+24 count,+28 pointer), and 8-bit alpha truncation of 255*strength*(N-i)/N for i=1..N-1. Another loop offsets four diagonals. Actual total intensity, final source and RT mapping, source selection, and per-effect descriptors remain partial. No claim of modern bloom-pyramid implementation. TBlur at 0x8219c960/0x8219ca18 selects paths including history-image operations at 0x8219b3c8; TPlayerBlur at 0x82323178 includes geometry construction. Not enough to identify these as motion-vector blur or reconstruct their full algorithms. No named VelocityMap string in this XEX. Do not import PC VelocityMap semantics as Xbox facts.

## 4. Port guidance

Use the existing Track C scene colour/depth ownership and post-effect boundary; no second renderer. Resolve colour, use one half-res scratch texture, evaluate original kernel and cubic depth alpha, blend before late render groups/UI. Use the game's native depth convention and matched snapshot timing. Preserve SDR legacy behavior before optional HDR-aware improvements. Keep the original thresholds as compatibility presets; map to a linear depth equivalent only after confirming projection and depth format. Avoid relying on alpha or depth clipping performed implicitly by UNORM in FP16. For later modernized DoF use a depth-aware gather to prevent foreground bleed, but that is a distinct mode. No code changes to PSU repo in this research delivery.

## 5. Verification and reproduction

`python extract.py <decrypted.xex> original_hlsl > evidence.json` (standard Python). `python verify.py` performs 10,000 random scalar kernel-equivalence tests and 20,002 alpha comparisons of corrected shader vs explicit post-cube lower clamp, using source float32 threshold values; these are real-number equation tests, not bit-exact Xenos simulation. Results in verification.json. `dof_reference.hlsl` is a portable SM4+ mathematical reference, not a compiled PC D3D9 replacement. Disassembly files are LLVM PowerPC output from the supplied executable; source bytes and exact calls are the primary evidence. Remaining gates: runtime depth encoding, sampler behavior, hardware blend/output, context mapping and render order on PC, full glare/history blur reconstruction. No test DLL or GPU run.