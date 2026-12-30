# D26 — Controller ABI: AOTI offline, AOTI online and PSUC.exe

Maintainer correction: use the supplied **PSUC.exe**, not the identically named-copy online executable, as the Clementine reference. This is the older supplied client, not a statement about current releases. Original PSU remains a separate target requiring its own executable.

## Identity

PSUC.exe: 9,392,128 bytes, SHA-256 `e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda`, PE32/i386, preferred base 0x400000, timestamp 2012-06-18, SizeOfImage 0x8F5000, entry RVA 0x3F9B16. Matches the pinned F01 rendering reference. First unnamed section at 0x401000 is writable data (0xC0000040), without execute flag; static analysis uses explicit code range 0x401000..0x86B000. No claim about loader/DEP or actual execution.

## Native controller owner

| Operation | Offline CALL / target | Online CALL / target | PSUC CALL / target |
|---|---|---|---|
| Init | 773279 / 777BF0 | 7568E5 / 75A130 | 7838A5 / 7870B0 |
| Update | 7733B9 / 777CB0 | 756825 / 759D10 | 7837E5 / 786C90 |
| Shutdown | 77330C / 777C80 | 75667B / 75A180 | 78363B / 787100 |
| Rumble start | 7735C2 / 778960 | 75679D / 759BE0 | 78375D / 786B60 |
| Rumble stop | 7735EB / 778A90 | 7567B5 / 759CD0 | 783775 / 786C50 |
| Action record base | A71400 | A559A8 | A8DDB8 |
| Transport record base | A712F8 | A558A0 | A8DCB0 |
| Native window | A6C76C | A50D34 | A8913C |

All addresses preferred-base VA. Five direct calls decoded independently from PSUC bytes. 31 D25 spans checked at corresponding PSUC sites: 19 byte-identical, 12 differing in absolute addresses or rel32 operands. Local deltas +0x2CFC0 for higher-level owner and +0x2CF80 for low-level transport are not a global relocation rule. In PSUC, owner vtable at 0x870268, first five entries 783750,783770,783790,783660,783850. Destructor 783610 and constructor 783870 install it. Accessor 7867E0 bounds index to two physical records with 36-byte stride; reset 786800 clears fields, sets complement to all ones and conditionally clears presence. Both 36-byte records start as writable file-backed zeros. Transport stride 0x84; enum count A8DCA8; factory A89140. Update 786C90 uses same 272-byte joystick state, held/complement/pressed/released stores at 786E09 and analog fields +10/+14/+18/+1C. Higher-level loop 7837E0 visits four logical indices but tests only first two physical records; presence +20; dispatch at 78381F. Y-negation preserved at 7836AA/7836C9. All 16 original masks at 0x870518 match offline/online, followed by four zeros. Original consumer mask lookup 0x8701E8. Rumble wrappers 783750/783770 preserve argument order, magnitude*100, 8/4-byte caller cleanup, AL=1 and ret 8/4. Effect parameter/start/stop checks match online.

This supports reuse of the same fused action-state implementation on all three references, with independently checked profile addresses. Does not establish whole input-factory/keyboard/mouse ABI, game runtime admission, or every executable build.

## Reproduce

```sh
python research/compatibility/verify_psuc_controller_abi.py /path/to/PSUC.exe
```

Verified five call edges, 31 instruction spans, all 16 action masks, two writable native records, window handle and owner vtable. Rejected both offline and online executables by hash. Exact locally tested verifier blob f57fd877944a5ff69453b140a92bbedbce869c0b. No executable bytes committed. No runtime or profile admission changes; full shared input-lifecycle adapter, patch transaction integration and Windows acceptance remain required. Coordinate with Track F #82 and Track E #5; do not enable unsupported clients by transplanting these addresses. D25 online verifier is retained as an independent online reference, not a second Clementine target.
