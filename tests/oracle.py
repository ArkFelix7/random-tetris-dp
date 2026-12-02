#!/usr/bin/env python3
"""Independent reference oracle for "random Tetris".

Exact P(win) via memoized recursion over FULL UNSORTED column-height tuples
(no symmetry reduction, deliberately naive), using fractions.Fraction.
Also a seeded Monte Carlo simulator for sanity checks.

Usage:
  python3 oracle.py w h l     # print exact fraction and float
  python3 oracle.py --table   # write reference.csv next to this file
  python3 oracle.py --check   # known-answer + Monte Carlo checks
"""
import csv
import math
import os
import random
import sys
import time
from fractions import Fraction


def exact(w, h, l):
    if l <= 0:
        return Fraction(1)
    if l > h:
        return Fraction(0)
    p = Fraction(1, w)
    memo = {}

    def P(state):
        # state: non-terminal tuple of heights (all < h, min < l)
        r = memo.get(state)
        if r is not None:
            return r
        total = Fraction(0)
        for i in range(w):
            nxt = list(state)
            nxt[i] += 1
            if min(nxt) >= l:          # win checked first
                total += 1
            elif max(nxt) == h:        # loss
                pass
            else:
                total += P(tuple(nxt))
        r = total * p
        memo[state] = r
        return r

    sys.setrecursionlimit(max(10000, 4 * w * h + 100))
    return P(tuple([0] * w))


def simulate(w, h, l, trials, seed=12345):
    if l <= 0:
        return 1.0
    rng = random.Random(seed)
    wins = 0
    for _ in range(trials):
        hts = [0] * w
        while True:
            i = rng.randrange(w)
            hts[i] += 1
            if min(hts) >= l:
                wins += 1
                break
            if hts[i] == h:
                break
    return wins / trials


def write_table(path):
    cases = [(w, h) for w in range(1, 6) for h in range(1, 7)]
    extras = [(6, 5), (3, 10), (7, 4)]
    rows, notes = [], []
    for w, h in cases + extras:
        t0 = time.time()
        for l in range(0, h + 2):
            f = exact(w, h, l)
            rows.append((w, h, l, "%.17g" % float(f), str(f)))
        dt = time.time() - t0
        if (w, h) in extras:
            notes.append("w=%d h=%d: %.2fs" % (w, h, dt))
    with open(path, "w", newline="") as fh:
        wr = csv.writer(fh)
        wr.writerow(["w", "h", "l", "exact_float", "fraction"])
        wr.writerows(rows)
    return len(rows), notes


def check():
    ok = True
    def chk(name, got, want):
        nonlocal ok
        good = got == want
        ok &= good
        print("%-28s got=%s want=%s %s" % (name, got, want, "OK" if good else "FAIL"))
    chk("w2 h4 l2", exact(2, 4, 2), Fraction(5, 8))
    for h in range(1, 11):
        chk("w2 h%d l1" % h, exact(2, h, 1), 1 - Fraction(1, 2) ** (h - 1))
    for h in range(1, 7):
        for l in range(0, h + 1):
            chk("w1 h%d l%d" % (h, l), exact(1, h, l), Fraction(1))
    chk("l=0 (w4 h3)", exact(4, 3, 0), Fraction(1))
    chk("l>h (w3 h3 l4)", exact(3, 3, 4), Fraction(0))
    N = 200000
    for (w, h, l) in [(2, 4, 2), (3, 5, 2), (4, 6, 3), (5, 5, 1), (3, 10, 6)]:
        e = float(exact(w, h, l))
        m = simulate(w, h, l, N, seed=w * 1000 + h * 10 + l)
        sig = math.sqrt(max(e * (1 - e), 1e-300) / N)
        z = (m - e) / sig if sig > 0 else 0.0
        good = abs(z) <= 3
        ok &= good
        print("MC w%d h%d l%d exact=%.6f mc=%.6f z=%+.2f %s" % (w, h, l, e, m, z, "OK" if good else "FAIL"))
    print("ALL OK" if ok else "SOME FAILED")
    return ok


def main(argv):
    if len(argv) == 2 and argv[1] == "--table":
        path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "reference.csv")
        n, notes = write_table(path)
        print("wrote %d rows to %s" % (n, path))
        for s in notes:
            print(s)
    elif len(argv) == 2 and argv[1] == "--check":
        sys.exit(0 if check() else 1)
    elif len(argv) == 4:
        w, h, l = map(int, argv[1:])
        f = exact(w, h, l)
        print(f)
        print("%.17g" % float(f))
    else:
        print(__doc__)
        sys.exit(2)


if __name__ == "__main__":
    main(sys.argv)
