# Native keyboard polling and repeat timing

Refs #44/#82/#2/#4/#60; follows keyboard profile and original capture research in #142. Pinned supplied game images only; online-named aliases byte-identical. Preferred-image VAs. Read-only static analysis.

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Keyboard vtable | 85A320 | 8423B0 | 870380 |
| Sample method (+4) | 7738D0 | 756B10 | 783AD0 |
| Publish method (+8) | 773700 | 756BC0 | 783B80 |
| VK conversion table | 85A220 | 8422B0 | 870280 |
| State initializer source | 859BC0 | 841C98 | 86FCA0 |
| Repeat-state base | A6BDA8 | 92AD48 | 962D58 |
| Held query | 75B6A0 | 745BC0 | 773770 |
| Press-or-repeat query | 75B730 | 745C20 | 7737D0 |
| Repeat advance | 75BB30 | 745E20 | 7739D0 |
| Rate step helper (offline wrapper) | 75B480 | 745B00 | 7736B0 |

## Polling and publication

Offline 778AF0 initializes a DirectInput keyboard interface; the constructor at 773600 installs the keyboard vtable, initializes 256-byte state at +4, sample-needed byte at +104h and Pause toggle sentinel at +108h=-1. The observed ordinary sample method uses Win32 GetKeyboardState, not DirectInput GetDeviceState. All three PE imports and indirect call instructions verify GetKeyboardState and GetFocus (not GetForegroundWindow). The sampling method uses ECX=this, no explicit arguments, plain RET. It samples only while +104h is nonzero; on success clears that flag, compares VK_PAUSE (13h) low toggle bit with prior +108h, and checks GetFocus against game HWND. A 0->1 or 1->0 toggle sets bit 7 of VK_PAUSE. API failure or mismatched focus clears bit 7 of all 256 state bytes; low toggle bits are retained. Publish extraction sets sample-needed to one for the next sample.

Offline 773700 calls 773770 to classify DirectInput presence/device information, publishes status, clears toggle flags, and if status != -1 calls 7737E0. Thus DirectInput still matters for device admission; do not claim the keyboard object can be removed. Extraction (ECX=this, stack output pointer, RET 4) scans VK index ascending, emits nonzero table IDs when sample bit 7 is set, stops at 14 entries. The optimized online/PSUC loops unroll four entries but preserve the limit/order. Caps/Num/Scroll toggle flags are separate; see actual VK indices 90h/14h/91h. A 14-entry game limit is not a hardware rollover measurement. Publisher copies 14 bytes and count to shared state. All three also have a bounded supplementary key stack merged into the held list, skipping duplicates and clearing the stack count after processing. Supplementary producers are not exhaustively traced; normal physical polling claims must not be generalized to every input injection or text path.

## Physical key availability versus serialized tokens

All three VK maps are byte-identical: 109 nonzero entries, 109 distinct IDs. The parser knows 119 nonempty tokens. Ten absent IDs/tokens: 51 EQUALS, 59 APOSTROPHE, 60 GRAVE, 86 OEM_102, 88 ABNT_C1, 92 ABNT_C2, 97 UNDERLINE, 99 STOP, 101 UNLABELED, 102 NUMPADENTER. Main Enter VK 0Dh yields 56 RETURN. The normal VK-only sample has no extended-key distinction for numpad Enter. Preserve tokens on read/write but do not promise native physical support for all of them. Original utility's further capture restrictions (#142) are a different boundary. No alternate producer for these ten IDs established in this pass. Coordinate any new binding policy with D/I; do not implement a second input owner.

## Repeat clock and high-FPS implications

All three initial state templates are byte-identical for 224 bytes. Base +0 = -1 status; +4 = 15 threshold; +8 = 21 wrap threshold; +0Ch holds current key bytes, +1Ch count, +20h previous held bits, +30h fourteen 8-byte records (byte ID, DWORD counter +4), +A0h pressed bits, +AFh released bits (each bitset 15 bytes). Offline 75B5E0 first invokes virtual +8 (publish), then 75B8F0 merges supplementary keys and 75B9B0 updates repeat/edge state. The previous key-bitset is replaced after deriving pressed=current & ~previous, released=previous & ~current. Repeat record cleanup at 75BAC0 clears ID/counter if key no longer held.

Advance 75BB30 / 745E20 / 7739D0 (ECX owner, one stack byte ID, RET 4) finds existing record, otherwise first empty record, inserts new ID with counter zero. For existing record:
    step = integer 60 / configured_rate
    counter += step
    if (counter >= 15 && counter < 15 + step) || counter >= 21:
        counter = 15

Press-or-repeat query rejects zero key and returns true when matching counter equals zero or 15; it does not consume the event. At regular 60 updates/sec and configured rate 60: initial press at zero, first repeat after 15 further updates (250 ms), subsequent repeat every six updates (100 ms). At nominal 30 with step=2, first repeat after eight updates (~267 ms), then every three (~100 ms); timing is quantized, not exact wall-clock. At configured rate >60 step becomes zero, so a fresh key remains at counter zero and the repeat predicate can remain true continuously; if update cadence instead increases while configured rate remains 60, repeat accelerates. These are static consequences assuming one advancement per sampled input tick, not measured current plugin bugs.

The offline 75B480 wrapper calls 75B4C0 (ECX=rate owner, EAX integer quotient, plain RET); owner +4 initialized to 60 by 753B50, written by 757670 via 75B460. At 5ED758..5ED79A the chosen game rate is published at 9A3830 and 9A382C, then passed unchanged to that setter. Optimized online/PSUC helpers directly load owner and divide 60 by +4. Thus the scheduler is not intrinsically wall-clock based. Offline frame dispatcher 4775F7 -> 760CD0 -> 75B5E0 at 760CF6. Complete cross-build scheduler rate setters and installed HighFPS policy are not asserted here; Track B owns cadence and should avoid feeding arbitrary >60 rates to this original integer helper or reusing press/repeat events on multiple simulation ticks. Prefer an elapsed-time accumulator or explicitly preserved stock cadence if a change is necessary. No patch installed.

Context gate offline 4BB500 tests requested mask against D5D0B4 with bit 1 removed when owner D5E830+128h is nonzero, requires logical record index zero, maps action index <114 via 96AD60 else zero, then calls held query. Other contextual helpers select pressed bits or repeat predicate, not identical input events. PSUC expanded context numbering is documented separately. No exhaustive action-consumer map.

## Verification

Run python3 research/compatibility/verify_keyboard_poll.py /path/to/reference.zip /path/to/PSUC.exe. Local PASS: three pinned executable identities plus duplicate alias; 41 pinned code spans (128-bit prefixes of SHA-256, whole file hashes full); three identical 256-byte VK maps, 360 token records, three identical 224-byte defaults, six vtable targets, six import/call receipts, six direct call edges. Exact locally executed script Git blob 5c0e1a3bc6760e90b9b7c3e1f995fc0c180d2abf matches committed file. Manual timing model and broader semantic observations are not execution of native code. No DLL, editor, INI or game change. No runtime, hardware or Windows test.
