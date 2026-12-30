# Small-radar audit (offline AOTI)

All addresses refer to the existing offline executable profile. The reference geometry below is recovered from the recorded v0.17 4K mask/frame draws and the executable's 720p preset, not a matched native 720p radar capture.

| Role | Address | Finding |
|---|---|---|
| Frame update | 59E190 (vtable slot 8BB908) | CSD update plus mask opening x/y/width/height stored at +AC..+B8 and duplicated at +38..+44 |
| Frame CSD | 493707 / update return 59E1FE | 128x128 frame in the captured 4K run |
| Compass CSD | 493707 / update return 59DA58 | Shares the same anchored coordinate space |
| Small-map camera setup | 5D4B00 | Uses mode-indexed position/scale; mode load at 5D4B09 |
| Temporary depth clear | 5D52C0 | SetViewport at 5D540B; clears depth, restores full viewport at 5D543E |
| Map marker clipping | 5D2CB0 | Reads frame opening fields |
| Marker projection | 5D5450 | Uses frame center; raw direction submission 5D59C7 is not independently scaled |
| Mask | 5D6100 | Four outer rectangles leave the opening defined by the frame fields |
| Large-map camera | 5D4A80 | Not directly patched; switching modes needs live verification |

Recorded 3840x2160 mode 23, safe area active: frame edges (3424,162)-(3552,290); opening (3426,164)-(3550,288). Reconstructing the 720p safe-area-relative coordinates gives frame (1056,54)-(1184,182) and opening (1058,56)-(1182,180). Intended 4K frame (3168,162)-(3552,546), opening (3174,168)-(3546,540), center (3360,354), depth-clear viewport x/y/w/h=(3171,165,381,381). Native mode 28 camera table contains normalized position (.75,-.6722222) and scale (.5,.6666667); center on 1280x720 is (1120,118). The small-map camera mode override does not change the global display mode.

The fix assumes ordinary widescreen mode 23..28 and valid small-map state. The camera selector is independent of the frame guard; if the frame's runtime state fails that guard, a mismatch is possible. The base rectangle may persist across mode changes until the original update runs again. The full map, zoom/rotation, marker rendering and masking require live validation. No claim of native visual equivalence or general aspect-ratio support.
