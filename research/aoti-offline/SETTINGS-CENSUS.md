# Native settings coverage census

Reference: owner-supplied AOTI offline archive, SHA-256 as pinned in verify_settings_native.py. This is a reader census, not a claim that every setting has a meaningful runtime effect. The supplied option.exe hash is 092c0c9d85681ac740534b83f1b67ebdcfa0230aed32a796c53603e1ec62de9f. Both option.exe and online.exe import GetPrivateProfileStringA and WritePrivateProfileStringA; their individual read/write and preset paths remain to be traced.

## Coverage

[settings-coverage.tsv](settings-coverage.tsv) records 95 distinct keys: 55 integer API calls, nine direct string calls, 31 keyboard table entries. All 74 existing editor schema rows match the native readers; 21 extra keys are not exposed. There are no new UI controls. Missing defaults are distinct from option.exe preset values. Destination VAs refer to the offline binary. For keyboard rows, destination is the binding table's decoded key field; for BUFFER_TYPE it is the parsed mode, not the temporary string buffer. Constructed path defaults are marked as such; literal server strings are not reproduced in this ledger. The census covers the identified direct API calls and table, not arbitrary indirect consumers or other executables.

The startup routine 0x758540 calls 0x7587E0 at 0x758635 with a path to PsuIlluminus.ini; the latter returns AL and uses the supplied filename at EBP+8. The block finishes with a normalization call at 0x759096 -> 0x7590B0. Original offline executable imports GetPrivateProfileIntA at IAT 0x8531DC, GetPrivateProfileStringA at 0x8530E0. The offline import directory has no WritePrivateProfileStringA entry; that does not rule out other writer mechanisms. No runtime execution performed.

## Display

- RESOLUTION reads default slot 0. Native unsigned clamp to 0..5 begins 0x759204. 0x75F10B..0x75F14B chooses width/height from six pairs at 0x859D2C and stores 0xA6C750/54, fallback slot 0. The supplied archive has modified slots 0, 3, 5 at 3840x2160; the remaining 800x600, 1024x768, 1280x1024. Do not replace actual table values with original option labels.
- WINDOW_MODE default 0, normalized to 0/1 (0x759258). At 0x75F1ED it copies to 0xA6C7F8; 0x75E4E9 also reads the configuration field. Detailed window styles and reset behavior remain open.
- COLOR_MODE default 1, normalizes nonzero to bit 0x10 at 0x75926A. Final D3D format-selection boundary not yet mapped.
- VSYNCWAIT default 1, nonzero becomes bit 0x8 at 0x75927B. 0x75FD5D..0x75FD7E tests that bit, selects 0 or 0x80000000 into 0xA6BF2C (consistent with D3D presentation intervals, but the device parameter consumer is not yet proven). Existing schema notes original utility forces VSync in windowed mode; verify utility before declaring this a runtime restriction.
- WORDWRAP default 1, normalized at 0x75928E..0x7592DB. The label does not prove how text layout uses it.
- The separately derived config field +0x644 is set to one if RESOLUTION == 5 at 0x758AD8..0x758AF5. Camera/projection readers include 0x488D9F with 16:9 and 4:3 constants. It is not an additional INI key and must not be mistaken for WORDWRAP.

## Audio and system

BGM/SE default on, STICKY_FOCUS off, all normalized 0..1 at 0x759942..0x759A87. BGM and SE are copied by 0x5CB5E6/0x5CB5F6 into runtime bytes 0x9A3AEC/ED. At 0x5CCF75..0x5CCFBA those bytes are compared against results of 0x753ED0 and 0x7545F0; differing values invoke 0x753EA0 and 0x7545C0 respectively (one stack arg, caller cleanup). This identifies real setting propagation; complete playback classification still outstanding.

STICKY_FOCUS is not just a descriptive label: 0x76FB22 calls GetForegroundWindow (IAT 0x853310), compares it to game HWND at 0xA6C76C and, if different, tests config +0x6F4 at 0x76FB33. Zero skips the following path. Related gates 0x76FE33, 0x7705C6 and 0x76F005. At 0x77638F nonzero sets audio object +0x5FC to 1; 0x760EF9 passes a boolean to 0x7FFCC0. Full buffer lifecycle and actual sound playback while unfocused require further investigation.

BUFFER_TYPE reads DEFAULT into a 32-byte local buffer. 0x758FA0 initializes mode 3, compares strings DEFER/HARD/SOFT via 0x7F9A5E and maps to 0/1/2; any other value retains 3. 0x7763AB..0x7763B1 copies configuration +0x6F8 to object +0x5F8. The final DirectSound flags and actual driver fallback are not yet traced. Do not advertise hardware acceleration benefits.

CHATLOG default 1, clamp 0..1 at 0x75915F; 0x469CCC checks +0xC before allocating an object. Full file-writing behavior not yet classified. MOUSE_OPERATION default 0, clamp at 0x7591B2; 0x5CB787 copies the flag to runtime byte 0x9A3AF6. Consumer reads 0x52DE22/0x53CA85 need further analysis. LANGUAGE default is the empty string, with 4-byte destination at 0xA6AAC8. Do not equate this missing-key value to a specific language without tracing resource selection.

## Input and additional keys

The keyboard reader 0x4BBD60 uses EBX = GetPrivateProfileStringA, loops 31 records of 0x28 bytes (key-pointer field from 0x96ADE4 to exclusive 0x96B2BC), and resolves missing defaults from 120 identifier/name pairs at 0x8870F8. API call 0x4BBDDA; 0x4BBDE1 converts the string, writes decoded value at record key-pointer minus 12; six contextual slots are propagated via 0x4BBDF4..0x4BBE0D. Hidden PL_VEHICLE_ATK defaults to empty; this is not proof the action works. Native gamepad defaults include BUTTON_A=1, BUTTON_B=2, BUTTON_START=12 and both camera axis keys=0; distinguish these missing-key defaults from the launcher presets. Five extra gamepad keys, three hidden graphics keys, three system keys, five path keys, four server keys and one keyboard key make up the 21 unexposed keys. Do not expose them based on the census alone.

## Next

Trace actual option.exe writes and preset transformations, final graphics presentation/format states, audio buffer flags, word wrap, mouse input and language resolution. Extend this ledger with proven consumer, writer, lifecycle and runtime evidence. Current tooltips and schema are unchanged. Verification PASS: the locally executed verifier has Git blob e88c0035601440be14daf74d35fda7e3e9533c09, matching the committed script. Its seven input ledger columns were independently reconstructed from the original binary and matched the committed projection (5203 ASCII bytes, FNV-1a 410785370). All 95 reader/default receipts in the verifier's scope pass; consumer annotations remain static analysis, not runtime acceptance. Constructed defaults and final writer/consumer paths still require further receipts.

### Additional audio owner boundaries

The BGM setter wrapper 0x753EA0 calls 0x76E980 with ECX = object from 0xA6AA80 and one byte-valued stack argument. The method saves the old byte at object +0x58, writes the new one, calls 0x76E2E0 with zero only on a nonzero-to-zero transition, returns the old byte in AL and uses RET 4. Its paired getter 0x76E9C0 returns +0x58 in AL. SE uses the separate object at 0xA6AA7C: wrapper 0x7545C0 calls 0x7709F0, which replaces byte +0x5B0 and returns the old value in AL with RET 4; getter 0x770A20 returns that field. Unlike the BGM setter, the SE setter does not itself issue a stop call. Exact music stop/fade semantics and already-playing effect behavior are not yet established. These are static disassembly findings, not added verifier claims.

## Native D3D9 presentation consumer follow-up

Supersedes the initial unconfirmed presentation interval boundary above. `python3 research/aoti-offline/verify_settings_presentation.py /path/to/reference.zip` passed 24 exact instruction receipts on the supplied offline executable; Git blob b99d063396cfec7e192c7a0de663f3ff1ae475de.

0x75F153 calls Direct3DCreate9 (thunk 0x7FE1B4, IAT 0x853444), with SDK argument 32 and stores its result at 0xA6BEF0. 0x75F1A8 publishes pointer 0xA6BEF8 at 0xA6C774 and 0x75F1D1 zeroes 0x38 bytes at 0xA6BEF8. This is the native D3DPRESENT_PARAMETERS record on x86, not a custom mode structure. The following relevant fields are established by offsets, assignments and the COM argument boundary:

| Offset | VA | D3D9 member | Native source |
|---|---|---|---|
| 0 | A6BEF8 | BackBufferWidth | A6C750 |
| 4 | A6BEFC | BackBufferHeight | A6C754 |
| 8 | A6BF00 | BackBufferFormat | adapter/desktop-dependent choice |
| 0x10/0x14 | A6BF08/0C | MultiSampleType/Quality | zero at 75F403/75F40D |
| 0x20 | A6BF18 | Windowed | 1 at 75F208 or 0 at 75F392 |
| 0x34 | A6BF2C | PresentationInterval | native VSYNCWAIT at 75FD5D |

0x75F1ED copies config +0x634 into A6C7F8; the presentation record's windowed branch at 0x75F1F9 tests the caller's input object +0x18 bit 0 (the complete upstream flag packing remains unclassified). Both branches copy the selected resolution dimensions.

0x75FD52 calls the shared configuration getter; 0x75FD5D loads +0x63C (normalized VSYNCWAIT bit 8). Enabled stores 0 (D3DPRESENT_INTERVAL_DEFAULT) at A6BF2C; disabled stores 0x80000000 (D3DPRESENT_INTERVAL_IMMEDIATE). At 0x75FD7E..0x75FDAB the six explicit arguments and self are pushed, including pointer A6BEF8 and output pointer A6C760. The root interface's vtable byte offset +0x40 (slot 16) is IDirect3D9::CreateDevice. The call receives the requested interval directly, with no intervening window-mode check in this creation path. This confirms the requested mode, not actual compositor synchronization or other reset paths. The original options utility's windowed VSync forcing is independently documented in OPTION-UTILITY.md.

Colour depth remains partially mapped: normalization at 0x75926A creates bit 0x10, but do not infer that it controls the observed format selection. 0x75F252..0x75F258 calls GetDeviceCaps(BITSPIXEL=12) in the windowed branch. At 0x75F275 it branches on desktop 16/32 bit; conditional support checks through 0x75FBA0 select formats 0x18/0x17 (X1R5G5B5/R5G6B5) or 0x15/0x16 (A8R8G8B8/X8R8G8B8), or retain/fall back to other values. Fullscreen branch copies local -0xC at 0x75F3B2; 0x75F740 enumerates adapter modes using candidate formats 0x16/0x18/0x17. No direct consumer of config +0x638 was identified in these routines. Do not promise a 16-bit or 32-bit backbuffer solely from the INI selection. Existing semantic labels remain as original UI intent pending full tracing.

Native multisampling starts disabled (MultiSampleType and Quality zero) before device creation. This does not rule out other offscreen MSAA targets or subsequent resets; the hidden ANTIALIASING setting's final consumer remains unresolved. No new game patches or settings UI changes.

## Lifecycle follow-up

[SETTINGS-LIFECYCLE.md](SETTINGS-LIFECYCLE.md) supersedes the partial device-creation account above: first CreateDevice is a temporary capability probe, followed by release and configured VSync on the second creation. It also reconciles native gamepad mapping with Track D and distinguishes startup audio setter calls from live INI refresh. The generated matrix covers all 95 identified keys and specifies pending runtime acceptance.
