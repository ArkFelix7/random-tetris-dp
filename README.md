# Randomized Tetris: probability of winning (dynamic programming)

CS 590 (Algorithms), Fall 2026, Project 2.

Blocks drop one at a time into uniformly random columns of a `w x h` play area.
Completed rows are never removed. The game is **won** once `l` rows are complete
(the shortest column has height `>= l`) and **lost** once any column reaches height `h`.
The program computes the probability of winning from an empty board.

## Approach

- **Configuration DP** (the algorithm in the report). The state is the multiset of
  column heights, kept in sorted order so that permutations share one entry:
  `Win(b) = sum over distinct heights v of (count(v)/w) * Win(b with one column v -> v+1)`.
  It has base cases *won* (`min >= l`) and *lost* (`max == h`) and is memoized in a hash table.
  It visits `C(w+h-1, w)` states.
- **Auxiliary DP for large boards** (report appendix). When there are more than 1e5
  configurations, the program uses an `O(w^2 h^2)` DP instead: `A(j, m)` is the
  probability that `m` blocks in `j` columns leave every column within `[l, h-1]`.
  100x100 instances take about 0.3 s each.

## Layout

| Path | Contents |
|---|---|
| `code/` | C++ solution: `tetris.cpp` (I/O), `solver.cpp` / `solver.h` (both DPs) |
| `report/` | Report source (`report.tex`, LaTeX + TikZ) and compiled `report.pdf` |
| `tests/` | Independent exact brute-force oracle (`oracle.py`, rational arithmetic over unsorted boards) and `reference.csv` |
| `submission/` | Packaged submission zip |
| `peer_eval_TEMPLATE.txt` | Blank peer-evaluation template |

## Build and run

```sh
cd code
g++ -o tetris *.cpp
printf '2\n2 4 2\n100 100 50\n' > input.txt   # p, then "w h l" per line
./tetris && cat output.txt                     # 0.625, 0.909488781963199
```

Output has one probability per line as a plain decimal (15 significant digits, no scientific notation).

## Verification

- Both DPs match the exact oracle on 190 instances (relative error < 1.5e-14),
  including the handout examples `(2,4,2) -> 0.625` and `(2,h,1) -> 1 - 0.5^(h-1)`.
- The two DPs agree on larger boards to about 1e-13.
- Monte Carlo simulation agrees with the 100x100 results.

```sh
python3 tests/oracle.py 2 4 2      # exact fraction + float
python3 tests/oracle.py --check    # known-answer and Monte Carlo checks
```

Rebuild the report with `tectonic report/report.tex`.
