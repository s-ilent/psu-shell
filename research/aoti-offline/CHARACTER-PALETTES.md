# Character palette resource groups (AOTI offline)

Reference: original PsuIlluminusOff.exe SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Preferred image VAs, static disassembly and section-aware data extraction. Research labels are not recovered original symbols.

The initializer at 0x544369 loads EBX=0x88A73C and iterates 12 groups (counter at 0x54436E, stride +0x10 at 0x54446E). The actual descriptor begins four bytes before EBX. Layout inferred directly from accesses at 0x544380, 0x5443AF, 0x5443FD, 0x544400, 0x54441C and 0x544422: +0 pointer to ID array; +4 ID count; +8 source offset in four-byte units; +12 copy count in four-byte units. Destination object allocates count*4 bytes (0x5443D2–0x5443E7). The native resource name table starts 0x99EBC8, indexed at 0x544403. Resource call 0x544413 → 0x755F30 uses ECX=owner and pushes (filename,0,0) in right-to-left order. Native code checks result byte +8 bit 1. Copy source is result+0x20+4*offset (0x544427, 0x544447); destination is allocated object +0xC pointer; copy length is 4*count. Source/destination element semantics are not fully recovered; the filenames and four-byte copy suggest colour palette entries.

| Row | Descriptor VA | Resource IDs (ordered) | Offset | Count |
|---|---|---|---:|---:|
| 0 | 0x88A738 | 75, 76, 77, 72, 73, 74 | 128 | 64 |
| 1 | 0x88A748 | 48, 49, 50, 51, 52, 53, 54 | 96 | 160 |
| 2 | 0x88A758 | 41, 42, 43, 44, 45, 46, 47 | 176 | 16 |
| 3 | 0x88A768 | 34, 35, 36, 37, 38, 39, 40 | 192 | 16 |
| 4 | 0x88A778 | 27, 28, 29, 30, 31, 32, 33 | 192 | 16 |
| 5 | 0x88A788 | 20, 21, 22, 23, 24, 25, 26 | 192 | 16 |
| 6 | 0x88A798 | 13, 14, 15, 16, 17, 18, 19 | 192 | 16 |
| 7 | 0x88A7A8 | 62, 63, 64, 65, 66, 67, 68 | 0 | 16 |
| 8 | 0x88A7B8 | 69, 70, 71 | 160 | 32 |
| 9 | 0x88A7C8 | 7, 8, 9, 10, 11, 12 | 128 | 32 |
| 10 | 0x88A7D8 | 0, 1, 2, 3, 4, 5, 6 | 240 | 16 |
| 11 | 0x88A7E8 | 55, 56, 57, 58, 59, 60, 61 | 224 | 16 |

The first group loads six organic skin palette variants (male 75–77, female 72–74) and copies entries 128–191. Group eight loads the three android skin palette variants 69–71 and copies entries 160–191. These ranges overlap other group ranges, so **the palette index alone is not a global skin classifier**. Preserve group and resource provenance. No evidence yet that final draw uses a paletted texture, or that a palette entry survives as a unique GPU-side identifier. Trace destination allocations into the character texture generation and material binding path before applying skin-specific lighting. Mixed skin/clothing/eye/hair textures may require a retained per-pixel mask; classify actual android skin separately per the maintainer's updated artistic policy; secondary colour and other android resources remain unclassified.

Verification: `python graphics/test_ao_multibounce.py --exe /path/to/PsuIlluminusOff.exe`. This checks all 12 static descriptor groups, their 78 ID entries, nine skin filenames and native lookup/copy instruction bytes. This is not a runtime classification test.

Related evidence: [AO and character lighting direction](../../evidence/ao-multibounce-skin.md), [original palette anchors](../../graphics/research/skin-palette-anchors.json).

The recovered [character resource identity and palette acquisition notes](../compatibility/CHARACTER-RESOURCE-LAYOUTS.md#character-draw-resource-parts-and-palette-acquisition) identify the named ga_PlyMakeCommonPal.nbl archive and its 78 indexed palette BIN filenames across 13 lexical families. That agrees in total with the native bank inventory, but does not independently establish resource-ID order or replace the twelve native descriptor groups. The actual palette bytes remain to be obtained and checked.
