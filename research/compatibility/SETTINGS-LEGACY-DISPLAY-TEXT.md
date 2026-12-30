# Legacy display/text settings and original form resources

Refs #44/#82. Supplements SETTINGS-FINAL-CONSUMERS.md, OPTION-UTILITY.md and cross-profile AA receipts. Original supplied option.exe and three distinct game binaries; online-named aliases identical. Addresses are preferred-image VAs, not portable runtime hooks. No game/utility execution or settings writes.

## Hidden antialiasing control

The embedded binary Delphi form contains TGroupBox GroupBoxAntialiasing at 0x4B7923, caption アンチエリアス (antialiasing). Its property stream explicitly contains length-prefixed Visible, value tag 8 (vaFalse), followed by the end-of-properties marker. Three child TRadioButton controls RadioButtonAntialiasingOff/x2/x4 have original captions OFF/x2/x4, tab orders 0/1/2. The group is hidden in the serialized form, not absent or merely disabled. Component table at 0x49DA80 maps the group to graphics-form +0x364, children +0x368/+0x36C/+0x37C. The latter is separated by the post-effect component entries. Localization references to the group and children do exist; no evidence here of a runtime visibility override. Do not infer release history or why the feature was disabled. Combined with no ANTIALIASING key literal in the utility and prior native zero-multisample receipts, this is stronger evidence of unfinished or disabled original AA. The preset's +9 byte is not a working INI setting. Our MSAA policy remains independent.

The player clipping TrackBarClippingPlayer at 0x4B7329 (graphics form +0x344) has Max=2 and no serialized Visible=False. Unlike AA, the player clipping option is present in the original form; this is not proof of a functioning game-side setting.

## COLOR_MODE has a genuine launcher consumer

Utility reader at 0x4055DC..0x40565C supplies default zero and normalizes nonzero to one, stores main-form +0x374. The writer at 0x4068A2..0x4068E8 serializes the boolean. Main-form ComboBox2 +0x2F8 holds the colour choice (16bit/32bit strings 0x49A832/0x49A838). At 0x4040DC..0x404107, the selection index maps to +0x374. This is distinct from the graphics subform offsets.

Only two direct callers of resolution-list builder 0x404694: 0x402C08 passes the stored +0x374 value during form refresh, 0x40481C passes the colour combo selection after the resolution/colour-change path. Builder accepts form and mode as two stack args (caller cleanup). Clears adapter and DEVMODEA buffers; loads USER32, optionally resolves EnumDisplayDevicesA, uses first enumerated device when available and a default-device fallback if the API cannot be resolved. Enumerates display settings via thunk 0x4990E0 -> IAT 0x4ACABC (EnumDisplaySettingsA). At 0x404775/0x404783 and the corresponding fallback branches it calls 0x404540 (EAX=form, EDX=16 or 32) according to selected mode. Mode other than 0/1 does not take either branch. No claim that every possible adapter failure is gracefully handled.

0x404540 compares DEVMODEA +0x68 (bits per pixel) to requested depth, +0x6C/+0x70 (width/height) to each table entry, +0x78 (display frequency) to the specified frequency or 0/1. Adds a unique formatted width x height string to the resolution list. The exact 21-DWORD table at 0x49A5D0 contains six triples and a zero sentinel:

| Width | Height | Nominal Hz |
|---:|---:|---:|
| 640 | 480 | 60 |
| 800 | 600 | 60 |
| 1024 | 768 | 60 |
| 1280 | 960 | 60 |
| 1280 | 1024 | 60 |
| 1280 | 720 | 60 |

Thus launcher colour choice affects which original resolution options appear. It does not by itself establish the created game backbuffer format; don't equate this table to the separately modified runtime resolution table in the supplied reference.

## Three-build game-side colour/wrap evidence

| Field | Offline | Online-named | PSUC |
|---|---|---|---|
| COLOR_MODE config +638h | A6B0F0 | A4F798 | A87BA0 |
| WORDWRAP config +640h | A6B0F8 | A4F7A0 | A87BA8 |
| Colour raw code operands | 3 | 3 | 3 |
| Wrap raw code operands | 6 | 4 | 4 |

All observed literal accesses are reader/normalizer. All other file-backed PE sections have zero exact DWORD occurrences of those two field addresses in each image. All 279 direct configuration-getter call candidates across three builds have no literal 0x638 or 0x640 in the first 32 bytes after the call. Bounded byte search, not dataflow proof; indirect aliases, arithmetic, register copies and runtime writes are not excluded. All normalize colour to 0 or bit 0x10; wrap remains a normalized boolean. The original game-side final-format proof is offline only; do not infer other-build device-format equivalence from the negative field search. No positive game consumer established in any of the three.

## WORDWRAP utility and a misleading resource caption

The option reader at 0x4056EE supplies default 1; comparison at 0x405755 accepts exactly 1, writes main-form +0x3B4. Writer 0x40698E..0x4069DA serializes equality to 1. 0x402D6A sets the check state of main-form +0x350, and 0x404EEB reads its check state to +0x3B4. The component table at 0x49C91C identifies +0x350 as CheckBox4, whose embedded DFM caption at 0x4B6367 is グローバルフォーカスサウンド (Global focus sound), not word wrap. A separate CheckBox5 has a word-wrap caption in the form resource; do not use those initial captions as evidence of INI binding. Runtime caption assignments at 0x4035E0 -> 0x407444 (group 2/index 0x19) and 0x408F46 -> 0x407444 (group 3/index 0x13) lead to setter 0x44157C with CheckBox4. The localization lookup reads main-form +0x3DC, then calls 0x401A4C -> 0x40C674. Literal text.bin at 0x49A840 is used in loading code at 0x402A3C. Actual external text.bin absent from supplied five-entry archive; cannot establish final displayed caption. No inference that WORDWRAP controls audio or that original utility displays the embedded caption in actual use.

## Text input false positive independently excluded

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| TTextInput vtable | 8AF7E8 | 898528 | 8CA3C0 |
| Constructor | 4C0580 | 4C0440 | 4C4840 |
| Initialization | 4C11D0 | 4C1080 | 4C5480 |
| Owner pointer | D5D880 | B63A90 | B9D480 |
| Text fitting call | 5758F3 | 5761A2 | 583272 |
| Helper | 4BFFA0 | 4BFE60 | 4C4260 |

RTTI primary COL and type descriptor confirm TTextInput. Constructor publishes its own pointer and invokes initializer. First 79 bytes of initializer identical across profiles, explicitly setting +640h=640 and +644h=2. Text fitting caller reads the same separate object global, null fallback first argument 0, second -1, otherwise two fields. EAX=text, two stack arguments, caller cleanup. Earlier offline helper inspection established glyph widths, newlines/control codes and truncation; this verifies the corresponding call and owner in other builds, not full helper-body semantic equivalence. These fields are not configuration +640h/+644h. Preserve legacy settings pending actual runtime evidence; no new patches.

## Verification

Run python3 research/compatibility/verify_legacy_display_text.py /path/to/reference.zip /path/to/PSUC.exe

Local PASS: 18 option code/resource spans, two resolution-builder edges by census, six mode triples, four key-reference receipts, hidden AA group and checkbox metadata; 11 game spans plus three identical 79-byte init receipts, six constructor/helper call edges, three RTTI identities, nine colour and 14 word-wrap code occurrences with zero additional non-code section hits, 279 bounded getter windows. Exact executed script blob 1e9f60228770d82831b5f0d18565d586fc63ddbe. Manual wider semantics are not all individual verifier assertions. No binaries or assets committed, no Windows/game tests, no changes to INI/schema/runtime. Further progress on final consumers requires distinct retail references, external localization data or controlled runtime instrumentation; retain conservative labels and avoid treating absence of direct references as absolute proof of inertness.
