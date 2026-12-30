# Player clipping direction and native AA across three builds

Refs #44/#82. Extends [remaining settings](../aoti-offline/SETTINGS-FINAL-CONSUMERS.md) and [player capacity](../aoti-offline/PLAYER-CAPACITY.md). Three pinned distinct game executables; online-named aliases remain byte-identical. All addresses are preferred-image VAs. Static research; no new hooks, settings, game files or runtime execution.

## Player selection is distance plus direction

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| TPlayerLODCtrl classifier | 4F2F10 | 4F2B30 | 4FD490 |
| Refresh | 4F2CB0 | 4F28D0 | 4FD230 |
| Threshold DWORD array | D619E8 | B67C00 | BA1648 |
| First initializer | 84EAF0 | 83B3D0 | 868710 |
| Category insertion | 4F3030 | 4F2C50 | 4FD5B0 |
| Direct classifier caller | 52A17B | 52A5D8 | 535C18 |
| Angle helper | 71ACC0 | 716FF0 | 7449E0 |

The classifier's 287-byte bodies are pinned independently. ESI owner, EBX candidate position, EDI priority, one stack ID, RET 4. Compute distance squared from owner+20h. Priority !=4 inserts category 0 directly; priority 4 tests the fixed distance array. Each of the four DWORDs has exactly two raw code operands, one FCOMP, one initializer. Squared floats 10000, 160000, 360000, 1000000 map to linear world units 100, 400, 600, 1000. At <=100 insert category 0 without the direction test. Beyond that, dot(normalize(candidate-owner+2Ch), owner+38h) must exceed owner+44h for insertion. The three distance boundaries are inclusive: <=400 category 0, <=600 category 1, <=1000 category 2, otherwise category 3 which the insertion routine rejects. Direction rejection returns AL=1 without insertion; do not confuse successful return with candidate admission. Degenerate vector and non-finite input behavior is not characterized.

All three insertion prologues are byte-identical for 64 bytes: category 0..2, bank index at +48h, bank stride 810h, record bank starts +50h, list head offsets 7D4h/7E8h, compare count with 100. This corroborates the same stock structural boundary; does not establish identical full resource namespace or all dynamic allocation code across builds. No change to existing expanded-list prototype or its limits.

## New: camera-dependent direction cone

The constructor initializes +44h to 0.71f (0x3F35C28F). The refresh function replaces that value. Offline 4F2CB0 selects the active record using global D5CF5C and array D50F30, index 0..9. When the record and its +4 pointer are present, it reads the DWORD at inner+ECh; otherwise fallback angle 0x1FFF. The analogous bodies in the other builds have the same input and field offsets. At 4F2D01 the position helper 489200 -> 4887A0 copies three components from inner+FCh when available; 4F2D1F -> 4886E0 reads direction at inner+D0h, otherwise uses fallback D50F64..6C. Position helper uses a zero fallback. Direction is normalized by 779BA0 at 4F2D6E and stored at owner+38h. The distance reference at owner+20h is separate: later in refresh the local-player object virtual +44h can write it at 4F2E62. Do not equate that reference with the cone origin.

The angle helper at 71ACC0 adds 0x4000 then jumps to 71AC60. The latter selects a quadrant using bits 14..15, a 10-bit quarter-wave table index, and interpolates between entries using low four bits. Identical 1025 float table in all three builds (0, .382683, .707107, .923880, 1 at indices 0/256/512/768/1024). This is cosine of a 16-bit-turn angle, with fallback 0x1FFF approximately 45 degrees. It returns ST0, caller cleanup. At 4F2D7B threshold +44h receives that cosine. At 4F2D95..4F2DCB, origin +2Ch receives copied position plus normalized direction times -12.5*(1+cosine), via 779AF0 vector scale and 779A80 vector add. Both constants are identical across builds. Thus the viewing-direction cone is offset backwards; fallback angle means about 21.34 world units backwards along the direction. It is not a plain camera-origin frustum test, nor is the 100-unit exemption a sphere about that shifted origin. The actual camera angle can vary; no claim that every game camera uses 45 degrees or that this is necessarily its render FOV.

Increasing only distance thresholds will not remove the direction gate or expand the selection/resource capacity. A real player-distance enhancement must preserve priority, near exemption, camera-relative selection and bounded allocation. No absolute runtime +24h operand in any of the three first code sections; CLIPPING_PLAYER is still parsed/copied with no identified connection. Do not reuse the existing scene/object/enemy multiplier blindly.

PSUC has a second 10000.0 initializer at 8686B0, global BA1630, unrelated to the four LOD thresholds. Its two other literal operands at 4FB27A/4FB6B5 assign the value to +88h of TWpnEffectLaserSight (primary table 8CD3AC). It is not a fifth player LOD threshold. These class observations are manually reviewed, not part of the verifier.

## ANTIALIASING: original presentation does not consume it

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Runtime AA DWORD | 9A3B18 | 992FB0 | 9CAA80 |
| Presentation record | A6BEF8 | A504C0 | A888C8 |
| MultiSampleType zero store | 75F403 | 748C33 | 776803 |
| MultiSampleQuality zero store | 75F40D | 748C39 | 776809 |
| Temporary CreateDevice | 75FD07 | 74779B | 77536B |
| Configured CreateDevice | 75FDAB | 747826 | 7753F6 |

Original device setup zeroes the 0x38-byte D3DPRESENT_PARAMETERS and explicitly sets +10h/+14h to zero. Offline writes immediate zero; the other builds use ESI, zeroed at entry and restored to zero at the windowed-path join. The fields are D3DMULTISAMPLE_NONE and quality zero. Each field has exactly one raw absolute operand, the explicit store. Both native CreateDevice calls receive the same presentation pointer; the first temporary device is released, VSync is configured, and a second device is requested. This is the original requested startup state, not a runtime capture of every offscreen target or reset. The config AA key is clamped and copied, but its runtime +2Ch has no direct absolute operand in any build. No other AA method is inferred.

Both supplied launcher binaries option.exe and online.exe contain no NUL-terminated ASCII ANTIALIASING, SHADOW_OBJ or SHADOW_TARGET key strings. This is limited evidence about the supplied launchers, not proof of all possible runtime writers. Do not expose legacy AA or map its numeric values to our MSAA; Track C's existing MSAA implementation is independent.

## Verification

Run python3 research/compatibility/verify_player_clipping_aa.py /path/to/reference.zip /path/to/PSUC.exe.

Local PASS: three executable hashes plus duplicate alias, two launcher hashes and six absent key literals, 12 pinned code spans, 12 threshold initializer/comparison pairs and their 24 raw references, three 64-byte insertion prologues, three constructor defaults, three cosine helpers and tables, three refresh-to-cosine edges, six direction-origin constants, six AA store/operand checks and six CreateDevice call instructions. Exact executed script blob 7e9f08c92aca6beaf131a664ef439a3125688f50. Wider manual semantic interpretations are not all individually asserted. Raw scans are bounded and do not exclude pointer-relative access. No UI, schema, INI, plugin, asset or Windows test changes. Share with C and I; no new controls without maintainer decision.

## Settings closure checklist item 1: CLIPPING_PLAYER

The goal is to establish whether the original INI setting controls player visibility, not to reverse-engineer the player renderer further. Reopened the three supplied executables and checked the actual normalization instructions: offline 5CB6D5..5CB6F7, earlier online 5CC175..5CC197, PSUC 5DE3C5..5DE3E7. Each reads config+6BCh and writes the normalized tier 0/1/2 to runtime+24h. The corresponding field addresses are 9A3B10, 992FA8, 9CAA78.

New bounded scan: every file-backed PE section, not merely the first code section, was searched for every little-endian DWORD address in the runtime record's first 30h bytes (unaligned occurrences included). Totals are 69/69/77 address occurrences; all are in the first code section, and none addresses runtime+24h or any byte +25h..+27h. There are 18 base-address occurrences in each build. Immediate boundary inspection identifies 13 calls to the rate helper (46D910/476B10/479740), one initializer (5CB560/5CC000/5DE250), one effect scalar helper (49AF50/49AED0/49DEE0), one motion predicate (4F52B0/4F4F20/4FF800), and two direct byte-zero accesses. The three rate helpers each read only +10h and return integer FPS; the scalar and motion predicate have the independently established narrower field accesses. The previous offline 89-getter census and three-profile fixed classifier threshold receipts remain applicable. This does not constitute exhaustive interprocedural alias analysis or exclude runtime-computed pointers.

Disposition: bounded negative consumer result, not proof of universal inertness. No evidence that changing CLIPPING_PLAYER changes the fixed player classifier's distance thresholds in any supplied build. Keep stored values/default and roundtrip compatibility; do not advertise a verified draw-distance effect, and do not redirect this legacy setting to a new threshold patch without explicit implementation approval. If maintaining an exposed legacy field, annotate its effect as unverified. No further investigation of unrelated model capacity or cone geometry is required for this setting. No live game test or runtime changes. Close checklist item 1 with this evidence and proceed to SHADOW_LEVEL. 
