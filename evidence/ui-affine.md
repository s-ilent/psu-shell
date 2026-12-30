# Explicit UI affine transform

Refs #1, #42/#45, #50. Based on main efaa899. This is a math primitive and behavior-preserving scalar refactor, not arbitrary-aspect admission. The existing owner classification, resolution gates, patches and legacy 100% paths remain untouched. Reconcile the display_domain.h include from #42/#45 when integrating.

## Coordinate contract

For explicit source anchor A, destination anchor B and positive uniform scale s, map p to B+(p-A)*s; invert with A+(p-B)/s. Extents (including clip extents) multiply by s, without translation. A physical world projection uses A=B; a logical canvas may have distinct A and B. A clip origin is a point and uses the same transform as its owner; this does not authorize a global scissor or pointer transform. A hit test must use the exact transform of the corresponding draw, with matching owner, resolution and scale lifetime.

Candidate fit scale is min(W/1280,H/720)*ScalePercent/100. This preserves shape at both wide and narrow aspects, without expanding the reference canvas beyond the shorter fitted axis. It is a policy choice pending native integration, not an assertion that all owners fit this way. The candidate constructor rejects dimensions outside 1280x720..7680x4320 independently, percentages outside 50..100, non-finite or excessive anchors and null output. It accepts offscreen finite anchors and publishes both axes only after validation.

The legacy scalar transform recovers a fixed point via d*extent/(extent-reference). This is singular at a reference-sized axis and cannot distinguish arbitrary source/destination anchors. The legacy live-scale step now uses the same explicit forward/inverse primitive, with its existing anchor recovery and operation order retained. New owner-specific mappings should supply explicit anchors instead of extrapolating that recovery. No new candidate constructor is called by a game hook yet.

## Validation

Run python test_ui_affine.py. Independently compiled and run with GCC -O2 and Clang -O2 ASan/UBSan, each with -Wall -Wextra -Werror: 539785 arithmetic and bitwise parity checks, plus 12 rejected constructors and unchanged output. Fourteen rasters, 51 scale values, seven anchor fractions including off-screen, seven offsets, physical and logical source domains. Explicit tests include 720p, rounded 1366x768, 3440x1440, 5120x1440, 1920x1200, 1280x960 and reference-sized axes. Legacy comparison tests include unadmitted rasters only as arithmetic checks. A freestanding probe of the scalar paths compiled to i386 Windows COFF using clang --target=i686-pc-windows-msvc. No full DLL cross-build, native execution or combined mapped installer test in this isolated batch.

## Remaining

Migrate known owner families (physical projection, corner safe area, centered windows and fixed virtual canvas) and their geometry, glyph, icon and clip sinks together. Preserve the exact admitted-mode operation sequence, derive radar projection and clear/mask from the same owner mapping, and exercise input inverse transforms only for proven hit-test consumers. Do not broaden settings or native mode selection until those integrations pass. No extra INI, patch claims, font assets or test package.
