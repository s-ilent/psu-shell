# Documentation map

Use the root [README](../README.md), [framework contract](../FRAMEWORK.md) and [workstreams](WORKSTREAMS.md) as current development guidance. [AGENTS.md](../AGENTS.md) defines contribution boundaries. The latest integrated receipt at this revision is [E37](../evidence/e37-integration.md).

## Current subsystem entry points

| Area | Starting point |
|---|---|
| UI and original engine | [Native semantic catalog](research/README.md), [offline native reference](../research/aoti-offline/README.md) |
| High FPS | [Track B status](track-b/INTEGRATION.md) |
| Graphics | [Renderer design](../graphics/research/RENDERER-DESIGN.md), [quality extension receipts](track-c/NATIVE-QUALITY.md) |
| Controllers | [Track D index](track-d/README.md) |
| Compatibility | [Executable admission](research/executable-admission.md), [cross-build evidence](../research/compatibility/README.md) |
| Diagnostics | [Debug workspace](DEBUG-WORKSPACE.md) |
| Audio | [H11 persistent positioning](track-h/H11.md), [E36](../evidence/e36-integration.md) |
| Settings | [Settings App](SETTINGS-APP.md), [Track I index](track-i/README.md) |
| Code quality | [Track G tooling](../quality/README.md) |

## History and evidence

[HISTORY.md](HISTORY.md) links superseded root guidance at an immutable revision. Per-track dated notes live in their own directories; `evidence/` records combined integration and feature verification. `research/` and `docs/research/` contain native binary-verifiable and semantic research, respectively. These are not interchangeable with current implementation instructions.

Keep test counts, binary identities and unresolved observations attached to the revision and fixture that produced them. Move obsolete guidance into history rather than appending conflicting instructions to current entry points. Preserve unique research and original shader identities, even when two records have identical bytes.
