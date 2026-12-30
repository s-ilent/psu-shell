# Rodin visual alternate selection

Supersedes the two geometry exceptions in the original alignment experiment. Actual pinned font and native bitmap data; explicit verified GSUB mappings or cmap alternate, never change native key, row, width, layout or runtime packing. The calibrated scale 15.5977422 px/em, x origin .2017963, baseline 13.8332636 are unchanged. All six use the same isotropic transform.

Full padded plane area-coverage comparison: render unhinted vector outlines through CairoSVG at 16 samples per native axis, box-average to native pixels on [-4,20]^2, compare against exact 2bpp alpha after native upload width crop (zero padding). Normalized alpha L1 = sum(abs(outline-native))/sum(native alpha), lower better. This is CPU raster comparison, not SDF or GPU output.

| Native key | Selected glyph | Source | Default L1 | Selected L1 | Default / selected IoU50 |
|---|---|---|---:|---:|---:|
| U+0025 | cid00236 | hwid | 1.806 | .763 | .173 / .446 |
| U+007E | cid00095 | cmap U+02DC | 2.973 | .362 | 0 / .636 |
| U+2011 | cid00662 | fwid | 2.027 | .384 | 0 / .500 |
| U+2018 | cid00670 | fwid | 2.459 | .838 | 0 / .417 |
| U+201C | cid00672 | fwid | 2.272 | .629 | 0 / .500 |
| U+223C | cid00665 | fwid (same outline as U+301C) | 1.467 | .296 | .103 / .652 |

Prior artificial percent L1 .962, tilde .482. The new tilde has slightly lower IoU50 (.636 vs .667) than its adjusted predecessor despite better alpha error; not a universal improvement. Fullwidth percent and tilde, native overline remain unchanged. Native U+007E record is distinct from input mapping U+007E -> U+203E. No runtime character substitution.

Scanned 1512 unique mapped alternate pairs across hwid/fwid/pwid/twid/qwid/jp78/jp83/jp90/jp04; 23 improved edge MAE by >=.5 native px. Fourteen box-drawing candidates improve bounds but worsen alpha error, reject. U+2044 halfwidth fraction slash remains >1 normalized alpha L1, preserve until stronger evidence. No automatic corpus-wide GSUB feature or nearest-outline heuristic. Calibrated audit all 8144 comparable rows: MAE .149087 prior geometry exceptions -> .147466 with variants, >2px edge outlier count 117 -> 113; ASCII .334435 -> .337218, so do not claim every metric improves. All 8167 visible outline bounds fit; minimum margin 3.5024275 native px vs required 2. 23 faint-only records excluded from fit but included in bounds. 141 unmatched retain native fallback.

Actual local contour scan and modified calibration audit executed. Reproducible standalone audit source supplied; full bake/pack and Windows runtime remain distinct gates. No source font, bitmap or atlas bytes committed.

The actual resolver accepted all six verified font mappings and rejected six deliberately altered target expectations. Exact locally executed resolver and calibration blobs match Git (79716515 and f040d339). The standalone candidate-audit source reproduces the probe algorithm; not separately executed from the repository. Full calibrated vector bake and runtime pack remain unverified in this turn.


## Calibrated production bake and pack acceptance

Maintainer approved stopping further individual glyph refinement. Local input fingerprints match the pinned OTF and extracted original native members. Ran the exact checked-in calibrated baker (Git blob b29670bcfd69967d6cea8287198295181b4cba9a), calibration (f040d339df90aafecdd27f26c394dd247a27fa9a), resolver (7971651506fd04cda26a641113ac497d8682350f), and existing main pack converter (fda7e2f6817c8f45743d17bb8d963cc6edc284d9). A separate local chunked implementation produced identical manifest and all 26 PNG page bytes, plus a byte-identical PSUSDF3 runtime pack. The final pack contains 8167 tiles, four blank and 141 fallback rows, exact size 102708208 bytes, SHA256 31bab6b31f1c3920aa43f83aee2897168589fc426ebe2e3c5b69ea2deccceaa2. An independent readback checked sorted unique keys, all 8312 native row identities including omitted rows, all 8167 exact tile payloads against the decoded atlas, and 3626148 distinct zero border texels. Minimum contour margin 3.5024275268294236 native pixels, full required range 2. Actual output delivered to maintainer separately as PSU-Rodin-calibrated-font.zip (18439404 bytes, SHA256 4eb13f72422306f4c6abbe378d41a4daeb469ff9ada294372f7db61d6a0063ef); verified archive CRC and pack digest. No font, original bitmap, derived atlas or runtime pack committed. Existing E19+ runtime and SDFFont=1 consume the asset without a new DLL or INI. This closes the offline production bake gate; Windows gameplay, native clipping, small-text appearance and actual device behavior remain runtime acceptance, not blockers for tool-source review. No further glyph fitting proposed without a concrete in-game defect.
