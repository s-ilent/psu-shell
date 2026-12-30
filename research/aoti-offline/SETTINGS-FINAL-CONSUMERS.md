# Remaining exposed settings: colour depth, word wrap and player clipping

#44 native settings research. Pinned AOTI offline PE only. All VAs refer to the original image. The result is a bounded static investigation, not proof of absence of indirect consumers. No native patches, new settings, or Windows runtime tests.

## Colour mode: actual format selection is independent of the known config bit

COLOR_MODE defaults to 1, normalized to 0 or 0x10 at 0x75926A. The only three absolute literal occurrences of 0xA6B0F0 in file-backed .text are operand bytes 0x758A9E/0x75926B/0x759277, all reader/normalizer. No downstream getter-relative use established.

The observed graphics initialization is more specific than a general adapter format scan:

- 0x75E080 constructs startup record 0xA6C7E0; +0x18 (0xA6C7F8) is explicitly set to 1 at 0x75E0CE. 0x75E1E5 passes record to 0x7610E0, then 0x75E920 -> 0x75F0F0 at 0x75E749. In the actual format setup 0x75F1E2 calls the shared config getter; 0x75F1ED copies WINDOW_MODE +0x634 to 0xA6C7F8, replacing the initial value. The windowed branch 0x75F1FC tests record +0x18 bit 0, not COLOR_MODE. No combined color-bit OR observed here.
- 0x75F1C9 calls 0x75F740 with three stack output pointers: local format at EBP-4, backbuffer format at EBP-0xC and depth format at 0xA6BEE8. Plain RET, caller cleanup. Candidate adapter enumeration uses formats 0x16/0x18/0x17 (X8R8G8B8, X1R5G5B5, R5G6B5). GetAdapterModeCount at 0x75F7D5, EnumAdapterModes at 0x75F819. **Enumeration filters for 640x480** at 0x75F81C/25, irrespective of selected presentation dimensions. It collects up to 16 unique reported formats. This is a format compatibility probe, not the final resolution selector.
- If at least one format was collected, the subsequent CheckDeviceType (0x75F9D3) and CheckDeviceFormat (0x75FA44) loops use device type table first entry 1 (HAL) and depth candidates 71/75/77/80/73 (D32/D24S8/D24X8/D16/D15S1). The first successful pair writes the three outputs at 0x75FA54/5F/6A. There are early exits without a successful pair; do not claim all output locals are initialized in those paths. The four-DWORD table at 0x859E14 is not a colour mode selector.
- Windowed setup uses desktop BITSPIXEL at 0x75F258 and branch 0x75F275. For desktop 16 bits, selected A8R8G8B8/X8R8G8B8 leads to conditional X1R5G5B5/R5G6B5 conversion; for desktop 32 bits, selected 16-bit formats lead to conditional 32-bit conversion. Helper 0x75FBA0 is called before the replacement assignments. Otherwise the original selected format is retained, or UNKNOWN for an unsupported desktop depth or failed conversion where the initially zero field remains. Fullscreen 0x75F3B2 copies the backbuffer format selected by the earlier probe. Neither observed path consumes +0x638.
- The final physical width/height come from 0xA6C750/54, separately from the 640x480 format probe. Retain Track E/C's distinction between probe, actual device and override behavior.

Thus original utility labels do not yet establish a working 16/32-bit toggle in this supplied executable. Do not silently change native values or claim the toggle is dead. Runtime D2 acceptance must compare final CreateDevice parameters and actual surface format for both values, holding display mode and presentation overrides constant.

## WORDWRAP: eliminate a false positive

A plausible lead was 0x5758E3/0x5758E9, where fields +0x644 and +0x640 are passed to a text helper. Those are **not** the native configuration fields of the same offsets.

Global 0xD5D880 is published at 0x4C0682 by constructor 0x4C0580, which installs primary vtable 0x8AF7E8. RTTI identifies TTextInput (COL 0x914424). Allocator at 0x4C26D6..0x4C26FB allocates 0x8A8 bytes. Constructor calls 0x4C11D0 at 0x4C061E; that initializes +0x640 = 640 and +0x644 = 2 at 0x4C120B/15. Destructor clears the global at 0x4C0715. These are object-local text limits, not boolean flags.

0x5758D0 reads that owner; for null it supplies first argument 0 and second -1, otherwise reads the two object fields. It passes EAX = text and two stack arguments (line limit, width limit) to 0x4BFFA0 at 0x5758F3, caller removes eight bytes. The helper returns a character count or -1 for nonpositive first argument, scans WORDs, handles newline and 0xF600..0xF8FF control codes, uses glyph-width helper 0x4BA410, accumulates widths plus 2, and terminates the string when the line limit is reached. This is a text truncation/line-fit mechanism with its own limits, not evidence of the WORDWRAP option. Actual visual line-breaking and all other dialogue/chat paths remain Track A territory.

The six absolute references to 0xA6B0F8 remain confined to reader/normalizer. No getter-relative consumer established. Preserve WORDWRAP and compare identical long text at runtime rather than adding a guessed patch.

## Player distance: independent native LOD classification

CLIPPING_PLAYER config +0x6BC is normalized to 0..2, copied to runtime +0x24 at 0x5CB6D5..0x5CB6F7. The runtime address 0x9A3B10 has zero raw absolute occurrences in .text; the config destination has six, all reader/normalizer. Indirect loads may exist. Do not infer the setting controls the following independent mechanism.

TPlayerLODCtrl (primary vtable 0x8B2338) candidate wrapper 0x4F2F10 receives ESI owner, EBX pointer to candidate position, EDI priority, one stack ID, returns AL, RET 4. 0x4F2F22 calls vector subtraction 0x779C70 (three stack pointers, plain RET) to subtract owner+0x20 reference position, then 0x4F2F2E calls 0x779AC0 (ECX vector, x87 ST0 result, plain RET), which computes squared length, not square root. At 0x4F2E62 the local-player object virtual +0x44 receives a pointer to owner+0x20 when its gating conditions hold; the exact virtual implementation was not traced in this batch. Do not equate every reference vector with the camera position.

Four initializer routines write exact squared-distance constants:

| Global | Init function | Squared units | Linear equivalent |
|---|---|---:|---:|
| 0xD619E8 | 0x84EAF0 | 10000 | 100 |
| 0xD619EC | 0x84EB00 | 160000 | 400 |
| 0xD619F0 | 0x84EB10 | 360000 | 600 |
| 0xD619F4 | 0x84EB20 | 1000000 | 1000 |

Each has one literal write and one literal compare in file-backed .text. Priority other than 4 inserts category 0 directly at 0x4F2F47. For priority 4, distance squared <=10000 inserts category 0 without direction check. Beyond that, 0x4F2F86 subtracts owner+0x2C and normalizes via 0x779BA0, then 0x4F2FB9 computes dot with owner+0x38 (0x779AA0, ECX first vector, stack second, ST0 result, RET 4). Dot <= owner+0x44 returns without insertion. Remaining squared-distance comparisons select category 0 through 400 units, 1 through 600, 2 through 1000, or 3 beyond (assuming finite vectors/thresholds and no other modifications). 0x4F3030 admits only categories 0..2, so category 3 is rejected at 0x4F3043/46 without adding a record. This is a candidate-bank selection boundary, not a guarantee of final visibility: list limits, record priority, bank swap, other render culling and resource availability still apply. Caller 0x52A17B inserts, then 0x52A189 queries previous category and translates via table 0x8B2364 into character byte +0x217. See PLAYER-CAPACITY.md for bank layout and budgets.

This establishes a concrete independent distance-selection path with a near exemption, direction gate and finite tiers. It does NOT establish a connection to CLIPPING_PLAYER. Keep that key outside the existing scene/object/enemy multiplier. Track C can evaluate whether these constants merit a separate bounded extension, with actual gameplay and allocation telemetry; #44 does not install it.

## Static phase disposition

All three settings retain their existing exposed values and conservative restart policy; the ledger now records positive boundaries and specific unresolved links. Hidden settings remain preserved. No new UI text or patches. The remaining questions should be carried into the existing D2/G5 acceptance cases rather than treating a negative literal search as proof of no effect. The other tracks own rendering and text behavior. #44 can proceed to consolidating acceptance and checking current editor parity; do not hold integration for exhaustive reverse engineering of all possible aliases.

Reproduce with `python3 research/aoti-offline/verify_settings_final_consumers.py /path/to/reference.zip`. Local PASS: 23 instruction span digests, 19 direct call edges, two RTTI identities, format table, four squared-distance initializers and eight literal scans. Exact verifier blob 623e3dc898c7a823a37d6ab86a307e9d8c409377. Static receipts pin code/data; prose inference and runtime effect remain distinct.
