/*******************************************************************************
 * matching_engine.h – Price-Time Priority Matching Engine
 *
 * Orchestrates order submission, matching, partial fills, and cancellation.
 *
 * Matching rules:
 *   1. Incoming BUY  matched against SELL side (lowest ask first).
 *   2. Incoming SELL matched against BUY  side (highest bid first).
 *   3. At each price level, orders are filled FIFO (time priority).
 *   4. Partial fills reduce the resting order's quantity; it stays in book.
 *   5. If incoming order is not fully filled, remainder rests in book.
 *
 * Complexity:
 *   submitOrder – O(k · log n)  where k = number of price levels touched
 *   cancelOrder – O(log n)
 ******************************************************************************/
#pragma once

#include "order.h"
#include "order_book.h"

#include <vector>
#include <string>

template <typename TreeType>
class MatchingEngine {
    OrderBook<TreeType> book_;
    std::vector<Trade>  trade_log_;
    std::vector<Order*> all_orders_;      // ownership of all allocated orders

public:
    ~MatchingEngine() {
        for (auto* o : all_orders_) delete o;
    }

    MatchingEngine() = default;
    MatchingEngine(const MatchingEngine&) = delete;
    MatchingEngine& operator=(const MatchingEngine&) = delete;

    // ── Submit a new order (matches + rests remainder) ───────────────────────
    std::vector<Trade> submitOrder(uint64_t id, OrderType type, int price,
                                   int qty, const std::string& symbol = "STOCK") {
        Order* order = new Order(id, type, price, qty, symbol);
        all_orders_.push_back(order);

        std::vector<Trade> trades;

        if (type == OrderType::BUY) {
            matchBuy(order, trades);
        } else {
            matchSell(order, trades);
        }

        // Rest remaining quantity in the book
        if (order->quantity > 0) {
            order->status = (order->quantity < order->original_qty)
                                ? OrderStatus::PARTIALLY_FILLED
                                : OrderStatus::ACTIVE;
            book_.addOrder(order);
        } else {
            order->status = OrderStatus::FILLED;
        }

        for (auto& t : trades) trade_log_.push_back(t);
        return trades;
    }

    // ── Cancel ───────────────────────────────────────────────────────────────
    bool cancelOrder(uint64_t order_id) {
        return book_.cancelOrder(order_id);
    }

    // ── Accessors ────────────────────────────────────────────────────────────
    const OrderBook<TreeType>& getBook()     const { return book_;      }
    OrderBook<TreeType>&       getBook()           { return book_;      }
    const std::vector<Trade>&  getTradeLog() const { return trade_log_; }

    std::pair<bool, int> getBestBid() const { return book_.getBestBid(); }
    std::pair<bool, int> getBestAsk() const { return book_.getBestAsk(); }
    std::pair<bool, int> getSpread()  const { return book_.getSpread();  }

private:
    // ── Match incoming BUY against resting SELLs ─────────────────────────────
    void matchBuy(Order* buy, std::vector<Trade>& trades) {
        while (buy->quantity > 0 && book_.hasAsks()) {
            auto bestAsk = book_.getBestAsk();
            if (!bestAsk.first || bestAsk.second > buy->price)
                break;   // no sell price <= buy price

            PriceLevel* level = book_.getBestAskLevel();
            fillAgainstLevel(buy, level, trades);

            // Remove empty price level
            if (level->empty())
                book_.sell_levels_.erase(bestAsk.second);
        }
    }

    // ── Match incoming SELL against resting BUYs ─────────────────────────────
    void matchSell(Order* sell, std::vector<Trade>& trades) {
        while (sell->quantity > 0 && book_.hasBids()) {
            auto bestBid = book_.getBestBid();
            if (!bestBid.first || bestBid.second < sell->price)
                break;   // no buy price >= sell price

            PriceLevel* level = book_.getBestBidLevel();
            fillAgainstLevel(sell, level, trades);

            if (level->empty())
                book_.buy_levels_.erase(bestBid.second);
        }
    }

    // ── Fill incoming order against all orders at a price level ───────────────
    void fillAgainstLevel(Order* incoming, PriceLevel* level,
                          std::vector<Trade>& trades) {
        while (incoming->quantity > 0 && !level->empty()) {
            Order* resting = level->front();
            int fill_qty = std::min(incoming->quantity, resting->quantity);

            // Determine buyer / seller IDs
            uint64_t buyer  = incoming->isBuy() ? incoming->order_id : resting->order_id;
            uint64_t seller = incoming->isBuy() ? resting->order_id  : incoming->order_id;

            Trade trade;
            trade.trade_id      = generateTradeId();
            trade.buy_order_id  = buyer;
            trade.sell_order_id = seller;
            trade.price         = resting->price;   // execute at resting price
            trade.quantity      = fill_qty;
            trade.timestamp     = static_cast<uint64_t>(
                std::chrono::high_resolution_clock::now().time_since_epoch().count());
            trade.symbol        = incoming->symbol;
            trades.push_back(trade);

            // Update quantities
            incoming->quantity -= fill_qty;
            resting->quantity  -= fill_qty;
            level->adjustQuantity(-fill_qty);

            if (resting->quantity == 0) {
                resting->status = OrderStatus::FILLED;
                level->removeOrder(resting);
                book_.order_map_.erase(resting->order_id);
            } else {
                resting->status = OrderStatus::PARTIALLY_FILLED;
            }
        }
    }
};
