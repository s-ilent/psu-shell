# Supplied PSUC.exe — required additional reference

Maintainer requested that PSUC.exe be included in all subsequent UI comparisons. Treat this supplied Clementine client as a distinct pinned executable reference, alongside AOTI offline and the earlier supplied AOTI online reference. Do not conflate it with the byte-identical PsuIlluminus.exe/PsuIlluminus_Clementine.exe aliases. Original PSU remains a required target whose reference is still missing. Maintain shared feature policy and independently verified executable-specific native maps.

PSUC.exe: SHA-256 e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda, 9,392,128 bytes, x86 PE32, image base 00400000, SizeOfImage 008F5000. First section 00401000..0086B000 is the pinned code census range. The PE timestamp is not evidence of client release date.

| Reference | RTTI vtables | Unique identity matches to PSUC | Identical recorded hierarchy |
|---|---:|---:|---:|
| Offline | 1885 | 1883 | 1881 |
| Earlier online | 1886 | 1885 | 1883 |
| PSUC | 1978 | — | — |

93 identities present only in PSUC relative to the earlier online reference, one online identity absent (anonymous-namespace marker name differs); net increase 92. Examples of additional RTTI include Gacha, GAS, weapon customization, activity log and world-name windows. These are class-name observations, not proof that each feature is accessible. Character editor primary and +20h subobject inheritance descriptors differ; do not reuse layout assumptions.

## Concrete native receipts

- CProject vtable 8C7DE0, scalar deleting destructor 496350, complete-destructor call 496353 -> 793380, allocator provider 790F50. Same 34-byte wrapper instruction shape after checking both direct-call targets; no runtime retirement installed.
- Native glyph enqueue 4BA180: all E5h bytes identical to both earlier builds, next byte INT3. Candidate glyph draw 4BA3F0, pool reset 4BA3A0, shared wrapper 5742B0. The wrapper calls 4BB310 at 5742FA. These latter candidates need separate full body/operand and ABI receipts. Prior main and alternate layout masked-body patterns have no exact match in PSUC; do not assume frame offsets or enqueue callers.
- Status window text/graphics dispatcher entries 5C1040/5C1050 jump to virtual +160h/+164h at 5C1048/5C108C, not +154h/+158h. Old slots now point at a RET 4 stub (72DC00); blindly transferring the offline hook would be wrong even with a relocated vtable and matching RTTI hierarchy. Item table 8D99CC: new text 5C5530, graphics 5C5830. Equip table 8D968C: new text 5C31F0, graphics 5C3410. Method bodies and icon/field semantics still require independent verification.

Run from root:

    python research/compatibility/compare_psuc.py --offline /local/PsuIlluminusOff.exe --online /local/PsuIlluminus.exe --psuc /local/PSUC.exe --output /local/psuc-comparison.json

Local pinned run passed. No executable committed, no runtime profile admission, full installer, DLL or Windows test. Keep PSUC as a separate explicit column in future comparisons; older two-build receipts remain valid only for their original pinned inputs. Coordinate #82 and #5.

Follow-up: [three-build status-window and icon queue map](STATUS-PROFILES.md) verifies shared queue/geometry/update code, different queue register at the online/PSUC geometry call, and a PSUC-only high-atlas rating decoration. Runtime admission remains outstanding.

## Settings and input differences — Track E research

These are profile-specific native observations, not new admitted hooks. The unchanged 31 configurable keyboard actions and 120 key identifiers do not imply unchanged contextual layout.

| Boundary | AOTI offline / earlier online | PSUC |
|---|---|---|
| Context binding bytes | 114 | 117 |
| Logical input record stride | 0x1EC | 0x1F8 |
| SND_MOVE_U/D/L/R first destination | 92..95 | 95..98 |
| SND_MOVE_U/D/L/R third destination | 106..109 | 109..112 |
| Fixed page navigation slots | No corresponding inserted slots | 90=PRIOR, 91=NEXT, 92=unbound alternate |
| Party shadow identity field | +0x334 offline; +0x338 earlier online | +0x338 |
| SERVERSAVE direct runtime byte consumers | Not established | Six; three paths set network-storage selector to one |
| LOW_TEX runtime mode operands | 18 per build | 19; extra texture-loading context forwards unchanged mode |

PSUC page navigation is a feature addition, not just relocation. TWindowList primary vtable 8D2C0C slots 85/86 and 93..96, TWindowSelectActivityLog 8D38B4 slots 85/86: see [keyboard profile research](SETTINGS-KEYBOARD-PROFILES.md) and its verifiers. The fixed PRIOR/NEXT tokens reach actual page-sized list movement; slot 92 feeds both directions under the 0x400 mask and is initially zero. Do not guess its intended key. Consider independent offline usability backport with Track A; never transplant the PSUC record layout or its absolute addresses. Track D owns input routing, Track I the settings editor.

Other settings evidence is recorded in [#119](https://github.com/s-ilent/psu-shell-dev/pull/119) (server-save/motion), [#120](https://github.com/s-ilent/psu-shell-dev/pull/120) (texture/shadow), [#125](https://github.com/s-ilent/psu-shell-dev/pull/125) (player distance/AA), and [#133](https://github.com/s-ilent/psu-shell-dev/pull/133) (legacy display/text). These are research receipts, not proof that all changes in PSUC are identified. No runtime admission or backport in this batch.

The [H24 historical audio correspondence](../../docs/agents/track-h/H24.md) preserves the earlier F07 decoder/request publication evidence for this distinct image. See the [archive reconciliation](../../docs/research/archive-listener-and-grouped-audio.md) for scope. No fresh PSUC binary verification or audio feature admission.
