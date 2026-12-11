"""Benchmark driver for the search program (src/main.c).

It runs the real program and types menu choices into it (like a user would),
then reads the numbers the program prints. Nothing in the C code is changed.

For each collection and each size (25/50/75/100% of the documents) it measures:
  documents, total words, unique terms, postings, build time,
  index load time (option 8), average / worst query time, queries per second,
  and the linear scan time for the same queries.

The program is run inside a temporary folder so the real data/index.txt
of the project is not overwritten by option 7.

Usage (from the project root, after compiling main.exe):
  python tests/benchmarks/run_benchmarks.py --exe main.exe \
      --name Cranfield --list Source/cranfield/doclist.txt \
      --spec tests/benchmarks/cranfield_spec_queries.txt \
      --workload Source/cranfield/queries.tsv --out reports/benchmarks
"""

import argparse
import json
import os
import random
import re
import subprocess
import tempfile

SIZES = [0.25, 0.50, 0.75, 1.00]


def read_list(path):
    """Reads a document list file and returns absolute paths."""
    base = os.getcwd()   # paths in the list are relative to the project root
    paths = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if line:
                paths.append(os.path.abspath(os.path.join(base, line)))
    return paths


def read_spec_queries(path):
    """Spec queries file: one 'label<TAB>query' per line."""
    queries = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if line and not line.startswith("#"):
                label, query = line.split("\t", 1)
                queries.append((label, query))
    return queries


def read_workload(path, limit):
    """Workload queries: a .tsv (id<TAB>text) or one query per line.

    The words 'and' / 'or' are removed: the program treats them as Boolean
    operators, and here we want every query to be a normal ranked search.
    """
    queries = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            text = line.rstrip("\n").split("\t")[-1]
            words = [w for w in text.split() if w.lower() not in ("and", "or")]
            text = " ".join(words)
            if text.strip(" ."):
                queries.append(text)
    return queries[:limit] if limit else queries


def sample(paths, fraction, seed=42):
    """Takes the same random part of the collection every time (fixed seed),
    keeping the original order of the documents."""
    if fraction >= 1.0:
        return list(paths)
    k = max(1, round(len(paths) * fraction))
    chosen = sorted(random.Random(seed).sample(range(len(paths)), k))
    return [paths[i] for i in chosen]


def run_program(exe, workdir, commands, timeout):
    result = subprocess.run([exe], input="\n".join(commands) + "\n", cwd=workdir,
                            capture_output=True, text=True, timeout=timeout,
                            encoding="utf-8", errors="replace")
    return result.stdout


def number(pattern, text, cast=float):
    m = re.search(pattern, text)
    return cast(m.group(1)) if m else None


def parse_query(chunk):
    if "No results" in chunk:
        matches = 0
    else:
        matches = number(r"Matching documents: (\d+)", chunk, int)
    return {
        "matches": matches,
        "index_us": number(r"Index search: ([\d.]+) us", chunk),
        "linear_us": number(r"Linear scan:\s+([\d.]+) us", chunk),
        "same": number(r"same results: (yes|NO)", chunk, str),
        "rejected": "not supported" in chunk or "at least one" in chunk,
    }


def run_one(exe, docs, spec, workload, timeout):
    with tempfile.TemporaryDirectory() as workdir:
        os.mkdir(os.path.join(workdir, "data"))
        list_path = os.path.join(workdir, "list.txt")
        with open(list_path, "w", encoding="utf-8") as f:
            f.write("\n".join(docs) + "\n")

        queries = [q for _, q in spec] + workload
        commands = ["1", list_path, "2", "3"]
        for q in queries:
            commands += ["4", q]
        commands += ["7", "9"]   # save the index for the load test
        out = run_program(exe, workdir, commands, timeout)

        # second run: only load the saved index
        load_out = run_program(exe, workdir, ["8", "9"], timeout)

    chunks = out.split("------------ Search Query ------------")[1:]
    results = [parse_query(c) for c in chunks]
    stats = {
        "documents": number(r"Loaded (\d+) documents", out, int),
        "skipped": number(r"WARNING: (\d+) document", out, int) or 0,
        "total_words": number(r"Total words:\s+(\d+)", out, int),
        "unique_terms": number(r"Unique terms:\s+(\d+)", out, int),
        "postings": number(r"Postings:\s+(\d+)", out, int),
        "avg_length": number(r"Avg length:\s+([\d.]+)", out),
        "build_s": number(r"Index built in ([\d.]+) seconds", out),
        "load_s": number(r"Index loaded in ([\d.]+) seconds", load_out),
        "load_texts_s": number(r"document texts read in ([\d.]+) seconds", load_out),
    }
    spec_results = [dict(label=l, query=q, **r) for (l, q), r in zip(spec, results)]
    workload_results = results[len(spec):]
    return stats, spec_results, workload_results


def summarise(results):
    timed = [r for r in results if r["index_us"] is not None]
    if not timed:
        return {}
    index_us = [r["index_us"] for r in timed]
    linear_us = [r["linear_us"] for r in timed]
    avg_index = sum(index_us) / len(index_us)
    avg_linear = sum(linear_us) / len(linear_us)
    return {
        "queries": len(timed),
        "avg_index_us": avg_index,
        "worst_index_us": max(index_us),
        "queries_per_second": 1e6 / avg_index,
        "avg_linear_us": avg_linear,
        "worst_linear_us": max(linear_us),
        "speedup": avg_linear / avg_index,
        "all_same": all(r["same"] == "yes" for r in timed),
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", required=True)
    ap.add_argument("--name", required=True)
    ap.add_argument("--list", required=True)
    ap.add_argument("--spec", required=True)
    ap.add_argument("--workload")
    ap.add_argument("--workload-limit", type=int, default=0)
    ap.add_argument("--out", default="reports/benchmarks")
    ap.add_argument("--timeout", type=int, default=7200)
    ap.add_argument("--sizes", default="0.25,0.5,0.75,1.0",
                    help="fractions of the collection to test, e.g. 1.0")
    args = ap.parse_args()

    exe = os.path.abspath(args.exe)
    docs = read_list(args.list)
    spec = read_spec_queries(args.spec)
    workload = read_workload(args.workload, args.workload_limit) if args.workload else []

    report = {"name": args.name, "list": args.list, "sizes": []}
    for fraction in [float(x) for x in args.sizes.split(",")]:
        subset = sample(docs, fraction)
        print(f"{args.name} {int(fraction * 100)}%: {len(subset)} documents ...", flush=True)
        stats, spec_results, workload_results = run_one(exe, subset, spec, workload, args.timeout)
        entry = {"fraction": fraction, "stats": stats,
                 "spec_summary": summarise(spec_results),
                 "workload_summary": summarise(workload_results),
                 "all_summary": summarise(spec_results + workload_results)}
        if fraction == 1.0:
            entry["spec_queries"] = spec_results
            entry["workload_queries"] = [dict(query=q, **r) for q, r in zip(workload, workload_results)]
        report["sizes"].append(entry)
        print(json.dumps({"stats": stats, "all": entry["all_summary"]}, indent=1), flush=True)

    os.makedirs(args.out, exist_ok=True)
    out_path = os.path.join(args.out, args.name.lower().replace(" ", "_") + ".json")
    with open(out_path, "w", encoding="utf-8") as f:
        json.dump(report, f, indent=1)
    print("Saved", out_path)


if __name__ == "__main__":
    main()
