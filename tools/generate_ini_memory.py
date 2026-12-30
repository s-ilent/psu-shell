"""Generate the PSU memory-only variant of the vendored inih r63 parser."""
from pathlib import Path
import re
import sys
root = Path(__file__).resolve().parents[1]
vendor = root / "third_party/inih"
src = (vendor / "ini.c").read_text()
code = src[src.index("/* Strip whitespace"):src.index("/* See documentation in header file. */\nint ini_parse_file")]
code += src[src.index("/* An ini_reader function"):src.index("/* See documentation in header file. */\nint ini_parse_string(")]
start = code.index("    /* Uses a fair bit of stack")
end = code.index("    size_t offset;", start)
code = code[:start] + "    *section = '\\0';\n\n" + code[end:]
code = code.replace("int ini_parse_stream(ini_reader reader, void* stream, ini_handler handler,\n                     void* user)", "static int ini_parse_stream(ini_reader reader, void* stream, ini_handler handler,\n                     void* user, char* line, char* section, u32 max_line)")
code = re.sub(r"    assert\([^\n]+\);\n", "", code)
code = code.replace("if (*end == ']') {", "if (*end == ']' && !end[1]) {").replace("sizeof(section)", "max_line").replace('ini_find_chars_or_comment(start, "=:")', 'ini_find_chars_or_comment(start, "=")').replace("if (*end == '=' || *end == ':')", "if (*end == '=')")
for old, new in (("size_t", "u32"), ("NULL", "0"), ("isspace", "psu_ini_space"), ("strchr", "psu_ini_char"), ("strlen", "psu_ini_length"), ("ini_handler", "PsuIniLocatedHandler"), ("ini_reader", "PsuIniReader"), ("ini_parse_string_ctx", "PsuIniStringContext")):
    code = re.sub(r"\b"+old+r"\b", new, code)
code = re.sub(r"\bini_(\w+)", r"psu_ini_\1", code)
code = "/* Derived from vendored inih r63 ini.c (BSD-3-Clause, Ben Hoyt, 2009-2025).\n   Memory-only adapter. Regenerate with tools/generate_ini_memory.py. */\n"+code
out = vendor / "psu_memory.inc"
if "--check" in sys.argv:
    assert out.read_text() == code, "Generated inih adapter is stale"
else:
    out.write_text(code)
