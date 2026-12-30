#!/usr/bin/env python3
"""Export the offline research corpus without needing the executable or DLL.

The export preserves source categories and historical observations. Neither a
profile literal nor a heuristic owner candidate is a recovered function.
"""
import argparse
import csv
import hashlib
import json
import re
import struct
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROFILE = "profiles/aoti_offline.h"
LEDGER = "docs/research/aoti-offline-symbols.tsv"
HEX = re.compile(r"0x[0-9a-fA-F]+$")
LITERAL = re.compile(r"^#define\s+(PSU_\w+)\s+(0x[0-9a-fA-F]+)[uUlL]*\s*(?:/\*.*\*/)?$")


def export(root):
    """Produce deterministic JSON data with original rows and source digests."""
    hashes = {}
    index = defaultdict(list)

    def load(path):
        data = (root / path).read_bytes()
        hashes[path] = hashlib.sha256(data).hexdigest()
        return data.decode("utf-8-sig")

    def table(path, delimiter=","):
        return list(csv.DictReader(load(path).splitlines(), delimiter=delimiter))

    def document(path):
        return json.loads(load(path))

    def address(value):
        if isinstance(value, str) and HEX.fullmatch(value):
            return f"0x{int(value, 16):08X}"
        return None

    def locate(value, category, source, row, field):
        va = address(value)
        if va:
            index[va].append({"category": category, "source": source,
                              "row": row, "field": field})

    ledger = table(LEDGER, "\t")
    seen = set()
    kinds = {"function", "callsite", "instruction", "return", "vtable",
             "vtable-slot", "global", "data", "thunk", "site"}
    for i, row in enumerate(ledger):
        key = (row["address"], row["kind"], row["analyst_name"])
        if (not address(key[0]) or key in seen or row["kind"] not in kinds
                or row["confidence"] not in {"static", "profile", "candidate", "static-disassembly", "static RTTI"}
                or not (root / row["evidence"]).is_file()):
            raise ValueError(f"invalid semantic row: {row}")
        seen.add(key)
        locate(row["address"], "semantic", LEDGER, i, "address")

    literals = []
    for line_no, line in enumerate(load(PROFILE).splitlines(), 1):
        match = LITERAL.fullmatch(line.strip())
        if match:
            name, value = match.groups()
            n = int(value, 16)
            # Range is only a search convenience; it does not prove a VA.
            possible_va = 0x400000 <= n < 0xEB0000
            literals.append({"name": name, "value": value, "line": line_no,
                             "possible_image_address": possible_va})
            if possible_va:
                locate(value, "profile_literal", PROFILE, len(literals)-1, "value")

    tables = {}
    coverage = [
        "evidence/coverage/static-callers.csv",
        "evidence/coverage/owner-candidates.csv",
        "evidence/coverage/owner-triage.csv",
    ]
    for path in coverage:
        rows = tables[path] = table(path)
        for i, row in enumerate(rows):
            for field in ("call", "return_address", "site", "update",
                          "origin", "outer", "owner_probe", "candidate_function"):
                locate(row.get(field), "historical_candidate", path, i, field)

    rtti = {}
    for path in ("evidence/coverage/rtti-vtables.json",
                 "graphics/research/native-renderer-anchors.json"):
        obj = document(path)
        classes = obj if path.startswith("evidence/") else obj["rtti"]
        rtti[path] = obj
        for cls, entries in classes.items():
            for i, row in enumerate(entries):
                for field in ("vtable", "complete_object_locator", "first_method"):
                    locate(row.get(field), "rtti", path, f"{cls}:{i}", field)

    observations = {}
    for path in ("evidence/lifecycle-aoti-offline.json",
                 "evidence/input-aoti-offline.json",
                 "evidence/timing-aoti-offline.json",
                 "graphics/research/runtime-render-buckets-0812.json",
                 "graphics/research/skin-palette-anchors.json",
                 "graphics/research/shader-manager-table.json"):
        obj = observations[path] = document(path)
        if isinstance(obj, dict):
            for name in ("sites", "groups"):
                for i, row in enumerate(obj.get(name, [])):
                    for field in ("va", "vtable", "method"):
                        locate(row.get(field), "recorded_evidence", path,
                               f"{name}:{i}", field)
        elif path.endswith("skin-palette-anchors.json"):
            for i, row in enumerate(obj):
                for j, va in enumerate(row["string_addresses"]):
                    locate(va, "string_anchor", path, i, f"string_addresses:{j}")

    # Include the mechanically checkable topology ledgers without conflating
    # their typed VA columns with member-relative offsets or analyst labels.
    topology = {}
    for name, fields in (
        ("symbols.tsv", ("va",)), ("calls.tsv", ("site", "target")),
        ("slots.tsv", ("vtable", "target")), ("fields.tsv", ("base_or_vtable",)),
        ("input-com-slots.tsv", ("site",)),
        ("input-subtitle-symbols.tsv", ("va",)),
        ("input-subtitle-calls.tsv", ("site", "target")),
        ("input-subtitle-slots.tsv", ("vtable", "target")),
        ("input-subtitle-fields.tsv", ("base_or_vtable",)),
        ("font-symbols.tsv", ("va",)),
        ("font-calls.tsv", ("site", "target")),
        ("font-slots.tsv", ("vtable", "target")),
        ("font-fields.tsv", ("base_or_vtable",)),
    ):
        path = "research/aoti-offline/" + name
        rows = topology[path] = table(path, "\t")
        for i, row in enumerate(rows):
            for field in fields:
                locate(row.get(field), "native_topology", path, i, field)

    manifests = {}
    edges = []
    for file in sorted((root / "evidence").glob("patch-claims-*.csv")):
        path = file.relative_to(root).as_posix()
        rows = manifests[path] = table(path)
        for i, row in enumerate(rows):
            locate(row.get("va"), "historical_patch_claim", path, i, "va")
            # Only decode exact original rel32 CALL records. Do not infer
            # indirect call targets, vtable ownership, or function bounds.
            raw = bytes.fromhex(row.get("original_hex") or "")
            va = address(row.get("va"))
            if va and len(raw) == 5 and raw[0] == 0xE8:
                target = (int(va, 16) + 5 + struct.unpack("<i", raw[1:])[0]) & 0xFFFFFFFF
                edge = {"site": va, "target": f"0x{target:08X}",
                        "return_address": f"0x{int(va, 16)+5:08X}",
                        "source": path, "row": i,
                        "confidence": "decoded_original_claim_bytes"}
                edges.append(edge)
                locate(edge["target"], "decoded_call_target", path, i, "original_hex")

    return {
        "profile": "aoti-offline-reference",
        "reference_sha256": "97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32",
        "image_base": "0x00400000",
        "warning": "Not a recovered symbol table. Source rows include historical and heuristic evidence; never use the export as a patch address authority.",
        "counts": {"semantic_rows": len(ledger),
                   "semantic_kinds": dict(Counter(r["kind"] for r in ledger)),
                   "profile_literals": len(literals),
                   "candidate_rows": {k: len(v) for k, v in tables.items()},
                   "native_topology_rows": {k: len(v) for k, v in topology.items()},
                   "historical_manifests": len(manifests),
                   "decoded_call_records": len(edges),
                   "indexed_address_values": len(index)},
        "source_sha256": hashes,
        "semantic_ledger": ledger,
        "profile_literals": literals,
        "coverage_tables": tables,
        "native_topology": topology,
        "rtti": rtti,
        "observations": observations,
        "historical_patch_manifests": manifests,
        "decoded_calls": edges,
        "address_index": dict(index),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    data = export(ROOT)
    args.out.write_text(json.dumps(data, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(json.dumps(data["counts"], indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
