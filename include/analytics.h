/*******************************************************************************
 * analytics.h – Order book analytics module
 *
 * Provides real-time market analytics by wrapping the SegmentTree for
 * range volume queries and computing metrics from the MatchingEngine state.
 *
 * Metrics:
 *   - Bid-Ask Spread
 *   - VWAP (Volume Weighted Average Price)
 *   - Total / Range Volume
 *   - Order flow imbalance
 ******************************************************************************/
#pragma once

#include "matching_engine.h"
#include "segment_tree.h"

#include <iostream>
#include <iomanip>
#include <cmath>

template <typename TreeType>
class Analytics {
    MatchingEngine<TreeType>& engine_;
    SegmentTree seg_tree_;

public:
    explicit Analytics(MatchingEngine<TreeType>& engine, int max_price = 10000)
        : engine_(engine), seg_tree_(max_price) {}

    // ── Segment tree maintenance ─────────────────────────────────────────────

    void onOrderAdded(int price, int quantity) {
        seg_tree_.update(price, quantity);
    }

    void onOrderRemoved(int price, int quantity) {
        seg_tree_.update(price, -quantity);
    }

    // ── Range volume query ───────────────────────────────────────────────────

    long long rangeVolume(int lo, int hi) const {
        return seg_tree_.query(lo, hi);
    }

    long long totalVolume() const {
        return seg_tree_.totalVolume();
    }

    // ── Spread ───────────────────────────────────────────────────────────────

    std::pair<bool, int> getSpread() const {
        return engine_.getSpread();
    }

    // ── VWAP (Volume Weighted Average Price) from trade log ──────────────────

    double computeVWAP() const {
        const auto& trades = engine_.getTradeLog();
        if (trades.empty()) return 0.0;

        double sum_pv = 0.0;
        long long sum_v = 0;
        for (const auto& t : trades) {
            sum_pv += static_cast<double>(t.price) * t.quantity;
            sum_v  += t.quantity;
        }
        return sum_v > 0 ? sum_pv / sum_v : 0.0;
    }

    // ── Order flow imbalance ─────────────────────────────────────────────────

    double orderFlowImbalance() const {
        const auto& book = engine_.getBook();
        long long buy_vol  = 0;
        long long sell_vol = 0;

        book.buy_levels_.forEach([&](int /*price*/, PriceLevel* lv) {
            buy_vol += lv->totalQuantity();
        });
        book.sell_levels_.forEach([&](int /*price*/, PriceLevel* lv) {
            sell_vol += lv->totalQuantity();
        });

        long long total = buy_vol + sell_vol;
        if (total == 0) return 0.0;
        return static_cast<double>(buy_vol - sell_vol) / total;
    }

    // ── Print analytics summary ──────────────────────────────────────────────

    void printSummary() const {
        std::cout << "\n";
        std::cout << "+==========================================+\n";
        std::cout << "|       ANALYTICS DASHBOARD                |\n";
        std::cout << "+==========================================+\n";

        // Spread
        auto spread = getSpread();
        std::cout << "|  Bid-Ask Spread : ";
        if (spread.first) std::cout << std::setw(8) << spread.second << " cents";
        else              std::cout << "     N/A       ";
        std::cout << "      |\n";

        // Best Bid / Ask
        auto bid = engine_.getBestBid();
        auto ask = engine_.getBestAsk();
        std::cout << "|  Best Bid       : ";
        if (bid.first) std::cout << std::setw(8) << bid.second << " cents";
        else           std::cout << "     N/A       ";
        std::cout << "      |\n";

        std::cout << "|  Best Ask       : ";
        if (ask.first) std::cout << std::setw(8) << ask.second << " cents";
        else           std::cout << "     N/A       ";
        std::cout << "      |\n";

        // VWAP
        double vwap = computeVWAP();
        std::cout << "|  VWAP           : " << std::setw(11) << std::fixed
                  << std::setprecision(2) << vwap << "      ";
        std::cout << "      |\n";

        // Volume
        std::cout << "|  Total Volume   : " << std::setw(11) << totalVolume()
                  << "            |\n";

        // Trades
        std::cout << "|  Total Trades   : " << std::setw(11)
                  << engine_.getTradeLog().size() << "            |\n";

        // Order flow
        double ofi = orderFlowImbalance();
        std::cout << "|  Flow Imbalance : " << std::setw(11) << std::fixed
                  << std::setprecision(4) << ofi << "            |\n";

        // Book depth
        std::cout << "|  Buy  Levels    : " << std::setw(11)
                  << engine_.getBook().buyLevelCount()  << "            |\n";
        std::cout << "|  Sell Levels    : " << std::setw(11)
                  << engine_.getBook().sellLevelCount() << "            |\n";

        std::cout << "+==========================================+\n";
    }

    // ── Print range volume ───────────────────────────────────────────────────
    void printRangeVolume(int lo, int hi) const {
        std::cout << "  Volume in price range [" << lo << ", " << hi << "]: "
                  << rangeVolume(lo, hi) << "\n";
    }
};
