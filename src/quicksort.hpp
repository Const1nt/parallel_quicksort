#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <random>

#include <parlay/parallel.h>

namespace qs {

using Val = std::int32_t;
using Sz = std::size_t;

constexpr Sz SWITCH_TO_INSERTION_SORT = 24;
constexpr Sz SWITCH_TO_SEQ_SORT = 1 << 15;
constexpr Sz BLOCK_SIZE = 1 << 14;

inline void exchange(Val &a, Val &b) { Val t = a; a = b; b = t; }

inline Val pivot(const Val *a, Sz n, std::mt19937 &rng) {
    return a[std::uniform_int_distribution<Sz>(0, n - 1)(rng)];
}

inline void seq(Val *a, Sz n, std::mt19937 &rng) {
    while (n > SWITCH_TO_INSERTION_SORT) {
        Val p = pivot(a, n, rng);
        Sz l = 0, i = 0, r = n;
        while (i < r) {
            if (a[i] < p) {
                exchange(a[l++], a[i++]);
            } else if (a[i] > p) {
                exchange(a[i], a[--r]);
            } else {
                ++i;
            }
        }
        if (l < n - r) {
            seq(a, l, rng);
            a += r;
            n -= r;
        } else {
            seq(a + r, n - r, rng);
            n = l;
        }
    }
    for (Sz i = 1; i < n; ++i) {
        Val x = a[i];
        Sz j = i;
        while (j && a[j - 1] > x) {
            a[j] = a[j - 1];
            --j;
        }
        a[j] = x;
    }
}

struct Counts {
    Sz less = 0;
    Sz equal = 0;
};

inline Counts count(const Val *a, Sz n, Val p, Counts *tree, Sz v) {
    Counts c{};
    if (n <= BLOCK_SIZE) {
        for (Sz i = 0; i < n; ++i) {
            c.less += a[i] < p;
            c.equal += a[i] == p;
        }
    } else {
        Counts left, right;
        Sz m = n / 2;
        parlay::par_do(
            [&] { left = count(a, m, p, tree, 2 * v); },
            [&] { right = count(a + m, n - m, p, tree, 2 * v + 1); });
        c = {left.less + right.less, left.equal + right.equal};
    }
    tree[v] = c;
    return c;
}

inline void scatter(
    const Val *a, Val *out, Sz n, Val p,
    const Counts *tree, Sz v, Sz l, Sz eq, Sz r) {
    if (n <= BLOCK_SIZE) {
        for (Sz i = 0; i < n; ++i) {
            Val x = a[i];
            if      (x < p)  out[l++]  = x;
            else if (x == p) out[eq++] = x;
            else             out[r++]  = x;
        }
        return;
    }
    Sz m = n / 2;
    Counts left = tree[2 * v];
    parlay::par_do(
        [&] { scatter(a, out, m, p, tree, 2 * v, l, eq, r); },
        [&] {
            scatter(
                a + m, out, n - m, p, tree, 2 * v + 1,
                l + left.less, eq + left.equal,
                r + m - left.less - left.equal);
        });
}

inline void fill(Val *a, Sz n, Val p) {
    if (n <= BLOCK_SIZE) {
        for (Sz i = 0; i < n; ++i) a[i] = p;
        return;
    }
    Sz m = n / 2;
    parlay::par_do(
        [&] { fill(a, m, p); },
        [&] { fill(a + m, n - m, p); });
}

inline void sort(Val *a, Val *buf, Sz n, bool to_buf, std::mt19937 &rng) {
    if (n <= SWITCH_TO_SEQ_SORT) {
        seq(a, n, rng);
        if (to_buf) {
            for (Sz i = 0; i < n; ++i) buf[i] = a[i];
        }
        return;
    }
    Val p = pivot(a, n, rng);
    auto tree = std::make_unique_for_overwrite<Counts[]>(4 * ((n + BLOCK_SIZE - 1) / BLOCK_SIZE));
    Counts c = count(a, n, p, tree.get(), 1);
    scatter(a, buf, n, p, tree.get(), 1, 0, c.less, c.less + c.equal);
    tree.reset();
    if (!to_buf) fill(a + c.less, c.equal, p);
    Sz r = c.less + c.equal;
    std::mt19937 left(rng());
    parlay::par_do(
        [&] { sort(buf, a, c.less, !to_buf, left); },
        [&] { sort(buf + r, a + r, n - r, !to_buf, rng); });
}

inline void par(Val *a, Sz n, std::mt19937 &rng) {
    if (n > SWITCH_TO_SEQ_SORT) {
        auto buf = std::make_unique_for_overwrite<Val[]>(n);
        sort(a, buf.get(), n, false, rng);
        return;
    }
    seq(a, n, rng);
}

}
