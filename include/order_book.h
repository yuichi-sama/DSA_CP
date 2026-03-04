/*******************************************************************************
 * order_book.h – Two-sided order book (buy & sell)
 *
 * Template-parameterized on the sorted-container type so the same order
 * book logic works with StdMapWrapper (MVP), AVLTree, SkipList, or Treap.
 *
 * Architecture per side:
 *   ┌─────────────────────────────────────────────────┐
 *   │  Sorted Tree  (Key=price → Value=PriceLevel*)   │
 *   │  ── O(log n) insert/erase/min/max               │
 *   ├─────────────────────────────────────────────────┤
 *   │  HashMap  (order_id → OrderLocation)            │
 *   │  ── O(1) lookup for cancel / modify             │
 *   ├─────────────────────────────────────────────────┤
 *   │  PriceLevel  (doubly linked list – FIFO)        │
 *   │  ── O(1) enqueue / dequeue / remove              │
 *   └─────────────────────────────────────────────────┘
 *
 * Complexity:
 *   addOrder    – O(log n)   (tree insert if new price level)
 *   cancelOrder – O(log n)   (hash lookup O(1) + tree erase if level empty)
 *   getBestBid  – O(log n)   (tree max)
 *   getBestAsk  – O(log n)   (tree min)
 ******************************************************************************/
#pragma once

#include "order.h"
#include "price_level.h"

#include <utility>
#include <unordered_map>
#include <vector>
#include <functional>

// ── Location record stored in the hash map ───────────────────────────────────
struct OrderLocation {
    int    price;
    Order* order;
};

template <typename TreeType>
class OrderBook {
public:
    // Buy  tree: key = price, value = PriceLevel*   (best bid = max key)
    // Sell tree: key = price, value = PriceLevel*   (best ask = min key)
    TreeType buy_levels_;
    TreeType sell_levels_;

    // O(1) order lookup by ID  →  { price, Order* }
    std::unordered_map<uint64_t, OrderLocation> order_map_;

    // Owned PriceLevels (for cleanup)
    std::vector<PriceLevel*> owned_levels_;

    // ── Add an order to the book (no matching – that's MatchingEngine) ───────
    void addOrder(Order* order) {
        TreeType& tree = order->isBuy() ? buy_levels_ : sell_levels_;
        PriceLevel* level = tree.find(order->price);

        if (!level) {
            level = new PriceLevel(order->price);
            owned_levels_.push_back(level);
            tree.insert(order->price, level);
        }

        level->addOrder(order);
        order_map_[order->order_id] = {order->price, order};
    }

    // ── Cancel / remove an order by ID ───────────────────────────────────────
    bool cancelOrder(uint64_t order_id) {
        auto it = order_map_.find(order_id);
        if (it == order_map_.end()) return false;

        Order*     order = it->second.order;
        int        price = it->second.price;
        TreeType&  tree  = order->isBuy() ? buy_levels_ : sell_levels_;
        PriceLevel* level = tree.find(price);

        if (level) {
            level->removeOrder(order);
            if (level->empty())
                tree.erase(price);
        }

        order->status = OrderStatus::CANCELLED;
        order_map_.erase(it);
        return true;
    }

    // ── Remove a specific order (used by MatchingEngine during fills) ────────
    void removeFilledOrder(Order* order) {
        auto it = order_map_.find(order->order_id);
        if (it == order_map_.end()) return;

        int        price = it->second.price;
        TreeType&  tree  = order->isBuy() ? buy_levels_ : sell_levels_;
        PriceLevel* level = tree.find(price);

        if (level) {
            level->removeOrder(order);
            if (level->empty())
                tree.erase(price);
        }
        order_map_.erase(it);
    }

    // ── Best bid / ask ───────────────────────────────────────────────────────
    std::pair<bool, int> getBestBid() const { return buy_levels_.getMaxKey();  }
    std::pair<bool, int> getBestAsk() const { return sell_levels_.getMinKey(); }

    PriceLevel* getBestBidLevel() const { return buy_levels_.getMaxValue();  }
    PriceLevel* getBestAskLevel() const { return sell_levels_.getMinValue(); }

    // ── Spread ───────────────────────────────────────────────────────────────
    std::pair<bool, int> getSpread() const {
        auto bid = getBestBid();
        auto ask = getBestAsk();
        if (bid.first && ask.first) return std::make_pair(true, ask.second - bid.second);
        return std::make_pair(false, 0);
    }

    // ── Queries ──────────────────────────────────────────────────────────────
    bool   hasBids()       const { return !buy_levels_.empty();  }
    bool   hasAsks()       const { return !sell_levels_.empty(); }
    size_t buyLevelCount() const { return buy_levels_.size();    }
    size_t sellLevelCount()const { return sell_levels_.size();   }
    size_t totalOrders()   const { return order_map_.size();     }

    // ── Traversal (for display) ──────────────────────────────────────────────
    void forEachBuyLevel(std::function<void(int, PriceLevel*)> fn) const {
        buy_levels_.forEachReverse(fn);   // descending (best bid first)
    }

    void forEachSellLevel(std::function<void(int, PriceLevel*)> fn) const {
        sell_levels_.forEach(fn);          // ascending (best ask first)
    }

    // ── Cleanup ──────────────────────────────────────────────────────────────
    ~OrderBook() {
        for (auto* lv : owned_levels_) delete lv;
    }

    OrderBook() = default;
    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;
    OrderBook(OrderBook&&) = default;
    OrderBook& operator=(OrderBook&&) = default;
};
