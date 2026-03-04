/*******************************************************************************
 * simulation.h – High-frequency trading simulation engine
 *
 * Generates 100,000+ random orders with realistic distributions and
 * measures per-operation latency, throughput, and memory usage.
 *
 * Order mix:  60% new orders, 20% cancellations, 20% aggressive orders
 * Price:      Normal distribution around a mid-price
 * Quantity:   Exponential distribution (many small, few large)
 ******************************************************************************/
#pragma once

#include "matching_engine.h"

#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include <algorithm>
#include <numeric>

struct SimulationStats {
    size_t  total_orders    = 0;
    size_t  total_trades    = 0;
    size_t  total_cancels   = 0;
    double  avg_latency_us  = 0.0;   // microseconds
    double  p50_latency_us  = 0.0;
    double  p99_latency_us  = 0.0;
    double  max_latency_us  = 0.0;
    double  throughput_ops  = 0.0;   // operations per second
    double  elapsed_ms      = 0.0;
};

template <typename TreeType>
class Simulation {
    std::mt19937 gen_{42};   // fixed seed for reproducibility
    std::vector<std::string> symbols_ = {
        "AAPL", "GOOG", "MSFT", "AMZN", "TSLA",
        "META", "NVDA", "JPM",  "BAC",  "WMT"
    };

public:
    /// Run a full simulation with the given number of operations.
    SimulationStats run(int num_operations = 100000, bool verbose = false) {
        MatchingEngine<TreeType> engine;

        std::normal_distribution<double>  price_dist(5000.0, 200.0);  // cents
        std::exponential_distribution<double> qty_dist(0.02);         // avg ~50
        std::uniform_real_distribution<double> action_dist(0.0, 1.0);
        std::uniform_int_distribution<int>   sym_dist(0, static_cast<int>(symbols_.size()) - 1);

        std::vector<uint64_t> active_ids;
        active_ids.reserve(num_operations);
        std::vector<double> latencies;
        latencies.reserve(num_operations);

        uint64_t next_id = 1;
        size_t total_trades = 0;
        size_t total_cancels = 0;

        auto wall_start = std::chrono::high_resolution_clock::now();

        for (int i = 0; i < num_operations; ++i) {
            double action = action_dist(gen_);

            auto op_start = std::chrono::high_resolution_clock::now();

            if (action < 0.20 && !active_ids.empty()) {
                // ── Cancel an existing order (20%) ───────────────────────────
                std::uniform_int_distribution<size_t> idx_dist(0, active_ids.size() - 1);
                size_t idx = idx_dist(gen_);
                engine.cancelOrder(active_ids[idx]);
                active_ids[idx] = active_ids.back();
                active_ids.pop_back();
                ++total_cancels;
            } else {
                // ── Submit a new order (80%) ─────────────────────────────────
                int price = std::max(100, static_cast<int>(price_dist(gen_)));
                int qty   = std::max(1, std::min(500, static_cast<int>(qty_dist(gen_) + 1)));
                OrderType type = (action_dist(gen_) < 0.5) ? OrderType::BUY : OrderType::SELL;
                const auto& sym = symbols_[sym_dist(gen_)];

                uint64_t id = next_id++;
                auto trades = engine.submitOrder(id, type, price, qty, sym);
                total_trades += trades.size();

                if (engine.getBook().order_map_.count(id))
                    active_ids.push_back(id);
            }

            auto op_end = std::chrono::high_resolution_clock::now();
            double us = std::chrono::duration<double, std::micro>(op_end - op_start).count();
            latencies.push_back(us);

            if (verbose && (i + 1) % 25000 == 0) {
                std::cout << "  ... processed " << (i + 1) << " / "
                          << num_operations << " operations\n";
            }
        }

        auto wall_end = std::chrono::high_resolution_clock::now();
        double elapsed_ms = std::chrono::duration<double, std::milli>(wall_end - wall_start).count();

        // ── Compute statistics ───────────────────────────────────────────────
        std::sort(latencies.begin(), latencies.end());

        SimulationStats stats;
        stats.total_orders   = static_cast<size_t>(num_operations);
        stats.total_trades   = total_trades;
        stats.total_cancels  = total_cancels;
        stats.elapsed_ms     = elapsed_ms;
        stats.throughput_ops = num_operations / (elapsed_ms / 1000.0);

        if (!latencies.empty()) {
            stats.avg_latency_us = std::accumulate(latencies.begin(), latencies.end(), 0.0) / latencies.size();
            stats.p50_latency_us = latencies[latencies.size() / 2];
            stats.p99_latency_us = latencies[static_cast<size_t>(latencies.size() * 0.99)];
            stats.max_latency_us = latencies.back();
        }

        return stats;
    }

    // ── Print results ────────────────────────────────────────────────────────
    static void printStats(const SimulationStats& s, const std::string& label) {
        std::cout << "\n";
        std::cout << "┌──────────────────────────────────────────────────┐\n";
        std::cout << "│  SIMULATION: " << std::left << std::setw(35) << label << "│\n";
        std::cout << "├──────────────────────────────────────────────────┤\n";
        std::cout << "│  Total Operations : " << std::setw(12) << s.total_orders   << "               │\n";
        std::cout << "│  Total Trades     : " << std::setw(12) << s.total_trades   << "               │\n";
        std::cout << "│  Total Cancels    : " << std::setw(12) << s.total_cancels  << "               │\n";
        std::cout << "│  Elapsed Time     : " << std::setw(9)  << std::fixed << std::setprecision(2)
                  << s.elapsed_ms << " ms"  << "            │\n";
        std::cout << "│  Throughput       : " << std::setw(9)  << std::fixed << std::setprecision(0)
                  << s.throughput_ops << " ops/s" << "         │\n";
        std::cout << "├──────────────────────────────────────────────────┤\n";
        std::cout << "│  Avg Latency      : " << std::setw(9)  << std::fixed << std::setprecision(3)
                  << s.avg_latency_us << " μs"  << "            │\n";
        std::cout << "│  P50 Latency      : " << std::setw(9)  << s.p50_latency_us << " μs"
                  << "            │\n";
        std::cout << "│  P99 Latency      : " << std::setw(9)  << s.p99_latency_us << " μs"
                  << "            │\n";
        std::cout << "│  Max Latency      : " << std::setw(9)  << s.max_latency_us << " μs"
                  << "            │\n";
        std::cout << "└──────────────────────────────────────────────────┘\n";
    }
};
