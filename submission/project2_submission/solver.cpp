// solver.cpp -- dynamic programming algorithms for randomized Tetris.

#include "solver.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

// Above this many sorted configurations, winProbability() switches to the
// polynomial-time algorithm instead of enumerating configurations. At 1e5
// configurations the configuration DP still answers in about 0.1 s.
const double kMaxConfigurations = 1.0e5;

// ---------------------------------------------------------------------------
// Configuration DP
// ---------------------------------------------------------------------------
//
// A board is the list of column heights in non-decreasing order, stored in a
// std::string (one char per column, value 0..h) so it can key a hash table.
// Heights are read as unsigned char, so boards up to 255 rows are supported
// (the project guarantees at most 100).
// Sorting is valid because every column is equally likely to receive the
// next block, so permuting columns does not change the win probability.
//
//   P(board) = 1                                  if min height >= lines (win)
//            = 0                                  if max height == h     (loss)
//            = sum over distinct heights v < h of
//                (count(v) / w) * P(board with one column v -> v + 1)
//
// Every drop adds one block, so each recursive call is on a board with one
// more block: the recursion always terminates (after at most w*h drops).

class ConfigurationSolver {
public:
    ConfigurationSolver(int width, int height, int lines)
        : width_(width), height_(height), lines_(lines) {}

    double solve() {
        std::string empty(width_, static_cast<char>(0));
        return winProbability(empty);
    }

private:
    static int height(const std::string& board, int column) {
        return static_cast<unsigned char>(board[column]);
    }

    double winProbability(const std::string& board) {
        // Base cases. The board is sorted, so board[0] is the shortest
        // column and board[width_ - 1] the tallest.
        if (height(board, 0) >= lines_) return 1.0;
        if (height(board, width_ - 1) >= height_) return 0.0;

        std::unordered_map<std::string, double>::const_iterator found =
            memo_.find(board);
        if (found != memo_.end()) return found->second;

        double result = 0.0;
        int start = 0;
        while (start < width_) {
            // board[start..end-1] is a run of equal heights. A block landing
            // in any of these columns gives the same sorted board, which we
            // build by raising the LAST column of the run (keeps it sorted).
            int end = start;
            while (end < width_ && board[end] == board[start]) ++end;
            int runLength = end - start;

            std::string next = board;
            ++next[end - 1];
            result += (static_cast<double>(runLength) / width_) *
                      winProbability(next);
            start = end;
        }

        memo_[board] = result;
        return result;
    }

    int width_;
    int height_;
    int lines_;
    std::unordered_map<std::string, double> memo_;
};

// ---------------------------------------------------------------------------
// Polynomial-time DP ("bins" formulation)
// ---------------------------------------------------------------------------
//
// The game is won exactly when, for some number of drops N, every column is
// in [lines, h-1] and the block just dropped raised its column from lines-1
// to lines. Summing over N and over which column receives the final block:
//
//   P(win) = sum_N  C(N, lines-1) (1/w)^(lines-1) ((w-1)/w)^(N-lines+1)
//                   * A(w-1, N-lines+1)
//
// where A(j, m) is the probability that m blocks thrown uniformly into j
// columns leave every column with a height in [lines, h-1]. A satisfies a
// DP recurrence that conditions on how many blocks land in the j-th column:
//
//   A(0, 0) = 1,  A(0, m) = 0 for m > 0
//   A(j, m) = sum_{c = lines}^{h-1} C(m, c) (1/j)^c (1-1/j)^(m-c) A(j-1, m-c)

class BinsSolver {
public:
    BinsSolver(int width, int height, int lines)
        : width_(width), height_(height), lines_(lines) {
        int maxBlocks = width_ * height_ + 1;
        logFactorial_.assign(maxBlocks + 1, 0.0);
        for (int n = 1; n <= maxBlocks; ++n) {
            logFactorial_[n] = logFactorial_[n - 1] + std::log(static_cast<double>(n));
        }
    }

    double solve() const {
        if (lines_ <= 0) return 1.0;
        if (lines_ > height_) return 0.0;
        if (width_ == 1) return 1.0;  // the single column reaches `lines` first

        const int low = lines_;        // smallest allowed final height
        const int high = height_ - 1;  // largest allowed final height
        if (low > high) return 0.0;

        // prev[m] = A(j-1, m); only m in [(j-1)*low, (j-1)*high] can be > 0.
        std::vector<double> prev(1, 1.0);  // A(0, 0) = 1
        for (int j = 1; j <= width_ - 1; ++j) {
            std::vector<double> cur(j * high + 1, 0.0);
            const Column column(j);
            for (int m = j * low; m <= j * high; ++m) {
                double sum = 0.0;
                for (int c = low; c <= high && c <= m; ++c) {
                    int rest = m - c;
                    if (rest >= static_cast<int>(prev.size()) || prev[rest] == 0.0)
                        continue;
                    sum += binomialPmf(m, c, column) * prev[rest];
                }
                cur[m] = sum;
            }
            prev.swap(cur);
        }

        // Combine: the last block lands in a column holding lines-1 blocks.
        double total = 0.0;
        const int others = width_ - 1;
        const Column column(width_);
        for (int rest = others * low; rest <= others * high; ++rest) {
            if (prev[rest] == 0.0) continue;
            total += binomialPmf(rest + lines_ - 1, lines_ - 1, column) * prev[rest];
        }
        // Floating-point rounding can push a probability near 1 slightly
        // above it; clamp so we never report a value greater than 1.
        return std::min(1.0, total);
    }

private:
    // One column out of `count`: log of the probability that a block lands
    // in it (logHit) or elsewhere (logMiss), computed once per column count.
    struct Column {
        explicit Column(int count)
            : single(count == 1),
              logHit(std::log(1.0 / count)),
              logMiss(count == 1 ? 0.0 : std::log1p(-1.0 / count)) {}
        bool single;
        double logHit;
        double logMiss;
    };

    // P(exactly k of n blocks land in one particular column).
    double binomialPmf(int n, int k, const Column& column) const {
        if (column.single) return k == n ? 1.0 : 0.0;
        double logValue = logFactorial_[n] - logFactorial_[k] - logFactorial_[n - k] +
                          k * column.logHit + (n - k) * column.logMiss;
        return std::exp(logValue);
    }

    int width_;
    int height_;
    int lines_;
    std::vector<double> logFactorial_;
};

}  // namespace

double winProbabilityConfigurations(int width, int height, int lines) {
    ConfigurationSolver solver(width, height, lines);
    return solver.solve();
}

double winProbabilityBins(int width, int height, int lines) {
    BinsSolver solver(width, height, lines);
    return solver.solve();
}

double configurationCount(int width, int height) {
    // Multisets of size w drawn from the h heights 0..h-1: C(w+h-1, w).
    double logCount = std::lgamma(width + height + 0.0) -
                      std::lgamma(width + 1.0) - std::lgamma(height + 0.0);
    return std::exp(logCount);
}

double winProbability(int width, int height, int lines) {
    if (configurationCount(width, height) <= kMaxConfigurations) {
        return winProbabilityConfigurations(width, height, lines);
    }
    return winProbabilityBins(width, height, lines);
}
