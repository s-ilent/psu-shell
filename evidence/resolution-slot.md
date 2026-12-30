# Track A: in-memory resolution slot (AOTI offline)

> Historical implementation receipt: custom resolution table selection. Current landscape sizing, native resolution selection and physical-raster UI policy are described in the [display contract](../FRAMEWORK.md#resolution-slot-versus-feature-eligibility).

The six width/height pairs begin at VA `0x859D2C` (file offset `0x45892C`). Native window construction at `0x75E7BA` and graphics initialization at `0x75F114` both check the settings index against 6 and index the same table at stride 8; the latter writes width/height to `0xA6C750/54`. Out-of-range native indices use slot 0. Both paths were checked on the two local reference executables.

`[Display] Width=0 Height=0` (separate lines) preserves the existing table. A nonzero pair must be 16:9, 1280x720 through 7680x4320. To select the overridden raster, set the native resolution index to 5. The patch transaction verifies both indexed readers and all six original pairs, accepting only the known restored 720p or supplied 4K table. It claims one eight-byte data span at `0x859D54`, feature 7; it does not patch any native instructions, files, desktop mode or D3D present parameters. Slots 0–4 are untouched. Unknown or already customized tables are rejected. Invalid configuration fails closed according to the existing framework contract.

Physical resolution remains the native engine's responsibility. This is not an arbitrary-aspect UI implementation, live resize, or configurable UI scale. Track C/E should review ownership of the shared Display configuration before merging.

Host verification: `python test_framework.py --exe <reference.exe> --baseline <v0.36 source>` for each supplied reference. Includes 64 override combinations, 48 table-byte corruptions, two reader corruptions, rollback, invalid settings, and default parity. Windows validation required: select 1280x720 in the launcher, request 2560x1440, check both engine and backbuffer dimensions via existing ImGui, open small and large map and menu, then restart with zero pair and verify native resolution. Verify fullscreen separately; device support is not inferred from dimensions.
