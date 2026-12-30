# Native text control interpretation

Refs #44/#1/#3/#82. Supplements TEXT-FORMATTER.md. Three distinct supplied game identities, exact pinned hashes, online aliases identical. Addresses are preferred-image VAs. No game execution.

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Control length classifier (CX WORD, EAX count, RET) | 4B9360 | 4B91C0 | 4BC610 |
| Control interpreter (EDX stream, EAX style, EBX optional substitution output, EAX signed result, RET) | 4B94A0 | 4B9300 | 4BC750 |
| Colour setter (EDX stream, ESI style, RET) | 4B96F0 | 4B9550 | 4BC9A0 |
| Saved default colour | D513A8 | B56938 | B8EF58 |
| Layout-state update | 4B91D0 | 4B9030 | 4BC480 |

## Colour values

All three use identical immediate constants. Packed values interpreted as RRGGBBAA from the named colours and low-byte opacity handling; not measured screen RGB.

| Token | Control | Packed RGBA |
|---|---|---|
| white | F800 | FFFFFFBE |
| red | F801 | FF0000FF |
| green | F802 | 00F000BE |
| blue | F803 | 0000FFFF |
| grey | F804 | 969696FF |
| yellow | F805 | FFFF00FF |
| orange | F806 | D76400FF |
| beige | F807 | FFCDB4FF |
| violet | F808 | 8049EEFF |
| purple | F809 | BC49BCFF |
| black | F80F | 000000FF |
| cd | F811 | saved default |

Setter returns without modification for null style. Existing style colour is +10h. If its low byte is <=32, new value is ANDed with FFFFFF00h before storage; otherwise the complete new constant is stored, not merely the RGB with original alpha. F811 loads saved default; offline 4B8166..4B816D copies sixteen DWORDs of the initial draw style to D51398, so +10h is its saved colour. Startup initializers 4B7B30/4B9320 also populate that default. F700 combines subsequent two WORDs as (w1<<16)|w2; F703 combines then shifts left eight and ORs FFh, producing RGB with full alpha. Both consume three WORDs. These are binary stream controls, not evidence of supported arbitrary numeric chat markup. Final GPU blend/colour conversion is not covered.

## Formatter-local escape directives

In formatter 4C35C0, local byte [esp+12h] initialized to one (4C361E). At 4C36E9 it identifies F815/F816 separately, jumping to 4C391C/4C3915 respectively. F815 clears the flag, F816 sets it. Both consume the matched pattern without outputting the corresponding WORD. Other recognised tokens emit only if flag is set. When clear, the branch at 4C3906 sets it again, terminates the table search without setting matched state, and the ordinary copy branch at 4C3942 copies the original WORD and sets the flag. Ordinary copy also resets it after an unrecognised/ordinary character. Thus nt suppresses the immediately following substitution opportunity, not all formatting until ut. This is a static control-flow interpretation; no example strings executed in the game. The three relevant instruction windows match byte-for-byte across profiles.

## Binary control dispatch is not identical to plain glyph counting

Length classifier returns positive count including the opcode or zero for unrecognized codes. F700/F703 return 3; F701/F702/F705 return 2; the named colours return 1. F480..F4FF and F500..F5FF also return 1 in this helper. Do not infer their rendering identity from count. Several higher controls return 0 here even when another interpreter recognizes them. The classifier has 43/41/43 raw direct E8 candidates in the first code section.

Interpreter returns positive consumed count, zero for unrecognized, or signed layout signals. F813/F814 return -1/-2; F81C/F81D/F81E/F81F return -3/-4/-5/-6. State helper 4B91D0 uses signed signal plus six to dispatch to flag updates; both its input state and caller behavior matter. F81C-family has layout-dependent caller paths, not yet fully named. Six direct interpreter calls per profile; two colour-setter calls per profile.

F820/F830/F840 call the following text providers and return one, placing a string pointer through EBX. The dispatcher loads the same per-profile global argument (offline D53824). Verified direct edges:

| Code | Offline | Earlier online | PSUC |
|---|---|---|---|
| F820 | 556650 | 557130 | 5630C0 |
| F830 | 556680 | 557160 | 5630F0 |
| F840 | 556760 | 557240 | 5631D0 |

Offline providers pass the low argument byte to 504AC0, which checks party-owner D5DDB0 and signed slot 0..5, then resolves a record through 554A80/554F10. F820 returns record+530h when flag 10000h at +1Ch is set, else fallback string 88A9E0. F830/F840 select resource strings using signed bytes +570h/+572h with additions 22h/26h respectively; fallback is the same pointer. Exact meaning of each field and script-supplied context not established. Caller 4B82D0 interprets, 4B83B2 checks returned pointer and 4B8463 recursively calls 4B8090 with a copied 64-byte style and replacement text. Width helpers 4BA0A0/4BA1A0 invoke interpreter and measure substituted text, returning width/count. This is a positive nonzero-width control path; simple TTextInput line-fit still excludes the F600..F8FF range. Do not globally delete these controls, count them as visible characters or assume all are zero-width. Inline icon identity and complete layout semantics remain open; no new drawing or input implementation.

## Original core table evidence

The later [actual AE/J core text corpus](ORIGINAL-ASSET-CORPUS.md#text-payload-validation) contains 11,024 entries and no private-use control or glyph codes, although 2,129 LF words occur. This negative result does not invalidate the native interpreter or establish the absence of controls in mission/dialogue strings. The external editor's [token-width heuristic](TEXT-RESOURCES.md#pc-corequest-string-tables) is not equivalent to the verified native classifier (notably F702/F705). Preserve binary control parameters and empty string slots independently of display markup.

## Verification

Run python3 research/compatibility/verify_text_controls.py /path/to/reference.zip /path/to/PSUC.exe.

Local PASS all three profiles, 33 palette immediates, nine pinned classifier/interpreter/colour spans, three indexed dispatch tables plus normalized jump targets per profile, nine escape-state windows, nine dynamic provider call edges, raw direct-call census. Exact executed script Git blob 13635bedc5a1054e0d6dd3f0a9fd0c91298ef597. Initial verifier run failed on a transcribed PSUC span hash; recalculated from the pinned image and all three passed. Manually inspected offline caller/provider bodies are not all separately asserted by this verifier. No runtime test or game modification; no final screen RGB or arbitrary markup support claimed.
