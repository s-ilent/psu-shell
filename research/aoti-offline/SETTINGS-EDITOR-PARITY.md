# Settings editor parity: distinguish missing defaults from presets

#44 follow-up. The native settings reference TSV and original INI values remain unchanged. The editor previously used the first original controller preset as its missing-key display label and duplicate-validation fallback. The original game instead reads the defaults in the pinned binary's [gamepad1] API calls. Eight exposed fields differ:

| Key | Missing native key | Original preset A |
|---|---:|---:|
| BUTTON_A | 1 | 4 |
| BUTTON_B | 2 | 3 |
| BUTTON_X | 3 | 1 |
| BUTTON_Y | 4 | 2 |
| BUTTON_R2 | 8 | 9 |
| BUTTON_L3 | 9 | 8 |
| STICK2_INPUT_X | 0 | 3 |
| STICK2_INPUT_Y | 0 | 6 |

For example, explicitly setting Y=4 while Cancel is absent used to trigger a false conflict against preset A's Cancel=4; actual Cancel defaults to 1. Explicit Confirm=3 with Attack missing should be rejected (native Attack defaults to 3). Existing hidden button fields and noncanonical numeric strings are not modeled by this exposed-field validation; do not silently rewrite them. Preset A/B/C selection still writes the original preset values only when explicitly requested. Modern SDL3 bindings are separate.

settings/native_defaults.h holds 28 additional known missing-key defaults: five display, two general, four audio and 17 native gamepad. Missing values now display the corresponding choice label; no write occurs on load or render. Native LANGUAGE stays unspecified because the game chooses an OS-language fallback and the launcher has its own English default. The tooltip identifies that distinction in simple terms. Existing 15 graphics defaults and 30 keyboard defaults are unchanged. The original 74-field schema is unchanged, and the actual resolution picker remains the custom mode/override control. Existing explicit blank or unknown values still use the prior display path. No new INI key, backup behavior, or game hook.

The native engine accepts button indices up to 28 and signed secondary axis selectors -8..8, but the reference utility choice table exposes 1..16 and nonnegative axes. Preserve existing values outside these choices. Expansion belongs to the controller owner after coordinated testing, not a silent schema alteration in this parity batch. COLOR_MODE, WORDWRAP and CLIPPING_PLAYER remain unproven consumer links; no removal or stronger help claims.

## Verification

```sh
python3 verify_settings_editor_defaults.py /path/to/reference.zip
```

Local read-only verifier passed all 28 default/section/key/API receipts and confirms all values are legal choices in the unchanged reference schema; eight of 17 controller defaults differ from preset A. A focused C++17 ASan/UBSan harness compiled the actual new default header and the isolated replacement duplicate-validation function with a minimal Field type; all 28 lookups, 17 missing native bindings, false-conflict avoidance and real-conflict rejection passed. This is not a full settings build. Regression assertions added to the existing field UI host test for labels, unchanged presets and missing-value validation. Full ImGui host suite, cross-link and Windows save/readback remain pending. Track E should run those gates before distributing the next settings binary. Original reference TSV Git blob e7cb17c87a7ad74befff2feb76fc5f9a63d62daf, new header 695e257035a8d74287be3af4b1086b1b7d6a154d, verifier 0fb25330916cb76c7fc9f7017c84ed150890d77e.
