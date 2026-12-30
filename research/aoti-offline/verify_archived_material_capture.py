#!/usr/bin/env python3
"""Reproduce the historical material/declaration tables from three pinned logs.

Read-only: no game process, native binary, or runtime graphics changes.
"""
import argparse
import hashlib
import json
import re
from collections import Counter, defaultdict
from pathlib import Path

INPUTS = {
    1: ("141376a030a320f44bc14851a3445a0998a8d60c6ac8466910b50c2c94e21cab", 1434, 966, 348),
    3: ("1c47d0c62ac649468d425c9fcd697cf28fe49788823f025b07776ae4b4b1a42f", 3138, 2013, 351),
    4: ("5952750612553c64e5888c2f055d07a7245fda76defe4b5f847ab8baf456ca06", 2787, 1695, 231),
}
PAIR = re.compile(r"(\w+)=([^ ]+)")
ELEMENT = re.compile(r"e=0x([0-9A-Fa-f]{8}):0x([0-9A-Fa-f]{8})(?= |$)")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def inspect(path, expected):
    raw = path.read_bytes()
    require(hashlib.sha256(raw).hexdigest() == expected[0], f"unexpected source: {path}")
    counts = Counter()
    decl = Counter()
    lit = Counter()
    samples = defaultdict(Counter)
    current = None
    frame_draws = 0
    frames = []
    for line in raw.decode("ascii").splitlines():
        kind = line.split(" ", 1)[0]
        fields = dict(PAIR.findall(line))
        counts[kind] += 1
        if kind == "draw_state":
            if current is not None:
                require(current["fixed"] == current["decl"], "incomplete fixed-function scope")
            current = dict(fields, fixed=False, decl=False)
            frame_draws += 1
        elif kind == "fixed_function":
            require(current is not None and not current["fixed"], "unexpected fixed-function record")
            require(fields["site"] == current["site"] and int(current["vs"], 16) == int(current["ps"], 16) == 0,
                    "fixed-function record does not match its draw")
            current["fixed"] = True
            fvf = int(current["fvf"], 16)
            if int(fields["r137"], 16) and fvf & 0x10:
                values = tuple(int(fields[f"t{i}_{j}"], 16) for i in range(2) for j in range(1, 7))
                lit[(fvf, values)] += 1
        elif kind == "vertex_decl":
            require(current is not None and current["fixed"] and not current["decl"], "unexpected declaration record")
            words = ELEMENT.findall(line)
            require(len(words) == int(fields["count"]) and tuple(x.upper() for x in words[-1]) == ("000000FF", "00000011"),
                    "invalid declaration extent or terminator")
            decl[(int(current["fvf"], 16), " ".join(f"{a.upper()}:{b.upper()}" for a, b in words))] += 1
            current["decl"] = True
        elif kind == "present":
            require(frame_draws == int(fields["observed_draws"]) and fields["detail_truncated"] == "0", "draw census mismatch")
            frames.append((int(fields["frame"]), frame_draws))
            frame_draws = 0
        elif kind in ("lighting_matrix", "lighting_material", "lighting_states", "lighting_light"):
            words = tuple(int(x, 16) for x in line.split()[3:])
            require(len(words) == {"lighting_matrix":16,"lighting_material":17,"lighting_states":18,"lighting_light":26}[kind],
                    "unexpected lighting record width")
            samples[(kind, int(fields["index"]))][words] += 1
    require(current is not None and current["fixed"] == current["decl"] and not frame_draws, "incomplete capture")
    require(len(frames) == 3 and counts["draw_state"] == expected[1], "draw count mismatch")
    require(counts["fixed_function"] == counts["vertex_decl"] == sum(decl.values()) == expected[2], "declaration census mismatch")
    require(sum(lit.values()) == expected[3], "lit census mismatch")
    return decl, lit, {"frames": frames, "lighting_records": {f"{k[0]}:{k[1]}": {"count":sum(v.values()),"distinct":len(v)} for k,v in sorted(samples.items())}}


def tables(results):
    declarations = ["fvf\tdeclaration_word_pairs_including_terminator\tcapture1\tcapture3\tcapture4"]
    combiners = ["fvf\tstage0_color_op_arg1_arg2_alpha_op_arg1_arg2\tstage1_color_op_arg1_arg2_alpha_op_arg1_arg2\tcapture1\tcapture3\tcapture4"]
    for kind, lines in enumerate((declarations, combiners)):
        keys = sorted(set().union(*(r[kind] for r in results)))
        for key in keys:
            fvf, detail = key
            columns = [f"0x{fvf:03X}"]
            if kind == 0:
                columns.append(detail)
            else:
                columns.extend(" ".join(map(str, detail[i:i+6])) for i in (0, 6))
            columns.extend(str(r[kind][key]) for r in results)
            lines.append("\t".join(columns))
    return ["\n".join(rows) + "\n" for rows in (declarations, combiners)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log_dir", type=Path)
    parser.add_argument("--research-dir", type=Path, default=Path(__file__).resolve().parents[2] / "docs/research")
    args = parser.parse_args()
    results = [inspect(args.log_dir / f"psu-graphics-capture-{n}.log", spec) for n, spec in INPUTS.items()]
    for name, derived in zip(("archive-material-declarations.tsv", "archive-lit-combiner-tuples.tsv"), tables(results)):
        require((args.research_dir / name).read_text() == derived, f"stored table differs: {name}")
    print(json.dumps({n: r[2] for n,r in zip(INPUTS,results)}, indent=2))
    print("PASS: pinned inputs, per-frame draw counts, declaration and combiner tables")


if __name__ == "__main__":
    main()
