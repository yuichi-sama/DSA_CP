# Advanced Stock Market Order Book Matching Engine

> **Hybrid & Randomized Data Structures** — Advanced DSA Project

A high-performance order book matching engine implementing **manual** AVL Trees, Skip Lists, Treaps, Pairing Heaps, Segment Trees, Tries, and Persistent BSTs. Includes a **Bloomberg-terminal-style web dashboard** and benchmarks across 100K+ simulated orders.

---

## 🏗️ Architecture

```
┌─────────────────────────────────────────────────────────┐
│                    MatchingEngine<TreeType>              │
│  ┌────────────────────────────────────────────────────┐ │
│  │              OrderBook<TreeType>                    │ │
│  │  ┌──────────────┐  ┌──────────────┐  ┌──────────┐ │ │
│  │  │  BUY TreeType │  │ SELL TreeType│  │ HashMap  │ │ │
│  │  │  (max=best   │  │ (min=best   │  │ O(1) ID  │ │ │
│  │  │   bid)       │  │   ask)      │  │ lookup   │ │ │
│  │  └──────┬───────┘  └──────┬──────┘  └──────────┘ │ │
│  │         └────────┬────────┘                       │ │
│  │           PriceLevel (FIFO Linked List)            │ │
│  └────────────────────────────────────────────────────┘ │
│                                                         │
│  TreeType can be:                                       │
│    • StdMapWrapper  (MVP baseline – std::map)           │
│    • AVLTree        (deterministic O(log n))            │
│    • SkipList       (randomized O(log n))               │
│    • Treap          (randomized BST)                    │
└─────────────────────────────────────────────────────────┘
```

## 📂 Project Structure

```
DSA2_Cp/
├── CMakeLists.txt              # Build system
├── include/
│   ├── order.h                 # Order & Trade types
│   ├── price_level.h           # FIFO queue per price
│   ├── avl_tree.h              # Manual AVL tree (rotations, balancing)
│   ├── skip_list.h             # Randomized skip list (geometric levels)
│   ├── treap.h                 # Randomized treap (priority rotations)
│   ├── pairing_heap.h          # Pairing heap (two-pass merge)
│   ├── std_wrappers.h          # std::map MVP wrapper
│   ├── order_book.h            # Template order book
│   ├── matching_engine.h       # Price-time priority matching
│   ├── segment_tree.h          # Range volume queries
│   ├── trie.h                  # Trade log indexing by symbol
│   ├── persistent_order_book.h # Versioned BST with path copying
│   ├── analytics.h             # VWAP, spread, volume analytics
│   ├── simulation.h            # 100K order simulation engine
│   └── benchmark.h             # Data structure comparison
├── src/
│   └── main.cpp                # Console application (ANSI colors)
├── frontend/
│   ├── index.html              # Web dashboard (Trading Floor)
│   ├── styles.css              # Dark theme, glassmorphism, neon accents
│   ├── engine.js               # JS matching engine (port)
│   └── app.js                  # UI controller, charts, interactions
├── gui/
│   └── gui_main.cpp            # ImGui GUI (optional, needs GLFW)
├── tests/
│   └── test_all.cpp            # 21 unit tests
├── README.md
├── ARCHITECTURE.md             # Detailed architecture documentation
├── COMPLEXITY.md               # Time/space complexity analysis
└── VIVA_GUIDE.md               # Viva preparation guide with Q&A
```

## 🚀 Build & Run

### Prerequisites
- **C++14 compiler** (g++ 6.3+, MSVC 2017+, or Clang 5+)

### Compile (MinGW / g++)
```bash
# Set PATH if MinGW is not in system PATH:
set PATH=C:\MinGW\bin;C:\MinGW\mingw32\bin;%PATH%

# Build and run tests (21/21 should pass):
g++ -std=c++14 -O2 -I include tests/test_all.cpp -o test_all.exe
test_all.exe

# Build and run the console application:
g++ -std=c++14 -O2 -I include src/main.cpp -o order_engine.exe
order_engine.exe
```

### Web Dashboard (Recommended)
```bash
# Serve the frontend:
cd frontend
python -m http.server 8080

# Open in browser:
# http://localhost:8080/index.html
```

## 🎮 Console Menu

| Option | Feature |
|--------|---------|
| 1 | Submit Buy/Sell order |
| 2 | Cancel order by ID |
| 3 | View order book (bid/ask ladder) |
| 4 | View trade log |
| 5 | Analytics dashboard (spread, VWAP) |
| 6 | Range volume query (segment tree) |
| 7 | Run 100K order simulation |
| 8 | Run benchmarks (all structures) |
| 9 | Persistent order book demo |
| 10 | Trade history search (trie) |

## 🌐 Web Dashboard

A Bloomberg-terminal-style trading interface with:

- **Trading Floor** — Live order book (green bids / red asks), order entry, analytics, trade feed
- **Benchmark Dashboard** — AVL vs Skip List vs Treap performance comparison with bar charts
- **Version History** — Persistent order book demo with timeline and rollback slider

Keyboard shortcuts: `B` = Buy, `S` = Sell, `Enter` = Submit

## 📊 Data Structures Implemented

| # | Structure | Type | Used For | Complexity |
|---|-----------|------|----------|------------|
| 1 | **AVL Tree** | Deterministic BST | Sorted price levels | O(log n) all ops |
| 2 | **Skip List** | Randomized | Alternative to AVL | O(log n) expected |
| 3 | **Treap** | Randomized BST | Alternative to AVL | O(log n) expected |
| 4 | **Pairing Heap** | Self-adjusting | Best bid/ask benchmark | O(1) insert, O(log n) delete |
| 5 | **Segment Tree** | Array-based | Range volume queries | O(log P) update/query |
| 6 | **Trie** | Prefix tree | Trade log by symbol | O(L) insert/search |
| 7 | **Persistent BST** | Path-copying | Versioned order book | O(log n) + O(1) rollback |
| 8 | **Hash Map** (std) | Hash table | O(1) order lookup | O(1) expected |
| 9 | **Linked List** | Intrusive DLL | FIFO at each price | O(1) all ops |

### Syllabus Coverage

| Topic | Implementation | File |
|-------|---------------|------|
| AVL / Red-Black Tree | AVL Tree with rotations | `avl_tree.h` |
| Fibonacci / Binomial Heap | Pairing Heap (simpler, same amortized) | `pairing_heap.h` |
| Tries / String indexing | Trie for trade log | `trie.h` |
| Skip List | Randomized skip list | `skip_list.h` |
| Treap | Randomized BST | `treap.h` |
| Segment Tree | Range volume queries | `segment_tree.h` |
| Persistent Data Structure | Path-copying BST | `persistent_order_book.h` |
| Cache-aware design | Contiguous arrays, hash maps | `order_book.h` |

## ✅ Test Results

```
  21 passed, 0 failed

  -- AVL Tree --        5 PASS
  -- Skip List --       3 PASS
  -- Treap --           2 PASS
  -- Pairing Heap --    2 PASS
  -- PriceLevel --      1 PASS
  -- Matching Engine -- 4 PASS
  -- Segment Tree --    1 PASS
  -- Trie --            1 PASS
  -- Persistent BST --  1 PASS
  -- StdMapWrapper --   1 PASS
```

## 📚 Documentation

- **[ARCHITECTURE.md](ARCHITECTURE.md)** — System design, component interactions, template strategy
- **[COMPLEXITY.md](COMPLEXITY.md)** — Time/space analysis for every data structure
- **[VIVA_GUIDE.md](VIVA_GUIDE.md)** — 30+ expected viva questions with detailed answers

## 👨‍💻 Author

Advanced Data Structures — Final Year Project
