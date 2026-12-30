# Script-driven dialogue selectors: native position provenance

New static analysis on the fingerprint in README.md. This page preserves the call chain rather than modifying the game's layout by guesswork.

## Original class hierarchy

RTTI gives these identities (VA, complete-object offset):

| Class | Primary vtable | Relevant subobject |
|---|---|---|
| TDialogSolo | 0x8C5ECC | TWindowEventCallback base at 0 |
| TCustomDialog | 0x8C5E1C | TDialogSolo at +0x80, secondary table 0x8C5DF4 |
| TDialogSoloTask | 0x8C5E9C | TDialogSolo at +0x20, secondary table 0x8C5E74 |
| TWindowSelectSirent | 0x8B85F4 | TWindowCSD +0x88 (0x8B85E8), TWindowActive +0xB8 (0x8B85E0) |
| TWindowCursor | 0x8B733C | own separate native draw and project |

TWindowSelectSirent -> TWindowSelect -> TWindowCommonActive -> TWindowCommon -> TWindowCore -> TTask is the primary branch; CSD and active interfaces are separately represented. No evidence here identifies a neighbouring message as the selector's parent.

## Native position pipeline

```text
Script handler 0x5E4A80 or 0x5E5290
    read two float operands (0x7DBAA0)
    read native screen dimensions (0x753BD0)
    multiply operands by dimensions
    -> 0x5EB880 (EAX conversation owner, 6 stack words)
       -> 0x5FA2C0 creates TDialogSoloTask
          -> 0x5FA360 constructor
             -> 0x5FA4C0 constructs TDialogSolo subobject
             -> 0x5FA6F0 creates selector from dialog subobject
                -> 0x57FFE0 creates native window / handle pair
                -> 0x5551A0 resolves handle to native object
                -> vtable +0x54 receives &dialog[0x44]
                   on TWindowSelectSirent: 0x57D790
                     -> 0x572B20 window position setter
                     -> CSD cast position setter 0x785A40
```

The initial two script reads return floats via x87. At 0x5E4AA8..0x5E4AC2 and 0x5E52B8..0x5E52D2, each handler multiplies the operands by the returned physical screen dimensions before passing the values on the stack. The corresponding calls to 0x5EB880 are 0x5E4BA1 and 0x5E53B1 (differing final flag 0/1; meaning still to establish). The constructor at 0x5FA4C0 stores the supplied position bits unchanged into the dialog subobject +0x44/+0x48 at 0x5FA5E2/0x5FA5F5. It queries screen size earlier, but those returned dimensions do not multiply these values again. 0x5FA6F0 obtains the native handle pair and resolves it repeatedly; 0x5FA7CB performs the virtual position call after checking the window flag 0x400000. 0x5FA7F6 invokes +0xF8 with the initial selected row (when type byte +0x20 == 2). TCustomDialog also calls the same creation helper with its +0x80 subobject via 0x5FA2A7; the task calls it with +0x20 via 0x5FA344. Another wrapper, TFukidasiDialog, has TDialogSolo at +0x98 (0x8C5F5C secondary), constructor call 0x5FB00C. These are shared helpers, not one fixed complete-object layout.

Window setter 0x572B20 copies the supplied vector into +0x38/+0x3C and selects the safe-area sign by anchor enum (+0xAC); for anchor zero it adds (0,0). It then resolves the CSD cast and writes that position at 0x572C2E. Thus the observed script path uses a screen-relative physical position, not an implied panel-centre or neighbouring-message coordinate. The TWindowSelectSirent wrapper 0x57D790 also invokes the native +0xF8 method with the existing selected row. Row setter 0x57D840 writes +0xFC, computes child cursor +0xBC from row-dependent extent and sets +0xB8 to zero.

The earlier cursor issue is separate: constructor 0x57D900 stores the independent cursor pointer at +0xF0; selection text method 0x57DD10 updates the cursor at 0x57DF1D -> 0x574EB0 -> CSD 0x574F0E. Cursor draw 0x574F50 later checks +0xAD and draws at 0x574F79. See [cursor lifetime evidence](../../evidence/tutorial-cursor-lifetime.md).

## Consequence for Track A

Current transform 28 enlarges the choice around its physical rectangle centre. For a selector whose script defines the top-left cast position in normalized screen coordinates, this moves its top-left position as the size changes. The native setter and script operands provide a much stronger candidate anchor (the supplied physical position) than using screen proximity. However, the two script handlers have not been identified as the precise tutorial screenshot's runtime path, and other construction paths can share TWindowSelectSirent. Do not globally replace its centre policy, invent a parent association or apply a second resolution multiplication. Next establish exact script creation provenance, native 720p coordinates and corresponding 4K position/extent. A future narrow correction can preserve script-origin position while scaling local extents consistently across CSD, text and cursor. Verify row hit tests using the same inverse policy.

Mechanical validation: verify_map.py checks the two multiplication instruction sequences, the virtual-position dispatch, selector vtable slots, original direct calls and the anchor-zero jump-table branch. This is static evidence, not proof of the screenshot's runtime provenance or visual correction. No hook or patch change here.

## Follow-up: Sirent factory, navigation and cursor visibility

Static analysis of the pinned original executable, December 12 2026. A byte scan for rel32 CALLs in the text section finds exactly one direct call to factory 0x57FFE0: 0x5FA717 in the shared TDialogSolo creation helper. The factory allocates 0x118 bytes and calls the TWindowSelect base constructor at 0x58003A; 0x580043, 0x580049 and 0x580053 install the primary, CSD (+0x88) and active (+0xB8) vtables 0x8B85F4/0x8B85E8/0x8B85E0. The only two code occurrences of the primary vtable immediate are 0x580045 (construction) and 0x5800C3 (destruction path). This is direct-reference evidence, not proof against indirect calls or all possible runtime object identities. The shared factory serves TDialogSoloTask, TCustomDialog and TFukidasiDialog; do not infer that every position originates in the two normalized script handlers.

The generic position setter stores the supplied coordinates in +0x38/+0x3C and resolves the cast through +0x94 at 0x572BE1..0x572C2E. For anchor 0, the native jump table at 0x572C5C selects 0x572B77, setting both offsets to zero. The +0x54 method 0x57D790 forwards to the setter, then refreshes the selected row through +0xF8. Position is therefore a cast-origin coordinate, not an implicit centre.

| Slot (byte offset) | Native method | Recovered role |
|---|---|---|
| +0x04 | 0x57DC10 | If +0xF8 byte is set, recompute layout via +0x100, clear byte, tail jump 0x563DA0 |
| +0xC0 | 0x57DC40 | Active-window test (0x560360), cursor visibility and animation update |
| +0xE0 | 0x57E0D0 | Resolve row by index, following linked entries +0x84 |
| +0x100 | 0x57E180 | Recompute maximum width and summed height from row metrics, resize according to +0xA4 flags |
| +0x148 | 0x57E310 | Move toward previous row, scroll/cursor update; RET 4 |
| +0x14C | 0x57E4C0 | Move toward next row, scroll/cursor update; RET 4 |
| +0x158 | 0x57E650 | Confirm selected row, callback at owner +0xC4 or fallback; RET 4 |
| +0x15C | 0x5800F0 | Sirent-specific cancel path; callback +4 or virtual +0x40; RET 4 |
| +0x16C | 0x57E100 | Find first active row in +0xF4 array (stride 0xB8) |

The navigation paths operate on index +0xFC and row count returned by +0x11C, not screen positions. The row-size path reads linked node width/height +0x8C/+0x90, stores aggregate metrics at owner +0xE4/+0xE8, and uses attributes 0x08/0x10 to resize the native rectangle. Cursor row pitch is stored at +0x108; +0xD8/+0xDC participate in scrolling. Cursor enable byte +0x10C is explicitly reset at 0x57E830 and set at 0x57E8B0. Cursor visibility +0xAD is set at 0x57DCA7 and cleared at 0x57DCCB/0x57DCE6 depending on active state and row availability. These native actions do not establish a mouse hit-test path. Do not inverse-transform button/row indices or force the cursor visible.

### Scaling policy follow-up

The plugin now preserves the live cast origin for the already-scoped Sirent class (anchor 0, attributes 0x18, zero project flags, valid project and native rectangle) if its CSD vtable matches and the 100%-scaled rectangle fits the screen. Otherwise the previous centre policy remains. This is a conservative presentation policy based on the newly recovered setter semantics, not evidence of the exact tutorial screenshot's script operand values. Text, panel, and independent cursor all use existing transform 28; no new writes, no change to native selection, scrolling or hit testing. Native dependency signatures and host tests are in the feature implementation. Visual verification and any actual mouse hit-test path remain open.

## Follow-up: conversation replacement, not demonstrated parent attachment

Script owner EAX at 5EB880 is copied to ESI. The native path calls 5EBD20 at 5EB8C3 before creating the solo selector task at 5EB908. 5EBD20 (ESI owner, returns AL, RET) dispatches on owner +3C minus one via the five-entry jump table at 5EBDD0. In state 2 it takes owner +48, passes task +20 (TDialogSolo) in ECX to 5FA6C0, and clears +48/+3C. 5FA6C0 resolves the generation-bearing window handle pair at +8/+C using 5551A0; if the object has flag 0x400000, it tail-dispatches virtual +40 (close path). In states 1/3/4 the dispatcher instead uses +4C/+44/+40 and corresponding native close routines; state 5 releases a handle pair at +50/+54. State 2 creation stores the returned task at owner +48 and sets +3C=2. These are alternative active conversation records, not a verified simultaneous parent-message/selector relationship. Other windows may coexist and close animations may overlap. Do not infer a parent from the current or previous dialog task. Runtime tutorial provenance remains unverified.

The current layout correction uses the existing scoped Sirent transform, not a new hook or relationship. For the verified CSD subobject, keep the script's physical origin if the 100%-scaled rectangle fits; otherwise select a pivot inside the original rectangle that moves only the overflowing axis inward. Hold this pivot fixed across 50–100% scale. Unknown CSD identities keep the earlier centre mapping. See [selector edge-fit evidence](../../evidence/selector-edge-fit.md).
