# Native aspect, anchors and resolution modes (AOTI offline)

Original PE SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Static disassembly, not an in-game trace. Addresses are original virtual addresses; analyst labels are descriptive.

## Anchor and safe-area path

- 0x564480: ESI points to output float2; calls 0x753BD0 at 0x56448D and converts the integer dimensions independently; fallback to 0x5644D0 at 0x5644BB; EAX returns output, RET.
- 0x5644D0: EAX output float2, lazy reference globals 0xD6B7E4/0xD6B7E8 = 640/480, initialization bit at 0xD6B7EC; RET.
- 0x564510: ESI output, RET; calls 0x758530 and 0x753BD0, fallback 0x5644D0; immediate float bits 0x3E199998 at 0x564558; 0x779E20 multiplies the vector by approximately 0.15.
- 0x564580: EAX output, RET; lazy reference margin 96/72 in 0xD6B7D8/0xD6B7DC, initialization bit at 0xD6B7E0.
- 0x5645C0: EDI output, EAX returns output, RET. Initially zeros both coordinates; config pointer from 0x758530, tests u32 at +0x644. Nonzero calls the reference and physical margin helpers, subtracts with 0x779E40 and halves with 0x779E20. Each component is approximately 0.075*physical_dimension - reference_margin/2. Thus 1280x720 gives (48,18), 3840x2160 gives (240,126). Zero configuration gives (0,0).
- 0x493C18..0x493CEC: gets reference and physical dimensions, subtracts them, gets safe area, and sets cast position through 0x785BF0. Flag masks 0x100000, 0x800000, 0x10000000, 0x80000000 select right/bottom, left/bottom, right/top and left/top paths respectively. See CSD-CAST-COORDINATES.md.

The existing mod rebase is the **difference** from the 1280x720 safe margin, approximately 0.075*(physical-reference720), not the absolute native safe area. Do not conflate the native 640x480 reference helper with the mod's 720p logical reference.

## Resolution classification

0x477738 calls 0x761150 with a stack output pair, caller cleanup. Classifier 0x477744 uses width and only checks height for width 1280:

| Native raster | Mode |
|---|---:|
| width 640 | 23 |
| width 800 | 24 |
| width 1024 | 25 |
| 1280x960 | 26 |
| 1280x1024 | 27 |
| 1280x720 | 28 |
| other | 23 |

0x4777A0 calls 0x75B330 (one stack argument, caller cleanup), which calls 0x75B4B0 at 0x75B337; store at 0x75B4B6 writes 0x93FE90, returns AL=1. Direct readers include 0x49F8C3, 0x4A11D0, 0x58C25D, 0x5D4A83, 0x5D4B09 and 0x5D52D9. Despite the historical RadarModeIndex label this is not a radar-only variable. Existing scoped radar adapters may select mode 28 locally; global mode remains untouched.

## Physical projection

0x489350 calls physical dimension wrapper at 0x48936D, defaults to 640x480 on fallback, calls helpers 0x780340 and 0x762D00, then converts normalized coordinates to physical pixels around 0x4893B8..0x4893F6: x=(1+transformedX*reciprocalDepth)*W/2, y=(1-transformedY*reciprocalDepth)*H/2. Three stack arguments, plain RET, x87 result; complete helper ABI remains pending. Preserve physical dimensions and do not virtualize this path globally.

## Implication

Rounded 16:9 rasters can share the existing anchor domain with independent pixel scales for X/Y. True aspect changes need a separate policy for camera presets, native mode consumers, HUD anchoring and clipping; the mode fallback is not evidence of correct ultrawide behavior. See evidence/rounded-widescreen.md for the injected change. The direct call sites and selected byte spans are covered by verify_map.py; semantic interpretations remain static findings.
