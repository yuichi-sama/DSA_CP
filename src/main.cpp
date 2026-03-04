/*******************************************************************************
 * main.cpp – Console-based entry point for the Order Book Matching Engine
 *
 * Menu-driven interface with ANSI color coding.
 * Compatible with C++14 (GCC 6.3+).
 ******************************************************************************/

#include "matching_engine.h"
#include "analytics.h"
#include "simulation.h"
#include "benchmark.h"
#include "trie.h"
#include "persistent_order_book.h"
#include "pairing_heap.h"

#include "std_wrappers.h"
#include "avl_tree.h"
#include "skip_list.h"
#include "treap.h"

#include <iostream>
#include <iomanip>
#include <string>
#include <sstream>
#include <limits>

// ── ANSI color codes ─────────────────────────────────────────────────────────
#ifdef _WIN32
#include <windows.h>
static void enableAnsiColors() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(h, &mode);
    SetConsoleMode(h, mode | 0x0004); // ENABLE_VIRTUAL_TERMINAL_PROCESSING
}
#else
static void enableAnsiColors() {}
#endif

namespace clr {
    const char* RST  = "\033[0m";
    const char* BOLD = "\033[1m";
    const char* GRN  = "\033[32m";
    const char* RED  = "\033[31m";
    const char* YEL  = "\033[33m";
    const char* CYN  = "\033[36m";
    const char* MAG  = "\033[35m";
    const char* GRY  = "\033[90m";
    const char* WHT  = "\033[97m";
}

// ── Engine (using AVL Tree as default) ───────────────────────────────────────
using DefaultTree = AVLTree<int, PriceLevel*>;

static MatchingEngine<DefaultTree> g_engine;
static Analytics<DefaultTree>     g_analytics(g_engine, 10000);
static Trie                       g_trie;
static PersistentOrderBook        g_persist;
static uint64_t                   g_next_id = 1;

// ── Banner ───────────────────────────────────────────────────────────────────
static void printBanner() {
    std::cout << clr::CYN << clr::BOLD;
    std::cout << "\n"
    "  +===================================================================+\n"
    "  |     ADVANCED STOCK MARKET ORDER BOOK MATCHING ENGINE              |\n"
    "  |     Hybrid & Randomized Data Structures                           |\n"
    "  |     AVL - Skip List - Treap - Pairing Heap - Segment Tree        |\n"
    "  +===================================================================+\n"
    << clr::RST;
}

// ── Menu ─────────────────────────────────────────────────────────────────────
static void printMenu() {
    std::cout << "\n" << clr::WHT << clr::BOLD << "  MAIN MENU" << clr::RST << "\n";
    std::cout << "  -------------------------------------\n";
    std::cout << "  " << clr::GRN << "1" << clr::RST << "  Submit Order (Buy/Sell)\n";
    std::cout << "  " << clr::RED << "2" << clr::RST << "  Cancel Order\n";
    std::cout << "  " << clr::WHT << "3" << clr::RST << "  View Order Book\n";
    std::cout << "  " << clr::WHT << "4" << clr::RST << "  View Trade Log\n";
    std::cout << "  " << clr::YEL << "5" << clr::RST << "  Analytics Dashboard\n";
    std::cout << "  " << clr::YEL << "6" << clr::RST << "  Range Volume Query\n";
    std::cout << "  " << clr::CYN << "7" << clr::RST << "  Run Simulation (100K orders)\n";
    std::cout << "  " << clr::CYN << "8" << clr::RST << "  Run Benchmarks (compare all)\n";
    std::cout << "  " << clr::MAG << "9" << clr::RST << "  Persistent Order Book Demo\n";
    std::cout << "  " << clr::GRY << "10" << clr::RST << " Trade History (Trie lookup)\n";
    std::cout << "  " << clr::RED << "0" << clr::RST << "  Exit\n";
    std::cout << "  -------------------------------------\n";
    std::cout << "  Choice: ";
}

// ── 1. Submit Order ──────────────────────────────────────────────────────────
static void submitOrder() {
    std::cout << "\n  " << clr::BOLD << "-- Submit Order --" << clr::RST << "\n";

    int type_int;
    std::cout << "  Type (1=BUY, 2=SELL): ";
    std::cin >> type_int;
    if (type_int != 1 && type_int != 2) { std::cout << "  Invalid type.\n"; return; }

    int price, qty;
    std::string symbol;
    std::cout << "  Price (cents)       : "; std::cin >> price;
    std::cout << "  Quantity            : "; std::cin >> qty;
    std::cout << "  Symbol (e.g. AAPL)  : "; std::cin >> symbol;

    if (price <= 0 || qty <= 0) { std::cout << "  Invalid input.\n"; return; }

    OrderType type = (type_int == 1) ? OrderType::BUY : OrderType::SELL;
    uint64_t id = g_next_id++;
    auto trades = g_engine.submitOrder(id, type, price, qty, symbol);

    if (g_engine.getBook().order_map_.count(id))
        g_analytics.onOrderAdded(price, qty);

    for (size_t i = 0; i < trades.size(); ++i) {
        const auto& t = trades[i];
        g_trie.insertTrade(t.symbol, t);
        g_analytics.onOrderRemoved(t.price, t.quantity);
    }

    const char* color = (type == OrderType::BUY) ? clr::GRN : clr::RED;
    std::cout << color << "  OK Order #" << id << " submitted ("
              << (type == OrderType::BUY ? "BUY" : "SELL") << " " << qty
              << " @ " << price << ")" << clr::RST << "\n";

    if (!trades.empty()) {
        std::cout << "  " << clr::YEL << trades.size() << " trade(s) executed:" << clr::RST << "\n";
        for (size_t i = 0; i < trades.size(); ++i) {
            const auto& t = trades[i];
            std::cout << "    Trade #" << t.trade_id << ": " << t.quantity
                      << " @ " << t.price << " (" << t.symbol << ")\n";
        }
    }
}

// ── 2. Cancel ────────────────────────────────────────────────────────────────
static void cancelOrder() {
    std::cout << "\n  " << clr::BOLD << "-- Cancel Order --" << clr::RST << "\n";
    uint64_t id;
    std::cout << "  Order ID: "; std::cin >> id;

    if (g_engine.cancelOrder(id))
        std::cout << clr::RED << "  OK Order #" << id << " cancelled." << clr::RST << "\n";
    else
        std::cout << "  X Order #" << id << " not found.\n";
}

// ── 3. View Order Book ───────────────────────────────────────────────────────
static void viewOrderBook() {
    const auto& book = g_engine.getBook();
    auto bid = book.getBestBid();
    auto ask = book.getBestAsk();
    auto spread = book.getSpread();

    std::cout << "\n";
    std::cout << "  +=======================================+\n";
    std::cout << "  |          ORDER BOOK                   |\n";
    std::cout << "  +=======================================+\n";

    // Asks
    std::cout << "  |" << clr::RED << "  -- ASKS (Sell Side) --" << clr::RST << "              |\n";
    int ask_count = 0;
    book.sell_levels_.forEach([&](int price, PriceLevel* lv) {
        if (ask_count++ >= 10) return;
        std::cout << "  |  " << clr::RED << std::setw(8) << price << " | "
                  << std::setw(6) << lv->totalQuantity() << " qty | "
                  << std::setw(3) << lv->orderCount() << " ord" << clr::RST << "  |\n";
    });
    if (ask_count == 0) std::cout << "  |    (no asks)                         |\n";

    // Spread
    std::cout << "  +=======================================+\n";
    std::cout << "  |  Spread: ";
    if (spread.first) std::cout << std::setw(6) << spread.second << " cents";
    else              std::cout << "   N/A       ";
    std::cout << "                  |\n";
    std::cout << "  +=======================================+\n";

    // Bids
    std::cout << "  |" << clr::GRN << "  -- BIDS (Buy Side) --" << clr::RST << "               |\n";
    int bid_count = 0;
    book.buy_levels_.forEachReverse([&](int price, PriceLevel* lv) {
        if (bid_count++ >= 10) return;
        std::cout << "  |  " << clr::GRN << std::setw(8) << price << " | "
                  << std::setw(6) << lv->totalQuantity() << " qty | "
                  << std::setw(3) << lv->orderCount() << " ord" << clr::RST << "  |\n";
    });
    if (bid_count == 0) std::cout << "  |    (no bids)                         |\n";

    std::cout << "  +=======================================+\n";
    std::cout << "  |  Total orders in book: " << std::setw(8) << book.totalOrders() << "      |\n";
    std::cout << "  +=======================================+\n";
}

// ── 4. Trade Log ─────────────────────────────────────────────────────────────
static void viewTradeLog() {
    const auto& trades = g_engine.getTradeLog();
    std::cout << "\n  " << clr::BOLD << "-- Recent Trades --" << clr::RST << "\n";
    if (trades.empty()) { std::cout << "  No trades yet.\n"; return; }

    size_t start = trades.size() > 20 ? trades.size() - 20 : 0;
    std::cout << "  " << std::setw(8) << "TradeID" << " | " << std::setw(6) << "Buyer"
              << " | " << std::setw(6) << "Seller" << " | " << std::setw(8) << "Price"
              << " | " << std::setw(6) << "Qty" << " | Symbol\n";
    std::cout << "  --------+--------+--------+----------+--------+-------\n";

    for (size_t i = start; i < trades.size(); ++i) {
        const auto& t = trades[i];
        std::cout << "  " << std::setw(8) << t.trade_id << " | "
                  << std::setw(6) << t.buy_order_id << " | "
                  << std::setw(6) << t.sell_order_id << " | "
                  << std::setw(8) << t.price << " | "
                  << std::setw(6) << t.quantity << " | " << t.symbol << "\n";
    }
    std::cout << "  (showing last " << (trades.size() - start)
              << " of " << trades.size() << " trades)\n";
}

// ── 5. Analytics ─────────────────────────────────────────────────────────────
static void analyticsDashboard() {
    std::cout << clr::YEL;
    g_analytics.printSummary();
    std::cout << clr::RST;
}

// ── 6. Range Volume Query ────────────────────────────────────────────────────
static void rangeVolumeQuery() {
    int lo, hi;
    std::cout << "\n  " << clr::YEL << "-- Range Volume Query --" << clr::RST << "\n";
    std::cout << "  Price range low : "; std::cin >> lo;
    std::cout << "  Price range high: "; std::cin >> hi;
    std::cout << clr::YEL;
    g_analytics.printRangeVolume(lo, hi);
    std::cout << clr::RST;
}

// ── 7. Simulation ────────────────────────────────────────────────────────────
static void runSimulation() {
    std::cout << clr::CYN;
    std::cout << "\n  Running 100,000 order simulation on AVL Tree engine...\n";
    Simulation<DefaultTree> sim;
    auto stats = sim.run(100000, true);
    Simulation<DefaultTree>::printStats(stats, "AVL Tree - 100K ops");
    std::cout << clr::RST;
}

// ── 8. Benchmarks ────────────────────────────────────────────────────────────
static void runBenchmarks() {
    std::cout << clr::CYN;
    Benchmark::runAll(100000);
    std::cout << clr::RST;
}

// ── 9. Persistent Demo ──────────────────────────────────────────────────────
static void persistentDemo() {
    std::cout << clr::MAG;
    std::cout << "\n  -- Persistent Order Book Demo --\n";

    g_persist.insert(100, 500, "Add AAPL bid at 100 (vol 500)");
    g_persist.insert(101, 300, "Add AAPL bid at 101 (vol 300)");
    g_persist.insert(105, 200, "Add AAPL ask at 105 (vol 200)");
    g_persist.insert(100, 800, "Update bid at 100 (vol 800)");
    g_persist.erase(101,       "Remove bid at 101");
    g_persist.insert(103, 150, "Add bid at 103 (vol 150)");

    std::cout << "\n  Version History (" << g_persist.versionCount() << " versions):\n";
    for (size_t v = 0; v < g_persist.versionCount(); ++v)
        g_persist.printVersion(v);

    std::cout << "\n  Rolling back to version 2...\n";
    size_t rb = g_persist.rollback(2);
    g_persist.printVersion(rb);

    std::cout << clr::RST;
}

// ── 10. Trie Search ──────────────────────────────────────────────────────────
static void trieSearch() {
    std::cout << "\n  " << clr::BOLD << "-- Trade History Search --" << clr::RST << "\n";
    std::string prefix;
    std::cout << "  Enter symbol or prefix: "; std::cin >> prefix;

    auto symbols = g_trie.searchByPrefix(prefix);
    if (symbols.empty()) {
        std::cout << "  No symbols found with prefix '" << prefix << "'\n";
        return;
    }
    std::cout << "  Found " << symbols.size() << " matching symbol(s):\n";
    for (size_t i = 0; i < symbols.size(); ++i) {
        auto* trades = g_trie.findTrades(symbols[i]);
        std::cout << "    " << symbols[i] << " -- "
                  << (trades ? trades->size() : (size_t)0) << " trade(s)\n";
    }
}

// ── Main ─────────────────────────────────────────────────────────────────────
int main() {
    enableAnsiColors();
    printBanner();

    bool running = true;
    while (running) {
        printMenu();
        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            continue;
        }

        switch (choice) {
            case 1:  submitOrder();       break;
            case 2:  cancelOrder();       break;
            case 3:  viewOrderBook();     break;
            case 4:  viewTradeLog();      break;
            case 5:  analyticsDashboard(); break;
            case 6:  rangeVolumeQuery();  break;
            case 7:  runSimulation();     break;
            case 8:  runBenchmarks();     break;
            case 9:  persistentDemo();    break;
            case 10: trieSearch();        break;
            case 0:
                std::cout << "\n  Goodbye!\n";
                running = false;
                break;
            default:
                std::cout << "  Invalid choice.\n";
        }
    }

    return 0;
}
