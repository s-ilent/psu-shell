# Native text input and IME ownership across three game profiles

Refs #44/#82/#1/#4. Follow-up to keyboard polling (#148) and TTextInput layout research (#133). Pinned AOTI offline, earlier online-named and distinct supplied PSUC images; online aliases byte-identical. Preferred-image VAs. No native executable modification or execution.

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Text window procedure | 4C4F70 | 4C4D20 | 4C9070 |
| WM_CHAR handler | 4C5250 | 4C5020 | 4C9370 |
| IME composition handler | 4C46D0 | 4C4480 | 4C87D0 |
| IME candidate handler | 4C4A30 | 4C47E0 | 4C8B30 |
| Bounded WORD append | 4BFDB0 | 4BFC70 | 4C4070 |
| Committed text buffer | D51528 | B56AB8 | B8F0D8 |
| Pending composition buffer | D51728 | B56CB8 | B8F2D8 |
| Editor state transfer | 4C588D | 4C565D | 4C9995 |
| IME positioning helper | 4C3D20 | 4C3BD0 | 4C7F20 |

## Separate message-driven path

Gameplay keyboard sampling uses GetKeyboardState and a VK-to-action table (#148). Text input has a separate ANSI WndProc subclass (not the gameplay polling wrapper). Offline installation at 4C3B90 obtains prior WndProc through GetWindowLongA(GWL_WNDPROC=-4), publishes previous pointer D5D890, then installs 4C4F70 with SetWindowLongA at 4C3BA8. Teardown at 4C3CC0 restores the prior pointer at 4C3CD5, clears ownership and resets related flags; a conditional module handle cleanup is also present. The corresponding registration/restoration calls and exact pointer operands are pinned in all builds. WndProc accepts four standard stack arguments, RET 10h, forwards unhandled or selected handled messages to the saved WndProc through CallWindowProcA. This is an existing subclass owner; a modern input hook must not assume the root WndProc is the only active handler or discard existing IME dispatch.

The dispatcher explicitly routes WM_CHAR (102h) to the character handler, WM_IME_STARTCOMPOSITION (10Dh), WM_IME_ENDCOMPOSITION (10Eh), WM_IME_COMPOSITION (10Fh) and WM_IME_NOTIFY (282h) through separate branches. WM_IME_SETCONTEXT (281h) masks lParam with 3FFFFFF0h, suppressing default composition/candidate UI flags; WM_IME_CHAR (286h) returns zero when the IME message path is enabled. Some paths conditionally forward; this is not a complete description of every message. The startup path also calls ImmDisableIME in a separate observed context; no claim that IME is universally disabled.

## Ordinary characters and committed composition

The WM_CHAR handler takes character in EAX, uses low WORD, plain RET. It requires the global active text flag and input mode ==1. It rejects values below 20h and between 7Fh and 9Fh. When the separate ASCII-only mode DWORD is nonzero, it also rejects values above 7Eh. For Japanese primary keyboard language (GetKeyboardLayout(0) & 3FFh == 11h), values A1h..DFh are converted by the native helper (offline 4BFF70, ECX input, EAX return) using subtraction of 140h modulo 16 bits, i.e. FF61h..FF9Fh; other above-ASCII values are rejected in this Japanese branch. Outside that branch the accepted low WORD is appended without general multibyte-to-Unicode conversion. ANSI message delivery is therefore a real limitation even though storage is 16-bit. Do not claim arbitrary Unicode, dead-key support, or surrogate-pair correctness. Backspace/Enter and other controls are not appended as text by this path; editing/confirmation actions need independent tracing.

Append receives EDX=destination, EDI=byte capacity, one stack source pointer, plain RET. It computes capacity/2-1 and scans existing WORD string before calling bounded copy at offline 4BFD60. All three 70-byte append bodies are identical. For 200h bytes, at most 255 nonzero WORDs plus terminator; not 255 Unicode graphemes or the final per-field input limit.

The composition handler (HWND, lParam flags on stack, caller cleanup, plain RET) acquires HIMC using ImmGetContext and dispatches on GCS flags. GCS_CURSORPOS (80h) queries cursor, normalizes negative result to zero. GCS_RESULTSTR (800h) uses ImmGetCompositionStringW with a 200h-byte local destination and converts the returned byte count to WORD count, terminates, then appends to the same committed buffer as WM_CHAR. GCS_COMPSTR (8h) uses the wide API and stores pending composition separately; GCS_COMPATTR (10h) requests up to 100h bytes and GCS_COMPCLAUSE (20h) up to 400h bytes. The offline pending-string copy passes capacity 100h bytes, despite a 200h-byte global region; do not conflate the two limits. No assertion of safe bounds on all API-returned lengths; these paths merit targeted boundary tests. The pending composition is not committed text and must not be inserted into the final field on every update.

Editor transfer (ESI object at observed branch): bounded copy with EAX=200h bytes, ECX=object+24h, EDX=committed buffer, then clears first WORD of shared buffer. Separate composition copy to object+224h uses twice object+20h as byte capacity. Candidate count/selection copied to +430h/+434h. These offsets agree across the three verified spans. This is the native editor state transfer, not evidence that this entire object is the earlier TTextInput object or that all text fields allow the same length. The transfer is gated by editing state and native action masks (offline 4C5800..4C588D); text and gameplay input paths are separate producers, not proof of independent focus/capture behavior. No blanket fix to gameplay suppression proposed.

## Candidates and original coordinate assumptions

All three use ImmGetCandidateListW: first request with zero buffer to get byte size, allocate, second request fills list. The offline code reads dwCount, dwSelection, dwPageStart and dwPageSize at +8/+C/+10/+14, recomputes page start when selection falls outside the page and copies WORD strings through list offsets at +18. Fixed candidate storage is cleared for 0x500 DWORDs (10 * 0x200 bytes). Observed copy loop bounds by candidate count and page size; no separate ten-entry clamp established in this loop. This is a review/acceptance target, not a reproduced overwrite. Additional legacy IME-reading paths exist; offline contains DBCS conversion using IsDBCSLeadByteEx and MultiByteToWideChar at 4C4586/4C4599. Online/PSUC lack that exact import/call pattern; their alternate reading mechanisms need further independent tracing.

The IME positioning helper sends COMPOSITIONFORM and CANDIDATEFORM data to ImmSetCompositionWindow and ImmSetCandidateWindow. All three explicitly use fixed point (637,477) and rectangle ending (639,479), consistent with 640x480 logical dimensions. Composition style is 0 or 1 depending on a native flag, candidate style 40h (CFS_EXCLUDE) on its applicable branch. This may deliberately move or suppress OS-managed IME UI rather than anchor it to the edit caret. Do not assume visual misplacement solely from these constants. Coordinate with Track A: test actual IME windows and game-rendered candidates at arbitrary aspect ratios before changing placement.

## Verification and scope

Run python3 research/compatibility/verify_text_input.py /path/to/reference.zip /path/to/PSUC.exe.

Local PASS for all three distinct game images and online alias equality: 27 pinned instruction spans (SHA-256 hex prefixes, full-file SHA-256 identity); 24 direct call edges; six IMM API thunk/name checks and three ANSI subclass-call checks per profile; one exact subclass operand and five committed-buffer raw operands per profile. Exact executed script blob cafe336700c820b6a7c8381735d965d15e24cb65. Wider semantic interpretations (including legacy candidate conversion and complete editing state) are manual inspection, not emulation. No Windows/IME test, no changes to settings, game, UI, input owner or configuration. Further work: map field-specific text restrictions and gameplay input suppression, identify legacy reading callbacks and compare modern IME behavior, test bounded composition/candidate lengths. Preserve native ownership.
