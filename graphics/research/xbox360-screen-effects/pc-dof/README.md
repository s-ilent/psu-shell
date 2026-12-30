# PSU screen-effects research — DoF pivot

Scope: recover console effects, particularly depth of field. The supplied Xbox 360 CSB files contain generic NinjaNext material programs, not a confirmed dedicated post-processing library. The new evidence below is from the **PC executables**; it is a plausible shared engine reference, not a verified Xbox 360 implementation.

## Evidence

MSVC RTTI links `TDepthOfField` to the render slot (vtable +0x10) in three supplied PC builds. The original local pivot package retained hashes, addresses and assembly excerpts; the integrated console reference includes its own [evidence and reference models](../README.md). Each render routine has two static DrawPrimitiveUP call sites, a fixed-function FVF 0x144 (XYZRHW | DIFFUSE | TEX1), a depth compare selector 0x203, and a two-iteration overlay loop. All were inspected statically; no game executable was launched.

| Build | Render | TYPDParamDepthOfField callback |
|---|---|---|
| PsuOff.exe | 0x487C00 | 0x493470 |
| PsuIlluminus.exe | 0x49D8F0 | 0x4A94C0 |
| PsuIlluminusOff.exe | 0x49D980 | 0x4A9540 |

AOTI offline details:
- 0x49D790 creates the effect object; constructor 0x49D810 clears two 20-byte parameter buffers.
- 0x49D950 copies five dwords to 0xD51190 and sets override bit 0 at 0xD5CFEC. 0x49D970 clears the override bit. 0x49D980 chooses the override or normal parameter block at 0x96A8E8. Normal block population is reachable via 0x54F170; authored scene parameter layout still requires data or live verification.
- Parameter offsets inferred from use: +0x00 signed view-Z threshold (float), +0x04 threshold step (float), +0x08 requested pass count (signed int), +0x0C horizontal displacement in pixels (float), +0x10 alpha (float, converted to 8-bit via multiply by 255). Do not infer active defaults from disk initialization: the constructor zeros the blocks.
- 0x49AF50 reads a quality-like config field and returns 0.33 / 0.66 / 1.0 for value 0 / 1 / other. At 0x49B39C this is stored in 0x96A8E4. 0x49D9A7–0x49D9BB converts count*scale to integer and exits when nonpositive. The integer helper at 0x7EB44C adjusts x87 rounding toward zero. This provides a concrete hypothesis for an invisible effect, not proof of the observed PC issue or launcher option label.
- 0x49B20F allocates four full-size texture/surface pairs and one half-size pair. 0x49B440 captures into slot 0. The DoF routine copies slot 0 texture (0xD51034) into slot 2 surface (0xD51048), restores previous target, then draws slot 2 texture (0xD51044) as two horizontally displaced full-screen triangle strips. The copy occurs once per depth-band iteration. Whether the source is updated by those overlays depends on the caller's active target alias; not verified here.
- 0x49DABF uses FVF 0x144 and calls both null shader wrappers (D3D9 SetVertexShader/SetPixelShader); neither a dedicated DoF PS nor depth-texture sampling is required by this PC algorithm. 0x49DD4C copies with blending/depth disabled; 0x49DD88 configures source-alpha/inverse-source-alpha blending; 0x49DD98 requests depth enabled, LEQUAL, depth writes off. 0x49DF24 draws the two offsets using a constant pretransformed Z. 0x49DF39 advances threshold by parameter +4. The routine restores the saved texture binding and calls the engine state-reset routine.
- Camera near/far are obtained from the active camera or fallback 1 and 30000. The threshold is clamped to no farther than the far plane. For negative view Z `z`, threshold depth is `(far + near*far/z)/(far-near)`, equivalent to the standard positive-distance perspective depth `(d-near)*far/(d*(far-near))` with `d=-z`. The two overlays pass where stored depth is at least that threshold. This is far-field, depth-gated repeated image displacement, not a physically based circle-of-confusion blur. The reference code verifies the depth formula and enumerates the schedule, but does not simulate render-target aliasing, edge sampling, or the framebuffer.

## Other effects and Xbox evidence

The Archive Explorer index contains 2,472 archives. The only indexed .pso/.vso/.csb names are the 49 custom shader files in d676f60b96e809c3169da19ffb5fee32. Named post-effect files include GlareFirstStage, GlareSecondStage and VelocityMap, plus VelocityPlayer shader families. This is a PC-oriented index, not a complete console file manifest. No dedicated DoF shader is named. The binaries contain RTTI for TBlur, TGlare, TPlayerBlur and TYPDParamBlur; those routines are separate from TDepthOfField. The previously decoded generic Xbox CSB is not sufficient to prove how those effects execute on console.

Contemporary evidence for actual 360 DoF: https://www.gamesradar.com/phantasy-star-universe-2/2/ ; https://worthplaying.com/article/2006/12/8/reviews/38301-xbox-360-review-phantasy-star-universe/ . The public Xbox recompiler https://github.com/DanielCoffey1/psu-decomp (tree commit 8f75fa23289fd12d749a77b29b5a1b7abd10b79f) provides a potential capture route, but its published repository excludes generated guest translations and executable images. No recovered DoF algorithm was found in its public documentation at the time of the pivot. The supplied original PSU console executable was subsequently examined directly; see [console DoF](../01-dof/README.md), [scene controllers](../03-controllers/README.md) and [PC comparison](../06-pc-comparison/README.md).

## Current interpretation and remaining evidence

The subsequent console reports supersede this initial acquisition plan: the original 2006 Xbox 360 executable has been identified and its DoF path, controllers, surface lifetimes and comparison with PC documented in the [screen-effects research index](../README.md). Do not request another console executable solely on the basis of this older PC pivot. That research does not prove AOTI console identity or PC GPU parity.

The PC fixed-function path above remains evidence of the original PC renderer. The integer quality truncation explanation now has [direct authored PC asset support](../../../../research/compatibility/ORIGINAL-ASSET-CORPUS.md#authored-ypd-depth-of-field-and-lens-flare-controls): all 14 actual YPD type -15 records have pass count 2 or 3, both of which truncate to zero at Q=0.33. Every record is referenced by a cue. This remains conditional on actual native selection and quality, not proof of a specific scene's missing DoF. Use current Track C runtime and acceptance records for activation and the enhanced effect; the older PC draw loop is not a specification for the replacement. Independent GPU captures and authored parameter verification remain distinct from static inspection. No new runtime test or implementation change in this documentation reconciliation.
