# Legacy native INI values: effective semantics and preservation

#44 research handoff to Track I (#60), with native input coordination through D (#4). Audited editor at 6e7b807de294fbe6ced5cdad4e2f7571327726eb. This batch does not modify settings application code, plugin parser, original values, or save policy. Track I now owns application implementation.

## Keep raw values and effective values separate

The native game uses GetPrivateProfileIntA for the 22 gamepad keys; the editor reads strings via GetPrivateProfileStringW and compares explicit strings against canonical choices. New edits should remain canonical, but unchanged values need not be canonical. Do not normalize all existing fields during load/save. The original engine accepts values beyond the original utility menu (button indices 1..28, axes -8..8). It also applies setting-specific normalization to numeric API results. As examples, unsigned RESOLUTION is capped at 5 (0x759204), WINDOW_MODE is nonzero -> 1 (0x759258), COLOR_MODE nonzero -> 0x10 (0x75926A), VSYNCWAIT nonzero -> 8 (0x75927B), WORDWRAP unsigned nonzero -> 1 (0x75928E), RATE signed clamp 0..2 (0x759333), INT signed clamp 1..4 (0x759387). Negative inputs to signed/unsigned clamps are not equivalent. These are post-API transformations, not rules for parsing raw strings.

## Confirmed editor validation gaps

At the audited commit, settings/schema.h validate_gamepad compares strings from exposed fields (including recovered missing-key defaults). Thus two strings denoting the same physical index can evade the duplicate check. In particular, an existing noncanonical value can remain untouched while another binding is explicitly assigned the canonical string for the same numeric index. The exact Windows interpretation of each alias should be checked with the same GetPrivateProfileInt API as the game, not a speculative std::stoi/base-0 parser. Numeric zero aliases, malformed/empty values, whitespace, signed values, quoted values, decimal leading zeros and hexadecimal are Windows acceptance fixtures, not claimed measured results.

More importantly the game reads all 22 fields, while the editor validates only 17. BUTTON_SELECT and BUTTON_NOT_USE_1..4 are absent from the editor schema and can collide with visible mappings. The latter four have zero masks, so a later assignment can erase a real action. Numeric model examples using native API results:

| Effective overrides (all others missing) | Final result |
|---|---|
| None | Cancel=1, Confirm=2, Attack=3, Photon Art=4 |
| BUTTON_NOT_USE_1=1 | Button 1 has zero mask; Cancel erased |
| BUTTON_SELECT=2 | Button 2 mask 0x40 replaces Confirm |
| BUTTON_A=3 | Attack replaces Cancel on button 3 |
| BUTTON_A=28, BUTTON_B=29, BUTTON_X=-1 | Cancel bound to 28; Confirm and Attack unassigned |
| STICK2_INPUT_X=-8, STICK2_INPUT_Y=9 | Axis X reversed slider 2, Y disabled |

The new model verifies every one of the 22 actual reader instructions (key, default, API and destination), both mapping spans, and native mask order. Bounded .text literal scan for each config destination returns only its reader store operand. This corroborates that the known mapping uses getter-relative access rather than direct globals; it does not prove absence of all aliases or intermediate transformations. Numeric model consumes API results; it does not emulate Windows profile parsing, device enumeration or SDL3.

Recommended I/D implementation: preserve raw strings and missing-state representation. When an original binding changes, build the actual staged INI using the existing safe-save pipeline and obtain numeric values for all 22 native keys from the Windows profile API. Compare physical indices and final masks using the native ordered mapping, not string equality or the original utility's presets. Report new collisions or missing essential actions (Confirm/Cancel) caused by an edit; provide explicit diagnostics for pre-existing hidden collisions without silently changing hidden keys. Do not block unrelated graphics/general edits because a legacy controller configuration is unusual. A pre-existing invalid configuration is not evidence that a user's controller is connected or that SDL3 is broken. Modern SDL3 actions remain independent; no new DirectInput UI requested. Apply only at validation/preflight, never on each draw frame.

## Missing-value sentinel collision

settings/config_win32.h read_field uses a fixed default marker and returns nullopt whenever the API returns that text. If an actual stored string equals the marker, the editor cannot distinguish it from absence and may show the wrong state. A simple candidate fix: when the first returned value equals the marker, retry with a distinct marker; only classify as absent if the second result equals the second marker. Preserve existing length/truncation guards and whole-file stale checks. This is an identified source-level ambiguity; Windows execution of this edge case remains pending. Do not replace the native profile reader with the plugin parser: their encoding and grammar differ.

## Save boundary and acceptance fixtures

The editor already copies native bytes to a same-directory temporary file, writes only edited keys using WritePrivateProfileStringW, flushes and checks all exposed values, then atomically replaces the file without a backup. Preserve that path. Semantic equality of exposed values is not a byte-for-byte preservation guarantee for hidden keys/comments under Windows profile APIs. Plugin saves use a different located INI parser and writer; do not impose native Win32 numeric aliases on its stricter grammar. Two INI replacements are individually atomic, not a joint transaction, as existing source notes.

Use isolated temporary synthetic fixtures, never the maintainer's real configuration or credential data. Pending cases for the existing Windows self-test:

- Mixed-case section/key, explicit empty keyboard binding, missing keyboard binding, unrecognized token: unrelated edit retains effective values and does not materialize missing keys.
- Fixed sentinel literal in an existing exposed field: read as explicit string, preserve across an unrelated edit, then reset explicitly and confirm absence.
- All 22 native gamepad fields, hidden SELECT and zero-mask collisions: compare actual numeric API results and final mask map; editing a visible binding must not silently erase an essential action.
- Decimal leading zeros, plus/minus, hexadecimal, trailing text, whitespace, quotes and overflow: record actual native API numeric interpretation before deciding alias policy. Do not require the game to accept every example. Preserve unchanged raw values.
- Existing valid native values 17..28 and reversed secondary axes: preserve on unrelated edits; do not coerce to a listed utility choice.
- Native ANSI and UTF-16 fixtures, unknown keys/sections including synthetic hidden system/server values: compare effective readbacks before/after and retain existing no-backup/temp cleanup checks. Do not expose or contact legacy endpoints. Do not claim byte-exact native preservation solely from profile readback.

## Verification

Run `python3 research/aoti-offline/verify_native_legacy_values.py /path/to/reference.zip`. Local run PASS on the supplied pinned executable: 22 exact readers/defaults/destinations, 22 bounded literal scans, two mapping spans, 20 masks and six numeric model cases. Exact script Git blob 07f39ac03826dcb6582ee8d0907c0acd6565486e. Model tests are not Windows or game runtime tests. No app code change or new test executable requested from the maintainer; extend the existing Track I acceptance suite.
