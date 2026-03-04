/*******************************************************************************
 * segment_tree.h – Segment Tree for range volume queries
 *
 * Array-backed segment tree over a discrete price range [1, max_price].
 * Supports point updates and range sum queries for order volume analytics.
 *
 * Use case: "What is the total resting volume between price 100 and 200?"
 *
 * Complexity:
 *   update     – O(log P)   where P = max_price
 *   query      – O(log P)
 *   build      – O(P)
 *
 * Space: O(4 · P)
 ******************************************************************************/
#pragma once

#include <vector>
#include <algorithm>
#include <stdexcept>

class SegmentTree {
    int n_;                        // price range [1 .. n_]
    std::vector<long long> tree_;  // 1-indexed segment tree

    void updateImpl(int node, int start, int end, int idx, long long delta) {
        if (start == end) {
            tree_[node] += delta;
            return;
        }
        int mid = (start + end) / 2;
        if (idx <= mid)
            updateImpl(2 * node,     start,   mid, idx, delta);
        else
            updateImpl(2 * node + 1, mid + 1, end, idx, delta);
        tree_[node] = tree_[2 * node] + tree_[2 * node + 1];
    }

    long long queryImpl(int node, int start, int end, int l, int r) const {
        if (r < start || end < l) return 0;           // no overlap
        if (l <= start && end <= r) return tree_[node]; // full overlap
        int mid = (start + end) / 2;
        return queryImpl(2 * node,     start,   mid, l, r)
             + queryImpl(2 * node + 1, mid + 1, end, l, r);
    }

public:
    /// Construct segment tree covering price range [1, max_price].
    explicit SegmentTree(int max_price = 100000)
        : n_(max_price), tree_(4 * max_price + 4, 0) {}

    /// Add delta volume at the given price index.
    void update(int price, long long delta) {
        if (price < 1 || price > n_) return;
        updateImpl(1, 1, n_, price, delta);
    }

    /// Query total volume in price range [lo, hi] (inclusive).
    long long query(int lo, int hi) const {
        lo = std::max(lo, 1);
        hi = std::min(hi, n_);
        if (lo > hi) return 0;
        return queryImpl(1, 1, n_, lo, hi);
    }

    /// Total volume across all prices.
    long long totalVolume() const {
        return tree_[1];
    }

    int maxPrice() const { return n_; }
};
