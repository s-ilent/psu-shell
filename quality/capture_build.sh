# Source from a build script after changing to the repository root.
# With --capture-commands, emit exact compiler argv as JSON lines instead of
# compiling. Linkers, resource generation and packaging stay in normal mode.
PSU_CAPTURE_COMMANDS=0
if [[ ${1:-} == --capture-commands ]]; then
    PSU_CAPTURE_COMMANDS=1
fi
psu_compile() {
    if (( PSU_CAPTURE_COMMANDS )); then
        python3 -c 'import json, os, sys; print(json.dumps({"directory": os.getcwd(), "arguments": sys.argv[1:]}))' "$@"
    else
        "$@"
    fi
}
