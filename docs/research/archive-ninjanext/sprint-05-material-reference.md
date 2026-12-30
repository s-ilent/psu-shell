<!-- Recovered historical research report from Library README(2).md; indexed text, not an original-byte export. Historical status statements and commands refer to the original sprint. See ../archive-ninjanext-common-shaders.md for current repository scope and reproduction status. -->

# PSU / NinjaNext common material reference — Sprint 5

This is an offline research reference, not a PC plugin or a renderer replacement. The archive is based on the prior Sprint 1 decoded catalogue, Sprint 3 lighting key table and Sprint 4 fog exception table. The original game shader bytes are not redistributed in this package. The earlier HLSL fragments are retained unmodified for convenience; the new Python reference joins their semantics and does not depend on HLSL compilation.

## Main findings

- 1,896 vertex and 40 pixel keys, each retained with SHA-256, declared interface, and semantic fields. The vertex table additionally contains transformation, lighting profile, primary colour behaviour, UV operations, input fetch map, and fog behaviour. The pixel table retains exact RGBA equations and texture slots/coordinates.
- Of 75,840 possible VS/PS pairs, 26,808 satisfy the semantic component-mask subset filter. 4,024 additionally have matching packed interpolator slots for all required semantics. This is not evidence of how the native linker maps interpolators.
- Requiring same fog and secondary-colour flags plus generated UV count equal to PS nonzero-operation count, alongside semantic subset compatibility, yields 7,568 candidates. Every known VS and PS is represented. Histogram of candidates per VS: 744 have one, 112 have two, 344 have three, 696 have eight. The latter two criteria are research hypotheses, not recovered native selection rules.
- There are 60 distinct exceptional VS keys (53 primary-colour exceptions, 11 fog exceptions, overlap 4); 67 of the filtered pair candidates involve exceptional keys. `resolve` refuses them by default. The opt-in research evaluator preserves recorded behaviour instead of normalising it away.
- 7,584 vertex cases and 30,272 joined vertex/pixel cases on four fresh deterministic inputs per entry/pair, no mismatches at 1e-6. Maximum vertex error 2.220446049250313e-16, maximum pixel error 6.661338147750939e-16. The comparison uses the existing finite-real instruction interpreter, pre-derived symbolic PS expressions, and a shared coordinate-sensitive synthetic sampler. No rasterization, hardware precision, real texture/sampler binding, GPU shader compilation, or independent emulator validation. Same decoder assumptions remain in both earlier and current tests. The synthetic tests do not establish the selected native pairs. Unknown-key rejection also tested.

## Use

`python inspect_key.py VS 0920000C 50002C00` or `python inspect_key.py PS 0 11000200` reads the bundled manifest. `reference.py` is a standard-library CPU model, not a generic NN material importer. `resolve(manifest, vs_key, ps_key)` requires exact compiled keys in `XXXXXXXX/XXXXXXXX` format and an explicitly provided pair; it rejects unknown or filtered-out keys and exceptional variants by default. `allow_exceptions=True` is only for research. `vertex` expects a 256-row logical float4 constant bank in the console register layout, position, normal, two UV inputs, three explicit blend weights, four logical indices, and vertex colour. `shade` requires an explicit sampler callback accepting `(slot, uv)` and supplied fog constants. The helpers assume finite, valid inputs (nondegenerate normals and fog ranges, valid bone/UV indices and affine matrices). No native ABI, real render states or framebuffer blend are modelled.

To reproduce the full tests (Python 3 and SymPy), unpack Sprint 1, Sprint 3, and Sprint 4 separately, then run from this directory:

```
python validate.py /path/to/psu_shader_sprint1/catalogue /path/to/psu_shader_sprint3/lighting_key_table.json /path/to/sprint4/fog_exceptions.json --cases 4
python pc_contract_check.py
```

`manifest.json`, `candidate_pairs.json`, `validation.json`, and `pc_contract_results.json` are generated data. The console register layout is research evidence only. The CLI and PC comparison script do not need earlier ZIPs.

## PC integration audit (source at 6c3229e100c8dd85bcb939225d913f2219ed03ca)

Current native owners: `graphics/modules/graphics_perpixel.inc` (`pl_begin`, `pl_combiner_state`, `pl_third`), `graphics/modules/graphics_world_base.inc` (`wb_begin`), `graphics/modules/graphics_replay_shader_select.inc`, and `graphics/modules/graphics_native_shader.inc`. Keep their existing admission, compiler, shader identity, state restoration, AO and fallback logic. `graphics/shaders/materials/legacy_lit_ps.hlsl` implements PC semantics, not the console cache ABI. The accepted fixed-function lit FVF families are 0x112/0x11a/0x212/0x21a; the unlit world families are 0x42/0x142/0x1c2. Do not infer material type solely from FVF or reuse a console key as a PC shader cache key.

Three PC world no-fog equations (colour, colour*texture, and colour*texture+layer) match the corresponding console common expressions 00000200, 11000200, 21900200 after final clamp for bounded input. `pc_contract_check.py` independently exercises 12,288 such source-equation cases; this is a limited equivalence, not a runtime identity. The PC implementation clamps the base before adding the layer and then clamps final colour/alpha. Extended range counterexample, explicit saturation, PC fog policy and custom scene shader shadows/alpha prevent universal substitution. The PC custom desert alpha `C.a*T0.a` is not the console over alpha `C.a*(T0.a*(1-T1.a)+T1.a)`.

For production Track C, use existing PC shader owners and native state-derived contracts. Preserve sampler, alpha test, framebuffer blend, depth, fog, light model, material colour sources, and original output clamp semantics. Do not add another hook owner or replace custom Scene shaders from console keys. Use this reference for offline comparison and explicit optional compatibility research only. A future native material selector must correlate real serialized material/texture records and mesh declarations with the draw-time chosen state/pair, record original flag words and distinguish selection from observed bytecode. A single compatible candidate is not proof of native selection.

Library metadata located `psu exes.zip` and `PSU-Archive-Explorer-main.zip`, but raw-byte materialization was denied. No PC executable or asset archive examined in this sprint. No changes to either GitHub repository or production runtime; no test DLL or new INI. HLSL is not newly compiled. DoF remains outside this common shader cache.
