/*******************************************************************************
 * benchmark.h – Comparative benchmarking of data structure variants
 *
 * Runs identical workloads against four order book implementations:
 *   a) StdMapWrapper  (MVP – std::map baseline)
 *   b) AVL Tree       (deterministic balanced BST)
 *   c) Skip List      (randomized O(log n))
 *   d) Treap          (randomized BST)
 *
 * Also compares Pairing Heap vs std::priority_queue for top-of-book.
 *
 * Output: formatted performance comparison table.
 ******************************************************************************/
#pragma once

#include "simulation.h"
#include "std_wrappers.h"
#include "avl_tree.h"
#include "skip_list.h"
#include "treap.h"
#include "pairing_heap.h"

#include <chrono>
#include <functional>
#include <iomanip>
#include <iostream>
#include <queue>
#include <random>
#include <string>
#include <vector>

class Benchmark {
public:
    // ── Run full order-book benchmarks across all tree types ──────────────────
    static void runAll(int num_ops = 100000) {
        std::cout << "\n";
        std::cout << "╔══════════════════════════════════════════════════════════════════════════╗\n";
        std::cout << "║                    BENCHMARK SUITE  (" << std::setw(7) << num_ops << " ops)                       ║\n";
        std::cout << "╠══════════════════════════════════════════════════════════════════════════╣\n";
        std::cout << "║  Running identical workloads on 4 data structure variants ...            ║\n";
        std::cout << "╚══════════════════════════════════════════════════════════════════════════╝\n";

        // Run simulations
        std::cout << "\n  [1/4] std::map (MVP baseline) ...\n";
        Simulation<StdMapWrapper<int, PriceLevel*>> sim_std;
        auto stats_std = sim_std.run(num_ops);

        std::cout << "  [2/4] AVL Tree ...\n";
        Simulation<AVLTree<int, PriceLevel*>> sim_avl;
        auto stats_avl = sim_avl.run(num_ops);

        std::cout << "  [3/4] Skip List ...\n";
        Simulation<SkipList<int, PriceLevel*>> sim_sl;
        auto stats_sl = sim_sl.run(num_ops);

        std::cout << "  [4/4] Treap ...\n";
        Simulation<Treap<int, PriceLevel*>> sim_treap;
        auto stats_treap = sim_treap.run(num_ops);

        // Print comparison table
        printComparisonTable(stats_std, stats_avl, stats_sl, stats_treap);

        // Heap benchmark
        runHeapBenchmark();
    }

    // ── Formatted comparison table ───────────────────────────────────────────
    static void printComparisonTable(const SimulationStats& s1,
                                     const SimulationStats& s2,
                                     const SimulationStats& s3,
                                     const SimulationStats& s4) {
        std::cout << "\n";
        std::cout << "┌─────────────────┬────────────┬────────────┬────────────┬────────────┐\n";
        std::cout << "│     Metric      │  std::map  │  AVL Tree  │ Skip List  │   Treap    │\n";
        std::cout << "├─────────────────┼────────────┼────────────┼────────────┼────────────┤\n";

        auto row = [](const char* label, double v1, double v2, double v3, double v4,
                      const char* unit, int prec = 2) {
            std::cout << "│ " << std::left << std::setw(16) << label
                      << "│ " << std::right << std::setw(8) << std::fixed << std::setprecision(prec) << v1 << std::setw(3) << unit
                      << "│ " << std::setw(8) << v2 << std::setw(3) << unit
                      << "│ " << std::setw(8) << v3 << std::setw(3) << unit
                      << "│ " << std::setw(8) << v4 << std::setw(3) << unit
                      << "│\n";
        };

        row("Elapsed (ms)",  s1.elapsed_ms,     s2.elapsed_ms,     s3.elapsed_ms,     s4.elapsed_ms,     "ms", 1);
        row("Throughput",     s1.throughput_ops,  s2.throughput_ops,  s3.throughput_ops,  s4.throughput_ops,  "K", 0);
        row("Avg Latency",   s1.avg_latency_us,  s2.avg_latency_us,  s3.avg_latency_us,  s4.avg_latency_us,  "us", 3);
        row("P50 Latency",   s1.p50_latency_us,  s2.p50_latency_us,  s3.p50_latency_us,  s4.p50_latency_us,  "us", 3);
        row("P99 Latency",   s1.p99_latency_us,  s2.p99_latency_us,  s3.p99_latency_us,  s4.p99_latency_us,  "us", 3);
        row("Max Latency",   s1.max_latency_us,  s2.max_latency_us,  s3.max_latency_us,  s4.max_latency_us,  "us", 1);
        row("Trades",        (double)s1.total_trades, (double)s2.total_trades,
                             (double)s3.total_trades, (double)s4.total_trades, "  ", 0);

        std::cout << "└─────────────────┴────────────┴────────────┴────────────┴────────────┘\n";

        // Highlight winner
        double best = std::min({s1.elapsed_ms, s2.elapsed_ms, s3.elapsed_ms, s4.elapsed_ms});
        std::cout << "\n  🏆 Fastest: ";
        if (best == s1.elapsed_ms) std::cout << "std::map";
        else if (best == s2.elapsed_ms) std::cout << "AVL Tree";
        else if (best == s3.elapsed_ms) std::cout << "Skip List";
        else std::cout << "Treap";
        std::cout << " (" << std::fixed << std::setprecision(1) << best << " ms)\n";
    }

    // ── Pairing Heap vs std::priority_queue benchmark ────────────────────────
    static void runHeapBenchmark(int n = 500000) {
        std::cout << "\n";
        std::cout << "┌──────────────────────────────────────────────────────────┐\n";
        std::cout << "│       HEAP BENCHMARK: Pairing Heap vs std::priority_queue│\n";
        std::cout << "├──────────────────────────────────────────────────────────┤\n";

        std::mt19937 gen(42);
        std::uniform_int_distribution<int> dist(1, 100000);
        std::vector<int> values(n);
        for (auto& v : values) v = dist(gen);

        // ── std::priority_queue ──────────────────────────────────────────────
        {
            auto t1 = std::chrono::high_resolution_clock::now();
            std::priority_queue<int> pq;
            for (int v : values) pq.push(v);
            long long sum = 0;
            while (!pq.empty()) { sum += pq.top(); pq.pop(); }
            auto t2 = std::chrono::high_resolution_clock::now();
            double ms = std::chrono::duration<double, std::milli>(t2 - t1).count();
            std::cout << "│  std::priority_queue : " << std::setw(8) << std::fixed
                      << std::setprecision(2) << ms << " ms  (checksum: " << sum << ")│\n";
        }

        // ── Pairing Heap (max-heap, default) ─────────────────────────────────
        {
            auto t1 = std::chrono::high_resolution_clock::now();
            PairingHeap<int> ph;
            for (int v : values) ph.push(v);
            long long sum = 0;
            while (!ph.empty()) { sum += ph.top(); ph.pop(); }
            auto t2 = std::chrono::high_resolution_clock::now();
            double ms = std::chrono::duration<double, std::milli>(t2 - t1).count();
            std::cout << "│  Pairing Heap        : " << std::setw(8) << std::fixed
                      << std::setprecision(2) << ms << " ms  (checksum: " << sum << ")│\n";
        }

        std::cout << "└──────────────────────────────────────────────────────────┘\n";
    }
};
