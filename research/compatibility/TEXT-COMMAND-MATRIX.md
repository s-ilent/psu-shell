# Exhaustive text-command return matrix

Refs #44/#1/#3/#82. Supplements TEXT-CONTROLS.md, TEXT-PRIVATE-GLYPHS.md and TEXT-DIALOGUE-PLAYBACK.md. Read-only research. Uses existing pinned verify_text_controls.py (classifier and interpreter code spans) plus every indexed byte-table entry and every normalized jump-table target in the two functions. This is a Python model of statically recovered return paths for non-null input, not x86 execution, side-effect emulation or a general grammar for all string consumers.

| Function | Offline | Earlier online | PSUC |
|---|---|---|---|
| Control-length classifier | 4B9360 | 4B91C0 | 4BC610 |
| Control interpreter | 4B94A0 | 4B9300 | 4BC750 |

Classifier uses three jump tables (4, 2, 3 entries), two byte-index tables (19 and 124 entries). Interpreter uses four jump tables (4, 2, 6, 10 entries), two byte-index tables (14 and 117 entries). Addresses relative to offline preferred image: classifier byte tables 4B9404/4B9424, interpreter byte tables 4B9620/4B9670. Relocate by -1A0h for earlier online, +32B0h for PSUC in this narrow family.

## Full return distributions

| Return value | Classifier | Interpreter |
|---:|---:|---:|
| 0 | 65116 | 65112 |
| 1 | 413 | 411 |
| 2 | 5 | 5 |
| 3 | 2 | 2 |
| -1 through -6 | 0 | 6 (one each) |

The complete 65536-element modeled arrays agree across all three profiles. 384 of the classifier's 413 one-WORD results are F480..F5FF; these also return one in the interpreter without performing a style or substitution operation, but are absent from the verified offline font payload. Their intended identity is still unknown. Zero means not recognized by this function; it is not a guarantee of an ordinary glyph, a valid character, a supported resource opcode or a harmless operation in every caller. Two-WORD commands are F701/F702/F705/F880/F890; three-WORD commands F700/F703. Six signed signals are F813/F814/F81C..F81F. The state helper normalizes those signals to one consumed WORD.

## Disagreement set

After normalizing signed signals to one, only four identifiers differ. All other modeled results agree.

| Identifier | Classifier | Interpreter | Interpreter action |
|---|---:|---:|---|
| F840 | 0 | 1 | Dynamic provider (third party-related provider) |
| F850 | 0 | 1 | Return one without style/substitution change |
| F860 | 0 | 1 | Same |
| F870 | 0 | 1 | Same |

The first two dynamic-provider controls F820 and F830 return one in both functions; F840 does not. F850/F860/F870 share the interpreter's immediate return-one path, not a known visible effect. Reserved/unimplemented semantics are a hypothesis, not a named feature. This asymmetric treatment is retained by PSUC. Dialogue TWindowCustomPut falls back to the classifier for these codes; state 1 advances reveal count on an unrecognized non-LF WORD, whereas the main layout interpreter can obtain replacement text for F840. Actual presentation/caller interactions remain untested. Preserve these separate contracts rather than using the classifier as the interpreter or removing unrecognized words indiscriminately.

## Verification

Run from the repository:

    python3 research/compatibility/verify_text_command_matrix.py /path/to/reference.zip /path/to/PSUC.exe

Local PASS on all three pinned executable identities, alias equality, prior control verifier plus decoded return matrix for all 65536 WORD values in each profile (196608 input/profile combinations; two modeled returns each). Initial expected set incorrectly included F820; recovered byte table showed it is recognized by both functions, corrected the assertion and reran all three successfully. Exact executed script blob 0b6a36e1757167ebd4d273dbf730df2b955acd08 matches committed file. No new hook, runtime patch, INI, executable or resource changes. Library search for ga_Text_AE.nbl, ga_Text_J.nbl and ga_Text did not surface a usable text archive, so actual resource grammar, frequency, and semantics of the unresolved commands remain unvalidated. This is not a runtime acceptance test.
