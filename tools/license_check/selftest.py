#!/usr/bin/env python3
"""Does license_check.py find a copy?  Takes functions at random from the GPL
projects of the corpus, plants them in the middle of one of our own files —
as they are, laid out differently, with every name changed — and counts how
many are found.  Nothing is written to disk.

  selftest.py CORPUS_FOLDER OUR_FILE.cpp
"""
import random
import re
import sys

import license_check as lc

SIZES = ((6, 10), (11, 20), (21, 40), (41, 100))


def functions(jobs, rng, per_project=60):
    for archive, project, default in jobs:
        found = []
        with open(archive, "rb") as f:
            for name, text in lc.tar_texts(f, "r|gz"):
                if not re.search(r"\.(c|cc|cpp)$", name) or lc.licence_of(text, name, default) != "copyleft":
                    continue
                found += re.findall(r"^[A-Za-z_][^\n;{}]*\([^;{}]*\)[^;{}]*\n?\{\n.*?^\}", text, re.S | re.M)[:20]
        yield from ((project, b) for b in rng.sample(found, min(per_project, len(found))))


def relaid(body):
    return re.sub(r"\s*\{\s*", "\n{\n  ", re.sub(r"\n\s*", "\n\t  ", body)).replace(";", " ;  // ours")


def renamed(body):
    names = {}
    return re.sub(r"[A-Za-z_]\w*", lambda m: m.group(0) if m.group(0) in lc.KEYWORDS
                  else names.setdefault(m.group(0), f"item{len(names)}"), body)


def main():
    corpus, host_file = sys.argv[1:3]
    index = lc.Index(corpus)
    host = open(host_file, encoding="utf-8", errors="replace").read().split("\n")[:300]
    jobs = [j for j in lc.read_repos(corpus) if j[1] in (
        "synfig/synfig", "pencil2d/pencil", "AnimeEffectsDevs/AnimeEffects",
        "friction2d/friction", "gphoto/libgphoto2", "darktable-org/darktable", "GNOME/gimp")]
    score = {}
    for project, body in functions(jobs, random.Random(7)):
        size = next((s for s in SIZES if s[0] <= body.count("\n") + 1 <= s[1]), None)
        if not size:
            continue
        for kind, change in (("identical", str), ("laid out again", relaid), ("all renamed", renamed)):
            planted = "\n".join(host[:150]) + "\n" + change(body) + "\n" + "\n".join(host[150:])
            hit = any(b > 150 for _, a, b, *_ in index.matches(planted, "x.cpp"))
            got = score.setdefault((kind, size), [0, 0])
            got[0] += hit
            got[1] += 1
    for (kind, size), (hit, total) in sorted(score.items()):
        print(f"{kind:15} {size[0]:3}-{size[1]:<3} lines: found {hit}/{total} ({100 * hit // total}%)")
    clean = index.matches("\n".join(host), "x.cpp")
    print(f"our file alone: {len(clean)} matches")


if __name__ == "__main__":
    main()
