# Early native-control UI reference: 720p versus 4K

Archive recovery pass 10, 2026-12-16. Source: owner-supplied PSU-Codex-handoff.zip, member evidence/logs/v0.6-three-way-reference.txt (96,307 bytes; 660 decoded lines; SHA256 d08d2cfad1c92b1ae76c685d6557ade2238eb313fa18684d23ebf90cc9ab0971). Reparsed locally. Compare [historical v0.32 owner evidence](archive-ui-runtime-owners.md), [native aspect research](../../research/aoti-offline/ASPECT.md), [native CSD coordinates](../../research/aoti-offline/CSD-CAST-COORDINATES.md), and [UI paths](../../research/aoti-offline/UI.md). The early archive provides an independent reference for native behavior preceding the newer adapter. It does not supersede later decoded semantics.

## Three captured profiles

| Observations | Anchor-vertices at 4K | Native-control at 4K | Native-control at 720p |
|---|---:|---:|---:|
| Requested mode | 23 | 23 | 28 |
| Effective mode | 28 | 23 | 28 |
| Raster | 3840x2160 | 3840x2160 | 1280x720 |
| Lines | 212 | 216 | 232 |
| CSD canvas records | 27 | 30 | 32 |
| CSD vertex records | 68 | 80 | 84 |
| Scaled CSD records | 44 | 0 | 0 |
| Project draw records | 14 | 14 | 15 |
| Matched project records | 13 | 14 | 15 |
| Raw vertex records | 48 | 45 | 48 |
| UI offset records | 5 | 5 | 9 |

All headers identify v0.6, 318 instrumented call sites. Native-control denotes the historical diagnostic profile with no recorded CSD scaling; not an entirely uninstrumented executable. Runs have different requested/effective mode numbers and are not identical timed scene replays. Use them as observed coordinate-domain reference, not a controlled isolation of every resolution-dependent effect.

In all three runs, precisely 11 canvas records use flags 0x18. Their requested dimensions equal the physical raster. The anchor-vertices profile overrides all 11 to 1280x720; both native-control runs preserve the requests. Every other canvas record in the three runs is 640x480 in both request and effective fields. All five 4K UI offset observations in each profile decode to approximately (239.99994,125.99997); all nine 720p offset observations decode to approximately (48,18). This supports the existing safe-area findings; these are observed helper values, not a prescription to apply them to all geometry.

## Native-control comparison

For each pair of runs, group CSD vertex records by (site, update_return, flags, format, count), and raw records by (site, format, count). Compare records in ordinal order within each common group. All arithmetic decodes the original IEEE float32 bounds; comparisons below use absolute tolerance 0.001 pixel. This is an approximate sample association, not a proven matching primitive identity or draw order across runs.

- CSD: 27 common groups containing 80 paired observations. One additional group at 720p only (00581F65 / 00581F09, flags 80000004, format 2, count 4; four samples). For all 40 paired records with flags 0x18, every bound coordinate and extent at 4K is 3x the 720p value. For the other 40 records, 37 preserve both width and height, four preserve all four coordinates, and none scales by 3x in both extent dimensions. Three extent differences are listed below. Mixed geometry domains exist even without the adapter.
- Raw vertices: 15 common groups containing 45 pairs, plus three 720p-only records at 0059AF06 (format 2, count 4). 38/45 preserve both extents; three fullscreen records at 005D209C (format 1, count 4) have bounds (0,0,3840,2160) versus (0,0,1280,720), exactly 3x. The remaining four extent differences occur in later triangle observations at 005840DF and 005841B2. Zero-sized bounds can satisfy both equal-size and triple-size comparisons; do not treat those degenerate cases as proof of scaling.

Representative paired bounds (x0,y0,x1,y1; rounded to 0.001 pixels):

| Site / update | Flags | 4K | 720p |
|---|---|---|---|
| 005737B0 / 005736B6, format 1 | 0 | 1785.5,1065,2034.5,1095 | 505.5,345,754.5,375 |
| 0056C5E4 / 0056C464, format 2 | 00100004 | 3473,1932,3524,1958 | 1105,600,1156,626 |
| 00590AF5 / 0059083B, format 2 | 80000004 | 288,162,318,192 | 96,54,126,84 |
| 0064DD20 / 00493BFA, format 1 | 80000014 | 190.5,84,290.5,84 | 190.5,84,290.5,84 |
| 00649781 / 00649701, format 2 | 18 | 0,0,1920,1536 | 0,0,640,512 |
| 006497B0 / 00649714, format 2 | 18 | 1152,1593,2688,1737 | 384,531,896,579 |
| 0064A65A / 0064A62A, format 2 | 18 | 0,0,3840,2160 | 0,0,1280,720 |
| 005D1738 / 005D1719, format 1 | 18 | 0,0,3838.5,2160 | 0,0,1279.5,720 |

The three non-0x18 extent differences:
- 005737B0 / 00573705, flags 0 format 1, first sample: 468x48 versus 460x48.
- 005737B0 / 00573736, flags 0 format 1, first sample: 43x48 versus 309x48.
- 00574F79 / 00574F13, flags 0 format 2, second sample: 11x18 versus 277x18.

All three retain vertical extent. The captures do not prove whether widths differ due to text, scene state, layout or a different sampled primitive. Do not fit a global scale model to them.

Font reference: first three format-2 glyph bounds at 004B75E5 are identical in extent across native-control resolutions, with widths 13,11,11 and height 17 pixels. Their positions differ by exactly +1280,+720 from 720p to 4K. The three corresponding 004B73DA samples have the same extents and same cross-resolution translation. Each 004B73DA bound is offset +11,+1 relative to its corresponding 004B75E5 bound within both captures. This demonstrates fixed-pixel geometry at these two observed sites; it does not identify the content or purpose of each pass. Current FONT.md and CSD-CAST-COORDINATES.md contain stronger producer-level evidence.

## Deduplication and recovered settings reference

The separately supplied Pasted text(20261210-215602).txt (1,462,733 bytes, SHA256 13c67c1f1993108eb1449e9838827c9d51fd24ca0422e4de452e44d0fb39d14d) matches all 9,169 lines of graphics0826.zip's psu-graphics-capture-2.log after line-ending normalization. It is not a third graphics capture. See [early renderer capture](archive-early-renderer-capture.md).

The old handoff contains settings/settings.tsv (46,980 bytes; SHA256 2e92531c940dc89853ec086aac0ab212c2ef42614937d4cddd68f808b24f8d68; Git blob e7cb17c87a7ad74befff2feb76fc5f9a63d62daf). The blob is identical to main 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54's settings/settings.tsv. The standalone Library copy could not previously be exported, but this handoff establishes a usable identical archived copy. The 74 rows comprise 5 Display, 15 Graphics, 4 Audio, 3 General, 30 Keyboard, 17 Gamepad. Existing SETTINGS-CENSUS.md expands this to 95 known native keys and OPTIONS/OPTION-UTILITY research distinguishes presets from missing defaults. No duplicate TSV imported; no obsolete setting help text promoted over later verified behavior.

The earlier v0.8.txt capture and v0.8 prefix of v0.8-v0.9-latest.txt were identified as overlapping candidates by header and record counts; no aggregate independent sample count assigned. Raw logs and original assets remain outside Git. No new execution, build, visual acceptance, or runtime change claimed.
