# F01 — Supplied PSUC (Clementine) rendering adapter

Pinned supplied PSUC.exe: SHA-256 e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda, image base 00400000, image size 008F5000, entry RVA 003F9B16. PSUC is the newer supplied Clementine revision, not an older AOTI-era build. This is not a claim about the current Clementine release.

## Native contract

All preferred-base VAs below were checked with objdump -D -Mintel on the supplied executable. The first raw section is unnamed and its file offset equals its RVA. The host test uses that property of this pinned input, not a general PE loader.

| operation | patch span | original argument contract | preserved continuation |
|---|---|---|---|
| final CreateDevice | 7753F2 +7 | out, params, behavior, hwnd, type already pushed; push adapter (EDX), factory (EAX) | 7753F9 tests EAX, branches to failure |
| BeginScene | 785308 +6 | device already pushed | 78530E ret |
| EndScene | 785318 +6 | device already pushed | 78531E loads device for Present |
| Present | 785323 +14 | push four null arguments and device (EAX) | 785331 native flag/HRESULT recovery |
| Reset | 78535D +6 | reset parameters already pushed, push device (EAX) | 785363 native recovery callback |
| final Release | 775C99 +6 | push device (EAX) after native null guard | 775C9F clears pointer |

The existing typed stdcall hooks have corresponding 7/1/1/5/2/1 argument counts, preserve nonvolatile registers and return the original COM HRESULT/refcount. Volatile ECX/EDX vtable loads replaced by typed hook dispatch are not live across original COM calls. In particular the Reset guard writes CL to the recovery flag before the patched span. No patch to the probe device (CreateDevice 77536B, GetDeviceCaps 7753A1, Release 7753AC, clear 7753AF). Factory A888C0, device A89130, original presentation params A888C8, reset-parameter pointer A89144. Do not substitute one for the other.

## Test

From repo root, check the supplied executable hash first:

    sha256sum /path/to/PSUC.exe
    cc -std=c11 -Wall -Wextra -Werror tests/clementine_render_host.c -o /tmp/psu-clementine-render-test
    /tmp/psu-clementine-render-test /path/to/PSUC.exe

Observed: 6 adapters, 18 guards, 291 individual byte mutations, 6 stage failures PASS.

The host harness checks exact original bytes, preserved prefixes, rel32 decoding and padding, rejects each changed guard or patch byte before staging, and injects a failure at every stage. No native code execution, Windows DLL build or real transaction commit. A stage failure requires the caller to discard the entire plan, as in the existing shared transaction. Keep executable local.

## Integration

The new include implements the six-site preparation callback but is intentionally not invoked by the current offline-only installer. Track E/F must add runtime executable identification and capability selection before wiring this into the existing FEATURE_RENDER owner. Unknown and unsupported clients remain forwarding-only. Do not enable offline graphics, overlay, timing, input, audio or UI consumers merely because rendering callbacks can be attached. Audit native access separately; the current input guards include literal offline VAs, profile_config.inc initializes fixed offline arrays, settings/install_paths.h remains offline-only. Preserve the compile-time constants required by existing naked assembly until their respective consumers are migrated.

Next: integrate capability isolation and the actual shared transaction harness, then port genuinely profile-independent graphics policies with Windows/local validation. Do not infer permission to use a mod on a live server.
