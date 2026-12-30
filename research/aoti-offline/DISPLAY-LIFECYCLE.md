# Native display reconfiguration boundary (E25)

Static receipts for the pinned AOTI offline executable, not a new patch or a Windows run. Run `python research/aoti-offline/verify_display_lifecycle.py /path/to/PsuIlluminusOff.exe`.

| Address | Native evidence |
|---|---|
| `75F1A8` | Sets pointer at `A6C774` to the native 56-byte presentation parameters at `A6BEF8`. |
| `75FDAB` | Final IDirect3D9 CreateDevice (vtable slot 16); branches on negative HRESULT. |
| `75E24F` → `7213D0` | Initialization passes device and presentation pointer (cdecl, caller discards 8 bytes). Callee copies 14 DWORDs to `D6EB20` and stores device at `D6D9E0`. |
| `775AC0` | EndScene then Present; the latter HRESULT is stored at EBP-4. |
| `775AF4`–`775B15` | Recovery requires bit 0 of `A6C7F8`, byte `A71258` clear and nonzero Present HRESULT; sets the byte before Reset. |
| `775B2B` | IDirect3DDevice9 Reset (slot 16) with original parameter pointer. Native code does not branch on the returned HRESULT at this site. |
| `775B30` → `760B00` → `760B50` | Passes 2 to a cdecl wrapper, then ORs it into the DWORD at the object pointed to by `A6C7C0` (thiscall, RET 4). Meaning of the flag's downstream consumers remains open. |
| `49B214`–`49B2D5` | Native creation loop owns five full/half-resolution scene texture/surface pairs; post-create state setter is the existing precision promotion boundary. |

The existing shared lifecycle releases/recreates plugin-owned resources across Reset. It does not establish that all native default-pool allocations, the native window, renderer copies, camera/radar projections and UI dimension caches can be changed together. Changing `D3DPRESENT_PARAMETERS` alone is not a verified native mode transaction; manufacturing a failed Present to force recovery would also set the game's flag. Do not force a second Reset, patch the mode table live or publish a new scene family while other native owners still retain pointers.

Next evidence needed: consumers and clearing of `A71258` and object flag 2, native resource release/recreate ordering, all aliases of scene-family resources, and coordinated window/renderer dimension publication. Resolution and scene/backbuffer precision remain startup choices; existing feature enablement and native capability gates are unchanged. The test build now requests both precision policies at startup, so this is not a prerequisite for testing them. Existing presentation and scene-transaction sanitizer tests remain applicable.
