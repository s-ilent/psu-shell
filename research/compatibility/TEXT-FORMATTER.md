# Post-entry text formatter and PSUC name IME mode

Refs #44/#82/#1/#4, supplements TEXT-INPUT-IME.md and TEXT-FIELD-LIMITS.md. Pinned three game images; no executable execution or modification.

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Formatter | 4C35C0 | 4C3470 | 4C77C0 |
| 25-entry table | 96B2C8 | 95A760 | 9927C0 |
| Hexadecimal helper | 4C39A0 | 4C3850 | 4C7BA0 |
| Chat callback call | 4BDA17 | 4BD907 | 4C1B27 |
| Other direct calls | 5758C2,6545CC | 576172,654A9C | 583242,5A2978,66B657 |

The table is identical for 1006 bytes, including the following delimiter WORDs 003C,007B,0000. Each of 25 records has a 32-byte ASCII pattern, a WORD control at +20h and a DWORD parameter count at +24h (all zero in the supplied records). Eleven named colours, aliases grouped below; values are internal controls, not RGB values.

| Aliases | Code |
|---|---|
| white, wht | F800 |
| red | F801 |
| green, grn | F802 |
| blue, blu | F803 |
| gray, grey, gry | F804 |
| yellow, yel | F805 |
| orange, org | F806 |
| beige, bei | F807 |
| violet, vio | F808 |
| purple, pur | F809 |
| black, blk | F80F |
| cd | F811 |
| nt | F815 |
| ut | F816 |

Patterns are enclosed in braces in the table. Formatter is one stack pointer, cdecl plain RET. Null input is ignored. It makes a heap copy of the source, then scans WORDs and replaces matching patterns in the destination. The comparison is bytewise and case-sensitive against WORD input; a wildcard branch and hexadecimal conversion helper exist, but none of the 25 pinned patterns uses a wildcard or nonzero parameter count. Do not infer arbitrary numeric markup support from those generic branches. F815 and F816 take distinct branches affecting whether the ordinary replacement branch emits controls; they are not ordinary named colours, and their final rendering semantics remain unresolved. Unknown patterns ordinarily fall through to copying the source WORD. The scan has an input-position ceiling of 255 and no explicit destination capacity argument. This is not a general-purpose safe parser contract or evidence that all possible inputs are safe. No malformed-input execution performed.

The ordinary chat callback makes a bounded local copy then invokes the formatter before calling the chat handler. Offline other call 5758C2 is gated on editor record type 6 and followed by 6CA510 and the actual TTextInput line-fit helper; 6545CC appears in a separate display path which also calls 6CA510. Do not equate all formatter invocations to network chat. The name accept/restore callbacks identified in TEXT-FIELD-LIMITS.md perform bounded copies of current/saved text and clear the active flag, with no direct formatter invocation. Full downstream name validation and final save/protocol restrictions remain open.

## Additional PSUC formatter caller

PSUC adds call 5A2978 inside 5A2920, ESI owner, plain RET. Constructor stores RTTI primary vtable 8D5C54 (TMainMenuSub) at 5A2459 and publishes global B9E440 at 5A2480. Destructor clears that global. Callback 5A2A10 reads the owner and calls 5A2920 if non-null; its pointer is installed at 5A2824. The callback finds the native control by owner+98h/+9Ch through 561D20, checks flag 400000h and type byte 2, takes its +F4h text, bounded-copies 40h bytes to local storage, calls the formatter, then 6F5450 and a conditional virtual +D8h on the object at 9CA8AC. This is an additional main-menu subcomponent text path, not proof of a particular visible feature or online command. Earlier builds each have three direct formatter candidates; PSUC four. The class owner, callback and call edge are verified; remaining identity and wider behavior need runtime/owner evidence.

## PSUC name editor mode bit resolved

The prior name-field study found OR EAX,4 at 5BBA90 before calling 4C1490. That setter masks out 20h, copies the resulting flags to composition owner +14h and pending global B9D4C8, then sets a pending-update byte (B9D4C5). At 4C9599..4C95D7, subject to the existing context/update gates, pending flags are copied to B9D4C0. The call at 4C95AD -> 7D138C is ImmGetOpenStatus (IAT 86D0A4). Bit 2 of the flags is compared with current BOOL; on a mismatch the branch calls 4C95D2 -> 7D1356, ImmSetOpenStatus (IAT 86D084), with requested BOOL. The surrounding EDI/EBP values are 1/0. Consequently the extra bit requests an open IME in that native update path, rather than changing text length or generic ASCII-insertion mode. Not a guarantee of OS success, active language composition, or actual typing behavior; Windows tests remain needed.

## Verification

Run python3 research/compatibility/verify_text_formatter.py /path/to/reference.zip /path/to/PSUC.exe. Local PASS all three hashes and online alias equality, 75 table records, three parser spans and identical hexadecimal helper, ten raw direct-call candidates, six additional PSUC spans, four edges, RTTI identity and two IMM thunk/import identities. Exact executed script blob 7c091cadd047dd34c916d6653b8194f4f5e5834e. An initial local assertion used the wrong RTTI string length; corrected to literal length and reran successfully. Static evidence, no native execution, settings changes or runtime patches. Further research should trace actual control-code rendering, field-specific name validation and post-format chat routing without assuming final network limits or semantics.
