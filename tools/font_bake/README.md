# PSU native bitmap -> SDF atlas (offline preparation)

Read [native font research](../../research/aoti-offline/FONT.md) first. This is an offline tool, not a runtime font replacement or a generic NBL unpacker.

Install the Python dependencies in a local virtual environment:

```sh
python -m pip install -r tools/font_bake/requirements.txt
python tools/font_bake/test_bake.py
python tools/font_bake/verify_native.py /path/to/PsuIlluminusOff.exe
```

Optional `--execute` assembles a temporary Linux IA32 harness around the isolated original upload function from the SHA-pinned executable and compares all output/untouched pixels with the decoder. The current environment cannot execute IA32 binaries; this gate is pending. Default verification is static and does not execute the game.

After locally extracting the three original members of de_font.nbl:

```sh
python tools/font_bake/bake.py --metrics /path/to/sega.bin --bitmaps /path/to/segafon.bin --mapping /path/to/sjis2uni.bin --out local/font-sdf
```

Use an output directory that does not yet exist. Default 4x bake, spread 4 native pixels and 1024-square pages; configurable 2/4/8x, spread 1..8, page 512/1024/2048/4096. The manifest identifies the source fingerprint, native record index/key/width, upload width, page, padded cell rectangle and unpadded source rectangle, all atlas coordinates in pixels. PNG grayscale values are linear unsigned distance encoding with threshold 0.5; positive inside. Sample without sRGB decoding. The width metric is **not** the cell width or a recovered complete advance equation. Preserve original layout and account for the padding in future UV/quad reconstruction.

Strict profile validation prevents silently accepting the unverified alternate 12-row or padded data layout. Until the original archive is available the parser's one-to-one cardinality and strict ordering requirements are provisional; a mismatch should trigger research, not a blind coercion. Do not commit source font payloads, generated atlases, manifests derived from real assets, or the original executable. Use `local/` for generated files. No actual PSU glyphs are distributed here. Tests use synthetic bit patterns.

## Real archive workflow (schema 2)

The maintainer-supplied little-endian NMLL version-2 font archive has been validated. The extractor is intentionally limited to this three-member font profile; it is not a general NBL unpacker.

```sh
python tools/font_bake/test_extract_nbl.py
python tools/font_bake/extract_nbl.py /path/to/de_font.nbl --out local/font-source
python tools/font_bake/bake.py --metrics local/font-source/sega.bin --bitmaps local/font-source/segafon.bin --mapping local/font-source/sjis2uni.bin --out local/font-sdf-4x --scale 4 --spread 2 --page-size 2048
python tools/font_bake/audit_bake.py local/font-source local/font-sdf-4x
```

For a compact comparison change scale to 2 and select a new output directory. Schema 2 adds per-glyph opacity_u8 (default 255): multiply reconstructed coverage by that value divided by 255. 23 of the actual glyphs require this to keep low-coverage-only strokes from disappearing. At 4x/spread2 the complete corpus takes 16 R8 2048-square pages, 64 MiB uncompressed; 2x/spread2 uses 4 pages, 16 MiB. Allocate resident pages according to use rather than assuming all 64 MiB must be loaded. These are CPU estimates for R8, not measured D3D9 allocations. The original source files and complete source-derived manifests remain local. No runtime renderer in this PR.


## Vector main-text alternative (schema 3)

Maintainer chose Rodin ProN B outlines for main text. Requires the separately supplied licensed font file, not stored here. Install requirements-outline.txt in addition to the original extractor dependencies.

```sh
python -m pip install -r tools/font_bake/requirements-outline.txt
python tools/font_bake/bake_outline.py --font /local/FOT-RodinProN-B.otf --metrics local/font-source/sega.bin --out local/rodin-sdf
python tools/font_bake/test_outline.py --font /local/FOT-RodinProN-B.otf --metrics local/font-source/sega.bin --atlas local/rodin-sdf
```

Uses vector segments and resolved nonzero fill boundaries, not rasterized masks. 8167 nonblank Rodin glyphs, four blank, 141 native fallbacks, 26 pages at default profile. Runtime must interpret the padded plane rectangle relative to the original glyph origin and retain native layout metrics. Schema 2 bitmap output is retained for native-only symbols if required. No font payloads or atlases in Git; verify licensing before distributing generated images. See FONT.md for fit decisions and acceptance limitations.

## Native-calibrated Rodin placement

Use the real extracted bitmaps to calibrate one font scale/origin/baseline, retaining native advances and explicitly verified Rodin glyph variants rather than per-glyph compression. The old invocation without --bitmaps retains the earlier fit for comparison. See [alignment audit](../../evidence/sdf-rodin-alignment.md).

```sh
python tools/font_bake/calibrate_alignment.py /local/FOT-RodinProN-B.otf local/font-source/sega.bin local/font-source/segafon.bin
python tools/font_bake/bake_outline.py --font /local/FOT-RodinProN-B.otf --metrics local/font-source/sega.bin --bitmaps local/font-source/segafon.bin --out local/rodin-sdf-calibrated
```

Schema 3 retains the existing fixed native plane (em_native_px=16 describes the nominal source coordinate frame); alignment metadata records the actual fitted scale. The PSUSDF3 binary contract is unchanged.

The native-calibrated profile selects six explicit outline variants from the pinned font (not alternate runtime codepoints). Optional contour audit: install CairoSVG locally and run `python tools/font_bake/audit_rodin_variants.py FONT METRICS BITMAPS`. See [variant evidence](../../evidence/sdf-rodin-variants.md). No changes to native identity, advance or runtime pack layout.
