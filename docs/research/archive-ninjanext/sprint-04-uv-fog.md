<!-- Recovered historical research report from Library UnityNN_sprint4_addendum.md; indexed text, not an original-byte export. Historical status statements and commands refer to the original sprint. See ../archive-ninjanext-common-shaders.md for current repository scope and reproduction status. -->

# Sprint 4: common UV generation, fog exceptions and PC comparison

## Reproduce

From this directory, with the Sprint 1 extracted catalogue available:

```
python uv_probe.py ../psu_shader_sprint1/catalogue
python fog_probe.py ../psu_shader_sprint1/catalogue
```

No extracted game binaries are redistributed. Both probes use the previous finite-real interpreter; they are not independent GPU validation. `uv_results.json` and `fog_results.json` contain per-entry maxima and matches. The former uses seeds 0–15, the latter seeds 9000–9015. UV test includes arbitrary independent UV coordinates, normals, affine matrix rows, and fractional source indices within [0,2). 1,896/1,896 entries, including 120 no-coordinate entries; 3,856 output pairs x 16 = 61,696 comparisons. 1,368 deduplicated evaluation groups including no-output groups. Fog: 948 x 16 = 15,168 entry-cases; 937 normal distance, 10 first light half-vector x, 1 direct+ambient red without emission. No unmatched. Prior exception hypotheses remain unverified on Xenia/hardware.

## Vertex word 1

- 31:30 transform mode; 29:27 input UV configuration (observed values 0/1/2), not a guaranteed declaration count. Value 0: 264 entries with zero UV inputs; value 1: 912 with one UV input and 192 with none; value 2: 528 with two UV inputs. Compiler removes unused inputs. No other values exercised.
- 26:24 count of generated coordinate pairs (0–4), matches all output declarations.
- 23:21, 20:18, 17:15, 14:12 = operation codes 0..4 (0 unused). 11:0 retain prior interpretation only for validated bits.
- 1 = UV direct (1896 occurrences); 2 = UV affine (936); 3 = view position XY (512); 4 = view normal XY affine (512). Normal is normalized after rigid/skinned transformation but projection-only uses input normal directly. No reflection-vector calculation in these ops.
- 0x10000000 (two-source profile): code 1/2 selects source using floor(c226[stage]), for valid tested indices 0/1. Microcode uses relative lookup into c252/c253 containing (1,0,0,0)/(0,1,0,0). No interpolation of the UV source index. No guarantee for indices outside the supported range, even though other one-hot rows exist.
- Affine transform for stage j uses logical rows c[152+3*j], c[153+3*j], xyz each; evaluate dot(row.xyz, float3(source.xy,1)). This is a stride of three even when the shader uses only two rows. `psu_common_uv.hlsli` is a reference helper, expects already computed view and normal and validated full key; not compiled.

## Fog exceptions

Ten entries export normalize(-normalize(view4)-light0.Direc4).x to TEXCOORD4.x. One entry 0960000C/50002C00 exports (direct * diffuse + ambient * materialAmbient).r, excluding emission. See exact key table in fog_exceptions.json. This is observed interpreter behaviour supported by earlier symbolic rigid lifts, not a recommendation to intentionally reproduce a suspected compiler issue in a modern renderer. Investigate independently before parity claims.

## PC comparison — source inspection only

Inspected psu-shell-dev HEAD (commit reported as 6c3229e100c8dd85bcb939225d913f2219ed03ca). Existing evidence and generated HLSL are not newly extracted native PC binaries or a new runtime capture. The named scene shader path is separate from D3D9 fixed function; do not treat the console common cache as a replacement for the named PC shader set.

- `graphics/research/NATIVE-SHADER-MIGRATION.md`: existing 49 assembly entries, 19 observed native manager names, exact bytecode gate, explicit shadow and AO behaviour. Retain existing ownership/gates.
- `graphics/shaders/native/SceneN_vs.hlsl`: two directional terms plus c41/c48, saturate COLOR0 before interpolation. No proof c41 equals a particular NN light field. `SceneN_ps.hlsl`: four subtractive shadow taps, center s3 and offsets s2, alpha from COLOR0.
- `graphics/shaders/native/SceneC1T2_ps.hlsl`: material RGB C0*T0*C1.a*(1-T1.a); alpha C0.a. Separate projective shadow gate. Not interchangeable with the console alpha-over families.
- `graphics/shaders/native/SceneC1T2_Desert_ps.hlsl`: RGB C0*lerp(T0,T1,T1.a); alpha C0.a*T0.a, not the console 33560200 alpha-over result. Same RGB before shadow does not imply RGBA equality. Both use the original projected shadow multiplier and depth gate.
- `graphics/shaders/materials/legacy_lit_vs.hlsl`: D3D9 row-vector matrices, nonindexed four-weight path, flag-dependent normal normalization and range/vertex fog. This is the PC replacement, not proof of original D3D9 driver internals.
- `graphics/shaders/materials/legacy_lit_ps.hlsl`: local/infinite viewer, directional or attenuated other lights, diffuse-facing specular gate, 3D half vector, specular before fog, saturation. These differ from the console reference (4D half vector, no facing gate, specular after fog, no explicit final clamp). Preserve PC state contracts rather than overriding them with Xbox behaviour. Existing GTAO separates emissive from ambient. Existing unlit world ownership covered separately.
- `evidence/fixed-function-shader-ownership.md` and `evidence/world-material-fog.md`: current scope, capture evidence and fallback constraints.

## Integration recommendation

Use a shared semantic vocabulary (UV sources, transform modes, material colour sources, separate RGB/alpha operations), with separate adapters for PC state, Xbox compiled-key reference and UnityNN serialized formats. Do not replace named Scene shaders with the common shader or add a second hook owner. Use console-authentic mode only where supported and explicitly selected. Keep unsupported cases native. No repository changes, actual PC executable or model archive available here; native serialized-material selector and actual usage frequencies remain unproved. No new DoF shader discovered; the common archive is not a postprocessing library. Next integration gate: actual PC materials and runtime state/compiled shader identity, then independent GPU parity before release.
