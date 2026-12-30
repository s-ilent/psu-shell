# Native display-mode consumers beyond radar

AOTI offline, original PE SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Static native evidence, not Windows gameplay. All addresses are preferred-image VAs. Complements Track A #42/#45 aspect and radar research. The global 0x93FE90 is not a radar-only index.

On eligible physical rasters, the current radar guard accepts native modes 23–28 and uses mode 28 as its scoped reference preset. The global display mode remains native. See the [display contract](../../FRAMEWORK.md#resolution-slot-versus-feature-eligibility).

## Direct operand census

Searching the full raw .text span for the little-endian address finds exactly seven occurrences, each decoded as a MOV absolute operand:

| Instruction | Native purpose |
|---|---|
| 49F8C3 | Camera-projected rendering size table, function 49F610 |
| 4A11D0 | Global getter, EAX result, plain RET |
| 58C25D | TBroadCast constructor mode-dependent vertical capacity |
| 5D4A83 | Radar preset setter |
| 5D4B09 | Radar preset setter |
| 5D52D9 | Radar draw position/mask data |
| 75B4B6 | Global setter |

This is a direct-address census, not proof that there are no computed-pointer or indirect consumers.

## Camera-projected rendering path

49F5F0 wraps 49F610 via call 49F5FE, pushing five arguments and cleaning 20 bytes. 49F610 receives the selected camera view (49F65C -> 489040) and projection-related output (49F6E5 -> 4894A0). The path accesses a draw resource at global D5332C, object +2A80, and record array EBX. At 49F8C0..49F8EA it loads record +8/+C/+10 and multiplies two extents by floats from 8AD744/8AD748 indexed by 8*mode. The exact effect name and caller semantics are not yet established.

| Mode | X | Y |
|---|---:|---:|
| 23 | 1 | 1 |
| 24 | 1.25 | 1.25 |
| 25 | 1.6 | 1.6 |
| 26 | 2 | 2 |
| 27 | 2 | 2.1333334 |
| 28 | 2 | 1.5 |

The table follows the ratios of native raster dimensions to 640x480. Do not substitute uniform UI scale for this camera-projected path without identifying its callers and physical projection semantics. Mode 28 is not a generally valid size table entry for an arbitrary raster.

## TBroadCast vertical capacity and clipping

Constructor 58C130 takes a stack object argument, calls base initializer 563BB0 at 58C153 with ID 0x39, writes vtable 8B9B9C at 58C15E (MSVC RTTI .?AVTBroadCast@@, locator 919F5C, type descriptor 9AB6F0). It initializes two banks of 32 records (object +98 and +F18, stride 74 hex), each with a word at +0 and position floats at +60/+64, other initialized words +68/+6C/+70. It publishes object pointer at D5E81C.

58C25D..58C27B computes mode-23; only indices 0..4 store a float into global 96D6F4. Values for modes 23..27 are 6, 9, 14, 16, 16. Mode 28 does **not** write the global. Its PE initial value is 6, not a sixth table entry. Thus the current value can depend on prior initialization; a global mode change does not itself update it.

58BF80 accepts EDX=owner, two stack arguments (index 0..31, copied record data), RET 8. It places the secondary record at owner+F18+index*74h, writes X from owner+38 and Y = owner+3C + 18*(index-capacity). Calls from 58C0D1, 58C118 and script path 5E599C are verified. The renderer at 58C990 takes EAX=record and one stack position argument, RET 4. It uses the same capacity and 18-pixel row pitch to reject out-of-range records at 58C999..58C9E4 and calculate a clipping extent at 58CA74..58CA93; calls 5672A0 at 58CACB. Vtable slot +8 points to 58C920. Do not infer full vtable length or exact broadcast message types from this evidence.

This is a native layout/clip relationship independent of radar. Any change to broadcast row count must preserve placement and clipping together, and remain bounded by the 32-record banks. The user has not requested a different message capacity, so preserve native behavior until separately validated.

## Indirect mode consumers

4A11D0 has two decoded direct calls: 75B493 and 761C9F.
- 75B490 returns AL=(mode==22). Callers 46D926 and 5ED734 use that predicate to select 25 versus 30 in one timing preset branch; all offline modes 23..28 give 30. 5ED761 stores selected integer to 9A3830 and 5ED766 stores float to 9A382C. Do not change the mode globally to make a UI path work.
- 761C80 uses the mode to select a float (50, 60 or default 59.94 approximately), initializes a 32-byte descriptor, calls 80AEC0 at 761D0E and sets one-shot byte A6C854. Modes 23..28 take the default branch. The wrapper 761270 is called at 4778C2/4778D9. Exact descriptor semantics and external subsystem are not claimed.

## Implications for arbitrary aspect

Maintain physical scene/presentation dimensions. Do not globally force mode 28 or virtualize the dimension getter. Derive square radar projection from physical axes and preserve scoped slot-7 publication (see #45). For ordinary UI, a uniform logical scale needs an explicit anchor and matched inverse rather than independent X/Y magnification; corner safe-area, centre, physical world anchors and fixed virtual-canvas owners must be distinguished. At 2560x1440 and 3440x1440, a height-relative 720p scale gives identical UI extents while independent axis scaling stretches the latter horizontally by 1.34375. Height-relative scaling is a candidate for wide displays, not yet an admitted policy for narrower screens. No new aspect mode, patches, settings or DLL changes in this research batch.

Reproduce with python research/aoti-offline/verify_display_mode_consumers.py /path/to/PsuIlluminusOff.exe. The verifier checks the fingerprint, seven operands, ten instruction spans, fifteen calls, four data receipts and TBroadCast RTTI/slot. Native rendering, input and clipping acceptance remains a Windows gate.
