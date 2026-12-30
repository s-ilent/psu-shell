# Native material animation

Pinned executable: SHA-256 `97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32`.
All addresses are preferred-image VAs. Names are analyst labels, not recovered symbols.

The [actual PC NN resource corpus](../compatibility/ORIGINAL-NN-RESOURCE-CORPUS.md#motion-tables) includes 19 NXMA material motions with 1414 key records (451 eight-byte, 963 sixteen-byte). Every root has authored frame rate 30. These serialized counts complement, but do not prove a mapping to, the native scalar curve dispatcher below. Category-dependent flags and channel indices must remain intact.

## Ordinary evaluation

At 0x4FF098, 0x72C990 receives four cdecl arguments (destination model,
base model, clip, float time). With the material-animation flag 0x10,
it maps time, calls 0x72BB90 at 0x72C9C7 to restore base material records,
then 0x72C780 at 0x72C9D6 to apply tracks. The graph contains material
pairs and separate color (+8), render-state (+C) and texture-stage (+10)
children. 0x72BB90 copies 80-byte color, 64-byte render state and stock
32-byte texture-stage payloads. A shallow destination clone is not safe.

The dispatcher iterates material indices in ascending order. UV track
channel flags 0x00800000, 0x01000000 and 0x01800000 target U, V or both.
The 40-byte track uses signed 16-bit material and stage indices at +8/+A,
key count at +1C and array pointer at +24. The stock stage has 32 bytes;
a separate 48-byte format exists. UV writes +8/+C and clears bit 30
of its flags. Exact independent RGB (0x200/400/800/E00) and alpha
(0x1000) dispatches write to the color child instead.

## Curve dispatch

| Key format (track+4 & 0xE77) | Function | Layout |
|---|---|---|
| 2 scalar | 0x73D530 | time/value, 8 bytes |
| 2 pair | 0x73F020 | time/U/V, 12 bytes |
| 4 scalar | 0x73D3C0 | time/value, 8 bytes |
| 4 pair | 0x73EFD0 | time/U/V, 12 bytes |
| 0x20 scalar | 0x73EC00 | time/value/incoming slope/outgoing slope, 16 bytes |
| 0x10 scalar | 0x73DD10 | time/value, incoming time/value offsets, outgoing time/value offsets; 24 bytes; time solver 0x73D950 |

Each evaluator receives keys/count/float time/output by cdecl. Step
search selects the greatest key time not greater than the sample (native
search initializes at index zero). It does not interpolate across key
boundaries. 0x73EC00 uses the left outgoing slope and right incoming
slope times segment duration in its cubic polynomial; after the last key
it returns the last value. The scalar dispatch table starts at 0x72C62C;
five function destinations precede the 31-byte selector table, including
entry 30 for type 0x20. The constant at 0x9099F4 is float 3.

## Evidence and limitations

Static binary signatures and direct relative call edges are checked
against the pinned executable. The portable read-only subset in
`modules/highfps/material_curve.h` reproduces eligible UV samples in
private records; the full texture record must match at ordinary time
before fractional draws are permitted. Mixed RGB/alpha tracks can now
coexist, but those color values are not fractionally evaluated. Stepped
UV keys remain discrete. Unknown flags, extended texture formats,
unmodeled time remaps and unsupported cubic formats are excluded.

The tests exercise curve math and a mock material graph, including
same-time parity, ownership, exact draw bytes and source preservation.
They do not demonstrate native in-game parity or coverage. See
[Track B integration](../../docs/agents/track-b/INTEGRATION.md) for current
implementation and runtime gates.

## Time-solved scalar cubic (type 0x10)

0x73DD10 finds the left key at 24-byte stride, returns its value after
the last key, otherwise calls 0x73D950 at 0x73DD75 (five cdecl float
arguments: left time, left outgoing time offset, right time, right
incoming time offset, sample time; returns parameter in ST0). Its
value polynomial uses the matching outgoing/incoming value offsets.
Thus the cubic control points are (t0,v0), (t0+outX,v0+outY),
(t1+inX,v1+inY), (t1,v1). Time is solved first, not normalized and
used directly as the value parameter. 0x73D950 stores coefficients in
float temporaries, begins at normalized time, tries up to eight Newton
iterations, then uses a separate bounded search. Constants: -2 at
0x909BF0; 3 at 0x9099F4; derivative/residual scale 2^-16 at 0x909998;
squared correction threshold 2^-32 at 0x8545D4. The portable subset
rejects reversed or crossing time handles, nonconvergence, derivative
degeneracy and fallback search rather than claiming full native parity.
The existing full same-time texture-record parity and replay identity
gates still apply. No extra native calls or write sites.

Full PE code-range hashes (SHA-256, preferred image VAs):

- 0x73DD10 length 185: `ec5212729daea721ea3461ab4a561302118bc1308b95225580b5c68843b3d860`.
- 0x73D950 length 951: `ad0253ceaad7ffc3a9dbfdf9edb9fd1ced551034e1e62e177d2e70df0b58e305`.

These hashes are static evidence; the native x87 implementation was not
executed in the current host. The independent Bernstein/bisection test
checks numerical agreement, not bit-exact native parity.
