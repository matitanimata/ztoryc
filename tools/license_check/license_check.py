#!/usr/bin/env python3
"""Local licence check: is any of our code copied from the projects we list?

Compares code with the sources of a fixed list of related projects, most of
them GPL, kept as archives in a corpus folder outside this repository. No
service is involved and nothing leaves the computer.

  license_check.py index --corpus DIR --repo . --known REF [--known REF ...]
  license_check.py scan  --corpus DIR --repo . --range BASE..HEAD
  license_check.py scan  --corpus DIR FILE [FILE ...]

Two comparisons, both blind to comments, spacing and strings:
  exact  the same names in the same order;
  shape  names and numbers ignored, so that renaming does not hide a copy.

What it does NOT see: projects that are not in the list, short pieces, and code
rewritten or translated into another language. «No match» is not a proof.

Exit code: 0 nothing found, 1 matches with copyleft code, 2 could not run.
Written from scratch for Ztoryc; the method (hashed windows of tokens, thinned
by keeping the minimum of each group) is the published one known as winnowing.
"""
import argparse
import hashlib
import io
import json
import multiprocessing
import os
import re
import subprocess
import sys
import tarfile

try:
    import numpy as np
except ImportError:
    print("license-check: numpy is missing (pip install numpy)", file=sys.stderr)
    sys.exit(2)

CODE = re.compile(r"\.(c|cc|cpp|cxx|h|hh|hpp|hxx|mm|m|py|js|ts|glsl|vert|frag|cl|sh)$", re.I)
VENDORED = re.compile(r"(^|/)(extern|external|3rd_?party|third_?party|thirdparty|vendor|libs?/3rd)[^/]*/", re.I)
MAX_BYTES = 3_000_000  # bigger files are generated tables
THIN = 8               # one fingerprint kept every 8 at most

# window: tokens per fingerprint; distinct: different tokens a window needs
# (a table of numbers or a row of connect() is not evidence); tokens and lines:
# the shortest stretch worth reporting.
STREAMS = {
    "exact": dict(window=22, distinct=11, tokens=36, lines=4),
    "shape": dict(window=45, distinct=13, tokens=60, lines=6),
}

KEYWORDS = set("""if else for while do switch case default break continue return goto
new delete this nullptr NULL true false class struct enum union namespace template
typename public private protected virtual override static const constexpr inline auto
void bool char int unsigned signed short long float double sizeof operator using
typedef try catch throw def import from as in is not and or None True False self
elif except finally raise with lambda yield pass del global assert var let function
await async typeof instanceof""".split())

C_SKIP = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|^[ \t]*#[ \t]*include[^\n]*', re.S | re.M)
PY_SKIP = re.compile(r'"""(?:\\.|[^\\])*?"""|\'\'\'(?:\\.|[^\\])*?\'\'\'|#[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
TOKEN = re.compile(r"\n|[A-Za-z_]\w*|\d[\w.]*|::|->|&&|\|\||[-+*/%=!<>&|^]=|<<|>>|\+\+|--|[^\s\w]")


def h64(text):
    return int.from_bytes(hashlib.blake2b(text.encode("utf-8", "replace"), digest_size=8).digest(), "little")


class Exact(dict):
    def __missing__(self, t):
        v = self[t] = h64(t)
        return v


class Shape(dict):
    def __missing__(self, t):
        c = t[0]
        if t in KEYWORDS:
            v = h64(t)
        elif c.isalpha() or c == "_":
            v = h64("\x01name")
        elif c.isdigit():
            v = h64("\x01number")
        else:
            v = h64(t)
        self[t] = v
        return v


TABLES = {"exact": Exact(), "shape": Shape()}
BASE = np.uint64(0x9E3779B97F4A7C15 | 1)
BASE_INV = np.uint64(pow(int(BASE), -1, 1 << 64))


def tokenize(text, name):
    """The tokens of a source file and the line of each one."""
    def skip(m):
        s = m.group(0)
        if s[0] in "\"'" and s[:3] not in ('"""', "'''"):
            return ' "" '
        return " " + "\n" * s.count("\n")
    skip_re = PY_SKIP if name.lower().endswith((".py", ".sh")) else C_SKIP
    raw = TOKEN.findall(skip_re.sub(skip, text))
    tokens, lines, line = [], [], 1
    for t in raw:
        if t == "\n":
            line += 1
        else:
            tokens.append(t)
            lines.append(line)
    return tokens, np.array(lines, dtype=np.uint32)


def windows(tokens, stream):
    """One hash per window of tokens; also the value of each token."""
    k = STREAMS[stream]["window"]
    table = TABLES[stream]
    v = np.fromiter((table[t] for t in tokens), dtype=np.uint64, count=len(tokens))
    n = len(v) - k + 1
    if n <= 0:
        return np.empty(0, np.uint64), v
    with np.errstate(over="ignore"):
        inv = np.cumprod(np.full(len(v), BASE_INV, np.uint64))
        fwd = np.cumprod(np.full(len(v), BASE, np.uint64))
        p = np.concatenate(([np.uint64(0)], np.cumsum(v * inv)))
        h = (p[k:] - p[:-k]) * fwd[:n]
        h ^= h >> np.uint64(31)
        h *= np.uint64(0xBF58476D1CE4E5B9)
        h ^= h >> np.uint64(29)
    return h, v


def thin(h):
    """Positions kept: the smallest hash of every THIN in a row."""
    if len(h) <= THIN:
        return np.array([int(h.argmin())]) if len(h) else np.empty(0, np.int64)
    view = np.lib.stride_tricks.sliding_window_view(h, THIN)
    return np.unique(view.argmin(axis=1) + np.arange(len(view)))


def licence_of(text, path, default):
    head = text[:4000]
    if re.search(r"SPDX-License-Identifier:[^\n]*GPL|GNU (Affero |Lesser |Library )?General Public|\bA?L?GPL", head, re.I):
        return "copyleft"
    if re.search(r"SPDX-License-Identifier:|MIT License|Permission is hereby granted|Redistribution and use|Apache License|Boost Software", head, re.I):
        return "permissive"
    return "vendored" if VENDORED.search(path) else default


# ---------------------------------------------------------------- index

def tar_texts(fileobj, mode):
    with tarfile.open(fileobj=fileobj, mode=mode) as tar:
        for m in tar:
            if m.isfile() and CODE.search(m.name) and 0 < m.size <= MAX_BYTES:
                yield m.name, tar.extractfile(m).read().decode("utf-8", "replace")


def index_project(job):
    archive, project, default = job
    files, out = [], {s: ([], [], []) for s in STREAMS}
    with open(archive, "rb") as f:
        for name, text in tar_texts(f, "r|gz"):
            path = name.split("/", 1)[-1]
            tokens, lines = tokenize(text, name)
            fid = len(files)
            files.append([project, path, licence_of(text, path, default)])
            for s in STREAMS:
                h, _ = windows(tokens, s)
                keep = thin(h)
                out[s][0].append(h[keep])
                out[s][1].append(np.full(len(keep), fid, np.uint32))
                out[s][2].append(lines[keep])
    return project, files, {s: [np.concatenate(a) if a else np.empty(0) for a in out[s]] for s in STREAMS}


def known_hashes(job):
    """Every window of a tree we already have the right to use."""
    repo, ref = job
    data = subprocess.run(["git", "-C", repo, "archive", "--format=tar", ref, "toonz/sources"],
                          check=True, capture_output=True).stdout
    out = {s: [] for s in STREAMS}
    for name, text in tar_texts(io.BytesIO(data), "r:"):
        tokens, _ = tokenize(text, name)
        for s in STREAMS:
            out[s].append(windows(tokens, s)[0])
    return {s: np.unique(np.concatenate(out[s])) for s in STREAMS}


def read_repos(corpus):
    jobs = []
    for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "repos.txt")):
        fields = line.split()
        if not fields or fields[0].startswith("#"):
            continue
        name = fields[0].split("/", 1)[1]
        default = fields[1] if len(fields) > 1 else "copyleft"
        archive = os.path.join(corpus, "tar", name.replace("/", "__") + ".tar.gz")
        jobs.append((archive, name, default))
    return jobs


def cmd_index(a):
    jobs = read_repos(a.corpus)
    missing = [j[1] for j in jobs if not os.path.exists(j[0])]
    if missing:
        print("license-check: archives missing: " + ", ".join(missing), file=sys.stderr)
        return 2
    jobs.sort(key=lambda j: -os.path.getsize(j[0]))
    files, parts = [], {s: [] for s in STREAMS}
    with multiprocessing.Pool(a.jobs) as pool:
        known = pool.map_async(known_hashes, [(a.repo, r) for r in a.known], 1)
        for project, pf, arrays in pool.imap_unordered(index_project, jobs, 1):
            print(f"  {project}: {len(pf)} files, {len(arrays['exact'][0])} fingerprints", flush=True)
            for s in STREAMS:
                h, fid, line = arrays[s]
                parts[s].append((h.astype(np.uint64), fid.astype(np.uint32) + np.uint32(len(files)), line.astype(np.uint32)))
            files += pf
        known = known.get()
    for s in STREAMS:
        h, fid, line = (np.concatenate([p[i] for p in parts[s]]) for i in range(3))
        if known:
            ours = np.unique(np.concatenate([k[s] for k in known]))
            pos = np.minimum(np.searchsorted(ours, h), len(ours) - 1)
            fresh = ours[pos] != h
            h, fid, line = h[fresh], fid[fresh], line[fresh]
        order = np.argsort(h, kind="stable")
        for tag, arr in (("hash", h), ("file", fid), ("line", line)):
            np.save(os.path.join(a.corpus, f"{s}_{tag}.npy"), arr[order])
        print(f"{s}: {len(h)} fingerprints")
    with open(os.path.join(a.corpus, "index.json"), "w") as f:
        json.dump({"streams": STREAMS, "thin": THIN, "files": files}, f)
    return 0


# ----------------------------------------------------------------- scan

class Index:
    def __init__(self, corpus):
        with open(os.path.join(corpus, "index.json")) as f:
            meta = json.load(f)
        if meta["streams"] != STREAMS or meta["thin"] != THIN:
            raise ValueError("the index was built with other settings: build it again")
        self.files = meta["files"]
        self.data = {s: [np.load(os.path.join(corpus, f"{s}_{t}.npy"), mmap_mode="r")
                         for t in ("hash", "file", "line")] for s in STREAMS}

    def matches(self, text, name):
        """[(stream, first line, last line, tokens, file id, its first and last line)]"""
        tokens, lines = tokenize(text, name)
        found = []
        for s, cfg in STREAMS.items():
            k = cfg["window"]
            q, values = windows(tokens, s)
            if not len(q):
                continue
            H, F, L = self.data[s]
            lo, hi = np.searchsorted(H, q, "left"), np.searchsorted(H, q, "right")
            per_file = {}
            for i in np.nonzero(hi > lo)[0]:
                if len(np.unique(values[i:i + k])) < cfg["distinct"]:
                    continue
                for j in range(lo[i], min(hi[i], lo[i] + 200)):
                    per_file.setdefault(int(F[j]), []).append((int(i), int(L[j])))
            for fid, hits in per_file.items():
                run = [hits[0]]
                for hit in hits[1:] + [None]:
                    if hit and hit[0] - run[-1][0] <= k + THIN:
                        run.append(hit)
                        continue
                    first, last = run[0][0], run[-1][0] + k - 1
                    a, b = int(lines[first]), int(lines[last])
                    if last - first + 1 >= cfg["tokens"] and b - a + 1 >= cfg["lines"]:
                        theirs = [r[1] for r in run]
                        found.append((s, a, b, last - first + 1, fid, min(theirs), max(theirs)))
                    run = [hit]
        return found


def added_lines(repo, base, head):
    """{path: set of lines added or changed between two commits}"""
    out = subprocess.run(["git", "-C", repo, "-c", "core.quotepath=off", "diff", "-U0", "--no-color", "--no-ext-diff",
                          "--diff-filter=AMR", base, head], check=True, capture_output=True).stdout.decode("utf-8", "replace")
    result, path = {}, None
    for line in out.split("\n"):
        if line.startswith("+++ "):
            path = line[6:].rstrip("\t") if line.startswith("+++ b/") else None
        elif line.startswith("@@") and path:
            m = re.match(r"@@ -\S+ \+(\d+)(?:,(\d+))?", line)
            start, count = int(m.group(1)), int(m.group(2) or 1)
            result.setdefault(path, set()).update(range(start, start + count))
    return {p: l for p, l in result.items() if CODE.search(p) and not p.startswith("thirdparty/") and l}


def cmd_scan(a):
    try:
        index = Index(a.corpus)
    except (OSError, ValueError, KeyError) as e:
        print(f"license-check: no usable index in {a.corpus}: {e}", file=sys.stderr)
        return 2
    todo = []  # (name, text, lines to look at or None)
    if a.range:
        base, head = a.range.split("..")
        for path, lines in sorted(added_lines(a.repo, base, head).items()):
            text = subprocess.run(["git", "-C", a.repo, "show", f"{head}:{path}"], check=True, capture_output=True).stdout
            todo.append((path, text.decode("utf-8", "replace"), lines))
    for path in a.files:
        with open(path, encoding="utf-8", errors="replace") as f:
            todo.append((path, f.read(), None))
    bad = other = 0
    for name, text, lines in todo:
        regions = {}
        for s, first, last, count, fid, t1, t2 in index.matches(text, name):
            if lines is not None and len(lines.intersection(range(first, last + 1))) < STREAMS[s]["lines"]:
                continue
            regions.setdefault((s, first, last), []).append((count, fid, t1, t2))
        shown = set()
        for (s, first, last), where in sorted(regions.items(), key=lambda r: (r[0][1], -r[0][2], r[0][0])):
            # the same stretch seen again, whole, inside one already printed
            if any(f <= first and last <= l for f, l in shown):
                continue
            shown.add((first, last))
            kinds = {index.files[w[1]][2] for w in where}
            blocking = kinds & {"copyleft", "vendored"}
            bad += bool(blocking)
            other += not blocking
            print(f"{'MATCH' if blocking else 'note '} {name}:{first}-{last} [{s}]")
            for count, fid, t1, t2 in sorted(where, key=lambda w: -w[0])[:4]:
                project, path, kind = index.files[fid]
                print(f"        {project} {path}:{t1}-{t2} ({kind}, {count} tokens)")
            if len(where) > 4:
                print(f"        … and {len(where) - 4} more files")
    projects = len({f[0] for f in index.files})
    print(f"license-check: {len(todo)} files against {projects} projects: "
          f"{bad} matches to look at, {other} with permissive code.")
    return 1 if bad else 0


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True)
    i = sub.add_parser("index", help="read the archives and write the index")
    i.add_argument("--corpus", required=True)
    i.add_argument("--repo", default=".")
    i.add_argument("--known", action="append", default=[], help="a commit whose code is already ours to use")
    i.add_argument("--jobs", type=int, default=6)
    s = sub.add_parser("scan", help="look for matches")
    s.add_argument("--corpus", required=True)
    s.add_argument("--repo", default=".")
    s.add_argument("--range", help="BASE..HEAD: only the lines added between two commits")
    s.add_argument("files", nargs="*")
    a = p.parse_args()
    return {"index": cmd_index, "scan": cmd_scan}[a.cmd](a)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as e:  # Python would exit with 1, which means "copied code"
        print(f"license-check: {type(e).__name__}: {e}", file=sys.stderr)
        sys.exit(2)
