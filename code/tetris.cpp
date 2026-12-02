// tetris.cpp -- reads problem instances from input.txt and writes the
// probability of winning each one to output.txt.
//
// Input:  p, then p lines "w h l" (width, height, required lines).
// Output: one probability per line, as a decimal number (e.g. 0.625).
//
// Build:  g++ -o tetris *.cpp

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

#include "solver.h"

namespace {

// Formats a probability as a plain decimal (never scientific notation) with
// 15 significant digits, dropping trailing zeros: 0.625 rather than
// 0.625000000000000, and 0.0000000175209... rather than 1.75e-08. Very small
// probabilities therefore print with many leading zeros instead of as 0.
std::string formatProbability(double value) {
    const int kSignificantDigits = 15;
    int decimals = kSignificantDigits;
    if (value > 0.0 && value < 1.0) {
        // A value in [10^-k, 10^-(k-1)) has k-1 zeros after the point.
        decimals = kSignificantDigits - 1 -
                   static_cast<int>(std::floor(std::log10(value)));
    }
    char buffer[512];
    std::snprintf(buffer, sizeof buffer, "%.*f", decimals, value);
    std::string text(buffer);
    std::string::size_type point = text.find('.');
    if (point != std::string::npos) {
        std::string::size_type last = text.find_last_not_of('0');
        if (last == point) last = point + 1;  // keep one digit: "1.0", "0.0"
        text.erase(last + 1);
    }
    return text;
}

}  // namespace

int main() {
    std::ifstream input("input.txt");
    if (!input) {
        std::cerr << "error: cannot open input.txt\n";
        return 1;
    }
    std::ofstream output("output.txt");
    if (!output) {
        std::cerr << "error: cannot open output.txt for writing\n";
        return 1;
    }

    int instances = 0;
    if (!(input >> instances)) {
        std::cerr << "error: input.txt must start with the number of instances\n";
        return 1;
    }
    for (int i = 0; i < instances; ++i) {
        int width = 0, height = 0, lines = 0;
        if (!(input >> width >> height >> lines)) {
            std::cerr << "error: instance " << i + 1 << " is missing or malformed\n";
            return 1;
        }
        output << formatProbability(winProbability(width, height, lines)) << '\n';
    }
    return 0;
}
