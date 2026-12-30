# Third-party notices and reference inputs

| Vendored component | License and provenance |
|---|---|
| Dear ImGui | [MIT notice](../third_party/imgui/LICENSE.txt), [manifest](../third_party/imgui/source-manifest.json) |
| inih | [BSD notice](../third_party/inih/LICENSE.txt), [provenance](../third_party/inih/README.psu.md) |
| ShaderWall UI subset | [Project-owned component provenance](../third_party/shaderwall-ui/README.md) |
| Gran Turismo 7 tone-mapping reference | [Polyphony Digital MIT notice](../graphics/GT7-LICENSE.txt) |

Release packaging uses the pinned [SDL3 3.4.22 x86 runtime archive](https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22-win32-x86.zip) with its upstream license. The optional app-local audio add-on uses the matched [DSOAL source](https://github.com/kcat/dsoal/tree/7ce0fbd4a2f40a8417af0a1e418b44e0c29c7bdf) and [OpenAL Soft source](https://github.com/kcat/openal-soft/tree/95095b698085511701c9d77b0f2f4df49b2597a8); retain their applicable notices and corresponding source/build requirements when distributing. The original font software and game font members are not release assets.

Original game data and executables are not supplied. The [combined native shader reference](../graphics/research/native-shaders/README.md) is retained; individual archived assembly material is an optional private test input. Editable reconstructed UI SVGs, fitting recipes and experiment records are retained in private development and are not included in this source snapshot. They are intended for a future high-resolution UI texture pack or optional/default mod. Original PSU texture atlases and generated replacement game archives are not bundled. The MIT license covers first-party code, not third-party intellectual property in the referenced game artwork. Preserve the original artwork attribution and obtain the requisite permissions before distributing derived texture packs.

Historical development issue/PR identifiers are provenance records, not active public issues or current validation claims.
