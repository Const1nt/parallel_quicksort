#include "quicksort.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

int main(int argc, char **argv) {
    if (argc != 3) return 1;
    const std::string mode = argv[1];
    const unsigned seed = std::stoul(argv[2]);
    const qs::Sz n = 100000000;
    const auto workers = parlay::num_workers();
    if (workers != (mode == "seq" ? 1 : 4)) return 1;
    std::mt19937 rng(seed);
    std::vector<qs::Val> a(n);
    for (auto &x : a) {
        x = static_cast<qs::Val>(std::int64_t(rng()) + std::numeric_limits<qs::Val>::min());
    }
    std::mt19937 pivot_rng(rng());
    auto expected = a;
    const auto start = std::chrono::steady_clock::now();
    if (mode == "seq") {
        qs::seq(a.data(), n, pivot_rng);
    } else {
        qs::par(a.data(), n, pivot_rng);
    }
    const double seconds = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - start).count();
    std::sort(expected.begin(), expected.end());
    if (a != expected) return 1;
    std::cout << mode << ',' << n << ',' << seed << ',' << workers << ','
              << std::fixed << std::setprecision(6) << seconds << ",ok\n";
}
