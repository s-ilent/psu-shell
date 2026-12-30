# TSubTitle: identity of historical glyph producer 0x557209

Static analysis, pinned original AOTI offline reference. The historical trace ledger marked outer return 0x557209 as unidentified centred text. The identity is now established by the original RTTI and call path, rather than inferred from glyph positions.

## Native object and rendering

TSubTitle primary vtable 0x8B536C, CSD secondary 0x8B5360 at +0x88. Constructor 0x556D00 installs these tables at 0x556D6E/0x556D76. It calls the project construction helper 0x4934D0 at 0x556DCC, stores the project handle wrapper at +0xA8, and uses resource name `sub_title` (0x8B5448) at 0x556E03. This class is not TQuestSubTitle; do not merge them based on the name. Primary slots +4 update 0x557010, +8 text 0x557050, +0x10 graphics 0x557240.

The text method checks string pointer +0xA0 and project handle +0xA8; resolves handles through 0x471AA0, looks up cast `font` (0x8B5440) via 0x782420 at 0x5570F9, and reads the cast position through 0x785690 at 0x557140 (ECX cast, stack float2 output, RET 4). Then 0x4B9FE0 measures text at 0x557159: EAX string, ESI output float2, stack arguments 18.0 and 0xFFFF, caller cleanup. The native X origin is cast_x minus half measured width (0x55715E-0x557172; 0x9099A0 = 0.5); Y is copied from cast position. It obtains camera depth values through 0x4892E0, copies 64-byte layout defaults via 0x4B7B30, sets text/depth/colour inputs and calls wrapper 0x5672A0 at 0x557204. The **return address is 0x557209**. It is not a function entry.

The update calls common CSD 0x493660 at 0x55703A. Graphics calls 0x784170 at 0x557298 and sets/restores project depth via 0x7855F0. Thus subtitle graphics and text are separate native passes, with a shared cast origin. The old ledger's unscaled glyph samples establish a historical observation, not a fresh runtime confirmation of a visible subtitle defect. 

## Separate authored YPD text controls

All 41 observed type -4 YPD text controls in the [original PC corpus](../compatibility/ORIGINAL-ASSET-CORPUS.md#attachment-name-and-other-authored-event-control-evidence) contain identical five words (0, -1, 0, 0, -1), including the possible text-file selector at +4 being -1. They do not identify an actual text filename or localized subtitle string; no native edge from those controls to this specific TSubTitle class has been established. Preserve quest/movie/subtitle owner distinctions.

## Scaling implications

A future correction should preserve cast-centred horizontal placement and apply the same coordinate domain to the background and text. The cast getter calls 0x789190 at 0x785699 and has additional transform/coordinate dependencies; its output domain and the resource's actual layout must be established before choosing the pivot. The camera depth query alone does not prove that this text is world-projected. No blanket text transform, no patch to this owner yet. Prefer cast/asset inspection and a fresh native-resolution versus 4K trace when available.

The supplemental tables record native functions, calls, vtable entries and member access evidence. Run the verifier linked in INPUT.md. This is static evidence, not gameplay validation.
