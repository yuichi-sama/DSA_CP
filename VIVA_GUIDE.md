# Viva Guide – Anticipated Questions & Answers

## 1. Project Overview

**Q: What is this project about?**
A: It is a real-time stock market order book matching engine that uses multiple advanced data structures to manage, match, and cancel limit orders with price-time priority. It demonstrates practical application of deterministic trees (AVL), randomized structures (Skip List, Treap), heaps (Pairing Heap), range query structures (Segment Tree), indexing (Trie), and persistence (path-copying BST).

**Q: Why did you choose a stock market order book?**
A: Order books are a natural fit because they require sorted containers (price levels), priority queues (best bid/ask), fast lookup (cancel by ID), range queries (volume analytics), and high throughput — exercising every data structure from the syllabus in one coherent system.

---

## 2. Data Structure Choices

**Q: Why AVL Tree instead of Red-Black Tree?**
A: AVL trees are more strictly balanced (height difference ≤ 1 vs ≤ 2× for RBT). For order books, where frequent searches/min/max operations dominate over insertions, AVL's tighter balance gives slightly better lookup. Both are O(log n), but we chose AVL for its clearer educational value.

**Q: What is a Skip List and why include it?**
A: A skip list is a probabilistic data structure using multiple layers of linked lists. Each higher layer "skips" over more elements. It provides O(log n) expected time for insert/search/delete with simpler code than balanced trees. We include it to compare a randomized structure against the deterministic AVL.

**Q: What is a Treap?**
A: A treap combines a BST (ordered by keys) with a heap (ordered by random priorities). Each node gets a random priority at insertion, and rotations maintain the heap property. This produces a random BST shape, giving O(log n) expected time for all operations.

**Q: Why Pairing Heap instead of Fibonacci Heap?**
A: Pairing Heap achieves the same amortized complexities as Fibonacci Heap (O(1) insert, O(log n) delete-min) with dramatically simpler code. Fibonacci Heap's theoretical O(1) decrease-key advantage rarely materializes in practice due to high constant factors.

**Q: How does the Segment Tree fit in?**
A: The segment tree maintains aggregate volume across all price points. It enables range queries like "what is the total volume between price 100 and 200?" in O(log P) time, which is essential for market analytics.

**Q: What is the Persistent Order Book?**
A: It uses path-copying persistence: every mutation (insert/delete) creates a new root by copying only the O(log n) nodes on the path from root to the modified node, sharing all unchanged subtrees with previous versions. This allows O(1) rollback to any historical state.

**Q: Why use a Trie for trade history?**
A: Tries enable prefix search — useful for finding all trades for symbols starting with "AA" (→ AAPL, AAL). Standard hash maps don't support prefix queries. The trie provides O(L) exact lookup where L = symbol length.

---

## 3. Matching Engine Design

**Q: How does price-time priority work?**
A: Orders match at the best available price first (price priority). Among orders at the same price, the earliest order fills first (time priority). This is implemented by keeping a sorted tree of price levels, where each level is a FIFO queue.

**Q: How are partial fills handled?**
A: When an incoming order's quantity exceeds the resting order at the front of a price level, the resting order is fully filled and removed, and the incoming order continues to match against the next resting order. If the price level is exhausted, matching moves to the next price level.

**Q: How is O(log n) cancellation achieved?**
A: A hash map stores `order_id → (price, Order*)`. Given an order ID:
1. O(1) hash lookup → get the price and order pointer
2. O(1) intrusive linked list removal from the PriceLevel
3. O(log n) tree erase only if the price level becomes empty

---

## 4. Performance & Benchmarking

**Q: How do you compare the data structures?**
A: We run identical workloads (100K random orders with 60% inserts, 20% cancels, 20% aggressive orders) on four order book variants: std::map, AVL, Skip List, and Treap. We measure wall-clock time, throughput (ops/sec), average/P50/P99/max latency.

**Q: Which structure performs best?**
A: Results vary by system, but typically std::map (red-black tree in most STL implementations) and AVL are comparable, with Skip List and Treap having slightly higher variance. The key insight is that all O(log n) structures are viable for 100K orders.

**Q: How does the Pairing Heap compare to std::priority_queue?**
A: We benchmark push/pop of 500K integers. std::priority_queue (binary heap, array-backed) typically has better cache locality, while Pairing Heap has better amortized merge and insert. For pure push/pop workloads, binary heap usually wins.

---

## 5. Technical Details

**Q: Why is everything header-only?**
A: Most code is templated (the OrderBook and MatchingEngine are parameterized on the tree type). C++ templates must be in headers. Making everything header-only simplifies compilation to a single `g++` command.

**Q: How do you handle memory management?**
A: Orders are allocated with `new` and owned by the MatchingEngine (freed in its destructor). PriceLevels are owned by the OrderBook. Data structure nodes are freed in each structure's destructor. No smart pointers are used to keep the implementation instructional.

**Q: What is the role of the intrusive linked list?**
A: Each Order has `prev` and `next` pointers embedded directly in the struct. This eliminates separate list node allocations and allows O(1) removal given a pointer to the order — critical for fast cancellation.

**Q: How does the template parameter work?**
A: `OrderBook<TreeType>` can be instantiated with any type that provides `insert`, `erase`, `find`, `getMinKey`, `getMaxKey`, `forEach`. This allows swapping AVL/SkipList/Treap without changing any order book logic.

---

## 6. Advanced Concepts

**Q: What is path-copying persistence?**
A: When modifying a node in a BST, we create a new copy of that node and all its ancestors up to the root, while reusing the unchanged subtrees. The old root still points to the old version. We store all roots in a version array.

**Q: What is the space overhead of persistence?**
A: Each mutation creates O(log n) new nodes (one per level of the tree). After m mutations on a tree of size n, total space is O(n + m·log n). Unchanged subtrees are shared, so it's much less than m·O(n).

**Q: What makes the Segment Tree efficient for range queries?**
A: The segment tree divides the price range into a balanced binary tree of intervals. Each node stores the sum for its interval. A range query [l, r] decomposes into at most O(log P) nodes whose intervals are fully contained, giving O(log P) time.

---

## 7. Web Frontend

**Q: Why did you build a web frontend instead of using the terminal?**
A: A web dashboard provides a much better visualization of the order book, trade feed, and analytics. The Bloomberg-terminal-style interface makes it easy to see bid/ask levels, spread, VWAP, and volume distribution at a glance. It also demonstrates real-world application — how actual trading platforms present data.

**Q: How does the web frontend relate to the C++ backend?**
A: The JavaScript `engine.js` is a faithful port of the C++ matching engine logic. It implements the same price-time priority matching, FIFO price levels, partial fills, and persistent order book with path-copying — but in JavaScript so it can run directly in the browser without a server. The C++ backend is the high-performance reference implementation; the web frontend is the interactive demonstration.

**Q: How are charts rendered without a library?**
A: We use HTML5 Canvas API directly. The price history chart draws lines and gradient fills. The volume chart draws rounded rectangles with color gradients. The benchmark bar charts draw bars with glow effects. This avoids depending on Chart.js or D3 — keeping the project self-contained.

**Q: What is glassmorphism and why use it?**
A: Glassmorphism is a UI design trend where panels look like frosted glass — using `backdrop-filter: blur()` with transparent backgrounds and subtle borders. Combined with the dark theme and neon accent colors (green for bids, red for asks, cyan for analytics), it creates a premium fintech aesthetic matching modern trading platforms.

**Q: How does the persistent order book demo work in the browser?**
A: The `PersistentOrderBook` class in `engine.js` uses path-copying (same as C++ version). Each insert/erase clones only the O(log n) nodes from root to the modified node. All versions are stored in an array. The UI provides a slider to navigate between versions and a rollback button that creates a new version pointing to a past snapshot.

