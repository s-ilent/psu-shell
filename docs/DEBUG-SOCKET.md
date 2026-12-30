# Debug socket and engine inspector

The debug frontend exposes the same element contract to the ImGui windows and to a loopback TCP socket. The ImGui controller and an external agent therefore enumerate, read and write the same fields; there is no second control path.

## Endpoint and lifecycle

- Default endpoint: `127.0.0.1:27099`.
- Override the port with environment variable `PSU_DEBUG_PORT` (1–65535). The listener always binds loopback only and is unauthenticated by design.
- The server starts lazily on the first native timing event when the ImGui debug frontend is active; it never starts in `DllMain` or from the worker thread.
- A worker thread owns all sockets and never reads game state or process memory. Complete request lines enter a bounded request/response slot queue. The game thread drains them at `TIMING_AFTER_PACE` through the same `DebugRuntime` as the panel, using the snapshot refreshed every native frame and the bounded `SafeMemory` reader.
- Socket lifetime is process-scoped once started and independent of D3D device resets. Bind/listen failure is reported in the UI/statistics and does not affect the game.
- Limits: line-delimited requests (8 KiB request line), bounded response line (128 KiB; the full descriptor list is about 80 KiB), at most four clients, at most eight requests and one mutation per native frame, at most 4096 bytes per memory read. Oversized or malformed input receives an error or is dropped without touching game state.

## Protocol

Newline-delimited JSON, one request per line and one response per line. Requests may carry a correlation `id` for ops other than `get`/`set`; `get`/`set` use `id` as the field id and echo it. Envelopes:

```json
{"ok":true,"id":"request-id","result":{...}}
{"ok":false,"id":"request-id","error":{"code":"unknown_field","message":"unknown field"}}
```

### `list`

Returns windows → sections → field descriptors:

```json
{"id":"req-1","op":"list"}
```

Each field descriptor includes `id`, `label`, `kind` (`bool`, `int`, `uint`, `uint64`, `float`, `text`, `action`), `flags`, `readOnly`, `available`, `source` (the engine research or implementation reference), and the applicable bounds/choices.

### `get`

```json
{"op":"get","id":"pacing.framerate.rate"}
{"op":"get","ids":["engine.display.width","engine.timing.frame_tick","graphics.rendering.msaa"]}
```

Result: `{"values":{"id":value,...},"errors":{"id":"reason",...}}`. Values are read live at the game-thread service point; `errors` entries use field status names (`unavailable`, `unknown_field`, `failed`).

### `set`

```json
{"op":"set","id":"pacing.framerate.rate","value":144}
{"op":"set","id":"graphics.rendering.msaa","value":2}
```

Validation uses the shared contract (type, range, choices, availability, read-only). On success the returned `PsuDebugCommand` is queued through the existing lifecycle owner and the response is `{"status":"queued"}`. Changes apply at the next native frame boundary and are visible on later `get` calls. Errors: `unknown_field`, `read_only`, `unavailable`, `invalid_value`, `failed`. Engine readouts are read-only; only options with existing lifecycle owners are writable.

### `mem.read`

```json
{"op":"mem.read","address":"0x00A6C750","length":8}
```

Result includes `address`, `length`, `data` (lowercase hex) and `stable:true`. The read is validated (non-null/low address, overflow, maximum length), performed twice through `ReadProcessMemory` and retried a bounded number of times; a concurrent writer yields `unstable` instead of torn data. Invalid/unmapped addresses return `invalid_address` or `unmapped`. No arbitrary memory write operation exists.

### `struct.list` / `struct.read`

`struct.list` returns documented named AOTI-offline structures. `struct.read` reads a named structure (resolving its live root) or an explicit field layout:

```json
{"id":"req-7","op":"struct.read","name":"camera_core"}
{"id":"req-8","op":"struct.read","name":"csd_canvas0"}
{"id":"req-9","op":"struct.read","address":"0x00A6C750","fields":[{"name":"width","offset":0,"type":"u32"},{"name":"height","offset":4,"type":"u32"}]}
```

Named schemas: `camera_core`, `csd_canvas0`, `csd_canvas1`, `joystick_action0`, `joystick_action1`, `joystick_device0`, `joystick_device1`, `se_owner`. The base names `joystick_action`, `joystick_device` and `csd_canvas` with `"index":0|1` are accepted too. Supported explicit types: `u8`, `u16`, `u32`, `u64`, `i8`, `i16`, `i32`, `i64`, `f32`, `f64`, `ptr`, `bytes:N` (N ≤ 64). Each field reports `status:"ok"` with a decoded `value`, or `status:"error"` with an error code; `partial` marks responses with failed fields. Named schemas require the AOTI offline executable and return `unavailable` on other profiles. The JSON parser arena is bounded (128 nodes, depth 8, 190-byte strings), so an explicit `struct.read` request carries at most about 40 fields in practice even though the handler cap is 64.

### `ping` / `info`

`ping` returns `{"pong":true,"protocol":1}`. `info` reports endpoint, protocol, executable id, catalog window/section/field counts and socket statistics.

## Engine data in the ImGui windows

Engine fields are read on demand through the same `SafeMemory` backend and are tagged with their source. Sources are the repository native research record:

- `engine.display.*`: screen width/height globals (`A6C750/A6C754`), native display mode (`0x93FE90`), final device/HWND globals (`A6C760/A6C76C`), renderer pointer and dirty byte (`[0xD5D9E0]+0x42`), native RATE tier (`0x9A3AF8`) and post-effect byte (`0x9A3AEF`). References: `docs/research/aoti-offline.md`, `research/aoti-offline/DISPLAY-MODE-CONSUMERS.md`, `research/aoti-offline/TIMING.md`.
- `engine.timing.*`: native frame tick (`0x9A3824`), rate (`0x9A3830`), field state/root/transition globals, plus `TimingEvent` pacing intervals and counters. References: `docs/research/aoti-offline.md`, `research/aoti-offline/TIMING.md`.
- `engine.camera.*` and `engine.light.*`: selected camera index/table/core, view/inverse/projection matrices and direction (`+0x10/+0x50/+0x90/+0xD0`), shared view (`A5DF70`), and up to eight native light records (`D6D198`, stride `0xC8`, count `D6D134`, enabled/type before the cursor, derived position/direction at `+0x60/+0x6C`). References: `docs/research/aoti-offline.md`, `research/aoti-offline/TIMING.md`, `research/aoti-offline/RADAR-CAMERA.md`, `research/aoti-offline/fields.tsv`.
- `engine.input.*`: raw native joystick action state and device records (`A71400` stride `0x24`, `A712F8` stride `0x84`) plus plugin input lifecycle counters. References: `research/aoti-offline/INPUT.md`, `docs/research/aoti-offline.md`.
- `world.csd.*`: CSD canvas records (`A715FC`/`A71618`). Reference: `research/aoti-offline/CSD-CAST-COORDINATES.md`.
- `world.radar.*`: icon queue count/buffer via pointer global `D5E8B8`. References: `research/aoti-offline/fields.tsv`, map-icon evidence.
- `world.audio.*`: SE/BGM owner pointers (`A6AA7C`/`A6AA80`), active record count, listener origin/look, SE gain, focus bit and bounded SE record fields. References: `research/aoti-offline/AUDIO-TOPOLOGY.md`, `research/aoti-offline/AUDIO-GAIN.md`.
- Plugin overview/options/counters come from the refreshed `PsuDebugSnapshot` (`debug/debug_api.h`); engine anchors live in `debug/engine_anchors.h` and are gated by executable identity. Other executables report engine fields unavailable instead of reading guessed addresses. Failed/unmapped pointers report an error or unavailable state and never retain a stale last-good value.
- Dynamic native objects without a verified static root (for example radar state and tracked UI windows) are intentionally not read by guessed address; use `mem.read`/`struct.read` with a pointer obtained from a verified root, or extend the anchor table with new verified evidence.

## Client

`tools/psu_debug_client.py` is a standard-library client:

```sh
python tools/psu_debug_client.py list
python tools/psu_debug_client.py get engine.display.width pacing.framerate.rate
python tools/psu_debug_client.py set graphics.rendering.msaa 2
python tools/psu_debug_client.py mem-read 0x00A6C750 8
python tools/psu_debug_client.py struct-list
python tools/psu_debug_client.py struct-read camera_core
```

Use `--host`/`--port` to target a non-default endpoint. The client prints pretty JSON and exits non-zero on protocol errors.

## Safety rules

- Reads never dereference an address in the provider/parser; all game-memory access goes through `SafeReader`.
- Reads are bounded and stable-checked; structured reads return per-field partial results. No arbitrary memory writes.
- The worker thread never touches game state; requests are serviced only on the game thread at the existing native boundary, and socket failures never propagate into render/timing callbacks.
- `set` uses the existing `PsuDebugCommand` validation and lifecycle owners; no new patch site or persistent INI write is introduced.
