/*******************************************************************************
 * test_all.cpp – Unit tests for all data structures and modules
 * Compatible with C++14 (GCC 6.3+).
 ******************************************************************************/

#include "avl_tree.h"
#include "skip_list.h"
#include "treap.h"
#include "pairing_heap.h"
#include "std_wrappers.h"
#include "order.h"
#include "price_level.h"
#include "order_book.h"
#include "matching_engine.h"
#include "segment_tree.h"
#include "trie.h"
#include "persistent_order_book.h"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <stdexcept>

static int pass_count = 0;
static int fail_count = 0;

#define TEST(name) static void name()
#define RUN(name) runTest(#name, name)

static void runTest(const char* nm, void(*fn)()) {
    try {
        fn();
        std::cout << "  \033[32mPASS\033[0m  " << nm << "\n";
        ++pass_count;
    } catch (const std::exception& e) {
        std::cout << "  \033[31mFAIL\033[0m  " << nm << " -- " << e.what() << "\n";
        ++fail_count;
    } catch (...) {
        std::cout << "  \033[31mFAIL\033[0m  " << nm << " -- unknown exception\n";
        ++fail_count;
    }
}

#define ASSERT_EQ(a, b) do { if ((a) != (b)) { \
    throw std::runtime_error("ASSERT_EQ failed: " + std::to_string(a) + " != " + std::to_string(b)); } } while(0)

#define ASSERT_TRUE(x) do { if (!(x)) { \
    throw std::runtime_error("ASSERT_TRUE failed"); } } while(0)

// ── AVL Tree ─────────────────────────────────────────────────────────────────
TEST(avl_insert_find) {
    AVLTree<int, int> tree;
    tree.insert(5, 50); tree.insert(3, 30); tree.insert(7, 70);
    tree.insert(1, 10); tree.insert(9, 90);
    ASSERT_EQ(tree.find(5), 50);
    ASSERT_EQ(tree.find(3), 30);
    ASSERT_EQ(tree.find(9), 90);
    ASSERT_EQ(tree.find(99), 0);
    ASSERT_EQ(tree.size(), (size_t)5);
}

TEST(avl_erase) {
    AVLTree<int, int> tree;
    for (int i = 1; i <= 10; ++i) tree.insert(i, i * 10);
    ASSERT_TRUE(tree.erase(5));
    ASSERT_EQ(tree.find(5), 0);
    ASSERT_EQ(tree.size(), (size_t)9);
    ASSERT_TRUE(!tree.erase(99));
}

TEST(avl_min_max) {
    AVLTree<int, int> tree;
    tree.insert(10, 1); tree.insert(5, 2); tree.insert(15, 3);
    ASSERT_EQ(tree.getMinKey().second, 5);
    ASSERT_EQ(tree.getMaxKey().second, 15);
    ASSERT_TRUE(tree.getMinKey().first);
    ASSERT_TRUE(tree.getMaxKey().first);
}

TEST(avl_update) {
    AVLTree<int, int> tree;
    tree.insert(5, 100); tree.insert(5, 200);
    ASSERT_EQ(tree.find(5), 200);
    ASSERT_EQ(tree.size(), (size_t)1);
}

TEST(avl_large) {
    AVLTree<int, int> tree;
    for (int i = 0; i < 10000; ++i) tree.insert(i, i);
    ASSERT_EQ(tree.size(), (size_t)10000);
    ASSERT_EQ(tree.find(5000), 5000);
    for (int i = 0; i < 5000; ++i) tree.erase(i);
    ASSERT_EQ(tree.size(), (size_t)5000);
    ASSERT_EQ(tree.getMinKey().second, 5000);
}

// ── Skip List ────────────────────────────────────────────────────────────────
TEST(skiplist_basic) {
    SkipList<int, int> sl;
    sl.insert(5, 50); sl.insert(3, 30); sl.insert(7, 70);
    ASSERT_EQ(sl.find(5), 50);
    ASSERT_EQ(sl.find(3), 30);
    ASSERT_EQ(sl.size(), (size_t)3);
    ASSERT_TRUE(sl.erase(3));
    ASSERT_EQ(sl.find(3), 0);
    ASSERT_EQ(sl.size(), (size_t)2);
}

TEST(skiplist_min_max) {
    SkipList<int, int> sl;
    sl.insert(10, 1); sl.insert(5, 2); sl.insert(20, 3);
    ASSERT_EQ(sl.getMinKey().second, 5);
    ASSERT_EQ(sl.getMaxKey().second, 20);
}

TEST(skiplist_large) {
    SkipList<int, int> sl;
    for (int i = 0; i < 10000; ++i) sl.insert(i, i);
    ASSERT_EQ(sl.size(), (size_t)10000);
    ASSERT_EQ(sl.find(9999), 9999);
}

// ── Treap ────────────────────────────────────────────────────────────────────
TEST(treap_basic) {
    Treap<int, int> tr;
    tr.insert(5, 50); tr.insert(3, 30); tr.insert(7, 70);
    ASSERT_EQ(tr.find(5), 50);
    ASSERT_TRUE(tr.erase(5));
    ASSERT_EQ(tr.find(5), 0);
    ASSERT_EQ(tr.size(), (size_t)2);
}

TEST(treap_large) {
    Treap<int, int> tr;
    for (int i = 0; i < 10000; ++i) tr.insert(i, i);
    ASSERT_EQ(tr.size(), (size_t)10000);
    ASSERT_EQ(tr.getMinKey().second, 0);
    ASSERT_EQ(tr.getMaxKey().second, 9999);
}

// ── Pairing Heap ─────────────────────────────────────────────────────────────
TEST(pairing_heap_max) {
    PairingHeap<int> ph;
    ph.push(10); ph.push(30); ph.push(20); ph.push(50); ph.push(5);
    ASSERT_EQ(ph.top(), 50);
    ph.pop();
    ASSERT_EQ(ph.top(), 30);
    ASSERT_EQ(ph.size(), (size_t)4);
}

TEST(pairing_heap_min) {
    PairingHeap<int, std::greater<int>> ph;
    ph.push(10); ph.push(30); ph.push(20); ph.push(5); ph.push(50);
    ASSERT_EQ(ph.top(), 5);
    ph.pop();
    ASSERT_EQ(ph.top(), 10);
}

// ── PriceLevel ───────────────────────────────────────────────────────────────
TEST(price_level_fifo) {
    PriceLevel pl(100);
    Order o1(1, OrderType::BUY, 100, 10, "TEST");
    Order o2(2, OrderType::BUY, 100, 20, "TEST");

    pl.addOrder(&o1); pl.addOrder(&o2);
    ASSERT_EQ(pl.front()->order_id, (uint64_t)1);
    ASSERT_EQ(pl.totalQuantity(), 30);
    ASSERT_EQ(pl.orderCount(), 2);

    pl.removeOrder(&o1);
    ASSERT_EQ(pl.front()->order_id, (uint64_t)2);
    ASSERT_EQ(pl.totalQuantity(), 20);
}

// ── Matching Engine ──────────────────────────────────────────────────────────
TEST(matching_basic) {
    MatchingEngine<StdMapWrapper<int, PriceLevel*>> engine;
    engine.submitOrder(1, OrderType::SELL, 100, 50, "AAPL");
    engine.submitOrder(2, OrderType::SELL, 101, 30, "AAPL");
    ASSERT_EQ(engine.getBestAsk().second, 100);

    auto trades = engine.submitOrder(3, OrderType::BUY, 100, 20, "AAPL");
    ASSERT_EQ(trades.size(), (size_t)1);
    ASSERT_EQ(trades[0].quantity, 20);
    ASSERT_EQ(trades[0].price, 100);
}

TEST(matching_partial_fill) {
    MatchingEngine<AVLTree<int, PriceLevel*>> engine;
    engine.submitOrder(1, OrderType::SELL, 100, 10, "X");
    auto trades = engine.submitOrder(2, OrderType::BUY, 100, 25, "X");
    ASSERT_EQ(trades.size(), (size_t)1);
    ASSERT_EQ(trades[0].quantity, 10);
    ASSERT_TRUE(engine.getBestBid().first);
    ASSERT_EQ(engine.getBestBid().second, 100);
}

TEST(matching_multi_level) {
    MatchingEngine<AVLTree<int, PriceLevel*>> engine;
    engine.submitOrder(1, OrderType::SELL, 100, 10, "X");
    engine.submitOrder(2, OrderType::SELL, 101, 10, "X");
    auto trades = engine.submitOrder(3, OrderType::BUY, 105, 15, "X");
    ASSERT_EQ(trades.size(), (size_t)2);
    ASSERT_EQ(trades[0].price, 100);
    ASSERT_EQ(trades[1].price, 101);
}

TEST(matching_cancel) {
    MatchingEngine<AVLTree<int, PriceLevel*>> engine;
    engine.submitOrder(1, OrderType::BUY, 100, 50, "X");
    ASSERT_TRUE(engine.cancelOrder(1));
    ASSERT_TRUE(!engine.getBestBid().first);
}

// ── Segment Tree ─────────────────────────────────────────────────────────────
TEST(segtree_basic) {
    SegmentTree st(1000);
    st.update(100, 50); st.update(200, 30); st.update(300, 20);
    ASSERT_EQ(st.query(100, 300), 100LL);
    ASSERT_EQ(st.query(100, 100), 50LL);
    ASSERT_EQ(st.query(150, 250), 30LL);
    st.update(200, -30);
    ASSERT_EQ(st.query(100, 300), 70LL);
}

// ── Trie ─────────────────────────────────────────────────────────────────────
TEST(trie_basic) {
    Trie trie;
    Trade t1; t1.trade_id = 1; t1.symbol = "AAPL";
    Trade t2; t2.trade_id = 2; t2.symbol = "AMZN";
    Trade t3; t3.trade_id = 3; t3.symbol = "AAPL";

    trie.insertTrade("AAPL", t1);
    trie.insertTrade("AMZN", t2);
    trie.insertTrade("AAPL", t3);

    auto* res = trie.findTrades("AAPL");
    ASSERT_TRUE(res != nullptr);
    ASSERT_EQ(res->size(), (size_t)2);

    auto prefix = trie.searchByPrefix("A");
    ASSERT_EQ(prefix.size(), (size_t)2);
}

// ── Persistent Order Book ────────────────────────────────────────────────────
TEST(persistent_basic) {
    PersistentOrderBook pob;
    pob.insert(100, 500);
    pob.insert(200, 300);
    pob.erase(100);

    ASSERT_EQ(pob.query(100, 1).second, 500);
    ASSERT_EQ(pob.query(200, 2).second, 300);
    ASSERT_TRUE(!pob.query(100, 3).first);
    ASSERT_EQ(pob.query(200, 3).second, 300);

    size_t v4 = pob.rollback(1);
    ASSERT_EQ(pob.query(100, v4).second, 500);
    ASSERT_TRUE(!pob.query(200, v4).first);
}

// ── StdMapWrapper ────────────────────────────────────────────────────────────
TEST(stdmap_wrapper) {
    StdMapWrapper<int, int> m;
    m.insert(5, 50); m.insert(3, 30); m.insert(7, 70);
    ASSERT_EQ(m.find(5), 50);
    ASSERT_EQ(m.getMinKey().second, 3);
    ASSERT_EQ(m.getMaxKey().second, 7);
    ASSERT_TRUE(m.erase(3));
    ASSERT_EQ(m.size(), (size_t)2);
}

// ── Main ─────────────────────────────────────────────────────────────────────
int main() {
    std::cout << "\n  ===========================================\n";
    std::cout << "  Running all unit tests...\n";
    std::cout << "  ===========================================\n\n";

    std::cout << "  -- AVL Tree --\n";
    RUN(avl_insert_find); RUN(avl_erase); RUN(avl_min_max);
    RUN(avl_update); RUN(avl_large);

    std::cout << "\n  -- Skip List --\n";
    RUN(skiplist_basic); RUN(skiplist_min_max); RUN(skiplist_large);

    std::cout << "\n  -- Treap --\n";
    RUN(treap_basic); RUN(treap_large);

    std::cout << "\n  -- Pairing Heap --\n";
    RUN(pairing_heap_max); RUN(pairing_heap_min);

    std::cout << "\n  -- PriceLevel --\n";
    RUN(price_level_fifo);

    std::cout << "\n  -- Matching Engine --\n";
    RUN(matching_basic); RUN(matching_partial_fill);
    RUN(matching_multi_level); RUN(matching_cancel);

    std::cout << "\n  -- Segment Tree --\n";
    RUN(segtree_basic);

    std::cout << "\n  -- Trie --\n";
    RUN(trie_basic);

    std::cout << "\n  -- Persistent Order Book --\n";
    RUN(persistent_basic);

    std::cout << "\n  -- StdMapWrapper --\n";
    RUN(stdmap_wrapper);

    std::cout << "\n  ===========================================\n";
    std::cout << "  Results: " << pass_count << " passed, " << fail_count << " failed\n";
    std::cout << "  ===========================================\n\n";

    return fail_count > 0 ? 1 : 0;
}
