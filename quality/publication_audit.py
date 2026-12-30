#!/usr/bin/env python3
"""Read-only screening of Git history before PSU Shell publication.

Run against a complete authenticated mirror. The JSON is private review
material, not a clearance certificate. No matched secret text is printed.
"""
import argparse
import collections
import json
import re
import subprocess
from pathlib import PurePosixPath

PATTERNS = {
    "credential-format": re.compile(
        rb"github_pat_[A-Za-z0-9_]{24,}|gh[pousr]_[A-Za-z0-9]{20,}|"
        rb"sk-[A-Za-z0-9_-]{20,}|AKIA[A-Z0-9]{16}|"
        rb"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----|"
        rb"https?://[^/ :@]+:[^/ @]+@"),
    "local-path": re.compile(
        rb"[A-Za-z]:[\\/](?:Users|Development|Documents)[\\/]|"
        rb"/home/[^ /\r\n]+/|/Users/[^ /\r\n]+/|/mnt/data/"),
    "hardware": re.compile(rb"RTX\s?\d{4}|GTX\s?\d{3,4}|Ryzen\s?\d|Core i[3579]-\d+", re.I),
    "private-contact": re.compile(rb"[A-Za-z0-9._%+-]+@(?:gmail|outlook|hotmail|protonmail|proton)\.[A-Za-z]{2,}", re.I),
}
REVIEW_SUFFIXES = {
    ".exe", ".dll", ".xex", ".elf", ".bin", ".afs", ".nbl", ".csb",
    ".snt", ".xnt", ".dds", ".msasm", ".zip", ".7z", ".tar", ".gz",
    ".xz", ".dmp", ".log", ".pfx", ".pem", ".key", ".ttf", ".otf",
    ".wav", ".ogg", ".mp3", ".flac", ".png", ".jpg", ".jpeg", ".bmp",
    ".webp", ".ico", ".tga", ".svg",
}

def git(repo, *args):
    return subprocess.check_output(["git", "-C", repo, *args])

def path_reason(path):
    p = PurePosixPath(path)
    lower = path.lower()
    if "native-shaders/decompiled/" in lower:
        return "original-shader-reference"
    if p.suffix.lower() in REVIEW_SUFFIXES:
        return "asset-or-artifact-review"
    if p.name.lower() in {".env", ".netrc", "credentials.json", "id_rsa", "id_ed25519"}:
        return "sensitive-filename"
    return None

def inspect(repo, expected_heads=0, max_blob=64 * 1024 * 1024):
    shallow = git(repo, "rev-parse", "--is-shallow-repository").strip() == b"true"
    refs = git(repo, "for-each-ref", "--format=%(refname) %(objectname)").decode().splitlines()
    branches = [r for r in refs if r.startswith("refs/heads/")]
    # Review historical path names even if a blob also appeared under a benign name.
    path_candidates = set()
    for raw in git(repo, "log", "--all", "--format=", "--name-only", "-z").split(b"\0"):
        path = raw.decode("utf-8", "replace").lstrip("\n")
        reason = path_reason(path)
        if path and reason:
            path_candidates.add((reason, path))
    rows = git(repo, "rev-list", "--objects", "--all").splitlines()
    counts = collections.Counter()
    categories = collections.Counter()
    findings = []
    identities = set()
    with subprocess.Popen(["git", "-C", repo, "cat-file", "--batch"],
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
        for row in rows:
            sha, _, rawpath = row.partition(b" ")
            path = rawpath.decode("utf-8", "replace")
            proc.stdin.write(sha + b"\n")
            proc.stdin.flush()
            header = proc.stdout.readline().split()
            if len(header) != 3:
                raise RuntimeError("Missing object or invalid cat-file response")
            obj, kind, rawsize = header
            size = int(rawsize)
            counts[kind.decode()] += 1
            reasons = set()
            if size > max_blob:
                # Drain without allocating unbounded memory. The object still needs manual review.
                remaining = size
                while remaining:
                    block = proc.stdout.read(min(remaining, 1024 * 1024))
                    if not block:
                        raise RuntimeError("Truncated object")
                    remaining -= len(block)
                reasons.add("oversize-unscanned")
                data = b""
            else:
                data = proc.stdout.read(size)
                if len(data) != size:
                    raise RuntimeError("Truncated object")
            if proc.stdout.read(1) != b"\n":
                raise RuntimeError("Invalid object separator")
            if kind in {b"blob", b"commit", b"tag"}:
                for label, pattern in PATTERNS.items():
                    if pattern.search(data):
                        reasons.add(label)
            if kind in {b"commit", b"tag"}:
                headers = data.split(b"\n\n", 1)[0]
                for line in headers.splitlines():
                    if line.startswith((b"author ", b"committer ", b"tagger ")):
                        # Preserve distinct identity only in memory, report count, never address text.
                        identities.add(line.rsplit(b" ", 2)[0].split(b" ", 1)[1])
            if kind == b"blob":
                if data.startswith((b"MZ", b"\x7fELF", b"XEX2", b"PK\x03\x04", b"\x1f\x8b", b"7z\xbc\xaf\x27\x1c")):
                    reasons.add("binary-or-archive-review")
                reason = path_reason(path)
                if reason:
                    reasons.add(reason)
            # Avoid revealing exact matching values, even in a potentially revealing filename.
            for reason in sorted(reasons):
                categories[reason] += 1
                findings.append({"category": reason, "object": obj.decode(), "kind": kind.decode(), "path": path, "size": size})
        proc.stdin.close()
        if proc.wait() != 0:
            raise RuntimeError("git cat-file failed")
    return {
        "shallow": shallow,
        "ref_count": len(refs), "local_head_count": len(branches),
        "expected_minimum_heads": expected_heads,
        "minimum_ref_count_met": not shallow and bool(expected_heads) and len(branches) >= expected_heads,
        "object_counts": dict(counts),
        "distinct_commit_or_tag_identities": len(identities),
        "finding_counts": dict(categories),
        "historical_path_candidates": [{"category": r, "path": p} for r, p in sorted(path_candidates)],
        "findings": findings,
        "limitations": [
            "Heuristic screening only; independently inspect provenance, dependencies, author identities and archives.",
            "Verify all intended branches/tags/PR refs were fetched and compare the remote ref manifest.",
            "Issue/PR comments, releases, workflow artifacts, wiki, repository metadata and cached server-side objects are outside Git history.",
            "A clean report alone does not authorize publication.",
        ],
    }

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--repo", default=".")
    p.add_argument("--expected-heads", type=int, default=0)
    p.add_argument("--output", required=True, help="Private JSON report path (outside the repository)")
    args = p.parse_args()
    result = inspect(args.repo, args.expected_heads)
    with open(args.output, "x", encoding="utf-8") as out:
        json.dump(result, out, indent=2)
        out.write("\n")
    print(json.dumps({k: v for k, v in result.items() if k not in {"findings", "historical_path_candidates"}}, indent=2))
    return int(not result["minimum_ref_count_met"] or bool(result["findings"] or result["historical_path_candidates"]))

if __name__ == "__main__":
    raise SystemExit(main())
