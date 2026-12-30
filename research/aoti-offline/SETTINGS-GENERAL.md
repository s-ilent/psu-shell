# Original keyboard and general settings

Scope: #44 native settings research. Uses the supplied AOTI archive, separately fingerprints PsuIlluminusOff.exe, option.exe and online.exe. Preferred-image VAs, not raw offsets or interchangeably valid addresses. This is static research; no Windows run, UI change or game patch. Related input engine work remains Track D; audio remains Track H; graphics remains C.

## Keyboard: original utility and game contract

The utility has 120 token records at 0x49EA14 (8-byte stride, count 0x49EDD4), first DWORD numeric code and second string pointer. For the pinned binary every code equals its index (0..119); index 0 is empty. The game's table at 0x8870F8 has the same 120 entries in the same order. All 30 visible keyboard bindings in settings/settings.tsv match both the utility and the game, including every default and all 120 choices. Do not substitute Windows virtual key or DirectInput scan codes for these logical token indices.

Utility records: 30 entries, 44-byte stride, base 0x49EDD8, count at 0x49F300. +0 current value, +4 edit value, +8 status flags, +0xC default token index, +0x10 INI key string, +0x14..+0x28 six contextual indices (-1 absent). 0x40ABCC reads [keyboard] using +0xC defaults and the string reader vtable slot +0, dispatch at 0x40AC48, converts returned string via 0x40AA48, stores +0 at 0x40AC8A. 0x40AB08 serializes +0 via index/code helper 0x40AA00 and token helper 0x40AA24, writes through slot +4 at 0x40AB78. Both loops take one stack INI object argument, plain RET, caller cleanup. Main form read calls 0x4062CA -> 0x40ABCC and save calls 0x40736D -> 0x40AB08. Unrecognized utility string returns 0; comparison helper and case normalization should be audited separately if adding aliases. The game's 0x4BBCF0 compares literal bytes case-sensitively, returns the matched index or 0 for no match. Preserve canonical uppercase tokens in the editor, and distinguish missing value (default) from explicit blank (unassigned).

Dialog lifecycle: 0x40ACC4 copies current +0 to editing +4, 0x40ACE0 accepts editing +4 into +0, 0x40ACFC resets editing +4 from default +0xC. 0x40A1AB calls reset. 0x40AD18 clears two status bits then sets bit 1 if edited differs from default. These are in-memory copy loops; no file rewrite at the reset routine itself. The original utility does not have multiple keyboard presets at this boundary, unlike the three controller columns.

Game table: 31 entries, 40-byte stride, base 0x96ADD8. +0 decoded token, +8 default index, +0xC key pointer, +0x10..+0x24 six contextual slots. Reader 0x4BBD60, INI call 0x4BBDDA, conversion 0x4BBDE1, stored token 0x4BBDE9. For decoded nonnegative tokens and contextual indices 0..113, 0x4BBE03 writes the low token byte into 0x96AD60+index. All 30 shared bindings match in defaults, but **20 contextual lists differ** between the utility and game. For example WND_MM_SC1 is 67 vs 70, and SND_MOVE_U is 83,49,97,28 vs 92,52,106,28. Preserve the native indices rather than transplanting the utility lists. ML_ANS has no utility contexts but native slot 85. The unexposed PL_VEHICLE_ATK defaults to token 0 and has all six contexts -1 in the supplied game table; not evidence of a usable binding. No extra control proposed.

See [keyboard-settings.tsv](keyboard-settings.tsv) for the directly extracted comparative rows. This verifies all editor keyboard choice sets, not every action's gameplay meaning.

## Mouse operation

Config +0x14 is normalized and copied at 0x5CB787..0x5CB78D to byte +0xA of runtime 0x9A3AEC, absolute 0x9A3AF6. Two observed consumers are distinct from general mouse device polling (INPUT.md).

- 0x52DE10 receives player object pointer on stack, RET 4, returns AL. Called at 0x52C9AF. At 0x52DE22/31 a zero flag bypasses the mouse branch. Later it checks the press-edge mask from 0x7631C0 (0xA6C88C), bit 1 in value (mask 0x1), via 0x52DF13/18. Non-null pointing owner 0xD5DECC required. Calls 0x5485B0/0x5485F0 populate world vectors, followed by intersection/distance and target/context processing; 0x52E072 calls object virtual +0x2E0 with computed direction. Previous work established button bits 1/2/4 are the native first three mouse buttons. Do not infer all menus or hit testing are disabled by the setting.
- 0x53C9D0 takes object in EAX, two stack output pointers (float magnitude and direction WORD), RET 8, initializes both to zero and evaluates other control paths first. At 0x53CA85 the flag gates a fallback which tests held mask from 0x7631B0 (0xA6C874), mask 0x2, then calls 0x4BB7C0 at 0x53CAC9. The resulting vector is converted into a magnitude (scaled, capped at 1.5) and an angle via atan2-style x87 FPATAN at 0x53CB1E. Callers 0x53C6BF/0x53CBBB use the magnitude/direction outputs. Actual camera-relative semantics and exact action names are not completely mapped.

A concise future tooltip can say "Enable mouse-based character control." This is more precise than claiming the option disables all mouse input. No runtime change, no additional input capture and no new patch owner.

## CHATLOG: one setting, four log categories

The single config +0xC (CHATLOG) zero gate at 0x469CCC..0x469CD1 bypasses ALL four 0x6C-byte allocations in 0x469CB0. They pass three stack arguments (name, 1, 0) to constructor 0x759B00 (ECX=this, returns EAX, RET 0xC):

| Name | Name VA | Owning pointer |
|---|---|---|
| ActionLog | 0x8A3110 | 0xD53364 |
| ChatLog | 0x8A3108 | 0xD53360 |
| MailLog | 0x8A3100 | 0xD5335C |
| CasinoLog | 0x8A30F4 | 0xD53358 |

0x469865 calls setup, 0x469BB2 calls teardown 0x469E60 (plain RET), which destroys all four via 0x759B60 and releases/zeros pointers. Missing/failed individual allocation leaves its pointer null. Constructor stores name, +0x40 file handle initially null, +0x60 day sentinel -1 and +0x68 daily flag. Third arg 0 defers actual open. 0x759D20 gets configuration LOG_PATH at +0x220; tries directory creation at 0x759D4C; formats "%s%s_%04d%02d%02d.txt" at 0x859060 from directory, category and date components, then opens append-text ("at") at 0x759DC6 -> 0x7E8F2F. This is an original path, not a proposal to move the log directory. Do not claim directory creation succeeds on all paths. The date helper receives 9; time-zone implementation deserves separate review, so do not call these necessarily local dates. 0x759C90 (thiscall, one stack string, RET 4) compares date at 0x759CC1, flushes/closes on day change and lazily opens on nonnull write; passes string/stream to 0x7EC9D6 at 0x759D12. 0x759C60 flushes an open handle. 0x759B60 flushes/closes at destruction. 0x75A0A0 converts wide-string input into a temporary 1024-byte buffer and calls writer at 0x75A0E2; actual encoding conversion policy remains unverified. In the ChatLog path at 0x5011A0, timestamp helper is followed by speaker/context formatting and newline stripping (0x501245) before text output and flush. This is not a claim that every possible category event occurs in offline play.

User-facing recommendation for next coordinated settings build: rename "Save chat log" to "Save activity logs" or "Save game logs"; tooltip "Save chat, action, mail and casino logs to disk." Stored key remains CHATLOG. Do not change existing user values or paths, expose four separate toggles, or create INI backups. Current batch is documentation only.

## online.exe: verified language read, generic writer boundaries

Pinned online.exe SHA-256 571f3ca2780d10561cb787b4a74dc610114e5167b310c2fc9474044acd32e8dc. Startup at 0x4026EA obtains path via 0x401E0C, then calls 0x401A0C at 0x402719 (two stack args, plain RET). That routine uses an INI object and reads [system] LANGUAGE through slot +0 at 0x401ABD; default pointer 0x47F184 points to AE (observed disassembly/data). At 0x402771 the resulting string is passed to 0x401924. This is a separate launcher UI language read from the offline game's OS-fallback logic.

Generic string read method 0x4496E8 (EAX self, EDX section, ECX key, stack default and output; RET 8) calls GetPrivateProfileStringA via thunk 0x47DF14, IAT 0x48C318 at 0x449728 with 2048-byte buffer. Generic write method 0x449748 calls WritePrivateProfileStringA via thunk 0x47E094, IAT 0x48C418 at 0x449779. Additional decoded calls at 0x449B26 (section deletion), 0x449B80 (key deletion), 0x449B9E (profile flush) pass null arguments appropriate to those generic operations. These are library method capabilities; their presence does not establish that startup actually writes, deletes or flushes game settings. Reachable app-level writer census remains open; no new launcher write claim. Preserve unknown INI content in the replacement settings app.

## Verification

From the repo root:
```sh
python3 research/aoti-offline/verify_settings_general.py /path/to/reference.zip > /tmp/keyboard-settings.tsv
diff -u research/aoti-offline/keyboard-settings.tsv /tmp/keyboard-settings.tsv
```
Local run PASS against all three exact executable fingerprints; 30 shared defaults, 120 shared tokens, 20 differing contextual lists, 31 game records, 31 instruction signatures, 29 direct call receipts and string constants. Verifier blob a57dd42a2aa45c5ade1a76ad8009b3240f89d558 and output blob 490b7fddbf1bb846860776b9847e44f1d8346fb6; checked against current main schema blob e7cb17c87a7ad74befff2feb76fc5f9a63d62daf. Numeric receipt counts refer to script checks (10 option +18 game +3 online, 4+19+6 calls). Additional prose based on disassembly is not automatically verified by those signatures. WORDWRAP consumer, hidden keys and launcher application-level writes remain unresolved. No Windows runtime tests.

## Maintainer wording decision

Use **Save chat logs**, not Save activity logs. The display metadata overlay uses that exact label and the tooltip "Save chat, action, mail and casino logs to disk." Mouse control retains its label with the tooltip "Enable mouse-based character control." The reference TSV, stored keys, choices and defaults remain unchanged. See [SETTINGS-LANGUAGE-ASSETS.md](SETTINGS-LANGUAGE-ASSETS.md) for the following research batch.
