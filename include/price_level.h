/*******************************************************************************
 * price_level.h – FIFO queue of orders at a single price
 *
 * Each price level maintains a doubly-linked list of Order pointers in
 * arrival order (time priority).  This enables:
 *   • O(1) enqueue / dequeue
 *   • O(1) removal of any order given its pointer (via intrusive list)
 *   • O(1) access to total resting quantity at this price
 *
 * Complexity:
 *   addOrder    – O(1)
 *   removeOrder – O(1)
 *   front       – O(1)
 ******************************************************************************/
#pragma once

#include "order.h"

class PriceLevel {
public:
    explicit PriceLevel(int price) : price_(price) {}

    // ── Accessors ────────────────────────────────────────────────────────────
    int  getPrice()       const { return price_;          }
    int  totalQuantity()  const { return total_quantity_;  }
    int  orderCount()     const { return order_count_;     }
    bool empty()          const { return head_ == nullptr; }

    // ── Front of the FIFO queue (earliest order) ─────────────────────────────
    Order* front() const { return head_; }

    // ── Add order to tail (FIFO enqueue) ─────────────────────────────────────
    void addOrder(Order* order) {
        order->prev = tail_;
        order->next = nullptr;
        if (tail_) tail_->next = order;
        else       head_       = order;
        tail_ = order;
        total_quantity_ += order->quantity;
        ++order_count_;
    }

    // ── Remove a specific order (O(1) with intrusive pointers) ───────────────
    void removeOrder(Order* order) {
        if (order->prev) order->prev->next = order->next;
        else             head_             = order->next;

        if (order->next) order->next->prev = order->prev;
        else             tail_             = order->prev;

        total_quantity_ -= order->quantity;
        --order_count_;
        order->prev = order->next = nullptr;
    }

    // ── Update aggregate quantity (e.g. after partial fill) ──────────────────
    void adjustQuantity(int delta) { total_quantity_ += delta; }

private:
    int    price_          = 0;
    Order* head_           = nullptr;
    Order* tail_           = nullptr;
    int    total_quantity_  = 0;
    int    order_count_     = 0;
};
