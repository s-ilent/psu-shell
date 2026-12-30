# Keyboard configuration and contextual input across three game profiles

Refs #44/#82 and Track D #4. Supplements the offline keyboard-settings.tsv, SETTINGS-LIFECYCLE.md and INPUT.md. Reference identities pinned in verify_keyboard_profiles.py. The two supplied online-named game files are identical; PSUC is distinct. All addresses preferred-image VAs. No input patch, game execution, settings or schema changes.

## Complete table comparison

| Boundary | Offline | Online-named | PSUC | option.exe |
|---|---|---|---|---|
| First action record | 96ADD8 | 95A270 | 9922D0 | 49EDD8 |
| Key ID/name table | 8870F8 | 86FBF0 | 89DC08 | 49EA14 |
| Context byte table | 96AD60 | 95A1F8 | 992258 | n/a |
| Context count | 114 | 114 | 117 | n/a |
| Logical record stride | 1EC | 1EC | 1F8 | n/a |
| INI reader | 4BBD60 | 4BBBC0 | 4BF170 | 40ABCC |
| Reader direct caller | 4BB1CB | 4BB02B | 4BE47B | n/a |
| Logical record initializer | 4BB480 | 4BB2E0 | 4BE770 | n/a |

All 120 numeric key IDs and corresponding strings (0..119, ID 0 empty) are identical in all four executables. All 31 action names and defaults match across the game builds; all 30 utility action names/defaults match the game subset. The game table has 40-byte records: decoded key at +0, another DWORD +4, default ID +8, key pointer +C, six signed context indices +10..+24. Utility table uses 44-byte records and different context numbering (see historical keyboard-settings.tsv).

In the game reader the default identifier is matched to the 120-entry ID/name table, then the corresponding string is passed to GetPrivateProfileStringA, with 128-byte output capacity. The decoder at reader-70h compares the received string bytewise, case-sensitively, returns the matching index or zero if unknown. Missing key and explicitly empty/unknown token are not equivalent: missing key uses the record default, explicit empty or unmatched token decodes to zero. Do not silently rewrite preserved custom values. Reader writes DWORD +0 and copies AL to up to six valid contextual slots in the byte table. Repeated key assignments to different actions are normal; this loop does not clear them based on physical key duplication. Context index -1 is skipped. PL_VEHICLE_ATK is present in all three games with default zero and all six indices -1, absent from the utility; reading the setting alone does not establish an active vehicle attack action. PL_VEHICLE_ACC is present and bound to Right, slot 36.

Logical record initialization is a separate operation: four records, copying 114 or 117 DWORDs of default action data (not the byte table above) into each record. PSUC initializer 4BE770 uses destination [EAX-1D8h] for selector, [EAX-1D4h] for copied data, ECX=75h at 4BE79C, add EAX,1F8h at 4BE7DF. Earlier two initializers copy 72h DWORDs and step 1ECh. Do not apply offline offsets or assume logical records and physical controller slots are the same thing.

## PSUC inserts three contextual slots

All configurable contextual destinations match between offline and online-named. PSUC changes only four configurable rows, two indices per row:

| Key | Offline/online-named | PSUC |
|---|---|---|
| SND_MOVE_U | 92,52,106,28 | 95,52,109,28 |
| SND_MOVE_D | 93,53,107,29 | 96,53,110,29 |
| SND_MOVE_L | 94,54,108,30 | 97,54,111,30 |
| SND_MOVE_R | 95,55,109,31 | 98,55,112,31 |

The complete initial byte table is pinned per image, including offline slot 87=255 versus the online-named/PSUC zero (semantics unverified). PSUC slots 90/91/92 contain 110 PRIOR (Page Up), 115 NEXT (Page Down), zero. None is a destination in the 31 INI action records. These are real original fixed context bindings, not extra INI names.

RTTI TWindowList table 8D2C0C, COL 939D34, TD 9D275C: slots 85/86 target 586DB0/5870B0. These methods read slots 90/91 at 586E86/587196 respectively, then call 7737D0 through their input gate. Successful paths at 586F82/587290 adjust list +FC by a page-sized amount calculated from +44 and +108, clamped at the two ends; issue native scroll/update and callback paths. This positively identifies page navigation, subject to object/gate conditions. Four other virtual methods (slots 93..96: 589A60, 589B90, 589C80, 589DB0) also read these two key slots through repeat/alternate input branches. Exact method targets pinned, not all runtime behavior.

Slot 92 starts unbound and has four absolute byte-read operands, two in TWindowList and two in TWindowSelectActivityLog (primary table 8D38B4, COL 93A110, TD 9D2854; slots 85/86 at 58E110/58E440). Do not infer the intended physical key or claim the keyboard path works. It is not a new configurable action.

## Utility binding lifecycle

option.exe 40ABCC reads all 30 known entries through virtual +0, using the defaults at record +C converted to key strings and stores decoded result at +0. 40AB08 writes all 30 through virtual +4 using +0, even when not modified. 40ACC4 copies current +0 to edit +4 (caller 4048E9); 40ACE0 commits edit +4 to +0 (caller 40A180); 40ACFC copies defaults +C to edit +4 (caller 40A1AB). Per-action dialog 40AE34 restores default to its temporary selection +314, 40AE58 clears it to zero. Main list refresh calls 40AD18 to clear low two flag bits and mark bit 1 when edit differs from default. The UI uses the resulting flags in its row styling. Do not equate modified/default state with a proven duplicate-conflict detector. The precise full dialog validation and physical keyboard capture are separate from this verified binding lifecycle. Preserve unknown keyboard keys, including the hidden vehicle action, and support contextual key reuse rather than imposing a global unique-key policy.

## Verification

Run: python3 research/compatibility/verify_keyboard_profiles.py /path/to/reference.zip /path/to/PSUC.exe

Locally PASS on all four distinct executable identities plus equality of the online aliases: 123 action records, four identical 120-entry key tables, three initial context tables, nine game code spans and three direct reader call censuses, three logical-record stride checks, ten PSUC page-context absolute operand receipts, two RTTI identities/eight slots, eight utility reader/writer/edit spans. Exact executed script Git blob 09eae50b36868791c8c4e34beece80554b38ffc3 matches committed file. Wider manually reviewed semantics (page movement math, call gates, utility row styling) are not individually asserted. Static byte receipts do not establish gameplay acceptance. Coordinate profile-specific layout with Track D and keyboard editor behavior with Track I. No runtime changes, configuration writes or new visible bindings.


## Follow-up: capture filtering and slot 92

The original utility's per-action capture path is more restrictive than its serialized token vocabulary. Dialog entry/exit 40B1D8/40B1E8 toggles main-form +3E0; 4073D0 accepts WM_KEYDOWN or WM_SYSKEYDOWN only while that flag is one. It forwards wParam/lParam at 4073F9 to 40A7E8, stores the resulting ID (negative converted to zero) in main-form +3E4, marks the event handled, and calls 40B188. That handler normally copies the captured ID to dialog +314; its alternate Word-key branch for 0x12 or 0x79 directly calls 40A7E8 with zero second argument, then clears the Word key. The selection is committed to the selected row's edit field at 40AE0E. No scan-code capture or modifier chord encoding is established at this boundary.

40A7E8 first calls sanitizer 40A82C, then bounds-checks against the 256-entry VK table at 49E610/count 49EA10. Raw table has 109 nonzero entries. The sanitizer maps VK values 08,0D,10,11,12,13,14,15,19,1B,1C,1D,2C,5B,5C,5D,90,91 (hex) to zero. Thirteen of those have nonzero table entries. Thus 96 distinct nonzero IDs remain in a model of all byte-valued VK inputs, not a guarantee that each can be captured on every keyboard. Notably the special case in 40A7E8 for VK_RETURN=0D would use extended bit 24 of lParam to choose RETURN (56) or NUMPADENTER (102), **but the preceding sanitizer maps 0D to zero**, making this branch unreachable for ordinary VK_RETURN input through the traced path. Both tokens remain recognized by the game parser. BACK, ESCAPE, PAUSE, CAPITAL, KANA, KANJI, CONVERT, NOCONVERT, SYSRQ, APPS, NUMLOCK and SCROLL likewise have raw entries but are filtered. The lookup distinguishes stored tokens from the actual physical capture policy; don't carry the original limitations into a modern editor automatically. Keep reserved/system keys and runtime behavior subject to owner review.

The list-refresh helper 40AD18 clears both low flag bits in all 30 rows then sets bit 1 only if edit differs from default. The row-style routine reads bit 1 at 40A8EE and bit 0 at 40A918; the raw absolute references to the first flag DWORD (49EDE0) are exactly those two operands and the reset base operand. The edit-to-current commit at 40A180 calls 40ACE0, which unconditionally copies all edit DWORDs to current in its loop. The individual assignment at 40AE0E writes just the selected row. No duplicate-rejection test occurs at these observed assignment/commit boundaries; indirect writers and other dialog paths remain possible. Do not interpret the existence of a bit-0 style as evidence of a functional conflict validator.

PSUC slot 92 (9922B4, initial zero) is read by both page-up and page-down routines in TWindowList and TWindowSelectActivityLog. All four reads occur after a 0x400 input-mask test; they pass the same byte to 773770 (cdecl stack key ID, AL boolean), which scans a count at 962D74 and compares the byte IDs at 962D64. Each successful check joins the corresponding page-navigation branch; failure falls through to 4BEA20 with EDX=92 and stack args 0,0x400. This establishes a shared alternate trigger, not a third distinct page direction. Its intended key and whether the zero ID can ever be present in the event list are unresolved. Do not assign it or change the original input masks. The actual Page Up/Page Down slots 90/91 remain separate.

Follow-up verifier: python3 research/compatibility/verify_keyboard_capture.py /path/to/reference.zip /path/to/PSUC.exe. Local PASS: 14 pinned spans, 13 call edges, 256 VK entries, modeled 96 distinct nonzero mapped byte VKs and four alternate-slot operands. Exact executed blob 307aa998a87a69c74bee8a4e0aaf2d92ee201a58. The mapping count is a static model of the pinned sanitizer, not execution of native code or GUI testing.
