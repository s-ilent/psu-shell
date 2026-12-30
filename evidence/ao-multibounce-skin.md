# Track C — multibounce GTAO and stylized character lighting direction

Maintainer direction: retain optional GTAO for contact shading; use the Jimenez multibounce fit to soften attenuation, preserve additive sprites, prioritize UI/SDF and character shading. Defer GI and render-prepass redesign. This patch does not change native draw scheduling.

## Multibounce

The existing material shader already separates ambient from direct/specular/emissive. Apply the per-channel cubic fit to ambient contributions only, at the existing same-frame material replacement and diagnostic AO entry points. Use the bounded base texture RGB squared as a conservative approximate linear reflectance; this is **not recovered albedo** and no colour-space conversion of the native final image is introduced. Base texture and D3D material data may already encode baked lighting. The fit is clamped to [visibility,1]; AO=1 and AO=0 are unchanged. Unlit combiners, alpha, fog, direct/specular/emissive math, soft particles and additive sprites retain their existing paths. No new setting, patch site, capture file, or resource. Existing AmbientOcclusion opt-in remains the gate. Source and embedded shader are updated together.

Reference: Jimenez et al., Practical Real-Time Strategies for Accurate Indirect Occlusion (2016), https://www.activision.com/cdn/research/PracticalRealtimeStrategiesTRfinal.pdf . The coefficients are the published mathematical fit, not copied library code.

## Character skin identity: static native evidence

Executable SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Preferred image VAs. The table at 0x99EBC8 is indexed by palette ID. IDs 69–71 = android, 72–74 = female, 75–77 = male skin palette files. All nine strings were read from their actual PE sections. At 0x5443FD/0x544400 the loader fetches an ID via [EBX-4] and the current loop index; 0x544403 loads the filename via ECX*4; 0x544413 calls 0x755F30 with ECX resource owner and stack (filename,0,0); result byte +8 bit 1 is tested; 0x54444B/0x544452 copy the selected palette bytes into the destination. The loop at 0x54446E advances EBX by 16. These are resource loading facts, not a skin draw/material classification. In particular android palettes are not evidence of organic skin; a face/clothing composite texture may need a per-pixel region mask. Follow the palette through texture creation/composition and draw ownership before adding an opt-in skin variant. Do not classify by RGB, skinned vertices, character owner, or palette ID alone.

Proposed look: soft pre-integrated diffuse response based on NdotL and a bounded curvature/profile proxy; restrained view rim tinted by existing light and skin colour, no PBR or physical SSS claim. Preserve native alpha, face/eye/hair/clothing boundaries, character customization, Cast parts and lighting-off behavior. No skin shader is enabled by this patch.

## Validation

Connector-side numeric sweep of the fit (257x257 visibility/reflectance combinations), exact generated-source parity against original before editing, and section-aware local executable inspection of the skin table and lookup/copy instructions. Reproducible script: python graphics/test_ao_multibounce.py --exe /path/to/PsuIlluminusOff.exe. Full integrated builds, test script execution, runtime ps_3_0 compiler instruction limits, visual coverage and Windows GPU performance still outstanding. No intermediate manual test requested.

Follow-up: [native character palette groups](../research/aoti-offline/CHARACTER-PALETTES.md) records all 12 group descriptors and 78 IDs. Organic skin row copies 64 four-byte entries starting at 128; android row copies 32 starting at 160. Other groups overlap these ranges, so preserve group identity instead of treating index ranges as a global mask. All descriptors directly inspected against the reference executable. Extended optional native verifier; not yet executed from checked-out branch.

Maintainer update: CAST skin is also a desired special material, with separate neutral diffuse/rim response. Do not assume all android palettes are skin. Supersedes the organic-only artistic policy; see [dual mask core](skin-mask-core.md).
