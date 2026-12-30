# Character-name and chat field limits

Refs #44/#1/#4/#82, follow-up to TEXT-INPUT-IME.md. Pinned three executable identities, preferred-image VAs. All results static. The existing Track A name-input test identifies the creation callbacks 5A8160/5A8600; this pass independently traces the actual editor configuration and copy calls, not the injected UI scaling implementation.

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Name capacity setup | 5AA6F2 | 5AB262 | 5BBAF0 |
| Name callbacks | 5A8160/5A8600 | 5A8C90/5A9130 | 5B9520/5B99F0 |
| Chat configuration | 4BEDF0 | 4BECB0 | 4C2F70 |
| Chat callback | 4BD9C0 | 4BD8B0 | 4C1AD0 |
| Bounded WORD copy | 4BFD60 | 4BFC20 | 4C4020 |
| Line-fit helper | 4BFFA0 | 4BFE60 | 4C4260 |
| Text insertion | 4C0080 | 4BFF40 | 4C4340 |
| Direct insertion caller | 4C0867 | 4C0727 | 4C4B27 |

## Independent limits

The TTextInput owner (offline D5D880, earlier online B63A90, PSUC B9D480) has current text +18h, secondary text +218h, saved text +418h, cursor +618h, current/saved WORD capacity +61Ch, secondary WORD capacity +620h, logical width +640h and line count +644h. Separate composition owner (offline D5D8D8 / B63AE8 / B9D4D8) has pending composition capacity +20h and buffer +224h. Do not confuse these owners or their limits.

| Field | Character creation | Ordinary chat |
|---|---:|---:|
| Current/saved WORD capacity | 32 | 80 |
| Composition WORD capacity | 32 | 80 |
| Secondary WORD capacity | 63 | 159 |
| Logical width | 216 | 180 |
| Lines | 1 | 3 |
| Callback copy capacity in bytes | 64 | 160 |

The creation branch at 5AA686..5AA733 opens the editor, calls width setter with D8h and line setter with one (ESI=1), installs two callbacks at +648h/+64Ch, then sets capacities and writes terminating WORDs at the new ends of the buffers. Earlier online branch is equivalent at 5AB1F6..5AB2A3. PSUC has the same capacity stores and corresponding setter calls, and additionally ORs 4 into EAX at 5BBA90 before passing the value to its shared mode setter 4C1490. Offline 5AA695 and online 5AB205 pass the mode unchanged. This is a real PSUC delta; downstream mode behavior, actual IME state and name validation require further tracing. It is not evidence of a different maximum name length or the same enum as the text insertion filter.

Both name callbacks copy exactly 40h bytes of capacity to the current destination, one from +18h and one from +418h; null owner takes the same bounded copy with null source. Chat setup at 4BEEF2 etc. has 50h/50h/9Fh capacities and sets +681h to zero. It configures B4h width and three lines through two separate calls to the fit helper before assigning the same chat callback to both callback fields. Chat callback at 4BD9C0 copies current text to a local buffer of A0h bytes, then calls 4C35C0 for additional string processing and 4BE5B0 for subsequent handling. No claim that the local buffer capacity equals final network protocol maximum. The ordinary chat callback and the separate suspended-chat-state copy at 4BDD88 are not the same operation.

Bounded copy takes EAX byte capacity, ECX destination, EDX source, returns number of copied WORDs in EAX, plain RET. It computes floor(bytes/2)-1 and explicitly writes zero. Hence the 32/80 slots allow at most 31/79 nonzero 16-bit code units, respectively, not guaranteed visible characters or code points. The secondary buffers are not additional input allowances. The fit helper receives EAX text, stack line count and width, caller cleanup, returns retained WORD count; it counts explicit newline and accumulated glyph width +2 against line budget; F600h..F8FFh controls are excluded from width calculation. It overwrites the first out-of-budget WORD with zero. A logical width limit can therefore truncate shorter strings than the storage limit. Native glyph metrics and actual render scaling are independent concerns; no changes to Track A's UI scale or Track C's font policy.

## Insertion mode

The direct caller pushes TTextInput+14h, byte capacity 2*(+61Ch), cursor +618h, source (other editor owner +24h, or null), destination +18h. The insertion helper is cdecl five arguments, returns updated cursor. It invokes the accepted-character count helper at insert-40h and copies using the filter at insert+130h. The latter two bodies are byte-identical in all three images. The observed generic filtering values:
- 0: copy any nonzero WORD (subject to upstream delivery, length and field rules).
- 1: printable ASCII 20h..7Eh only.
- 2: printable ASCII, A-Z converted to lowercase.
- 3: printable ASCII, a-z converted to uppercase.
- Other signed values: no accepted WORDs through this helper.

These are actual generic insertion modes, not a claim that the character-name or chat field always uses a particular value. The mode passed to the lower-level IME configuration setter above is a separate field. No claims about complete name character policy, final save or protocol limits, profanity/filter data, surrogate-pair handling or exact observed runtime length. The current task establishes storage, rendering-width and generic insertion boundaries independently.

## Reproduction

python3 research/compatibility/verify_text_fields.py /path/to/reference.zip /path/to/PSUC.exe

Local PASS all three exact executable hashes, identical online aliases, 18 code-span digests, explicit capacity/layout/termination instructions, two callback pointers per profile, 24 call edges (two chat fit, one editor insertion, five copy per profile), PSUC mode delta. Exact executed verifier Git blob bd8c618444a622a41aa8dab8e0ab7a21f7888061 matches committed file. First local assertion used the wrong offset for the name composition store; corrected from +32 to +34 and reran all profiles. No runtime, Windows, game, INI, UI or DLL changes. Keep field limits intact; coordinate with A/C/D if changing font or text delivery. Original PSU/pristine retail online references remain unavailable.
