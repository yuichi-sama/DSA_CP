# Architecture & Class Diagram

## System Architecture

```
                    ┌──────────────────────┐
                    │      main.cpp        │
                    │   (Menu Interface)   │
                    └──────────┬───────────┘
                               │
           ┌───────────────────┼───────────────────┐
           │                   │                   │
    ┌──────▼──────┐    ┌──────▼──────┐    ┌───────▼───────┐
    │  Matching   │    │  Analytics  │    │  Simulation   │
    │  Engine<T>  │    │  Module     │    │  & Benchmark  │
    └──────┬──────┘    └──────┬──────┘    └───────────────┘
           │                  │
    ┌──────▼──────┐    ┌──────▼──────┐
    │ OrderBook<T>│    │ SegmentTree │
    └──────┬──────┘    └─────────────┘
           │
     ┌─────┼─────┐
     │     │     │
  ┌──▼──┐ ┌▼──┐ ┌▼────────┐
  │Tree │ │Map│ │PriceLevel│
  │Type │ │   │ │(DLL)     │
  └─────┘ └───┘ └──────────┘
```

## Class Hierarchy

### Core Types (`order.h`)
- `OrderType` – enum {BUY, SELL}
- `OrderStatus` – enum {ACTIVE, PARTIALLY_FILLED, FILLED, CANCELLED}
- `Order` – struct with id, type, price, qty, timestamp, symbol, intrusive list pointers
- `Trade` – struct recording executed match details

### Sorted Containers (interchangeable via template parameter)
All implement the same interface: `insert`, `erase`, `find`, `getMinKey`, `getMaxKey`, `forEach`

| Class | File | Description |
|-------|------|-------------|
| `StdMapWrapper<K,V>` | `std_wrappers.h` | Thin wrapper around `std::map` (MVP) |
| `AVLTree<K,V>` | `avl_tree.h` | Manual AVL with rotations |
| `SkipList<K,V>` | `skip_list.h` | Randomized multi-level linked list |
| `Treap<K,V>` | `treap.h` | BST on keys, max-heap on random priorities |

### Priority Queue
| Class | File | Description |
|-------|------|-------------|
| `PairingHeap<T,Cmp>` | `pairing_heap.h` | Self-adjusting heap with O(1) insert |

### Order Book Layer
| Class | File | Description |
|-------|------|-------------|
| `PriceLevel` | `price_level.h` | FIFO doubly-linked list of orders at one price |
| `OrderBook<TreeType>` | `order_book.h` | Combines TreeType + HashMap + PriceLevels |
| `MatchingEngine<TreeType>` | `matching_engine.h` | Price-time matching with partial fills |

### Advanced Structures
| Class | File | Description |
|-------|------|-------------|
| `SegmentTree` | `segment_tree.h` | Range sum queries over price axis |
| `Trie` | `trie.h` | Symbol-indexed trade history |
| `PersistentOrderBook` | `persistent_order_book.h` | Path-copying versioned BST |

### Application Modules
| Class | File | Description |
|-------|------|-------------|
| `Analytics<TreeType>` | `analytics.h` | VWAP, spread, order flow, volume queries |
| `Simulation<TreeType>` | `simulation.h` | Random order generation + latency measurement |
| `Benchmark` | `benchmark.h` | Comparative performance testing |

## Data Flow

```
User submits BUY order (price=100, qty=50)
  │
  ▼
MatchingEngine::submitOrder()
  │
  ├─► Check SELL side: getBestAsk()
  │     └─► TreeType::getMinKey()  → O(log n)
  │
  ├─► If match found (ask ≤ buy price):
  │     ├─► Fill against PriceLevel::front()  → O(1)
  │     ├─► Reduce quantities
  │     ├─► If resting order fully filled → remove from book → O(log n)
  │     ├─► Generate Trade record
  │     └─► Continue matching if qty remains
  │
  └─► If qty remains after matching:
        ├─► book.addOrder()  → O(log n)
        │     ├─► TreeType::insert(price, PriceLevel*)
        │     ├─► PriceLevel::addOrder(order)  → O(1)
        │     └─► HashMap::insert(id, location)  → O(1)
        └─► Return generated trades
```

## GUI Component Hierarchy

```
┌─ Main Window (Full screen, dark theme) ──────────────────┐
│                                                           │
│  ┌─ Left ─────┐  ┌─ Center ──────┐  ┌─ Right ─────────┐ │
│  │ Order Book  │  │ Order Entry   │  │ Analytics       │ │
│  │ ┌─ Asks ──┐ │  │ [Type ▾]     │  │ Spread: 5       │ │
│  │ │ RED     │ │  │ [Price    ]  │  │ VWAP: 100.5     │ │
│  │ └────────┘ │  │ [Quantity ]  │  │ Volume: 10000   │ │
│  │ ─ Spread ─ │  │ [Symbol   ]  │  ├─────────────────┤ │
│  │ ┌─ Bids ──┐ │  │ [SUBMIT ██] │  │ Benchmark       │ │
│  │ │ GREEN   │ │  ├─────────────┤  │ [Run ██████]    │ │
│  │ └────────┘ │  │ Trade Feed   │  │ Bar charts      │ │
│  │            │  │ (scrollable) │  ├─────────────────┤ │
│  │            │  │              │  │ Version History  │ │
│  │            │  │              │  │ [Rollback ▾]    │ │
│  └────────────┘  └──────────────┘  └─────────────────┘ │
└───────────────────────────────────────────────────────────┘
```

## Web Frontend Architecture (`frontend/`)

The web dashboard is a standalone HTML/CSS/JS application that ports the C++ matching engine logic to JavaScript.

### Component Structure

| File | Responsibility |
|------|---------------|
| `index.html` | Layout with 3 tab views (Trading Floor, Benchmark, Version History) |
| `styles.css` | Dark theme, glassmorphism, holographic grid, neon color system |
| `engine.js` | Core engine: `MatchingEngine`, `PersistentOrderBook`, `BenchmarkRunner` |
| `app.js` | UI controller: DOM updates, canvas charts, event handlers, toast system |

### JavaScript Engine Classes

```
MatchingEngine
  ├── buyLevels (Map<price, PriceLevel>)       ← Bids
  ├── sellLevels (Map<price, PriceLevel>)      ← Asks
  ├── orderMap (Map<orderId, metadata>)        ← O(1) lookup
  ├── submitOrder(type, price, qty, symbol)     ← Match + Rest
  ├── cancelOrder(orderId)                      ← Remove from book
  ├── bestBid() / bestAsk() / spread()          ← Analytics
  └── rangeVolume(lo, hi)                       ← Segment-tree-like

PersistentOrderBook
  ├── versions[] (array of BST roots)
  ├── insert(price, volume) → new version
  ├── erase(price) → new version
  ├── rollback(version) → new version
  └── getSnapshot(version) → sorted array

BenchmarkRunner
  ├── runTreeBenchmark(ops)                     ← AVL vs SkipList vs Treap
  └── runHeapBenchmark(ops)                     ← Binary vs Pairing Heap
```

### Design Choices
- **No external dependencies** — pure vanilla HTML/CSS/JS, no React/Vue/npm
- **Canvas-based charts** — price history line chart, volume bars, benchmark bars
- **Glassmorphism UI** — `backdrop-filter: blur()` with neon glow borders
- **Responsive layout** — CSS Grid with media queries for smaller screens
- **Toast notifications** — success/error/info feedback on every action
