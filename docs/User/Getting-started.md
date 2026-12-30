# Getting started

The primary target is the 32-bit AOTI Offline executable. Check [feature status](../../PUBLIC-PREVIEW.md) before testing other executable profiles.

## Installation and configuration

Use a single verified plugin build. Place `dinput8.dll` and `psu-fix.ini` beside the game executable. Back up your settings first. Optional SDL3 controller support requires a matching x86 SDL3 runtime and its license.

Use the matching `PSUSettings.exe` to edit game settings and the plugin configuration. See [the Settings App guide](../SETTINGS-APP.md). Experimental graphics and timing features are disabled by default.

If a feature fails, check `psu-fix.log` for executable profile, requested and applied settings, and capability errors. Redact private paths before sharing logs.

Close the game before uninstalling the plugin. Remove only the files it installed and restore your saved settings if necessary.
