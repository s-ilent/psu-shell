# Original options utility: presets and settings write paths

Reference is the supplied **option.exe**, SHA-256 `092c0c9d85681ac740534b83f1b67ebdcfa0230aed32a796c53603e1ec62de9f`. All addresses here are preferred-image VAs in this utility, not PsuIlluminusOff.exe addresses. No executable execution or modification.

Reproduce: `python3 research/aoti-offline/verify_option_presets.py /path/to/reference.zip`. The fingerprint-checked script extracts the three initialized graphics records, 33 main-form reader and 35 writer dispatch sites, 17 gamepad records and eight language records. Static signatures and output were checked against the supplied archive. The direct byte scan is restricted to these known routines; it is not a whole-executable call graph or an exhaustive census of all utility dialogs. See [settings-coverage.tsv](settings-coverage.tsv) for option read/write columns and [option-presets.tsv](option-presets.tsv) for the stored values.

## Graphics presets

Initializer 0x402254 (plain RET, no arguments evident) writes three 28-byte records at 0x4A5188/0x4A51A4/0x4A51C0. They are generated at startup, not a static initialized-data table. 0x407B86 calls the initializer. 0x404140/0x404168/0x404190 copy seven DWORDs from a selected preset to form+0x37C; Custom sets byte +0x37C to 3 instead of copying a record. The construction path at 0x402760 copies the middle record; the preset UI refresh at 0x40862C/0x408654/0x40867C calls 0x409BD8 with the corresponding record pointer in EDX and form in EAX. Original radio captions have not been decoded here; A/B/C are positional analyst labels, corresponding to higher/middle/lower quality by values. These are not proposals for modern graphics presets.

| Stored INI key | A | B | C | Offline missing default |
|---|---:|---:|---:|---:|
| INT | 1 | 2 | 2 | 2 |
| RATE | 0 | 0 | 1 | 0 |
| LOW_TEX | 0 | 0 | 2 | 0 |
| CLIPPING_SCENE | 2 | 2 | 1 | 2 |
| CLIPPING_OBJECT | 2 | 2 | 1 | 2 |
| CLIPPING_ENEMY | 2 | 2 | 1 | 2 |
| CLIPPING_PLAYER | 2 | 2 | 1 | 2 |
| CALC_MOTION | 1 | 1 | 0 | 1 |
| POSTEFFECT | 1 | 1 | 1 | 1 |
| LOD0 | 32 | 16 | 12 | 16 |
| LOD1 | 32 | 20 | 15 | 20 |
| LODBUF | 32 | 12 | 8 | 8 |
| MIPMAP | 1 | 1 | 1 | 1 |
| ANISOTROPIC_FILTER | 1 | 1 | 0 | 1 |
| SHADOW_LEVEL | 0 | 0 | 0 | 0 |

Noteworthy: the middle preset is close to the offline defaults but LODBUF is 12 instead of 8. The upper preset uses 32/32/32 for LOD0/LOD1/LODBUF, 60 FPS nominal, and still disables native shadows. The lower preset uses medium effect detail and medium clipping, compressed textures, and CPU motion. It is not the lowest possible value for every field. POSTEFFECT and MIPMAP are enabled in all three. Record offset +9 holds values 2/1/0, but the main-form read/write sequence skips ANTIALIASING entirely; do not interpret these as saved AA settings. Resource names RadioButtonAntialiasingOff/x2/x4 exist, but control reachability and any other writer remain unverified. Do not claim native AA is functional based on those names.

Internal record offset +1 stores INT-1; +2 stores 2-RATE. The writer at 0x406A06 increments INT and at 0x406A79..0x406A80 reverses RATE. Other 15-key preset fields serialize directly from their member values. Native clamp receipts at 0x405CA0, 0x405D30, 0x405DBC prove the utility clamps high LOD to 6..64 and the other two to 0..32; expanding game limits does not automatically expand the original options utility. The original utility's middle preset supplies missing graphics values (except direct/default transformations and clamping). Utility and game defaults must remain separate.

## Main form and INI ownership

Reader 0x404F14 receives form EAX and INI object EDX (saved locals -0x16C/-0x170). It calls the INI object's virtual +8 for integer read or +0 for string read. The writer uses +0xC for integers and +4 for strings. Read sites 0x404F72..0x406165; writer sites 0x4063D5..0x40732A. The 33/35 entries refer to these bounded blocks only; separate input dialog loops use the same abstraction. Actual Windows API thunks 0x498BF8 (GetPrivateProfileStringA IAT 0x4AC324) and 0x498D78 (WritePrivateProfileStringA IAT 0x4AC424). String read method 0x476AE4 passes the stored filename from self+4, a 2048-byte local buffer, default, key and section; RET 8. String write method 0x476B44 passes filename, value, key, section to the write thunk, tests return, and raises through utility error handling on failure; RET 4. Full class hierarchy and integer conversion helpers not yet reconstructed.

- RESOLUTION utility default 0; out-of-range values are reset to slot 0 at 0x405557..0x405562. WINDOW_MODE default 0 and nonzero normalized to 1. COLOR_MODE utility default 0 (16-bit), whereas offline missing default is 1 (32-bit). Preserve the offline default in our editor.
- VSYNCWAIT: read path 0x4056C3..0x4056E8 selects true if raw value is 1 **or** window mode is nonzero. Write path 0x406908..0x406965 forces 1 for nonzero window mode even if its stored control is off. This confirms a utility rule, not a runtime D3D constraint. The replacement editor need not reproduce it without proof that the game requires it.
- WORDWRAP utility default 1, equality-to-one at 0x405755..0x405767. Runtime text behavior remains open.
- Audio: BGM and SE utility defaults 1; STICKY_FOCUS also defaults 1 at 0x40606D, unlike the game's default 0. BUFFER_TYPE utility internal mapping 1=DEFER, 2=HARD, 3=SOFT, 0=DEFAULT or other; compare branches 0x4061CA..0x4062A4 and write dispatch 0x4071D5..0x40732A. This differs from the game's internal enum (0/1/2/3); serialized names are identical.
- VER is explicitly written with 0x2774 (10100) at 0x4063A0..0x4063D5; game missing default 100. PASSWORD, SERVERSAVE, CHATLOG, MOUSE_OPERATION and five path values also round-trip through the main form. Utility owns broader configuration than the new editor; retaining unknown keys is essential. No behavioral conclusion about server/password settings is made here.
- LANGUAGE is writer-only in the main-form pair: 0x406518 calls 0x401B74, then string write at 0x40655D. Getter indexes an eight-record table at 0x49A170, stride 20, via global index 0x49A20C. Language selection at 0x401AEC..0x401B44 compares a candidate code and falls back to system language matching, then index 1. Table codes J, AE, F, G, empty, CS, CT, empty. Two empty entries are not additional supported languages. Utility UI localization vs game resource availability is a separate question.

## Gamepad presets

Table 0x49FCF0, 17 records of 32 bytes, count at 0x49FF10. +0/+4 hold current/editing binding values, +0xC distinguishes axes (1) from buttons (0), +0x10/+0x14/+0x18 are the three presets, +0x1C points to the INI key. At 0x40BC80 a signed byte stack argument selects the preset; loop 0x40BC98 copies that column to +4, advancing both pointers by 32, plain RET (caller cleanup). 0x40BC48 copies +0 to +4; 0x40BC64 copies +4 to +0. Reader 0x40BEB0 uses preset A as missing default (+0x10), loops via 0x40BF30 and clamps against the number of available choices; writer 0x40BE20 iterates +0 at 0x40BE70. All 51 preset values agree with the current embedded schema; no changes needed. The offline game's separate native missing defaults are not identical. BUTTON_SELECT and the four BUTTON_NOT_USE keys are not in this utility table. Keyboard preset/reset and online.exe individual writers are still pending.

## Acceptance and limits

The exact verifier Git blob c7fe385dc8ac8d35f0a92714b28deb59e5062048 passed locally against the supplied archive. The main-form call-site table was additionally reviewed in objdump disassembly. No runtime launch or save was attempted. No changes to settings UI, plugin or game. Preserve all existing unknown keys. Keep detailed evidence in this document; concise user-facing tooltips should describe visible behavior rather than the utility's internal fields.
