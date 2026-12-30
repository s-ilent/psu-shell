# Sprint 6 — PC versus Xbox 360 screen-effect ownership

Follow-up to [the five console sprints](../README.md), #3, #166 and #170. Read-only static comparison of supplied PsuOff.exe, PsuIlluminus.exe and PsuIlluminusOff.exe with the original PSU XEX (SHA-256 7734e7b159e4771e827fd6571aafa6c5096ff2ea2841937df53127f256482eb4). Not pristine-build or AOTI console equivalence evidence.

## Primary effect slot census

Preferred-image VA, RTTI primary vtable +10h (TPlayerBlur +14h).

| Class | PSU Offline | AOTI Online | AOTI Offline |
|---|---|---|---|
| TDepthOfField | 487C00 | 49D8F0 | 49D980 |
| TBlur | 485FD0 | 49BC80 | 49BD10 |
| TGlare | 488440 | 49E160 | 49E1B0 |
| TLensflare | 489D10 | 49FCC0 | 49FD50 |
| TScreenFog | 48B370 | 4A1320 | 4A13C0 |
| TVolumeShadow | 48BAE0 | 4A1A60 | 4A1B00 |
| TScreenSwing | 48CB90 | 4A2AB0 | 4A2B50 |
| TPlayerBlur | 5F4960 | 612E60 | 612140 |
| TTransparent | 49CD70 | 4B2D00 | 4B2D80 |

Detailed findings below are from AOTI offline. RTTI presence is not a semantic or ABI admission test.

## Glare

49E1B0 tests descriptor D5CFF8 override or D5CFF4 default, flag D5CFFC bit0, scalar 96A900 >1e-5, nonempty context count [D5DF38]+10C. GetRenderTarget 49E207 saves RT0 in this+24; SetRenderTarget 49E218 binds D51048; Clear 49E230 clears colour. PC already has a dedicated authored glow buffer, not scene thresholding. Constructor 49E050 registers at context offsets +100/+118; do not assume console bucket numbers transfer.

Post 49E250: 49E71C–727 truncates descriptor count*quality; 49E750–757 computes i*spacing; 49E75B–76C computes (N-i)*strength*255/N. Fixed-function fallback 49E8BF–962 iterates count +18, pointer +1C, skips near-zero directions, draws individually displaced quads. Shader branch 49E7C0 caps directions at eight, converts displacement to UV with extra factor 2/3 (909C70), uploads four float4 PS registers at 49E80E, binds manager +15C/+160 at 49E881/88D, draws at 49E8AF. These are GlareFirstStage per existing shader manager manifest and maintainer HLSL. Shader computes component-wise max(0,T(uv-c0.xy),...,T(uv-c7.xy)). It does not consume vertex colour, so with SRC_ALPHA/ONE state at 49E70C the sampled/maximized alpha matters rather than assuming vertex opacity controls the programmable contribution. Xbox uses weighted additive shifted copies. This is a genuine filtering difference; not a claim about full pipeline visual intensity. Unwritten direction constants, live shader identity, sample/alpha/target details pending. Second count/strength/spacing +0C/+10/+14 at 49EB3D–90; four draw sites 49EC2B/EC99/ED07/ED6B. Restore at 49ED98. Named GlareSecondStage in archive averages four samples along a texture-encoded vector; do not assume its active use by TGlare from name alone.

## Other owners

- TBlur 49BD10/49BD40 uses homologous admission: mode2, nonempty context +F4, no exclusion mask 4, not both masks 20/40. Mode1 post mask 0A. 49C290/49C2C0 select alpha (49C2F0/49C4C0), stencil (49C900/49C960), separate (49CDE0/49CE30); ordinary outer gate rejects separate case as on Xbox. Global 49BD90 fixed FVF144/null shaders, history texture D5103C, alpha blend and this+24 opacity, draw 49C055; clear history-invalid bit, bind history surface D51040 at 49C0A6, copy texture D51034 with blending disabled at 49C21F. Exact scene capture alias and recursive feedback timing pending.
- TScreenFog 4A13C0 selects D511A8 override / 96A918 default via D5D010 bit0; calls 4A15E0 twice at record +4/+34, signs +1/-1. Structurally compatible tag plus 48-byte layers; not full geometry equivalence.
- TScreenSwing 4A2B50 checks grid +34/+38, amplitude +3C, resources, group count +12C, flags; alpha-only colour write at 4A2C20; draw 4A2CD1. Preserve existing path pending visual comparison.
- TVolumeShadow 4A1B00 saves RT0 at this+30, binds D51048 and clears colour at 4A1B58. Post 4A1CE0 projection helper 4A1B60 and target restore 4A1CB0, four DrawPrimitiveUP sites 4A20F8/2230/236A/24AE. Console callbacks merely bracket the geometry group; not equivalent to a proven stencil volume algorithm. Keep PC path.
- Lensflare/PlayerBlur PC entries found, complete algorithm comparison still pending. TTransparent presence on PC does not establish console absence. All four Xbox global DoF lifecycle classes are present in PC RTTI, but equivalent PC mode writes have not been established.

## Restoration direction

First restore console DoF using existing Track C depth/scene ownership: device-depth cubic response, original half-resolution nine-tap kernel, earlier scene depth snapshot, later colour boundary before fog/flare/UI. Do not derive its activation from legacy PC authored count. Need PC context mapping and actual capture/resource identity. Second restore console weighted glare filtering within native TGlare, preserving authored geometry, parameters, quality and separate modern bloom. Retain all other native effects until a specific discrepancy is observed. Respect #166/#170 (POSTEFFECT is not a universal effect switch; RATE can suppress individual paths). No new owner, runtime implementation, or settings.

## Validation and limits

Local scan/check package psu_360_effects_sprint6.zip: three image hashes, 48 RTTI chains (16 named classes per image), 27 effect slots, 25 offline instruction byte spans, three constants verified. Original/online images have first-section flags without execute bit; scanner uses known first code section. Corrected transcribed instruction VA 4A15BE -> 4A15BB and reran checks successfully. Full local scan, manifest, checker and receipt retained in conversation package; this file is the consolidated evidence record. No binary, raw assets, native shader compilation, Windows or GPU validation. Existing PC shader source reference pinned at 5762cc7f4e0e6867de784343a469838e1a5f9d8d.
