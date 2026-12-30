# Original online.exe configuration and launch ownership

Refs #44/#82; companion to OPTION-UTILITY.md and SETTINGS-PATHS.md. Supplied launcher SHA-256 571f3ca2780d10561cb787b4a74dc610114e5167b310c2fc9474044acd32e8dc. Preferred-image VAs specific to this launcher. Read-only static analysis; no process launch, INI change, network interaction or patch operation.

## Bounded key and INI-class census

All 95 known native setting names from settings-coverage.tsv were searched as NUL-terminated ASCII in all file-backed sections, then every corresponding address was searched as a DWORD in file-backed .text. Only LANGUAGE at 47F323 has a code operand (401A91). Short-key coincidental strings without code operands are not settings. This does not exclude computed strings, indirect pointers, other APIs or additional unknown keys.

The GetPrivateProfileStringA thunk at 47DF14 (IAT 48C318) has exactly three raw direct E8 candidates, at 449728/449824/44992D. The WritePrivateProfileStringA thunk at 47E094 (IAT 48C418) has exactly four at 449779/449B26/449B80/449B9E. Each IAT operand occurs only in its own thunk in .text. These belong to the generic Delphi INI library, not separate launcher controls.

The TIniFile class pointer at 448D08 has one absolute .text reference, 401A37. It points to the method table at 448D54. Slot +0 is 4496E8 (string read), +4 is 449748 (string write). Read uses EAX=self, EDX=section, ECX=key, two stack arguments (default and output), RET 8; reserves a 2048-byte buffer and calls the API with filename from self+4. Write takes EAX=self, EDX=section, ECX=key, one stack value, RET 4, and tests the API return before invoking error handling. Slots +4C/+50/+54 lead to 449B08/449B5C/449B8C, which respectively request section deletion, key deletion and profile-cache flush using the generic API's null arguments. All five method addresses occur solely in the method table as raw .text operands and have zero direct E8 candidates. Indirect virtual use is possible, so these scans alone do not establish unreachable code.

The application-specific function 401A0C constructs the INI object through 401B44 at 401A3B, uses only virtual +0 at 401ABD with section system, key LANGUAGE and default pointer read from 47F184 (AE), copies the result to the caller and destroys the object using virtual -4 at 401B28. Returns AL status; two stack pointers, caller cleanup. Its sole direct caller is startup at 402719. No write dispatch from this traced object lifetime. The presence of a generic write API import is not evidence of a second graphics/settings editor. No positive application-level game INI writer found in online.exe.

## Configuration filename

401E0C takes one stack output string pointer, plain RET. Sole direct caller 4026EA. It invokes 401DC0 with CSIDL 1Ch (Local AppData); this helper uses SHGetMalloc/SHGetSpecialFolderLocation/SHGetPathFromIDListA through thunks 47E2BC/47E2C2/47E2D4. Conversion BOOL is not checked before AL=1, as in the game-side helper. Success concatenates backslash, SEGA\\PHANTASY STAR UNIVERSE Illuminus\\ and PsuIlluminus.ini (47F4A0/A2/C9). Failure obtains the current executable path through GetModuleFileNameA (401F14 -> 47DF02), extracts its directory and appends PsuIlluminus.ini (47F4DA). No file-existence condition in this selection: missing file under Local AppData does not itself enable the fallback. Separate main form +318h installation directory is derived in constructor 401FAC via 44B690; executable launches use that directory, not the INI path.

## Language selection

401924 accepts a stack string pointer and writes selected index at 47F20C (initial -1), plain RET. It copies up to three leading ASCII letters into a scratch DWORD, then if nonempty compares the original input against eight code strings using helper 45FB4C and count 4. Invalid or empty input goes to GetUserDefaultLangID (4019A7 -> 47DF50), compares the zero-extended result directly to the first DWORD of each 20-byte record, falls back to index 1. Do not promise correct Windows language fallback for regional LANGIDs: table values are short identifiers, and no masking of returned LANGID is observed. Missing key default AE bypasses that fallback. Table at 47F16C:

| Index | ID | Code | Resource |
|---:|---:|---|---|
| 0 | 0x11 | J | LangJ.bin |
| 1 | 0x09 | AE | LangAE.bin |
| 2 | 0x0C | F | LangF.bin |
| 3 | 0x07 | G | LangG.bin |
| 4 | -1 | empty | empty |
| 5 | 0x04 | CS | LangCS.bin |
| 6 | 0x04 | CT | LangCT.bin |
| 7 | -1 | empty | empty |

The two Chinese entries share the numeric ID, so the first matching one wins in fallback. This is launcher resource selection, not proof of support for every game asset language. Startup 402771 calls selector, 4027C0 calls 4019DC to obtain selected resource, 4027C7 passes it to 404350, then form initialization at 4027D7 uses the loaded object. Later 402836/40284C request and load text.bin through the language-resource object. Neither payload is supplied in the archive. No attempt to interpret absent final text.

## Launch dispatch (not a game settings writer)

402130 takes EAX=form and DL mode; only two direct callers, menu dispatch 402AD1 (DL=0) and 402ADC (DL=1). A preliminary local-file gate 403FA0 is called first. The successful gate path chooses executable under form+318h and command-line arguments as follows:

| Route | Executable | Arguments | Native boundary |
|---|---|---|---|
| Online | PsuIlluminus.exe | -PSU | 4021B5/402209 |
| Offline | PsuIlluminusOff.exe | -PSU -OFF | 402222/402276 |
| Options | option.exe | -PSU | 40237C, call 4023FF |
| Ending | PsuIlluminusOff.exe | -PSU -ENDING | 402534..4025A0 |

The first three routes call helper 40289C (EAX=form, EDX=file, ECX=args), which calls ShellExecuteA at 4028B8 through 47E2C8 with verb open, null working-directory argument and SW_SHOWNORMAL=1. Return <=32 reaches failure handling. Ending route instead assembles a quoted command line at 40254C, initializes STARTUPINFOA at 402560 (size 44h, STARTF_USESHOWWINDOW, show value 5), calls CreateProcessA at 4025A0 with null application name, null environment/current directory and creation flag 20h (NORMAL_PRIORITY_CLASS), checks BOOL. Original executable names/arguments are useful to preserve when replacing or bypassing the launcher. Do not infer meaning of all game switches from the names alone or change existing launch policy. The original launcher also contains unrelated file/update and website paths; these are outside #44, no live use or analysis of remote services.

## Verification

Run python3 research/aoti-offline/verify_online_launcher.py /path/to/reference.zip.

Local PASS: 14 pinned code/data spans, 95 known-key string/address census, four API thunk/call censuses, five method-table targets and six caller censuses, eight language records. Exact local script Git blob 5b1c69c8132d03cde312eeef99b0dab0ba013ff2 matches committed file. Manual interpretations of launch arguments and shell-folder behavior are not all individually asserted. Bounded static receipts, not a complete reachability or alias proof; no native runtime acceptance. No game/launcher binary, assets, settings application, INI or patch changes. Original option.exe remains the identified settings writer. Retain checked LocalAppData selection, existing editor ownership and no persistent INI backups.
