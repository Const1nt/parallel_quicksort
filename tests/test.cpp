#include "quicksort.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <vector>
#include <ranges>

using qs::Sz;
using qs::Val;
constexpr Val MAGIC_NUMBER = 0x664388B3;
static std::size_t checked = 0;

static void require(const bool ok, const char *what) {
    if (!ok) {
        std::cerr << "FAIL: " << what << '\n';
        std::exit(1);
    }
}

static void check(const std::vector<Val> &input, unsigned seed = 0) {
    auto expected = input;
    std::ranges::sort(expected);
    for (const auto sort : {qs::seq, qs::par}) {
        std::vector a(input.size() + 2, MAGIC_NUMBER);
        std::copy(input.begin(), input.end(), a.begin() + 1);
        std::mt19937 rng(seed);
        sort(a.data() + 1, input.size(), rng);
        require(a.front() == MAGIC_NUMBER && a.back() == MAGIC_NUMBER, "sort bounds");
        require(
            std::equal(expected.begin(), expected.end(), a.begin() + 1),
            "sort result");
    }
    ++checked;
}

static void check_partition(const std::vector<Val> &a, Val p) {
    const auto n = a.size();
    std::vector<qs::Counts> tree(
        4 * ((n + qs::BLOCK_SIZE - 1) / qs::BLOCK_SIZE) + 4);
    const auto c = qs::count(a.data(), n, p, tree.data(), 1);
    std::vector<Val> expected;
    for (const auto x : a) {
        if (x < p) expected.push_back(x);
    }
    require(c.less == expected.size(), "less count");
    for (const auto x : a) {
        if (x == p) expected.push_back(x);
    }
    require(c.less + c.equal == expected.size(), "equal count");
    for (const auto x : a) {
        if (x > p) expected.push_back(x);
    }
    std::vector out(n + 2, MAGIC_NUMBER);
    qs::scatter(
        a.data(), out.data() + 1, n, p, tree.data(), 1, 0, c.less, c.less + c.equal);
    require(out.front() == MAGIC_NUMBER && out.back() == MAGIC_NUMBER, "scatter bounds");
    require(
        std::equal(expected.begin(), expected.end(), out.begin() + 1),
        "scatter result");
}

static void check_ninther_counterexample() {
    constexpr int k = 1 << 13;
    std::vector<Val> a;
    for (int i = 0; i < 8; i++) {
        for (int j = k; j > 0; j--) a.push_back(j);
    }
    a.push_back(0);

    std::mt19937 x(0), y(1);
    require(qs::pivot(a.data(), a.size(), x) != qs::pivot(a.data(), a.size(), y), "fixed pivot");
    check(a, 0);
    check(a, 1);
}

int main() {
    check_ninther_counterexample();
    Sz combs = 1;
    for (Sz n = 0; n <= 9; ++n, combs *= 3) {
        for (Sz code = 0; code < combs; ++code) {
            std::vector<Val> a(n);
            Sz x = code;
            for (auto &v : a) {
                v = static_cast<Val>(x % 3) - 1;
                x /= 3;
            }
            check(a);
        }
    }
    std::mt19937 rng(943905889);
    constexpr auto min = std::numeric_limits<Val>::min();
    constexpr auto max = std::numeric_limits<Val>::max();
    for (const Sz n : {23, 24, 25, 127, 128, 129, 16383, 16384, 16385,
                   32767, 32768, 32769, 65535, 65536, 65537, 286855, 1000223}) {
        std::vector<Val> a(n);
        for (int shape = 0; shape < 8; ++shape) {
            for (Sz i = 0; i < n; ++i) {
                switch (shape) {
                    case 0: a[i] = static_cast<Val>(std::int64_t(rng()) + min); break;
                    case 1: a[i] = static_cast<Val>(i); break;
                    case 2: a[i] = static_cast<Val>(n - i); break;
                    case 3: a[i] = -8507; break;
                    case 4: a[i] = i % 2 ? min : max; break;
                    case 5: a[i] = static_cast<Val>(i % 43) - 21; break;
                    case 6: a[i] = static_cast<Val>(i < n / 2 ? i : n - i); break;
                    case 7: a[i] = i == n / 2 ? max : min; break;
                }
            }
            check(a);
            if (n > qs::BLOCK_SIZE) {
                for (const auto p : {min, Val(0), max}) {
                    check_partition(a, p);
                }
            }
        }
    }
    std::vector<Val> a(321375);
    for (auto &x : a) {
        x = static_cast<Val>(rng() % 1779) - 889;
    }
    for (int repeat = 0; repeat < 8; ++repeat) {
        check(a, repeat);
    }
    std::cout << "PASS " << checked << " arrays, workers=" << parlay::num_workers() << '\n';
}
