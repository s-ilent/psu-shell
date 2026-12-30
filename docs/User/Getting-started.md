# Getting started

The primary target is the 32-bit AOTI Offline executable. Check [feature status](../../PUBLIC-PREVIEW.md) before testing other executable profiles.

## Installation and configuration

Use a single verified plugin build. Place `dinput8.dll` and `psu-fix.ini` beside the game executable. Back up your settings first. The default package includes the matching x86 `SDL3.dll` (SDL3 3.4.22) and `SDL3-LICENSE.txt` for modern controller support; keep the DLL beside the game executable. Native controller fallback remains available.

Use the matching `PSUSettings.exe` to edit game settings and the plugin configuration. See [the Settings App guide](../SETTINGS-APP.md). Experimental graphics and timing features are disabled by default.

### Optional audio and font assets

- The single release ZIP includes the DSOAL/OpenAL Soft add-on under `Optional/DSOAL/`. It is optional, keeping the original sound path available. With the game closed, install only the matched x86 `dsound.dll` and `dsoal-aldrv.dll`, plus **one** `alsoft.ini` configuration (speakers or headphones/HRTF). The pair requires a compatible installed x86 Visual C++ runtime. Do not replace pre-existing wrappers; test in a separate copy if necessary. Keep upstream notices and use the verified paired release rather than mixing DLL versions.
- The baked `psu-font.sdf` pack is included beside `dinput8.dll` in the release ZIP; activating it is optional. Enable `SDFFont=1` in `psu-fix.ini` if you want it. The experimental renderer uses native fonts for unmatched glyphs or absent assets. The source font software is not included.

If a feature fails, check `psu-fix.log` for executable profile, requested and applied settings, and capability errors. Redact private paths before sharing logs.

Close the game before uninstalling the plugin. Remove only the files it installed and restore your saved settings if necessary.
