# Native language-dependent UI assets and bounded settings scans

#44 continuation; pinned offline executable and online.exe from the reference archive. Addresses are preferred-image VAs. Static research, not native execution.

## Language and widescreen asset selection

0x4B5710 takes an asset identifier in EAX and a destination pointer on the stack, preserves ESI, returns AL, plain RET. It searches the six IDs at 0x886CE8 (0x2E,0x2F,0x31,0x32,0x37,0x30), returning false for an unmatched ID. Calls shared configuration getter at 0x4B572F; reads +0x644 at 0x4B5734 (the flag derived from RESOLUTION==5 in the original reader), and reads runtime language index at 0x9A3B1C at 0x4B573E. **This uses the primary language index, not the secondary allocated language resource state.** Boolean widescreen contributes 0 or 3; German index 4 contributes 1, French index 3 contributes 2, any other language contributes zero. The resulting index selects one of six table pointers at 0x96ACB0; each points to six filename pointers. The selected name is copied to the caller's destination with count 32 via 0x7E8350 at 0x4B5776. Direct callers verified at 0x500BFD and 0x6488BF.

[language-assets.tsv](language-assets.tsv) contains the actual 36 entries, including repeated entries. Localized variants only for ga_title, ga_window_cm and de_loading; ga_screenshot, ga_gameover and ga_window share the same name for all three columns within each width mode. All six categories have separate _w names. This is evidence of distinct original widescreen assets and of a French/German-specific filename policy, not proof all named assets are installed. Do not change the flag globally, conflate it with WORDWRAP, or expand visible language choices without actual asset verification. Share with Track A for UI asset/resolution work, while leaving patch ownership there.

## WORDWRAP: bounded negative evidence

The read-only verifier finds six literal occurrences of 0xA6B0F8 in file-backed offline .text, at operand-byte VAs 0x758AD4, 0x759290, 0x759299, 0x7592B1, 0x7592B9, 0x7592DD. All belong to the original reader/normalizer. The normalization block 0x75928E..0x7592DB converts unsigned nonzero to 1; no direct absolute downstream read in this census. A raw literal scan is not complete pointer-alias or dynamic call analysis, and does not rule out a getter-relative access or a field copied with a larger structure. No confirmed line-breaking consumer yet; retain original option and stored encoding, do not claim unused. A focused native differential test with identical long dialogue/chat text and both values is needed, capturing layout/wrap decision at the text owner.

## Launcher INI writer boundary

The prior generic read/write methods at 0x4496E8 and 0x449748 occur as address literals only at adjacent entries 0x448D54/0x448D58 respectively in the file-backed launcher image. No direct E8 rel32 candidates to 0x449748 in .text. Four direct candidates to the WritePrivateProfileStringA thunk 0x47E094 (0x449779,0x449B26,0x449B80,0x449B9E) match the already documented library write/delete/flush methods. The launcher language-default pointer at 0x47F184 resolves to AE. This narrows the application-level writer search to indirect dispatch; it does NOT prove that the launcher never saves settings. No changes to launch arguments or INI behavior.

## Verification

```sh
python3 research/aoti-offline/verify_settings_language_assets.py /path/to/reference.zip > /tmp/language-assets.tsv
diff -u research/aoti-offline/language-assets.tsv /tmp/language-assets.tsv
```

Local run PASS: 36 filename entries, four call edges, three exact selector spans, wordwrap literal census, launcher default/method pointer and direct-call census. Verifier blob 49b017615f0bf9114c0bfe094ef1bb4f6f06a71b; generated table blob 999eb2f530fbfa669c85f2f5a792bbd6ad94d4d0. No Windows runtime or actual asset load observed. No game executable or DLL changed.
