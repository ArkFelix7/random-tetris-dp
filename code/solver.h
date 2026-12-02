// solver.h -- Randomized Tetris: probability of winning.
//
// Game: a w x h play area starts empty. Blocks drop one at a time into a
// column chosen uniformly at random. Completed rows are never removed.
// The game is WON as soon as `lines` rows are complete (the shortest column
// has height >= lines) and LOST as soon as some column reaches height h.
// (If both happen on the same drop -- possible only when w == 1 and
// lines == h -- the completed lines count, so the game is won.)

#ifndef TETRIS_SOLVER_H
#define TETRIS_SOLVER_H

// Primary algorithm (the one described in the report): memoized dynamic
// programming over board configurations. A configuration is the multiset of
// column heights, stored with its columns in sorted order so that
// permutations of the same board share one table entry.
double winProbabilityConfigurations(int width, int height, int lines);

// Polynomial-time dynamic program used when the number of sorted
// configurations is too large to enumerate (e.g. 100 x 100 boards).
// It runs in O(w^2 h^2) time; see the report's Appendix.
double winProbabilityBins(int width, int height, int lines);

// Number of non-terminal sorted configurations the configuration DP may
// visit (an upper bound), computed in floating point to avoid overflow.
double configurationCount(int width, int height);

// Chooses the configuration DP when it is small enough, otherwise the
// polynomial DP. Both return the same probability (up to rounding), and
// both handle lines <= 0 (probability 1) and lines > height (probability 0).
double winProbability(int width, int height, int lines);

#endif
