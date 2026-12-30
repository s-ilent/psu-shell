# Building from source

Run commands from the repository root. The plugin targets Windows x86.

| Target | Windows | Linux cross-build |
|---|---|---|
| Lean plugin | `build.cmd` | `bash build-cross.sh` |
| ImGui plugin | `build-imgui.cmd` | `bash build-imgui-cross.sh` |
| Settings app | `build-settings.cmd` | `bash build-settings-cross.sh` |

Windows builds require the x86 MSVC environment. Linux builds use clang-cl and lld-link; ImGui and Settings use Zig 0.15.2. The production install gate requires an original AOTI Offline reference executable via `PSU_PLAN_EXE`.

## Host checks

```sh
python3 tests/test_components.py
python3 tests/test_framework.py
python3 tests/test_profile_reader.py
python3 quality/verify_install_plan.py --host-only
```

Host checks do not establish Windows gameplay compatibility. Additional differential tests may require local [reference inputs](../Third-party-and-reference-inputs.md). Historical workflows are preserved in `ci/archived-workflows/` and not activated automatically.

See the [framework contract](../../FRAMEWORK.md) for native ABI details.
