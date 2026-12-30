# D27 — Shared input lifecycle correspondence

Follow-up to [D26 controller ABI](CONTROLLERS.md). Pinned PSUC.exe and distinct AOTI online PsuIlluminus.exe only. Original PSU remains unprovided. Offline is the implemented baseline; the 11 existing lifecycle wrappers in modules/input_lifecycle.inc remain unchanged.

## Native boundaries

| Boundary | PSUC patch VA / length | Online patch VA / length | stdcall argument bytes |
|---|---|---|---:|
| Factory | 774FA7 / 5 | 7473D7 / 5 | 20 |
| Factory release | 774FB9 / 6 | 7473E9 / 6 | 4 |
| Mouse create | 784D81 / 11 | 757DD1 / 11 | 16 |
| Mouse release | 784DD1 / 6 | 757E21 / 6 | 4 |
| Mouse state | 784E1B / 9 | 757E6B / 9 | 12 |
| Joystick create | 786EB0 / 17 | 759F30 / 17 | 16 |
| Joystick state | 786D28 / 16 | 759DA8 / 16 | 12 |
| Joystick release | 78703F / 6 | 75A0BF / 6 | 4 |
| Enum devices | 7870E1 / 27 | 75A161 / 27 | 20 |
| Keyboard create | 787146 / 6 | 75A1C6 / 6 | 16 |
| Keyboard release | 7871E4 / 6 | 75A264 / 6 | 4 |

All preferred-image VAs. Actual file bytes checked independently for each image. DirectInput8Create factory thunk PSUC 80D56A -> IAT 86D05C; online 7E068A -> IAT 83F05C. Resolve the PE import descriptor and hint/name, matching dinput8.dll!DirectInput8Create, not merely the thunk byte shape. Factory globals A89140 / A50D38; instance A89138 / A50D30; HWND A8913C / A50D34. Keyboard device A8DEE0 / A55AD0. Factory IID, mouse and keyboard GUIDs all match the offline evidence.

The optimized native sites differ from offline: all ten indirect calls already push the COM object, and the two-byte vtable load is removable when replacing the three-byte indirect call with a five-byte direct call. Preserve *all* intervening bytes in original order (including enum count reset and stack-relative LEAs that construct joystick arguments). The same-sized replacement leaves continuations unchanged. Preserve native surrounding null checks, HRESULT tests, unacquire and effect-release operations; do not replace effect Release with joystick Release. Factory direct CALL requires no prefix. Mouse native buffer length 20; joystick 272. Mouse GetDeviceState remains slot 9, and native reacquire remains slot 7. Keyboard polling is intentionally not a new observer hook, matching offline coverage. Enum callback 787060 / 75A0E0 returns with ret 8 and copies the GUID by value to the native create helper.

## Evidence and limitations

```sh
python research/compatibility/verify_input_lifecycle.py /local/PSUC.exe /local/PsuIlluminus.exe
```

Observed PASS on each pinned image: eleven exact site spans, eleven exact caller-context spans, three GUIDs, named factory import and eleven same-length candidate replacement spans using a dummy rel32 destination. The script is read-only and uses the PE section map. The cleanup column is derived from the original argument pushes and existing wrapper contracts; it is not a fresh compiled-wrapper execution test. No runtime patch writes, no executable output, no broadened hash gate. Source verifier local Git blob 6122b35be6e5d71a379786ab2dc96683716a4741. D26 controller owner spans remain independent.

Next integration dependency: per-profile selection of globals and thunk, staged context/signature guards and input callback admission through E's shared transaction. Do not compile offline constants into a live online wrapper or infer admission from the read-only receipts. Need combined mapped plan, x86 link, and physical Windows acceptance. Existing first-section non-executable characteristic caveat remains. No new settings, dependencies or hooks installed here.
