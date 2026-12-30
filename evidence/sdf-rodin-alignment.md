# Rodin native ink alignment audit

Actual attached de_font.nbl extracted locally, all three member SHA-256s match FONT.md. The supplied Rodin OTF matches the original vector bake fingerprint. Run `python tools/font_bake/calibrate_alignment.py /local/FOT-RodinProN-B.otf /local/font-source/sega.bin /local/font-source/segafon.bin`. No source assets or derived glyph bitmaps are committed.

Compare exact fontTools outline bounds to native bitmap ink boxes at alpha >=170 (the two-bit level above 0.5), after native rounded upload-width cropping. Pixel-square bounds are a quantized contour proxy, not measured edge distances or proof of visual equivalence. Fit one isotropic scale, x origin and baseline with soft-L1 IRLS on full-width records except native row indices divisible by five. 6289 train; 1630 held-out from all comparable widths. 8312 total, 141 unmapped, 4 blank, 23 without >=170 native ink, 8144 comparable. The 23 receive common placement but do not enter calibration. Native advances, row IDs, clipping and runtime PSUSDF3 plane remain unchanged. Previous bake compressed 106 glyph advances independently. New scale 15.5977422 native px/em, origin +0.2017963, baseline 13.8332636. Two explicit exceptions for native narrow percent and raised tilde; preserve other overhangs. No automatic per-glyph squeeze. Common profile selected by --bitmaps using pinned inputs; old invocation reproduces legacy geometry.

| Group | N | Old edge MAE | Common fit | Calibrated |
|---|---:|---:|---:|---:|
| All | 8144 | .401832 | .149843 | .149087 |
| Held out | 1630 | .401309 | .150846 | .149621 |
| ASCII | 94 | .519961 | .399916 | .334435 |
| Kana | 182 | .482857 | .329135 | .329135 |
| CJK | 6722 | .346279 | .072333 | .072333 |
| Narrow | 281 | .558442 | .429896 | .407991 |

All 8144 measured transformed bounds fit the existing padded plane with full range; 117 have at least one edge error >2 native pixels and remain review candidates. At alpha >=85 (faint fringe), old MAE .696941 vs new .823158; don't claim improved coverage or optical identity from the half-coverage metric. Percent/tilde exceptions use native boxes directly and are not independent held-out validation. The held-out common fit is the meaningful generalization check.

Actual local audit completed; exact audit source and inputs are reproducible. The --bitmaps path retains the existing per-tile boundary/range and zero-border checks. Full new SDF rebake, pack verification and Windows spacing/clipping tests pending. New alignment is an opt-in calibrated bake, not a silent change to installed assets. Source font and extracted bitmaps remain local.

Follow-up local validation: synthetic decoder, affine recovery, percent exception and preserved ordinary/fraction slash geometry checks passed. All 8167 visible exact transformed outline bounds, including the 23 faint native-reference exclusions, passed the padded plane geometry check; minimum contour-to-plane edge 3.5024275 native pixels vs required range 2. The tested audit source matches Git blob dc9178391f195e62ab41cd98c50d1e2bcc42b6e9. Full new bake and GPU acceptance are still separate gates.
