# PSU Xbox 360 screen effects — second research sprint

Source: decrypted XEX SHA-256 `7734e7b159e4771e827fd6571aafa6c5096ff2ea2841937df53127f256482eb4`, original 2006 Xbox 360 PSU. All addresses below are guest virtual addresses. This extends the earlier `psu_360_screen_effects.zip` report; the executable is not a verified AOTI build. No repository changes or runtime execution. `verify.py` checks the disassembly byte evidence against the original XEX and evaluates the actual scalar arithmetic instruction sequence for the player trail curve. `reference.py` is a portable mathematical/tap-plan reference, not a game patch. No asset uploads are needed for these findings.

## 1. Resource ownership and scheduling

Texture lookup 0x82199cd0 indexes six pointers at 0x828f797c; surface lookup 0x82199cf8 indexes three pointers at 0x828f7970. Allocation 0x8219a910–0x8219ac34 establishes textures 0–3 full resolution, 4–5 half resolution; colour surfaces 0–1 full, 2 half. There is a special allocation branch (320 x 736 with a different creation flag) for full-resolution surfaces, so these are logical render dimensions, not a universal physical layout. Full depth surface 0x828f7ae0, resolved depth texture 0x828f7ae8, half-depth scratch 0x828f7ae4. Resolve helper 0x82403d10, RT setter 0x823f5830, texture setter 0x825b9478, screen geometry draw 0x823fe5b0. Blend helper 0x825b9bf8 calls enable setter 0x823f2878, then source/destination factors and equation. First argument 0 disables blending regardless of factors; 1 enables. The state setter uses enum values 0x302 SRC_ALPHA, 0x303 INV_SRC_ALPHA, 1 ONE, 0 ZERO, 0x8006 ADD, 0x800a SUBTRACT. Distinguish blend-disabled copies from additive draws.

The main frame executes groups 30,31,32,33,34,36, optionally 37–39, then the global DoF function, then 41/42. `TGlare` registers callbacks for group numbers 33 and 36 at 0x8219d9e4/0x8219da04; tests that group 34 is active. The pre/post callbacks redirect RT and restore saved RT; callback dispatch order inside groups has not been executed. `TBlur` tests group 31 on mode 2, and its constructor registers callbacks with group IDs 30/32 (0x8219b184 and 0x8219b1a4). Use actual PC semantic owners, not an assumption that numeric group IDs transfer across platforms.

## 2. Glare: complete core pass graph

Pre callback 0x8219dc08 checks normal/override descriptor, disable bit, quality >1e-5 and group 34 nonempty; saves RT0 to object+0x24, binds surface1 and clears. This is separate geometry accumulation, not thresholding main scene colour. No extra depth surface bind in pre-callback; exact depth-test policy for emitter draws requires runtime or material analysis. Post callback 0x8219dd00 performs:

| Callsite | Operation |
|---|---|
| 0x8219de70 | bind shader pair 6 (sample RGB, replace alpha with vertex alpha) |
| 0x8219dfa0 | resolve glow surface1 to full-res texture2 |
| 0x8219dfb8 | bind half-res surface2; bind half-res depth scratch at 0x8219dfc8 |
| 0x8219dfec | clear scratch |
| 0x8219e014 | blend disabled (SRC_ALPHA/INV_SRC_ALPHA factors set but inactive) |
| 0x8219e0e0 | draw half-res quad of texture2, vertex alpha=1 |
| 0x8219e110 | resolve scratch to texture4, bind immutable texture4 at 0x8219e11c |
| 0x8219e138 | enable SRC_ALPHA/ONE, ADD |
| 0x8219e280 | for each i=1..N1-1 and each nonzero authored direction, add translated quad of texture4 |
| 0x8219e2d4 | resolve accumulated result B to texture5 |
| 0x8219e2f8 | clear same scratch surface |
| 0x8219e314 | disable blending |
| 0x8219e3e0 | draw unshifted texture5 into half-res scratch (slightly different upper UV edge) |
| 0x8219e3fc | enable SRC_ALPHA/ONE, ADD |
| 0x8219e508/54c/58c/5c4 | four diagonal shifts per i=1..N2-1, sample immutable texture5 |
| 0x8219e604 | resolve accumulated result C to texture4 |
| 0x8219e614/624 | restore saved scene RT and full depth surface |
| 0x8219e62c | bind pair 1 (texture * vertex colour) |
| 0x8219e6e8/7a4 | draw texture5 then texture4 to scene, both white vertex colour, still SRC_ALPHA/ONE ADD |
| 0x8219e814/818/81c | restore ordinary blend factors with blend disabled, release program/reset states |

Pass 1 directions are two float components, stride 8, count at descriptor+24 and pointer+28. Skip if both abs components <=1e-5. Displace geometry (not UV) by i*spacing1*direction. Pass 2 uses (+/-i*spacing2,+/-i*spacing2). Positive quad displacement is not positive sampling displacement. No recursive texture feedback within an accumulation: each pass reads its immutable resolved input. Half-texel terms and edge coverage are in assembly. The first base UV rectangle runs from 0.5/W,0.5/H to (W+0.5)/W,(H+0.5)/H; second base subtracts 1 from the upper numerator. Fullscreen final quads use the former upper edge. Exact pixel-centre mapping, sampler state translation, target quantization, and edge coverage remain hardware acceptance gates.

Descriptor (normal default pointer at 0x828f7b84, override at 0x828f7b88):

| Offset | Type | Meaning | Default constructor value |
|---|---|---|---|
| 0 | i32 | directional count | 2 |
| 4 | f32 | directional strength | 0.5 |
| 8 | f32 | directional spacing | 2.2000000477 |
| 12 | i32 | diagonal count | 2 |
| 16 | f32 | diagonal strength | 0.2000000030 |
| 20 | f32 | diagonal spacing | 1.2000000477 |
| 24 | i32 | direction count | not initialized in visible default setter |
| 28 | pointer | direction list | not initialized in visible default setter |

Default writes at 0x8219dadc–0x8219db0c. Constants from 0x820009f0, 0x82012a04, 0x8200a268, 0x82012a00. Do not invent default direction vectors. Subsequent [original PC Glare.xnr extraction](../../../../research/compatibility/ORIGINAL-SCREEN-EFFECT-RESOURCES.md#glarexnr) confirms eight unnormalized cardinal/diagonal vectors and authored spacing 1.8 in both passes. That is a PC asset, not the original console's missing authored direction resource; do not substitute its values for the constructor defaults above. The quality factor Q is runtime at 0x82715f24; N=trunc(float(count)*Q). Each pass always draws the unshifted base copy even when N<=1; the offset loop runs only N>1. For bounded authored strength, weight per shifted quad = trunc(255*strength*(N-i)/N)/255 with single-precision intermediate arithmetic; weight is packed into high byte with white RGB. Defaults at Q=1 give first shifted weight 63/255 and second 25/255; diagonal spread total 100/255 plus base. At Q=0.66, count 2 gives N=1, no shifted draws, but base copies remain. Q <=1e-5 bypasses the entire effect. Final output before conversion is scene.rgb+B.rgb*B.a+C.rgb*C.a. For alpha-one intermediates it is scene+B+C, not C alone or normalized blur. Alpha of scratch and final blend depends on actual target format/separate-alpha state; do not assume alpha-one on FP16 or infer exact energy from RGB alone. This is why the reference takes resolved RGBA as explicit input.

## 3. Temporal screen blur (TBlur)

Controller object fields +0x24 effective opacity, +0x28 override opacity, +0x2c ordinary opacity, +0x30 current mode, +0x34 override mode, +0x38 ordinary mode, +0x3c saved RT. Constructor 0x8219b1b4 sets ordinary/override opacity 0.9 (float at 0x82012940) and both modes/current mode to 2. Do not claim default effect is active just from this initialization. Update routine 0x8219b288 selects override or ordinary and marks history invalid (global 0x82715ec8 bit 0) if mode changes; constructor also sets bit0. Override-valid bit 0x80 is consumed on update. Mode 1 post callback 0x8219ca18 -> 0x8219b3c8 (subject to global flags &0xA ==0).

Mode 1: bind pair 1; if history-valid, use full-res texture1, alpha = trunc(255*opacity)/255, blend enabled SRC_ALPHA/INV_SRC_ALPHA, and draw full-screen at 0x8219b5fc. Pair1 multiplies sampled RGBA by vertex RGBA, so RGB=lerp(current,history.rgb,history.a*quantizedOpacity), not necessarily opacity alone. Clear invalid bit at 0x8219b628. Resolve blended scene to texture0 (0x8219b660), save current RT, bind full-res surface1, copy texture0 with blend disabled (0x8219b778), resolve to texture1 (0x8219b7cc), restore RT. Thus the history is the blended result, not an unfiltered previous frame. On invalid history skip read but seed history with current image. If alpha=1 and opacity=0.9, actual coefficient 229/255 ~0.898, geometric decay half-life ~6.44 frames (not seconds). A modern 60/120 fps implementation may use dt-adjusted coefficient, but that's a deliberate enhancement. Never reuse history across scene/resource resets. Original reset is proven for mode change; additional safe port reset conditions are recommendations.

Mode 2 has three paired pre/post paths, selected by global bits 0x20,0x40,0x10 (and gate 0x4). Pre functions 0x8219b830, 0x8219bee8, 0x8219c488; corresponding post 0x8219b9f0,0x8219bf88,0x8219c520. Pre 0x8219b830 sets colour write mask 8 (alpha-only), draws fullscreen zero-alpha colour and restores mask 15. Pre 0x8219bee8 issues a clear with mask 0x20 and configures stencil-related state; third pre redirects RT to surface1 and clears it. Post routines resolve full-res texture slots 0/1/2, use pair1, alpha=trunc(255*(1-opacity)), SRC_ALPHA blending, subtract (ONE/ONE,0x800a) and add (ONE/ONE,0x8006) passes; conditional history invalidation gates. These are distinct selectively masked temporal blur variants, not simply 3 settings of one convolution. Full stencil compare/operation mapping, destination alpha and per-draw group31 mask semantics remain unresolved; do not ship an approximate equivalent based only on this outline. The source disassembly is preserved for the next pass.

## 4. TPlayerBlur: geometry-based trail

Draw function 0x82323178 checks history and output buffers, transforms via game matrix helpers, chooses textured/untextured path, calls 0x825b57a8 with a count `(object+0x170+2)*2` and geometry pointer object+0x164. Geometry updater 0x82323468 reads two 3D positions from matrix translation components, stores at +0xc8/+0xd4. History +0xf8, records stride 24 bytes = two float3 endpoints. Capacity 256 records evidenced by 0x823235b0. Four control point pairs at +0xfc,+0x114,+0x12c,+0x144 (second endpoint +12); count at +0x15c. At 0x823238f8 and 0x82323960 it evaluates the cubic interpolation helper 0x82323290 separately for each endpoint, inserts paired samples with t=i/(num+1), then appends current endpoints. Helper implements exact real-number cubic Bezier P0*(1-t)^3+3*P1*t*(1-t)^2+3*P2*t^2*(1-t)+P3*t^3 (3.0 from 0x82029ae8). 10,000 random points match instruction dataflow; not bit-exact PPC floats. Geometry generation reverses history order and writes paired vertex positions, increasing packed colour component based on `(count-i)*byteAt0xb0/count`, and varying a float field (textured path) by `1-(count-i)/count`. Two output strides 24/16 depending on texture presence. Exact primitive topology enum, vertex colour byte interpretation, and blend/texture states of trail remain to be traced. Evidence supports a geometry ribbon/strip trail, not a screen-space velocity map or per-pixel motion blur. No claim about all character motion effects in the console.

## 5. Track C recommendations

* DoF already sufficiently reconstructed: implement the prior half-res kernel and cubic mask as a compatibility mode using matching scene/depth snapshot; not dependent on more material work.
* Glare: first identify PC equivalent of authored glare group and its material input. Reuse scene ownership, half-res scratch and existing draw boundaries. Preserve native direction list, per-tap quantization and both additive contributions in compatibility mode; existing modern bloom can remain a separate optional effect. Use depth and HDR-safe explicit alpha policy after checking original target behavior. No threshold-only substitute for emitter extraction.
* Temporal blur: mode 1 is implementable now with a persistent full-res history and explicit reset. Mode 2 needs state mapping; avoid global temporal blend for selectively blurred geometry.
* Player blur: keep original geometric trail and improve antialiasing or sampling if desired. Do not replace it with unrelated camera motion blur. Need trace of endpoint owners to identify which weapons/animations use it.

## 6. Reproduction

`python verify.py /path/to/original-decrypted.xex` compares raw instruction words against the XEX; evaluates the scalar FP curve helper; validates selected branch destinations and approximate quantized falloff. `python reference.py` displays example tap lists with explicitly illustrative directions. `verification.json` contains actual counts/errors. The reference tests do not independently verify full glare GPU rendering. Original HLSL source is in Sprint 1 archive; relevant original shaders are included here unchanged. No repository or live game changes. The current open issues are masked temporal variants, complete glare descriptor direction ownership, exact GPU sampling/alpha conversion, and console DoF mode writers. The supplied binary is original PSU, not AOTI.