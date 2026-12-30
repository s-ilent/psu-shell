# Historical UI runtime owner and coordinate evidence

Archive recovery pass 9, 2026-12-16. Complement the existing [dialogue provenance](../../research/aoti-offline/DIALOGUE.md), [CSD coordinate research](../../research/aoti-offline/CSD-CAST-COORDINATES.md), [radar frame owner](../../research/aoti-offline/RADAR-FRAME-OWNER.md), and [diagnostic sampling](../../evidence/csd-trace-sampling.md). These are recovered v0.32 diagnostic records, not stock rendering traces or new validation of current Track A.

## Source deduplication

Two supplied historical text exports were recovered and parsed locally:
- Pasted text(20261210-233706).txt, 395811 bytes, 1797 lines, SHA256 fdd7706fc940fa676f2ad2a6997322be986cb8da8a9a025d8599787141b5e91d.
- Pasted text(20261210-233922).txt, 432758 bytes, 1967 lines, SHA256 b1c8e6149cf6624cf272b2a0ff5fbb3a85cbcde92ccd2a263e82ae6280c6922c.

The entire shorter file's 1797 decoded lines equal the first 1797 lines of the longer file in order. The latter adds 170 lines; these are NOT two independent runtime samples. All counts below use the longer export only. Header identifies unified profile, AOTI offline reference, 3840x2160, mode requested/effective 23. This is an instrumented trace with bounded sampling, not frame-by-frame exhaustive coverage. No runtime pointers or textual game content reproduced.

## Native window identity census

Joined all 108 selectable-window records to the primary identities in the regenerated [RTTI census](archive-full-rtti-census.md). All eight vtables resolved. Counts are log observations, not instances or frames. Eligibility is the diagnostic's own classification, not an original game field or current policy.

| Vtable | RTTI class | Records | Eligibility |
|---|---|---:|---|
| 008B6F9C | TWindowCommon | 40 | 0 |
| 008B78D4 | TWindowMessage | 11 | 0 |
| 008B7504 | TWindowDialog | 10 | 0 |
| 008B7F5C | TWindowSelect | 25 | 1 |
| 008BFDAC | TSaveWindow | 10 | 1 |
| 008BBEC4 | TLobbyActionMenu | 3 | 2 |
| 008B769C | TWindowList | 6 | 1 |
| 008B85F4 | TWindowSelectSirent | 3 | 0 |

Native anchor enum observed: seven records anchor=0 (four TWindowMessage, three TWindowSelectSirent); other 101 anchor=1. TWindowCommon always observed at update return 005734D0. TWindowSelect and TWindowList observed at 005736B6, 00573705, 00573736 and 00573D1B. SaveWindow observed at 005736B6 and 00573705. TWindowSelectSirent observed at 005736B6, 00573705 and 00573736. Shared update sites cannot alone distinguish derived owner identity. Do not infer relationship between consecutive windows; existing static DIALOGUE.md supplies stronger creation/position provenance.

## CSD canvas and project identity

40 canvas observations; every requested size exactly equals the effective size in logged float32 bits. Decoded sizes and flags:

| Project flags | Canvas width x height | Samples |
|---|---|---:|
| 00000000 | 640 x 480 | 15 |
| 00000018 | 3840 x 2160 | 10 |
| 80000004 | 640 x 480 | 4 |
| 10000004 | 640 x 480 | 4 |
| 00100005 | 640 x 480 | 3 |
| 00100004 | 640 x 480 | 2 |
| 10000005 | 640 x 480 | 1 |
| 00800004 | 640 x 480 | 1 |

The mixed logical canvas sizes are observed within one 4K session; do not assume a single global canvas from the physical screen. The exact flag pattern 0x18 is associated with physical size here, not a universal flag decoder. Existing source research is needed for meanings of individual bits.

21 project draw records: 20 matched cached provenance, one unmatched at 005727F2 (flags=0, update_return=0). All 21 log logical=0. Logical is the historical diagnostic field, not a contradiction of the observed 640x480 canvas records. Unmatched draw demonstrates that an observed draw can lack known update provenance. No inference that a stale cache caused the unmatched event.

778 CSD vertex records, 20 distinct draw sites, 30 distinct update returns. 143 format 1, 635 format 2, all finite. 557 scaled, 221 unchanged by the historical adapter. These sampling counts do not measure actual UI coverage. 582 font glyph records (534 scaled, 48 not); 132 raw vertex records (72 scaled, 60 not; 66 each formats 1 and 2, all finite). Both font glyph passes 004B75E5 (312) and 004B73DA (270) occur. All 38 sampled font enqueue provenance triples use enqueue 004B874E; 33 use origin_return 005672EF, two use 005AF2B6/005AF408, two use 004B7A94/004B7AE1, one uses 005FC146. Five distinct non-common origins plus common wrapper. 35 distinct nonzero outer returns and three zero outer returns. Neither enqueue nor glyph log totals are complete queue operations.

## Dialogue anchor and arrow evidence

68 dialogue anchor records, all kind=1. Direct equality compared using recorded float bit pairs, not inferred coordinates.

| Mode | Flags | Samples | Chosen pair |
|---|---|---:|---|
| 2 | 00000034 | 44 | Projected = layout |
| 2 | 00000030 | 8 | Projected = layout |
| 2 | 00000000 | 8 | Projected = layout |
| 1 | 00000036 | 8 | Smooth |

In every mode-2 sample the chosen bits equal both projected and layout, and differ from smooth. In every mode-1 sample chosen bits equal smooth and differ from projected and layout. This establishes observed choices in this diagnostic only, not the semantics of native flag bits or an exhaustive dialogue positioning state machine.

51 arrow observations: TFukidasiNormal (008B9384) 43 mode-2 and two mode-1; TWindowMessage (008B78D4) four mode-0; TWindowDialog (008B7504) two mode-3. Distinct parent identities resolve through the complete RTTI catalogue. Do not assume all dialogue tails are world projections or all belong to a single message type.

## Radar and marker provenance

Two lookup records: 0059D73A name hari, 0059DB78 name direction. These are literal CSD lookup names. Four identical frame observations (native input float bits decode to approximately x=3426, y=164, w=h=124; adapter output x=3174, y=168, w=h=372). Four identical clear-viewport records: input 465,37,127,127 -> output 3171,165,381,381. The frame and clear rectangle have separate origins and extents; do not force their sizes equal. See existing radar research for actual transforms and camera identity.

Four marker records at sites 0059B11A, 0059B14E, 0059B222, 0059B0B0. First three share input anchor bits 45010946,44905084 and extent bits 42840000,42840000 (66 x 66); fourth uses anchor 44C7A2CF,448692F3 and extent 42F78000,42F78000 (123.75 x 123.75). All four offset bits zero. This only records observed producer geometry; it does not identify each marker's game meaning.

## Other archive dispositions

The recovered snapshot handoff contains evidence/material-packet-snapshot.md, Git blob fd8fd7763c8a89a3e986d638db547710e0af6878. Reassembled from six base64 chunks and verified Git blob hash; exact same blob exists on main 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54. No duplicate import. The earlier 148-packet WRITEONLY/DYNAMIC negative result is already preserved there.

Pasted text(20261210-230407).txt (40634 bytes, SHA256 2876819ebaf984e035a04635f5fca411867317d9601536b10163012b40dd23bc) is a 680-line concatenated log of five enhanced-renderer starts (0.5.1, 0.6 twice, 0.6.1, 0.8), not native stock behavior. All five show 3840x2160 windowed non-MSAA backbuffer request/result and separate scene_msaa active samples=8; all 30 capability records report success for 2/4/8 samples on formats 21/22 with depth 75. All five log native_caps max_af/effective_af=16, filter bits 03030700, and 19 named VS/PS pairs. Later logs show successful NVIDIA A2C/SSAA capability queries. These are capability, creation and comparison-toggle logs, not evidence of actual visual coverage or corrected A2C edges. No further old feature code imported.

No fresh game execution, build, or runtime visual acceptance. Raw logs remain outside Git. Current UI code and native semantic notes take precedence over the v0.32 adapter's historical policy.
