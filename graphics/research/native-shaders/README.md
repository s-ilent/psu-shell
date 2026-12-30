# Combined native shader reference

[Combined reference](combined-reference.md) preserves the maintainer's
consolidated HLSL reconstruction across the original shader families.
The original per-shader assembly dumps and duplicate ZIP are not bundled.

The actual runtime's editable implementations are in
[the shared shader directory](../../shaders/native/). The four shared HLSL
families and their entry-point maps generate the combined embedded runtime
source with:

```sh
python graphics/tools/embed_native_shared.py
python graphics/tools/embed_native_shared.py --check
```

The retained combined research document is a reference, not the same thing
as the current production HLSL or a guarantee of byte-identical original
assembly. Individual original assembly comparisons require authorized local
reference files. Set `PSU_NATIVE_SHADER_REFERENCE` to their directory and
run the native shader differential tests listed below.

```sh
python graphics/tests/test_native_passes.py
python graphics/tests/test_native_scene.py
python graphics/tests/test_native_scene_vertex.py
```

[SHA256SUMS](SHA256SUMS) preserves the original reference's input identities.
The ordinary host tests do not require the original dumps.
