# D25 — AOTI online controller ABI evidence (read-only)

This is preparatory compatibility research, not an enabled executable profile or a restart of deferred Track F. Do not delay the offline integration gate.

## Supplied reference

Both `PsuIlluminus.exe` and `PsuIlluminus_Clementine.exe` in the supplied Illuminus archive are 9,166,848 bytes with identical SHA-256 `7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd`. PE32/i386, preferred base 0x400000, linker 7.10, timestamp 2008-11-17. This is a specific supplied online-client image, not evidence about every Clementine release or the original PSU executable. The archive also contains the known offline executable, option.exe and online.exe (no corresponding exact controller mask/accessor signatures in those latter two). Original PSU game executable is absent.

Important: first unnamed section at 0x401000 has flags 0xC0000040 (read/write initialized data, no execute flag). Readable disassembly and action data are present, but its loader behavior/DEP compatibility and provenance as a reconstructed image have not been established. No runtime claims.

## Direct owner ABI

| Native operation | Offline CALL / target | Online CALL / target |
|---|---|---|
| Initialize | 0x773279 / 0x777BF0 | 0x7568E5 / 0x75A130 |
| Update | 0x7733B9 / 0x777CB0 | 0x756825 / 0x759D10 |
| Shutdown | 0x77330C / 0x777C80 | 0x75667B / 0x75A180 |
| Vibration start | 0x7735C2 / 0x778960 | 0x75679D / 0x759BE0 |
| Vibration stop | 0x7735EB / 0x778A90 | 0x7567B5 / 0x759CD0 |

Offline state base 0xA71400 -> online 0xA559A8. Online accessor 0x759860 takes a stack index, checks 0 <= index < 2 and uses LEA (index*9)*4; invalid index returns slot zero. Native transport records at 0xA558A0 (stride 0x84, two entries ending immediately before action records); two 0x24-byte native action records at 0xA559A8. The first 72 bytes are file-backed zeros in writable section. Online HWND 0xA50D34 verified at cooperative-level setup 0x759F5B (flags 5, COM slot 13). Initial HWND zero is file-backed. Enumeration 0x75A130 initializes two slots, resets enumeration count 0xA55898 and calls attached-only class-4 COM enum. Shutdown 0x75A180 loops twice, internal release takes index in EDI; use outer no-argument cdecl boundary instead. Higher-level constructor/destructor store owner vtable 0x842298. It has the five verified entries 0x756790,0x7567B0,0x7567D0,0x7566A0,0x756890. No recovered RTTI name for this owner claimed (preceding COL pointer zero).

Update at 0x759D10 polls COM slot 25 and reads DIJOYSTATE2 (272 bytes, slot 9). Strides 0x84 transport/0x24 actions; old held at +0, new held written at +0, complement +4, pressed +8 and released +0xC derived by XOR/AND at 0x759E89. Movement and camera pairs +0x10/14/18/1C written via x87 stores. Presence bit +0x20 set at 0x75A065. Neutral reset 0x759880 clears fields and sets complement all ones; optional DL clears presence. Update caller 0x756820 preserves this in EDI, loops four higher-level indices but only queries first two physical records; accessor 0x759860, presence bit test, unchanged index dispatch to 0x7567F0 at 0x75685F. Analog consumer 0x7566E0 uses both pairs and negates Y before passing to 0x745100. Digital consumer 0x756730 masks bits using table 0x842218. Original button mapping table at 0x842548 contains exactly the shared 16 action masks, followed by four zero entries; 0x759AE0 constructs the native button map from original settings. Thus the shared CaState, ca_masks and fusion policy have a matched static input contract without sharing addresses.

Rumble wrappers 0x756790/0x7567B0 preserve same stack argument order and magnitude*100; caller cleans 8/4 bytes after native cdecl call then returns AL=1 and ret 8/4 for original wrapper. Online targets use 0x84-byte transport records, +0x2C device, +0x30 effect, +0x7C actuator count and +0x80 active byte. Start flags 0x20000140, 0x80000000 and stop via effect vtable +0x20 verified. All five candidate outer CALL edges compatible with the existing direct backend signatures at static ABI level.

## Reproduce and boundaries

`python research/aoti-online/verify_controller_abi.py PsuIlluminus.exe PsuIlluminus_Clementine.exe`

Local verifier passed the pinned online image: five CALL edges, 31 instruction spans, exact action masks, writable native record initialization, HWND and vtable. Offline image rejected by hash. Source verifier Git blob fc45726e678127f5317b027cf58706054db33260. The matching alias is byte-identical. This is not an actual mapped-memory/Windows/DEP test.

The online profile still needs the entire shared input lifecycle (factory, keyboard, mouse, COM adapters, focus), executable selection/guards, combined checked patch transaction and runtime acceptance. Do not enable the online feature by transplanting only these addresses or weakening executable checks. Original PSU needs its own reference and analysis. No changes to runtime, build, profile selection or settings in D25. D24 remains the tested offline integration candidate.
