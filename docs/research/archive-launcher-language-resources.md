# Launcher language archives and localized UI resource provenance

Archive recovery pass 15, 2026-12-16. This note records the recovered original language packages and UI archive metadata, distinct from in-game quest text, CSD resources and font files. Companion to [resource filenames](archive-resource-filenames.txt), [named resource lifecycle](archive-native-resource-lifecycle.md), and [native language asset selection](../../research/aoti-offline/SETTINGS-LANGUAGE-ASSETS.md).

## Recovered original payloads

Both owner Library files were successfully materialized and examined read-only.

| Archive | Bytes | SHA256 |
|---|---:|---|
| LangAE.bin | 394352 | aa78e55a22332ac51510770b93c4d2939f635aceae6e50a9b6fdedc02cf8797f |
| LangJ.bin | 391744 | 98c8d5753398ef46a575458d0ba4e050dbe68589f6bb3cc686ddc8bfe0673f07 |

These packages contain 13 BMP files and one text.bin each, not the in-game ga_Text_*.nbl archives. Exact ASCII strings LangAE.bin, LangJ.bin, text.bin, back.bmp and gamestart_on.bmp were found in the supplied launcher online.exe (SHA256 571f3ca2780d10561cb787b4a74dc610114e5167b310c2fc9474044acd32e8dc, 596992 bytes). The supplied option.exe (SHA256 092c0c9d85681ac740534b83f1b67ebdcfa0230aed32a796c53603e1ec62de9f) contains both language names and text.bin; neither of the pinned AOTI game executables contains either exact Lang filename. These are literal-string observations and member names, not a confirmed executable call graph or active load receipt. Do not conflate the launcher with PsuIlluminus.exe.

## Observed container layout

Both headers are eight little-endian DWORDs: (1,14,423,32,256,16,16,0). Observed fields +0 version-like value 1; +4 entry count; +8 index byte length measured from table start; +0xC table offset; +0x10 name-area offset. Remaining words retained as observed values, without assigning unproved flags. Fourteen 16-byte directory records start at 0x20, each containing four DWORDs: zero, member byte length, archive-relative data offset, archive-relative name offset. Names are contiguous NUL-terminated ASCII from 0x100 through exclusive 0x1C7. Payload begins at 0x1D0. Every member begins at the 16-byte aligned end of the previous one, all padding is zero, and final aligned end equals file length. All member offsets and sizes validated in both packages.

| Index | Literal name | Offset (hex) | Size (bytes) | Dimensions |
|---:|---|---:|---:|---|
| 0 | back.bmp | 1D0 | 125318 | 296x420 |
| 1 | gamestart_on.bmp | 1EB60 | 7142 | 256x24 |
| 2 | support_on.bmp | 20750 | 7142 | 256x24 |
| 3 | option_on.bmp | 22340 | 7142 | 256x24 |
| 4 | staff_on.bmp | 23F30 | 7142 | 256x24 |
| 5 | cansel_on.bmp | 25B20 | 7142 | 256x24 |
| 6 | 06_on.bmp | 27710 | 7142 | 256x24 |
| 7 | autorun_back.bmp | 29300 | 168998 | 400x420 |
| 8 | pso_install_on.bmp | 52730 | 9638 | 360x24 |
| 9 | directx_on.bmp | 54CE0 | 9638 | 360x24 |
| 10 | hp_on.bmp | 57290 | 9638 | 360x24 |
| 11 | shuryou.bmp | 59840 | 9638 | 360x24 |
| 12 | pso_install_unselect.bmp | 5BDF0 | 9638 | 360x24 |
| 13 | text.bin | 5E3A0 | AE 8392 / J 5782 | N/A |

All 26 BMPs use a 40-byte DIB header, one plane, eight bits/pixel, positive height, pixel offset 998; internal size and row extent agree with enclosing directory. All 14 corresponding payloads have different hashes between the two archives; same sizes and positions for the bitmap members do not mean identical contents. No bitmap pixel data committed.

## text.bin grouped string index

Member-relative little-endian offsets. First DWORD is complete member length; second DWORD is directory offset 8. Fourteen group-start pointers extend from offset 8 to exclusive 0x40. Group pointer values are identical in both languages:

```
40 48 58 E8 1A4 1DC 1F4 208 3E8 460 48C 49C 4E0 504
```

Each group contains contiguous DWORD string offsets. First string offset 0x548 in both languages closes the last group and the whole pointer table. Counts derived from adjacent group boundaries: 2,4,36,47,14,6,5,120,30,11,4,17,9,17 (322 total). Every offset is even, in bounds, unique, increasing. Each points to UTF-16LE terminated by a single zero code unit, with no gaps between strings and no trailing member padding. All 644 strings decode strictly. No string contents retained.

| Observation | AE | J |
|---|---:|---:|
| text.bin SHA256 | e32daae121dcb4c2fc97161c4ab50d723050430e2632441ee159910a910e656a | 13a9127178e244d9064390927b115df0aee7010ff7f28cd2daeae44bf191040b |
| Groups | 14 | 14 |
| Strings | 322 | 322 |
| Empty strings | 10 | 10 |
| UTF-16 code units excluding terminators | 3198 | 1893 |
| Longest string (code units) | 72 | 39 |

The two group layouts establish a shared index structure, not semantic equality of every translated entry. This is not a general decoder for all PSU BIN formats. Do not assume a font encoding or language archive parser for game dialogue based on this launcher package.

## Reproduce read-only census

```sh
python3 research/aoti-offline/inspect_launcher_language.py /local/LangAE.bin /local/LangJ.bin
```

The [metadata verifier](../../research/aoti-offline/inspect_launcher_language.py) returns archive and member hashes, sizes, offsets, bitmap dimensions and aggregate text table metadata, with no extracted original assets. The actual two-file check passed: 28 directory entries, 26 bitmap extents and 644 string offsets; 11 mutated-header/truncation fixtures rejected. Tested local script blob 639fae54cc87421333f7601207c5da756b5d314d equals committed blob; SHA256 01a4aad2b699b095cf7827c320282347b0f0aa13de055ae5f71080acb8ac2bc9. Generated JSON receipt SHA256 ed48a44b30934d1b2bed941ca92edbaff55b432d07cce0af98f8b9fe3405cb63. No native utility execution, save changes, rendering or generalized archive support verified.

## Original widescreen UI archive evidence

Retrieved complete indexed native-archive-inventory.json (eight entries). This is an earlier historical inventory, not a fresh raw NBL payload inspection. All eight records reported NMLL magic, status "not decoded" and -1 for literal ad_actionpallet002 and ad_actionpallet003 string searches. This negative search does not establish that the named assets are missing from a compressed or relocated archive.

| Original resource | Bytes | Reported SHA256 |
|---|---:|---|
| ga_window.nbl | 321536 | 03598f72ff29aed98d34b9818dbca8422e78648423ed17038297ea8b3df55e08 |
| ga_window_cm.nbl | 256000 | 793fb8afd1f7ae462f59454d712adf63a6ed077fce462359ef9d2367d19ccab9 |
| ga_window_cm_fre.nbl | 256000 | 168b0403afc5a40a3b91e2e1ea67e010e7740896bbbe4c9725a339d4c49766c5 |
| ga_window_cm_ger.nbl | 258048 | 5c763bb67a4aa44ed87c90ad9e2cfd39e219ad28afed9853c2212431930b5134 |
| ga_window_cm_w.nbl | 860160 | ff6d480a6deeda0d00d76bee752d0451e16b0747db9c9b0ebdff90ba7fdc78e2 |
| ga_window_cm_w_fre.nbl | 843776 | 5e8538b2aec56144ebd6d993e42da2cfd0c19e2504cd987746ae3dc140dac0f7 |
| ga_window_cm_w_ger.nbl | 843776 | 8ae357cb6a2debc1c13e69f8a5b1e5b48230ed7c410a7e2b37888296fd7cd0bf |
| ga_window_w.nbl | 321536 | 4d96fb01ff513c1d5204a6f2ec464d0f661e551f41c3f6df37368e7f588c378b |

Cross-checked all 36 selector entries in main's language-assets.tsv: 24 distinct names, all 24 exactly present in the archived filename inventory. This closes the earlier name-inventory comparison, not actual installed-resource or payload validation. The eight historical fingerprint receipts establish distinct reported byte identities even when sizes match. Actual resource-to-atlas association still requires decoded payloads. Separate JSON import attempted twice but tool returned internal error; the complete eight-record evidence is preserved here instead.

No original language archive, text contents, bitmap, or NBL payload committed.
