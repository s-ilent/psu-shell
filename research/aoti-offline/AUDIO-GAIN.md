# Track H — native volume and active voice refresh

Continuation of [AUDIO-TOPOLOGY.md](AUDIO-TOPOLOGY.md) and [SPATIAL-AUDIO.md](SPATIAL-AUDIO.md). Pinned AOTI offline reference; all VAs are preferred-image addresses. Names are analyst labels. No game modifications or Windows runtime claims. Native middleware strings identify SNDF 2.26b and CRI ADXF/PC 7.63, ADXT/PC 10.04, ADXDS 0900, ADXPC(PRO) 1.45, ADXCS/PC 1.22, AIXP/PC 2.89, MWSFD/PC 4.22 (February 2007 builds). Version strings alone do not establish reachability; the gain paths below establish two distinct owners and live stream/voice consumers.

## Effects: final gain is already logarithmic

The game SE owner [0xA6AA7C] stores its request multiplier at +0x5AC. The native setter 0x76F390 simply writes input / 127; it does not iterate existing voices. Its eight decoded call sites to the multiplier 0x770DF0 are 0x76F45A/638/829/987/BB9/EC5, 0x770125/30F. Do not use this field as persistent user gain: original transition paths at 0x76F101/12C/16B/196 write it. The base update at 0x76F19C..0x76F313 checks lifetime and stops/clears records, not a general gain refresh. Original request paths also skip the per-voice gain call when calculated level >=127, e.g. 0x76F666..67F.

The derived owner vtable 0x85A350 slot +0x14 = 0x776710 (ECX this, two stack arguments voice-pair pointer and level, AL boolean, RET 8). Checks pointer/handle state, calls 0x7CFCC0 with middleware handle and level at 0x776754, stores result in first DWORD of the pair. SNDF's setter 0x7CFCC0 (cdecl two stack args, status EAX) acquires the native critical section [0xE94E18]+0x9234, searches the 96-entry 0x2C-stride bank for the handle's identity, stores level & 0x7F at state +0x48D9 + index*0x2C, calls 0x7CF480, and applies the resulting LONG to IDirectSoundBuffer::SetVolume slot +0x3C at 0x7CFD87. Other branches are complex: a zero identity at 0x7CFCFC takes an early LeaveCriticalSection and then appears to continue into the scan and final leave. Do not call this routine with invalid/destroyed handles; investigate its native error path rather than copying its control flow.

0x7CF480 (cdecl four stack args, LONG EAX) calculates volume from asset table byte (scale 1/255), several native 0..127 gain bytes (scale 1/127), a further curve helper 0x7D4170, and signed WORD offsets. x87 constants: 0x856FD8 double 20, 0x909A98 float 1/255, 0x863D20 float 1/127, 0x909B70 float 10000, 0x909CD8 float -100. Nonzero factors use 20 log10; zero factors substitute/add severe attenuation. The final 0x7CF604..0x7CF628 converts into hundredths of a dB with the signed per-group offset and lower bound -10000. Do not treat the intermediate levels as DirectSound dB values. Native attenuation, asset envelope and category offsets should all remain intact. The related routines 0x7D0F20 (five cdecl args) and 0x7D4BA0 (seven cdecl args) also use native log gains and final -10000 floor, with distinct record fields.

Nine confirmed SNDF output dispatches (not a claim of all DirectSound calls in the executable):

| SetVolume VA | Native calculator | Buffer bank pointer field |
|---|---|---|
| 0x7CF8A3 | 0x7CF480 | state+0x48F0, stride 0x2C |
| 0x7CFD87 | 0x7CF480 | same |
| 0x7D0191 | 0x7CF480 | same |
| 0x7D368A | 0x7D0F20 | same |
| 0x7D38D9 | 0x7D0F20 | same |
| 0x7D1685 | 0x7D0F20 | state+0x36F4, stride 0x30 |
| 0x7D18F5 | 0x7D0F20 | same |
| 0x7D4E2A | 0x7D4BA0 | same |
| 0x7D533F | 0x7D4BA0 | same |

All push native signed volume and buffer self then call through vtable +0x3C. The ordinary buffer COM pointer exists in both banks; the 0x2C bank also has optional 3D pointer at +0x48EC. The 0x30 bank is also 96 entries (scan bound 0x1200 at 0x7D225A). This is record capacity, not a claim of 192 simultaneously playable effects or safe capacity expansion. The game-side 32-record layer remains separate.

## Native master command and active-voice refresh

The middleware has a global native gain byte at state +0xD9D, initialized 127 at 0x7CD328. Its writer is not the game-side +0x5AC setter. The queued command consumer under the existing SNDF timer critical section (0x7CE5EF) dispatches from 0x7CEB86 to 0x7D6280. Native two-level byte/target tables at 0x7D6EC4/EA8 and 0x7D6F88/F4C identify command high/next byte A0/01 (other fields still matter) -> 0x7D6524. The handler writes CL to state+0xD9D, then calls 0x7D1FA0 (0x7D653A, args include 0xA001), loops 16 groups calling 0x7D1B90/0x7D3B10, and calls 0x7CF800 with (0xA012,0x20) at 0x7D656F. 0x7D1FA0 scans 96 ordinary-bank records, filtered by current command/matching state, and the corresponding dispatch branches call 0x7D4DC0 to recompute volume. 0x7CF800 scans 96 spatial-bank records and dispatches volume recalculation via 0x7CF480 on 0xA012. Both return to their native caller with ordinary RET; their stack arguments are caller cleaned. The group pass can have additional native side effects, and this is **not** yet a safe public refresh API. Do not synthesize an unvalidated command or issue one every rendered frame.

This establishes an original route that reaches already-allocated voices. A future user-gain adapter should compose once at each final gain boundary, then schedule a single coalesced native refresh when the user level changes, under verified owner/lock/lifetime semantics. Preserve native gain bytes and fades. The command enqueue producer, state masks, group effects, error handling, teardown and classification of non-effect use need separate receipts before implementing it. A direct COM iteration from the ImGui/render thread would race the 5-ms timer and voice reuse. A read/modify/write of existing backend volume alone would accumulate attenuation on repeated slider moves and lose the original level.

## Music: CRI ADX stream envelopes and output

The owner [0xA6AA80] handles two stream selectors, handles at +8/+0xC. 0x76E390 (ECX owner, selector and level, AL result, RET 8) validates readiness and -960..0, computes native level = int((input+960)*owner[+4])-960, then calls 0x800130 (cdecl handle, level) at 0x76E3FC. Other decoded calls to 0x800130 occur at 0x76E6B6/766/7BA/86E/899 in start/focus restore paths. Selector 0 maintains +0x64 applied value and +0x68/+0x6C focus fields. Getter 0x76E450 uses 0x800150 -> 0x8010A0 (returns stream+0xC4), inverts the owner scalar and clamps -960..0. Do not offset either native target/readback or getter inverse; scripts can depend on them.

0x800130 -> 0x801CD0 stores native target at ADX stream+0xC4 under the existing synchronization path and, subject to current stream state, invokes 0x801B20 -> 0x804460 to configure the envelope. Envelope records are referenced from stream+0x20+0xC*index. Envelope +0x1C holds current native level, +0x24 target, +0x20 internal ramp position, +4 step, +8/+0xC elapsed counters, +0x10/+0x14 duration/delay. 0x804380 advances and clamps the ramp (0..0x316938 internal), converts via 0x804000, and invokes completion callbacks. The active stream path 0x801390 invokes it at 0x8013FA. Conversion 0x804100 special-cases native 0 and -960 as full-scale and zero envelope endpoints, respectively, with multiple interpolation modes. Preserve endpoints, timing and callbacks. This is why changing stream+0xC4 or using a second ramp would be unsafe.

0x801420 uses EAX = stream subrecord, EDI = stream owner, returns void; this is an internal register ABI, not a standalone cdecl API. It obtains current level via 0x803FB0 (envelope+0x1C). Two paths:

- ordinary dispatch 0x801489: current + stream+0xCC -> stream object slot +0x2C;
- multichannel branch at 0x801460: loop channel count stream+0x8C, current + stream[+0xC8][channel] + stream+0xCC -> slot +0x34.

These are CRI internal vtables with caller cleanup, **not COM methods**. Constructor 0x803D10 writes vtable 0x86D618. Its +0x2C = 0x803C80 (clamps level to >= -960 then tailcalls 0x743870), +0x34 = 0x803CC0 (accepts channel zero and calls 0x743870). 0x743870 -> 0x7430E0 caches native level in the ADX instance +0x40 (WORD), combines optional additional level and calls 0x7499F0 -> 0x74D2D0 -> 0x74C0E0. At 0x7499FE the integer is multiplied by float 0.1; 0x74C112 multiplies by 100, subtracts 0.5, converts using the native float-to-int helper and clamps -10000..0. If global 0xA6A868 is nonzero, 0x74C14E issues IDirectSoundBuffer::SetVolume against object +8. Independently caches applied native gain *0.01 at object +0x50. This confirms ADX native integer units of tenths of a dB on the traced ordinary path (not the SNDF 0..127 scale); native -960 is -96 dB prior to offsets/clamps. Native envelope zero and endpoint semantics must remain intact.

There is also a distinct internal vtable at 0x86D708, set by constructor 0x803F30. Slot +0x34 = 0x803EE0 -> 0x8032D0 -> 0x8025D0, caches the original channel level at +0x1EC+4*index, scales by 0.1, and calls 0x74D330 for one channel or a pair. 0x74D330 computes exponential gain and stores float to object+0x58+4*channel (indices 0..31). Its downstream PCM application and ownership are not yet established; do not claim complete music coverage or treat this as another SetVolume COM slot. 0x803248 also reaches the ordinary 0x74D2D0 path. ADX routines can be shared by streamed voice, movie and other content, so stream ownership must be established before calling any broad sink exclusively BGM. No new adjustment to movie/voice categories.

## Implementation boundary decision (research only)

Candidate for SNDF: the nine final output call sites or their three calculator return values, one application of user attenuation, no change to native cache fields. Candidate for ADX: track stream identity from the two BGM handles and apply separate gain to the final ordinary and multichannel outputs without changing envelope targets/current/readback. Neither candidate is an approved patch plan yet: cover all dynamic stream types and existing voices, confirm function/COM ABI and synchronization; audit command enqueue, lifetime and voice reuse. Verify 100% bit-for-bit passthrough, monotonic 0..100 level, explicit mute, no amplification, no drift across repeated changes, no alteration to native fades, no category crossover, and no per-frame sweep or extra audio roots. A linear amplitude factor g in (0,1] corresponds to 2000*log10(g) DirectSound hundredths-dB offset (50% approximately -602). Add only to already-final valid volume; clamp to [-10000,0], use exact native pass-through at unity, preserve mute. This is a proposed policy, not native behavior. Do not apply that offset to stream level/cache, asset or positional inputs. Use a separately validated path for per-channel PCM gain.

## Windows acceptance and remaining work

Capture baseline counts, native vs applied levels, identity/generation and return codes at verified output boundaries with the existing diagnostic owner. Capture startup/stopped/active effects, looping ambient, UI, BGM crossfades, focus loss/regain, muted categories, change level repeatedly, voice reuse, movie/voice and exit. Record active backend module, time, thread and actual channel format without logging every audio event indefinitely. Perform with original and enhanced FPS. Actual mixing/latency, stream class and active refresh behavior are open. No DLL, INI, settings UI or backend installation in this research-only batch.

Run `python3 research/aoti-offline/verify_audio_gain.py /path/to/reference.zip`. Exact tested script Git blob ab36b64109c8719a31054f5ad1d4b60b313ddfb8: 27 instruction spans, 38 call edges, ten volume sinks, ten constants, internal vtable and command/bank checks PASS. Static executable receipts, not native execution or runtime acceptance. The next batch should resolve the active refresh producer and stream class/PCM consumer, then build a bounded comparison kit.

## Follow-up

See [AUDIO-REFRESH.md](AUDIO-REFRESH.md) for precise command fields, queue ownership, selector-0 primary music vs unclassified selector-1 content, ordinary output class for both game handles and verified PCM consumers. The earlier broad BGM label for selector 1 must not be used for category interception.
