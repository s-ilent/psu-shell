<!-- Recovered historical research report from Library README(1).md; indexed text, not an original-byte export. Historical status statements and commands refer to the original sprint. See ../archive-ninjanext-common-shaders.md for current repository scope and reproduction status. -->

# PSU Xenos common shaders — Sprint 2

## Reproduce

Requires Python 3.10+ and Sprint 1's extracted `catalogue` directory. The package contains new analysis code, results and a readable reference HLSL, not game binaries.

```
python analyze.py ../psu_shader_sprint1/catalogue results
python skin_probe.py ../psu_shader_sprint1/catalogue results
python key_codec.py ../psu_shader_sprint1/catalogue
```

## Results

- Exactly 83 base vertex keys (word 1 excluding its highest two bits). 77 admit three word-2 lighting profiles, six admit one. Each admits four transformation modes and both fog-coordinate flags. The key codec reproduces and looks up all 1,936 archive entries; it deliberately rejects unknown keys. This is a compiled-cache codec, not the original material-to-key function.
- Vertex word 1 mask 0x4 iff `u_LitSceneAmbi`; 0x8 iff COLOR1 export; 0x400 iff COLOR0 input. Word 2 mask 0x2000 iff `g_Output` and TEXCOORD4. `u_Light` appears iff word 1 bit 2 is set and the word 2 lighting profile is nonzero. All checks cover 1,896 entries. With light block present, the profiles 0x50000000 and 0x94000000 expose 5 and 12 active registers respectively; the declared struct array contains 8 lights. Active register counts do not establish light counts or types.
- All VS declaration counts equal fetch counts and fetch slots run consecutively from 95 downward. All PS word-1 keys zero. PS word 2 has leading 3-bit count equal to the number of nonzero four-bit fields in bits 24,20,16,12; bit 31 adds secondary colour; bit 11 fog; low remaining bits 0x200. All 40 entries roundtrip.
- Rigid position transform structurally matches the expected expression for 948/948 entries (628 distinct binary bodies). Mode 0: projection times world-view times homogeneous position. Mode 3: projection only. Position input from fetch 95, forced homogeneous w=1. The finite-real symbolic lifter deliberately marks dynamic constant reads and unsupported operations; its non-position output expressions are research data, not verified equations for every output.
- Mode 1: 4 bone matrices, no blend-index declaration. Mode 2: 32 matrices, indexed. Both have one loop start/end using loop ID 15; identical definition tail `00000000235c0001000100030000000000000000` across 948 entries. Experimental numeric model assumes loop word 0x00010003 encodes three iterations with aL=0,1,2. The weighted affine position reference with fourth weight 1-sum(first three) agrees on 8 cases per entry (7,584 entry-cases, 5,024 unique-body cases). Index test uses decoded fetch value in W,Z,Y,X order. The raw stream packing and native matrix upload order require separate verification. Test cases include zero weights and weights summing to one. Only valid, finite, affine input tested; registers initially zero in this numeric model. Not independent GPU/emulator validation. HLSL uses logical rows and supplies four selected matrices explicitly.
- Representative UV expressions establish direct UV, affine UV transform, view position XY, and normalized view normal XY with affine mapping. Dynamic `u_UvIdx` selection and the complete per-stage bit layout still require proof. Representative ambient-only equation: scene ambient * material ambient + emission; alpha is diffuse alpha.
- Fog output: 463 of 474 rigid fog-coordinate entries have the straightforward reciprocal-of-reciprocal-square-root expression over a homogeneous view-position dot4. 11 produce different lifted expressions; retain as unresolved rather than assert a game bug or universal formula. The `g_Output.Fog` remaining components reference constant registers. No claim for all skinned fog outputs.
- Interface compatibility table contains candidate PS keys whose input semantics/component masks are a subset of VS outputs; this is necessary but not sufficient to establish native shader pairs.

## NN source cross-reference

UnityNN `Marathon/Ninja/NinjaMaterial.cs`, `NinjaTextureMap.cs`, `NinjaMaterialLogic.cs`, `NinjaFlags.cs`, `Marathon/Editor/UnityParsers/NinjaMaterialResolver.cs`, and `Shaders/NN_Core.cginc` were inspected via GitHub. UnityNN models independent material flags, colour, texture descriptions and render-state logic. `NinjaMaterialResolver` currently uses raw 0x02 for cull off, 0x04 for unlit, and 0x08 for fog disabled. The Sonic 4 WP7 decompilation `Sonic4Episode1/AppMain/Nn/NnDraw.cs`, function `nnPutMaterialFlagGL`, uses 0x09 for no cull, 0x02 for disabled lighting, and 0x04 for disabled fog, plus draw flags and global fog state. These differ, but cross-platform/game variation prevents treating the GL implementation as PSU DX truth. The VS compiled mask 0x04 enables lighting metadata, not the same meaning as either serialized flag interpretation. Do not copy key flags directly into material enums. `NNS_SHADER_PROFILE`, `NNS_SHADER_CONFIG` and `NNS_SHADER_NAME` in the same decomp demonstrate a distinct shader-profile layer (different implementation, 128-bit shader names). `Argx2121/Sega_NN_tools/modules/nn/object_assets/materials.py` provides separate serialized texture flags for blend types, UV selection and UV transform; its low nibble enum is not directly the observed compiled nibble enum. Radfordhound's NN specification: https://gist.github.com/Radfordhound/5650ef12209da2709a6bf9b705bdd79c .

The PC repo's `graphics/research/shader-manager-table.json` has the separate named Scene/Shadow/Velocity/Glare shaders, not a proof of the CPU common-CSB selector. Actual PC game executable and model archives not mounted in this turn; library search did not recover them. No CPU selector or material-record-to-key correlation was established. Need PC material setup/selection functions and real asset records, or 360 executable reference, to prove the mapping. No changes to UnityNN or psu-shell-dev. No HLSL compiler or hardware differential run.

Sources for instruction field/ALU/loop conventions: https://github.com/xenia-project/xenia/blob/master/src/xenia/gpu/ucode.h .
