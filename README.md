# PSU Shell

PSU Shell is a Windows compatibility and enhancement plugin for **Phantasy Star Universe: Ambition of the Illuminus**. It preserves the original game's simulation and art direction while improving support for modern displays, controllers, graphics and performance.

This is a source development preview, not a validated binary release. You need your own copy of the game.

## Features

- Display and UI scaling, including radar, dialogue, fonts and input.
- Configurable SDL3 controller support, with native fallback, dead zones and rumble.
- Anisotropic filtering, MSAA and alpha-to-coverage; experimental lighting, ambient occlusion, bloom, grading and depth of field.
- F9 turbo and experimental high-refresh rendering with the original 60 Hz simulation.
- Native audio improvements and optional spatial and external audio-backend work.
- A standalone settings editor and optional in-game diagnostics.

Core settings default conservatively; unfinished features are opt-in. See [feature and compatibility status](PUBLIC-PREVIEW.md). AOTI Offline is the primary target.

## Documentation

[Documentation index](docs/README.md)

- [Getting started](docs/User/Getting-started.md)
- [Build from source](docs/User/Building.md)
- [Settings application](docs/SETTINGS-APP.md)
- [Developer overview](docs/DEVELOPMENT-OVERVIEW.md) and [research index](docs/README.md)
- [Third-party notices and reference inputs](docs/Third-party-and-reference-inputs.md)

Original PSU Shell code is [MIT licensed](LICENSE). Third-party components and referenced game artwork retain their respective rights. PSU Shell is unofficial; game executables, data archives and native fonts are not distributed here.

Editable UI atlas artwork and reconstruction recipes are preserved in private development; they are not included in this source snapshot. They are not yet a finished texture pack or enabled default mod.
