# Dialogue playback and embedded stream commands

Refs #44/#1/#2/#49/#82. Follow-up to TEXT-LAYOUT.md and TEXT-PRIVATE-GLYPHS.md. Exact supplied game identities, preferred-image VAs; online-named aliases byte-identical. Static research only; no runtime patch.

## Ownership

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| TWindowCustomPut primary vtable | 8C60D4 | 8AEEDC | 8E2B34 |
| Update (+4) | 5FC360 | 5FD010 | 611990 |
| Parse one command | 5FC3E0 | 5FD090 | 611A10 |
| Single playback step | 5FC5B0 | 5FD260 | 611BE0 |
| Input gate | 5FC7A0 | 5FD450 | 611DE0 |

MSVC RTTI type name verified via complete-object locator. Base has pure-virtual entries +2C/+30/+34; do not infer derived window rendering or all callback targets from the base table. Constructor copies the source string to a separately allocated buffer at +30h, sets page start +34h and cursor +3Ch to it, initializes state +44h to zero. Destructor releases owned text buffer. Update is thiscall, no stack args, plain RET, and calls a single-step helper using ESI=this. Full 121-byte update body is identical across all three. Command helper uses EAX=this, EBX=current stream pointer, returns consumed WORD count in EAX, plain RET. All three have one direct E8 parser candidate, from the state-1 branch of the step routine; two direct step candidates, both in update. Raw direct call census is not complete indirect reachability.

## The text renderer and playback owner cooperate

Main layout's early exit on F817/F812/F705/F702/F818 was identified in TEXT-LAYOUT.md. These are not all end-of-string commands. The playback owner handles the command, advances cursor by two bytes times consumed WORD count, resets elapsed counter to one, and changes state as appropriate.

| Command | Parameters (WORDs) | Action in TWindowCustomPut |
|---|---:|---|
| F701 | 1 | Write unsigned parameter to reveal interval +48h |
| F702 | 1 | State 3, timer +60h set from parameter |
| F705 | 1 | State 6, timer +60h set from parameter |
| F812 | 0 | State 4 |
| F817 | 0 | State 2 |
| F818 | 0 | State 5, timer +60h zero |
| F880 | 1 | Resolve associated object, dispatch object-specific audio request if present |
| F890 | 1 | Resolve resource identifier, dispatch audio request |
| 0000 | 0 | State 7, call virtual +38h, clear timer, return zero |
| Other | Variable | Delegate consumed length to 4B9360 / 4B91C0 / 4BC610 |

The command table has 122 byte entries F817..F890, only four non-default indices (F817/F818/F880/F890). Other comparisons precede that table. The complete parser span differs in addresses but control table and normalized five jump targets match.

The ten-state dispatch in the step routine yields the following observed state progression:

- State 0 decrements timer until negative or exits earlier through input gate plus secondary query 5638C0; then state 1.
- State 1 compares elapsed +58h with interval +48h. On a successful command parse it advances pointer by consumed WORDs, not revealed glyph count. For an ordinary non-LF WORD with no consumed command, increment reveal count +38h, allow input gate to zero current interval, then advance pointer one WORD. LF advances pointer without incrementing count. Each consumed unit resets elapsed +58h to 1. If interval not reached, increment elapsed.
- State 2 waits for input; successful gate invokes virtual +40h and returns to state 1. Otherwise invokes +3Ch in earlier builds.
- State 3 decrements timer until zero, then returns to state 1. Exact elapsed update count includes transition step; parameter is not milliseconds.
- State 4 waits for input, invokes +40h on success, skips an immediately following LF, assigns +34h page start from +3Ch, invokes +2Ch with new page pointer, clears revealed count and restores interval from +4Ch.
- State 5 performs the same page-start update once timer reaches zero, without the input gate. F818 initializes the timer to zero, so this is an automatic transition on the next applicable playback step, not a separately specified delay.
- State 6 decrements timer or exits early on input gate, then state 1.
- State 7 is the completion-state path (increments elapsed); state 8 separately waits on input and invokes +40h and +34h then state 9. State 9 may invoke the secondary query when input gate passes. Transitions into state 8 through other methods not mapped here.

Derived callbacks and complete input gate semantics not established; the wait labels describe this state-machine boundary, not a guarantee of a particular visible prompt. Other font renderers or text-resource consumers may interpret the same codes differently. This owner delegates F480..F5FF to the classifier, which returns one; these therefore do not increment revealed character count here. No actual glyphs in supplied font archive for those ranges, no positive remapping found. This strengthens the distinction between a logical stream command and an ordinary glyph lookup, without resolving their intended semantics.

## Native timing and rate dependency

At the constructor's field initialization span (offline 5FC1BD, online 5FCE6D, PSUC 6117ED) the source DWORD table starts with 1,2; +4Ch receives 1 and +50h receives integer quotient 60 / configured game rate times the second DWORD. Initial interval +48h is either +4Ch or zero depending on constructor flag, also written to byte +71h. Rate globals are 9A3830 / 992CC8 / 9CA780. Table bases 96E670 / 95DB28 / 995EEC. Two further direct stores to multiplier DWORD set it to 2 or zero based on a separate branch (offline 6C96B2/6C96C1, online 6CA732/6CA741, PSUC 6F3E12/6F3E21); enclosing dispatcher identity unresolved. Do not call this an INI setting.

With default multiplier 2, positive configured 60 -> 2 steps/update, 30 -> 4, >60 -> 0. Update checks +70h and +6Ch first. For positive +50h it loops up to the budget but may repeat a step within the budget when still in state 1 and +48h is zero. For nonpositive +50h it loops until state is no longer 1. It invokes virtual +30h with revealed count after processing; the +6Ch countdown branch invokes it without stepping. This is materially different from a zero-step idle policy, and could change dialogue speed/pause behavior if HighFPS feeds arbitrary configured rates. Nonpositive budget can be intentional (multiplier zero). Do not blindly clamp or replace with new time math; coordinate existing Track B cadence and runtime tests. No claim current integrated HighFPS path passes >60 to this global.

## PSUC delta

Earlier state 2/4/8 failed input-gate paths tail-call virtual +3Ch unconditionally. PSUC at 611C4B / 611C9C / 611D31 checks byte +71h against zero before dispatching +3Ch. If zero it returns directly. Same constructor flag initializes +71h and initial +48h as above. This is a concrete guard addition on three waiting paths, not simply address relocation; actual visible effect depends on derived callback behavior. The PSUC state step is 472 bytes instead of 444 (code span excluding state table); its state targets independently pinned. Keep this difference in compatibility notes.

## Embedded audio

F880 and F890 consume two WORDs even though they do not contribute visible glyphs in the playback owner. First route calls object resolver and object-specific request helper; second maps the parameter and calls audio dispatcher. The four edges in each parser independently verified:

| Route | Offline | Online-named | PSUC |
|---|---|---|---|
| F880 object resolution | 5197A0 | 519980 | 524B10 |
| F880 request | 52A970 | 52ADC0 | 5363F0 |
| F890 identifier mapping | 5CE830 | 5CF330 | 5E1590 |
| F890 request | 5CD3B0 | 5CDE60 | 5E00A0 |

Offline deeper receipts: 52A970 checks associated object's +228h WORD not FFFF, bounds signed +573h to 0..103 and parameter to 0..36, indexes 37-entry-per-row DWORD table 88FEB0, forwards result and scaled byte +574h to 52A800. The latter checks existing gates, calls 754250 or 612620 with position/vector from virtual +44h; these are nonpositional/position-associated audio request candidates, not a recovered exact sound-category name. F890's helper 5CE830 binary-searches WORD resource identifiers at 88BB50, returns row+E3h or -1; 5CD3B0 chooses a resource bank and has confirmed path via 754040 (bank 66h) to audio owner 76EB00. No exact voice/SE content or ID naming established, no audio assets examined. Cross-build downstream audio bodies not compared. Forward to H: preserve timing/ownership when changing audio backend, do not replay commands per rendered frame or re-dispatch on font measurement.

## Reproduction

python3 research/compatibility/verify_dialogue_controls.py /path/to/reference.zip /path/to/PSUC.exe

Local PASS: three exact game identities and alias equality, 18 pinned code spans including six offline downstream audio spans, 366 command byte entries, 15 normalized command targets, 30 state jump entries, three RTTI identities and update slots, six multiplier stores, 9 direct-caller census edges, 20 explicit parser/deeper audio call edges, three PSUC guards. Exact executed Git blob f2efe6ffb69144f272c1f5c222f1e0218df9dec3. Initial RTTI-length assertion was corrected to use literal length before all profiles passed. No Windows/gameplay/audio test or changes to executable, DLL, settings or assets. Derived callback ownership, resource grammar, F480/F500 semantics and actual timing under installed HighFPS policy remain open.
