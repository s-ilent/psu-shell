# inih r63
Upstream: https://github.com/benhoyt/inih/tree/r63
License: BSD-3-Clause; see LICENSE.txt. The original ini.c and ini.h are retained
byte-for-byte (Git blobs d0f950d87e0106f11bae82efca242f29d824fad8 and 727aa5cbfc4870588906544341542a211b5bd134).
PSU compiles the generated psu_memory.inc only, via core/ini_reader.h. The
generator removes FILE-based APIs, replaces CRT string/character helpers with
local equivalents, takes scratch buffers from the caller, disables multiline
and inline comments, and requires a closing bracket at end of a section line
and '=' as the assignment delimiter. The generated file preserves upstream
parser control flow and BSD attribution. No upstream build dependency or DLL.
Run python3 tools/generate_ini_memory.py --check to verify the derived source.

The editor requests inih's line-number callbacks to edit only the located assignment lines, without reserializing the rest of the document.
