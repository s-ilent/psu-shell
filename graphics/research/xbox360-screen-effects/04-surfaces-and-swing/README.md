# PSU Xbox 360 screen effects — surface semantics and screen swing

Source: supplied decrypted XEX SHA-256 `7734e7b159e4771e827fd6571aafa6c5096ff2ea2841937df53127f256482eb4`. Original PSU console build, not verified AOTI. Code VA maps to file offset VA - 0x82000000 + 0x3000; initialized data used here maps to VA - 0x82000000 - 0x5000. All claims below are static findings. No GPU capture, no production changes.

## Effect surface allocation

Allocation routine 0x8219A6D0 queries video configuration via 0x82184F78. Logical full size is 1152x648 or 1024x768; textures 0–3 full, 4–5 half. Scratch surfaces 0/1 full and 2 half in normal allocation; special physical layout branch allocates 320x736 surfaces (do not treat this as effect resolution). Six colour textures use the queried backbuffer format (r28). Scratch colour surfaces use constant 0x18280186 (low six bits 6, 8_8_8_8). Depth surface, depth texture and half-size depth scratch use 0x2D200196 (low six bits 22, 24_8). These are actual descriptor literals, not guesses based on output resolution. Native depth surface format is consistent with D24S8 rather than 24_8_FLOAT. Exact texture fetch swizzle and resolved depth sample conversion not independently confirmed. Relevant code: 8219A88C–898, 8219AA58–A64, 8219AB0C, 8219AB38, 8219AC28. Texture slot base 0x828F797C; surface slot base 0x828F7970. Backbuffer alpha and depth format checks feed capability bytes 0x828F7ACE/CF. Do not replace those checks with unconditional capability admission.

## Resolve helper

0x82403D10 translates flags into RB_COPY_CONTROL. Source low three bits, source 4 depth. When bits 0x70 are absent, inserts 0x10/50/70 for source surface sample enum 0/1/other. Control = ((flags & 0x377)-0x10) | (command<<20) at 82404074–94. Command 1 normally, 0 depth, 3 when flag 0x2000 present. Bits 8/9 are color/depth clear enable respectively. Null clear-colour argument produces zero vector at 82403DB0–C0; color clear helper called at 824040D8 when flag 0x100 set. Separate depth clear helper at 824040BC. Sample selector is 0/4/6 (sample0, pair01, four0123); this does not establish the depth resolve reduction rule. Compare Xenia [registers.h](https://github.com/xenia-project/xenia/blob/master/src/xenia/gpu/registers.h) and [xenos.h](https://github.com/xenia-project/xenia/blob/master/src/xenia/gpu/xenos.h), RB_COPY_CONTROL, TextureFormat, CopySampleSelect and BlendOp. These external definitions are interpretive references, not a GPU trace of PSU.

Depth resolve at 821F3028 uses flag 4 (raw depth, no clear), before groups 25/26 and before later effects. DoF colour resolves at 8219D670, 8219D7F0 use 0. For PC restoration reconstruct device depth from original projection, clip.z/clip.w (for standard D3D forward projection); do not substitute linear distance or blindly treat abs(view.z) as sampled depth. Preserve early depth boundary. Relative two-pixel kernel at 1152x648 equals about 6.67 pixels on each axis at 3840x2160. Offer screen-relative scale if preserving artistic appearance; not an original CPU parameter.

## Selective blur: resolved pass graph, not full visual equivalence

Group31 masks: alpha pre clears alpha only to 0, stencil pre clears stencil, ref1/replace on depth pass. Separate-target fallback remains unreachable through normal dispatcher (Sprint 3). Both reachable post handlers use pair1 modulation and write intermediate textures 2,1,2. The alpha path explicitly resolves current scene to T0 before extraction. The stencil path samples T0 without a local scene resolve; upstream producer still unresolved. Stencil mask comparison operand ordering and geometry state overrides unconfirmed.

| Step | Destination alpha path | Stencil path |
|---|---|---|
| scene capture | T0, flags0, 8219BA5C | no local capture |
| extraction | SRC_ALPHA/ZERO, 8219BC00 | stencil-gated SRC_ALPHA/ZERO, 8219C188 |
| resolve | T2 flags0, 8219BC44 | T2 flags0x100, 8219C1C4 (clear) |
| scratch clear | explicit 8219BC78 | from resolve |
| sample T2 with complement alpha q | 8219BD20 | 8219C2BC |
| resolve B | T1 flags0, 8219BD78 | T1 flags0x100, 8219C314 (clear) |
| ONE/ONE subtract sample T1 | 8219BDB4, B remains in scratch | 8219C354, scratch cleared |
| resolve | T2 flags0, 8219BE08 | T2 flags0x100, 8219C3A8 (clear) |
| restore scene, ONE/ONE add T2 if history valid | 8219BE58 | 8219C3F8 |

q = trunc(255*(1-opacity))/255 for valid opacity. At 8219BCFC–BD08 and 8219C298–C2A4, history-invalid bit SET disables blending; otherwise SRC_ALPHA/INV_SRC_ALPHA is enabled. Both draw onto cleared scratch. Subtract operation 0x800A maps to Xenos op1 (source minus destination) via 825B989C. T1/T2 are overwritten in-frame before sampled; no explicit read of previous-frame history in the alpha post routine. Distinguish global recursive temporal mode1. 

Let E be sampled RGB after extraction resolve, a its sampled alpha; B = E*q*a when history valid, else E (ignoring sample offsets/storage conversions). Let S be the sample operation, Q storage/resolve conversion. B and each later sample undergo Q/S as appropriate. Alpha path subtracts S(T1)-B; stencil subtracts S(T1)-0. Final addition skipped if history invalid. In the ideal identical-texel, identity-storage model this yields zero for alpha, B for stencil when valid. That is a *diagnostic limit*, not proof of a native bug or correct real rendered output. Half-texel coordinates, sampler/filter settings, RT clamping/precision and effective alpha state must be independently verified. `reference.py` models one RGB pixel after extraction, explicitly supplied alpha and pluggable sample/store functions. Do not ship this ideal model as a restoration of selective blur.

## Glare runtime resource

8219DAA0–DABC loads pointer at 0x8274C800 -> 0x8204BAD0 -> ASCII `Glare.ynr`, tag 0x594E5200. The generic resource lookup (825EC9E8 -> 825EBAE0) searches 20-byte records with 32-byte name comparison and passes the type tag to a virtual function. The name is now proven, not merely inferred from YNR. Related table strings include Glare.ynt, LensflareParam.ynr, lensflare.ynt. These are names in XEX, not recovered resource contents. Glare default setter writes first 24 bytes after lookup; direction count/pointer retained from resource. The renderer iterates 8-byte direction entries.

| Offset | Runtime field |
|---|---|
| 0x00 | int32 directional count (2) |
| 0x04 | float directional strength (.5) |
| 0x08 | float directional spacing (2.2) |
| 0x0C | int32 diagonal count (2) |
| 0x10 | float diagonal strength (.2) |
| 0x14 | float diagonal spacing (1.2) |
| 0x18 | int32 direction vector count |
| 0x1C | 32-bit pointer to array of float2 directions |

Original directions not recovered. `GlareRuntime.from_runtime_bytes` reads big-endian live memory, not serialized resource. Do not assume pointer is disk offset or invent direction list.

## TScreenSwing

RTTI type descriptor 0x82716020, vtable 0x82012AE0; constructor 821A0B18, mesh update 821A0D10, phase update 821A1048, pre 821A1108, post 821A1320. Groups 37 and 39 registered; group38 geometry must be present. Default cols16 rows12, sample arrays each 221 floats (884 bytes), 1152 triangle-list vertices, stride24. Object offsets +0x20 phase, +24/+28 hex X/Y array pointers, +2C amplitude .6, +30 speed 1, +34 cols, +38 rows, +3C period128, +48 vertex pointer. Phase advance adds speed divided by current timing scalar (initialized 60) and calls helper 825C1B00; exact wrap and timing behavior not verified.

For regular mesh vertex x=i*W/cols, y=j*H/rows, p=(2*x+y+phase*period)/period, q=(2*y+x+phase*period)/period. tri(t)=2*f-.5, f=t-trunc(t), f replaced with 1-f if f>=.5. Sample x'=clamp(x+tri(p)*amplitude*W/cols,0,W), y'=clamp(y+tri(q)*amplitude*H/rows,0,H). UV=((x'+.5)/W,(y'+.5)/H). The screen positions remain regular; only UVs warp. For nonnegative phase, displacement bound ±.3 cell in each axis (default ~21.6x16.2 px at widescreen). Negative phase follows truncation, not floor. Exact f32 intermediate rounding not modeled. Pre clears framebuffer alpha; group38 renders mask. Post resolves scene to T0, clears scratch, copies to scratch, resolves T2, restores scene and draws warped grid with DST_ALPHA/INV_DST_ALPHA (821A1654–60, factor map 825B972C/97F8). RGB = lerp(scene, warped sample, destination alpha) before format conversion. Actual mask producers and alpha channel blend policy not yet recovered.

## Other effects inventoried

- TLensflare: runtime vtable 0x82012A18, draw entry 8219F548, four direct resolves at 8219FA60, FB90, FDC8, 821A0044. Has distinct LensflareParam.ynr/lensflare.ynt resource names. Further draw and occlusion semantics not yet established.
- TScreenFog: vtable 0x82012A5C, draw 821A0560; geometry-based effect, no direct resolve in its draw body. Not ordinary material fog.
- TVolumeShadow: vtable 0x82012AA0, callbacks 821A0838/0858. Not yet reconstructed.

## Validation and limits

Run `python verify.py /path/to/supplied.xex` (stdlib). 8,663 disassembly word checks (8,049 unique), 1,556,621 code words scanned, 31 direct resolve calls, 12 manually reviewed resolve flag sites checked, 60 resolve-field arithmetic checks, 10,000 screen-swing analytic equivalence tests and 40,000 ideal selective model checks. These are byte provenance and arithmetic checks, NOT independent GPU comparisons or full PPC instruction execution. No original XEX is packaged. The original disassembly excerpts overlap intentionally. No game execution or production modifications. Next priority: lensflare (including occlusion), screen fog and volume-shadow draw paths; verify selective blur and resolved depth using actual frame trace rather than further asserting ideal equations.