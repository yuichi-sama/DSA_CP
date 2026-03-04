/*******************************************************************************
 * order.h – Core Order and Trade types
 *
 * Defines the fundamental types used throughout the matching engine:
 *   - OrderType   – BUY or SELL
 *   - OrderStatus – lifecycle state of an order
 *   - Order       – a single limit order (also acts as linked-list node)
 *   - Trade       – a record of an executed match
 *
 * Compatible with C++14 (GCC 6.3+).
 ******************************************************************************/
#pragma once

#include <cstdint>
#include <string>
#include <chrono>

// ─── Enumerations ────────────────────────────────────────────────────────────

enum class OrderType  { BUY, SELL };
enum class OrderStatus { ACTIVE, PARTIALLY_FILLED, FILLED, CANCELLED };

// ─── Order ───────────────────────────────────────────────────────────────────

struct Order {
    uint64_t    order_id;
    OrderType   type;
    int         price;          // price in cents (integer arithmetic)
    int         quantity;       // remaining quantity
    int         original_qty;   // quantity at submission time
    uint64_t    timestamp;      // nanosecond epoch for price-time priority
    std::string symbol;
    OrderStatus status;

    // Intrusive doubly-linked-list pointers (used by PriceLevel FIFO queue)
    Order* prev;
    Order* next;

    Order()
        : order_id(0), type(OrderType::BUY), price(0), quantity(0),
          original_qty(0), timestamp(0), status(OrderStatus::ACTIVE),
          prev(nullptr), next(nullptr) {}

    Order(uint64_t id, OrderType t, int p, int q, const std::string& sym)
        : order_id(id), type(t), price(p), quantity(q), original_qty(q),
          symbol(sym), status(OrderStatus::ACTIVE), prev(nullptr), next(nullptr)
    {
        timestamp = static_cast<uint64_t>(
            std::chrono::high_resolution_clock::now()
                .time_since_epoch().count());
    }

    bool isBuy()  const { return type == OrderType::BUY;  }
    bool isSell() const { return type == OrderType::SELL; }
};

// ─── Trade ───────────────────────────────────────────────────────────────────

struct Trade {
    uint64_t    trade_id;
    uint64_t    buy_order_id;
    uint64_t    sell_order_id;
    int         price;
    int         quantity;
    uint64_t    timestamp;
    std::string symbol;

    Trade() : trade_id(0), buy_order_id(0), sell_order_id(0),
              price(0), quantity(0), timestamp(0) {}
};

// ─── Global ID generators (simple counters) ──────────────────────────────────

static uint64_t g_next_order_id_counter = 1;
static uint64_t g_next_trade_id_counter = 1;

inline uint64_t generateOrderId() { return g_next_order_id_counter++; }
inline uint64_t generateTradeId() { return g_next_trade_id_counter++; }
