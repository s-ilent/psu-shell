<!-- Recovered historical research report from Library README(3).md; indexed text, not an original-byte export. Historical status statements and commands refer to the original sprint. See ../archive-ninjanext-common-shaders.md for current repository scope and reproduction status. -->

# Sprint 6 — Native PSU material selector and console key bridge

## Scope and sources

Static inspection of the newly attached `psu exes.zip`, `PHANTASY STAR UNIVERSE Illuminus.zip`, and `PSU-Archive-Explorer-main.zip`. The AOTI offline executable SHA-256 is `97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32`, matching the existing Track C evidence. The AOTI online and Clementine named executables have identical hashes; the base PSU offline binary is a separate build. No executables were executed. The game archives contain only executables; Archive Explorer is source and an archive filename index, not the underlying models. The Xbox 360 CPU executable is not supplied. The earlier Sprint 5 manifest provides decoded symbolic expressions for the console cache.

## Core result: native texture type is the compiled operation nibble

At the AOTI offline material dispatcher `0x72ef60`, the material pointer pair is read, flags obtained from descriptor +0, colour pointer from +8, logic pointer from +0xc, texture descriptor pointer from +0x10. The outer material type low nibble supplies the effective texture stage count (or zero under a global override). The texture routine at `0x72e4b0` reads each descriptor type at +0 and dispatches on `(type & 0xf) - 1` (switch at `0x72e530`, table `0x72ef34`). Its state writes go through the cached IDirect3DDevice9::SetTextureStageState wrapper `0x71fee0` (COM slot 67). Identical 11 cases recovered in three binaries:

| Build | Switch | Jump table | State wrapper |
|---|---|---|---|
| PSU offline | 6C9B10 | 6CA514 | 6BB710 |
| AOTI offline | 72E530 | 72EF34 | 71FEE0 |
| AOTI online | 72A710 | 72B114 | 71C0C0 |

`recover_pc_combiner.py` checks exact executable hashes, reads the native PE jump tables, and follows the straight-line push/call/jump paths with a tiny abstract stack evaluator. All 33 paths yield identical state-write sequences across builds. JSON records the ordered writes and instruction traces. A missing state write means unchanged, not zero. Types 0 and C–F bypass this switch; their effective behaviour depends on prior state and other paths and is not modelled.

Let P be previous RGBA, T the current texture, C the primary diffuse, S secondary/specular. Equations below omit D3D9 intermediate saturation and other state effects. RGB and alpha independently:

| Native type low nibble | RGB | Alpha |
|---|---|---|
| 1 | T * P | T.a * P.a |
| 2 | lerp(P,T,T.a) | P.a |
| 3 | T | T.a |
| 4 | T + P*(1-T) | T.a * P.a |
| 5 | lerp(P,T,T.a) | T.a + P.a*(1-T.a) |
| 6 | C * P | C.a * P.a |
| 7 | T*S + P | T.a + P.a*(1-T.a) |
| 8 | T*S + P | T.a * P.a |
| 9 | T + P | T.a + P.a |
| A | P - T | P.a |
| B | T * P | T.a * P.a |

The console pixel key is `secondary<<31 | stage_count<<28 | pack_nibbles_at_24_20_16_12 | 0x200 | fog<<11`. Codes 1,3,5,6,9,A occur in the supplied console cache; others are verified native PC operations but not observed as console permutations. Type 6 consumes an operation slot without sampling a texture; this explains the prior count discrepancy. `compare_console.py` reconstructs equations from the recovered PC state tuples rather than a manually authored per-key switch, initializes P=C, then applies the console fog and secondary-colour operations, and uses SymPy to compare all 40 PS entries / 160 output channels to the earlier instruction-derived expressions. **160/160 exact symbolic matches**. `material_key.py` round-trips all 40 keys and rejects unknown compiled sequences. This establishes the operation-nibble semantics; it does not establish that every PC draw uses the common Xbox program or that the Xbox CPU selects a given VS key. PC saturation, fog, framebuffer blending and sampling remain platform-specific. Do not automatically substitute PC code B with console code 1 for lookup: B is not observed in the cache.

## AOTI offline material and coordinate observations

- `0x72ef78`: flag 0x1 takes the early return-zero path; not a generic culling flag.
- `0x72f010–0x72f020`: flag 0x8 suppresses fog when the engine's fog state permits the call. Confirms the PC UnityNN fog-bit interpretation for this build.
- `0x72f091–0x72f09b`: flag 0x4 sets a global override. `0x72dd7e–0x72def7` shows white diffuse RGB, ambient drawn from the diffuse colour, active lights disabled and white global ambient in that override path. This is an unlit-style override, not proof of a blanket D3DRS_LIGHTING=0 in every variant.
- `0x72e27a–0x72e2f5`: flag 0x10 controls colour-vertex and diffuse source: when set, D3DRS_COLORVERTEX=1, D3DRS_DIFFUSEMATERIALSOURCE=1 (COLOR1), D3DRS_AMBIENTMATERIALSOURCE=0 (material); otherwise colour vertex off and material sources. Lighting state also depends on the override. Do not replace all material colour channels with vertex colour.
- `0x72e1c8–0x72e238` and `0x720200`: bit 0x01000000 selects specular enable (D3DRS_SPECULARENABLE=29) if neither of the checked global disable states is active, otherwise specular RGB and power are zeroed.
- `0x72e4bc–0x72e4ea`: texture record stride 0x30 when outer type &0xf0 ==0x10, otherwise 0x20. Count is low nibble, not an independent sequence of one-hot flags. Runtime descriptors may have been relocated or converted; serialized layout still needs actual model records.
- `0x72e724–0x72e7f2`: texture type 0x40000000 selects the no-UV-transform branch unless an active override intervenes. Bits 0x100/200/400/800 select direct UV channels 0/1/2/3. The transformed path writes D3DTTFF_COUNT2 and combines offset override modes. Bit 0x2000 selects normal-generated coordinates by default (D3DTSS_TEXCOORDINDEX=0x10000), with another runtime mode selecting position (0x20000); D3DTTFF=0x103 in that path. Further transform math and override combinations remain to be lifted.
- `0x72edb2–0x72edf6`: texture addressing flags: U/V clamp 0x10000/0x20000, mirror 0x100000/0x200000, otherwise wrap (D3D address values 3/2/1). Clamp takes precedence. Explicit repeat bits are not required by this switch.

The PC custom scene shader callback remains a distinct path; this is not proof of the native console VS selection function. The original PSU offline and AOTI online comparisons covered the operation switch, not all the material flag branches.

## UnityNN handoff

Use the native type nibble table above as a platform-qualified baseline for PSU PC NN texture operations. Type 2 and type 5 have identical RGB interpolation but different alpha. Type 6 is a virtual diffuse modulation stage and should not be treated as a texture sample. Type 7/8 consume the secondary colour, not generic reflection. Preserve stage index rather than compacting texture slots. Keep framebuffer blend, alpha test, depth and sampler state separate. Validate descriptor formats/counts and raw flags against model assets; do not apply to other NN platform revisions blindly. The prior UnityNN handoff flagged potential material flag discrepancy versus Sonic 4 GL: PSU PC directly supports its existing fog bit 0x8 and unlit-style bit 0x4; this is evidence against globally changing those to Sonic 4's GL values. Culling interpretation is not resolved by this batch. Do not alter production shaders or the existing Track C admission guards from this offline evidence alone.

## Asset inventory and next gate

The supplied Archive Explorer gzip index has 2,472 archives, 650,082 indexed paths, 69,580 .xnj path occurrences in 1,434 archives (7,346 unique paths). It is a name inventory, not model bytes. `asset_targets.json` selects five model-bearing archive identifiers and the one 49-file custom shader archive by their indexed filenames; these are proposed retrieval targets, not confirmed material coverage. A few representative extracted XNJ files or those hashed archives would allow material record parsing, stage sequence histograms, and runtime vs serialized comparisons. For the full console CPU selector, an Xbox 360 executable would be needed. No repository changes, DLL builds, GPU runs, or independent emulator comparisons performed.

## Reproduce

Python 3, GNU objdump, SymPy. Extract the three named executables from the two user-provided zips into a temporary folder (not included here). Use the Sprint 5 `manifest.json`:

```
python recover_pc_combiner.py /path/PsuIlluminusOff.exe /path/PsuIlluminus.exe /path/PsuOff.exe --out pc_combiner_evidence.json
python compare_console.py /path/manifest.json
python material_key.py /path/manifest.json
```

The JSON files are generated outputs. All three commands executed successfully in this sprint. The previous manifest is included in this package for standalone symbolic verification, without the proprietary binaries.
