#!/usr/bin/env python3
"""Read-only repository hygiene gate; no external dependencies or game files."""
import argparse
from collections import Counter, defaultdict
from pathlib import Path, PurePosixPath
import posixpath
import re
import subprocess
import urllib.parse

ROOT = Path(__file__).resolve().parents[1]
ROOT_FILES = frozenset({
    ".clang-format", ".clang-format-ignore", ".clang-tidy", ".gitignore",
    "AGENTS.md", "FRAMEWORK.md", "README.md", "PUBLIC-PREVIEW.md", "LICENSE", "LICENSE.md",
    "build-cross.sh", "build-imgui-cross.sh", "build-imgui.cmd",
    "build-settings-cross.sh", "build-settings.cmd", "build.cmd",
    "psu-fix.ini", "trace.c",
})
# Explicit maintainer-authorized research archive. Do not generalize this exception.
PRESERVED_ARCHIVES = frozenset({
    "graphics/research/native-shaders/decompiled/decompiled.zip",
})
FORBIDDEN_SUFFIXES = {
    ".exe", ".dll", ".obj", ".lib", ".pdb", ".ilk", ".exp", ".o", ".a",
    ".so", ".log", ".zip", ".7z", ".tar", ".xz", ".gz", ".dmp", ".bin",
    ".sdf", ".dds", ".nbl", ".res", ".pyc", ".pyo", ".scr",
}
LOCAL_DIRS = {
    "__pycache__", ".pytest_cache", ".zig-cache", "zig-cache", "zig-out",
    "build", "dist", "local", "captures", "references", "build-settings",
}
ACTIVE_GUIDES = (
    "README.md", "AGENTS.md", "FRAMEWORK.md", "docs/README.md",
    "docs/agents/WORKSTREAMS.md", "docs/agents/README.md", "docs/agents/AGENT-GUIDE.md", "docs/agents/RELEASE-CHECKLIST.md", "docs/SETTINGS-APP.md", "docs/DEBUG-WORKSPACE.md",
    "docs/HISTORY.md", "docs/agents/track-b/INTEGRATION.md", "docs/agents/track-d/README.md",
    "docs/agents/track-i/README.md", "tests/README.md", "tools/README.md",
    "quality/README.md", "evidence/README.md",
)
LINK = re.compile(r"\]\(\s*(?:<([^>\n]+)>|([^)\s]+))")
FENCE = re.compile(r"^\s{0,3}(\x60{3,}|~{3,})")

def git(root, *args):
    return subprocess.check_output(["git", "-C", str(root), *args])

def paths(root, ref=None):
    args = ("ls-tree", "-r", "--name-only", "-z", ref) if ref else ("ls-files", "-z")
    return {p.decode("utf-8") for p in git(root, *args).split(b"\0") if p}

def markdown_targets(text):
    fence = None
    for line in text.splitlines():
        match = FENCE.match(line)
        if match:
            marker = match[1]
            if fence is None:
                fence = marker
            elif marker[0] == fence[0] and len(marker) >= len(fence):
                fence = None
            continue
        if fence:
            continue
        for match in LINK.finditer(line):
            target = match[1] or match[2]
            if target.startswith(("#", "/")) or urllib.parse.urlsplit(target).scheme:
                continue
            raw_path = target.split("#", 1)[0].split("?", 1)[0]
            if raw_path:
                yield urllib.parse.unquote(raw_path)

def link_errors(tracked, reader):
    directories = {str(parent) for p in tracked for parent in PurePosixPath(p).parents}
    known = tracked | directories
    errors = set()
    for guide in ACTIVE_GUIDES:
        if guide not in tracked:
            continue
        for target in markdown_targets(reader(guide)):
            resolved = posixpath.normpath(posixpath.join(posixpath.dirname(guide), target))
            if resolved not in known:
                errors.add((guide, target))
    return errors

def clutter(tracked):
    return {p for p in tracked if "/" not in p and p not in ROOT_FILES}

def artifacts(tracked):
    bad = set()
    for p in tracked - PRESERVED_ARCHIVES:
        path = PurePosixPath(p)
        if (path.suffix.lower() in FORBIDDEN_SUFFIXES
                or any(part.lower() in LOCAL_DIRS for part in path.parts[:-1])
                or path.name.lower() == "imgui.ini"):
            bad.add(p)
    return bad

def duplicate_groups(root):
    # Git blob identity, not filename/size similarity. Identical native
    # shader identities and historical receipts are not deletion candidates.
    groups = defaultdict(list)
    for row in git(root, "ls-files", "--stage", "-z").split(b"\0"):
        if not row:
            continue
        meta, path = row.split(b"\t", 1)
        mode, sha, stage = meta.decode("ascii").split()
        if stage == "0" and mode.startswith("100"):
            groups[sha].append(path.decode("utf-8"))
    return [sorted(v) for v in groups.values() if len(v) > 1]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", help="Allow existing root clutter and guide-link failures from this Git revision during migration")
    parser.add_argument("--duplicates", action="store_true", help="Report exact tracked blob duplicates; never delete them")
    args = parser.parse_args()
    tracked = paths(ROOT)
    root_bad = clutter(tracked)
    links = link_errors(tracked, lambda p: (ROOT / p).read_text(encoding="utf-8"))
    bad_artifacts = artifacts(tracked)
    inherited_root = inherited_links = set()
    if args.baseline:
        previous = paths(ROOT, args.baseline)
        inherited_root = root_bad & clutter(previous)
        inherited_links = links & link_errors(
            previous, lambda p: git(ROOT, "show", args.baseline + ":" + p).decode("utf-8"))
        root_bad -= inherited_root
        links -= inherited_links
    print("Tracked files:", len(tracked))
    print("Root files:", sum("/" not in p for p in tracked))
    print("Directory counts:", dict(sorted(Counter(p.split("/")[0] for p in tracked if "/" in p).items())))
    print("Inherited root clutter:", len(inherited_root), "Inherited guide-link failures:", len(inherited_links))
    for p in sorted(root_bad):
        print("ROOT:", p)
    for p in sorted(bad_artifacts):
        print("ARTIFACT:", p)
    for guide, target in sorted(links):
        print("LINK:", guide, "->", target)
    if args.duplicates:
        for group in duplicate_groups(ROOT):
            print("IDENTICAL:", " | ".join(group))
    failed = bool(root_bad or bad_artifacts or links)
    print("Repository hygiene:", "FAIL" if failed else "PASS")
    return int(failed)

if __name__ == "__main__":
    raise SystemExit(main())
