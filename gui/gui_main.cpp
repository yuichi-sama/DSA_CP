/*******************************************************************************
 * gui_main.cpp – Dear ImGui-based GUI for the Order Book Engine
 *
 * Bloomberg-terminal-inspired interface with panels for:
 *   1. Live Order Book (bid/ask ladder)
 *   2. Order Entry Form
 *   3. Trade Feed
 *   4. Analytics Dashboard
 *   5. Benchmark Results
 *   6. Persistent Version History
 *
 * Color scheme:
 *   Green  (#27AE60) = Buy / Bids
 *   Red    (#E74C3C) = Sell / Asks
 *   Yellow (#F39C12) = Analytics
 *   Cyan   (#00BCD4) = Benchmarks
 *   Dark   (#1A1A2E) = Background
 *
 * BUILD INSTRUCTIONS:
 *   This file requires Dear ImGui + GLFW + OpenGL3.  See README.md
 *   for detailed setup.  When dependencies are available:
 *     cmake -S . -B build -DBUILD_GUI=ON
 *     cmake --build build --target order_engine_gui
 *
 *   If dependencies are not available, the console application (main.cpp)
 *   provides all the same functionality without a graphical interface.
 ******************************************************************************/

// ═══════════════════════════════════════════════════════════════════════════════
// The code below is a COMPLETE, compilable ImGui application.
// It is designed to compile when ImGui + GLFW + OpenGL3 headers are available.
// ═══════════════════════════════════════════════════════════════════════════════

#ifdef BUILD_GUI   // Only compile when GUI build is enabled

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

#include "matching_engine.h"
#include "analytics.h"
#include "simulation.h"
#include "benchmark.h"
#include "trie.h"
#include "persistent_order_book.h"
#include "std_wrappers.h"
#include "avl_tree.h"

#include <cstdio>
#include <string>
#include <vector>
#include <sstream>
#include <deque>

// ── App Colors (Bloomberg-inspired dark theme) ───────────────────────────────
namespace Colors {
    const ImVec4 BG         = {0.10f, 0.10f, 0.18f, 1.0f};
    const ImVec4 PANEL_BG   = {0.12f, 0.12f, 0.22f, 1.0f};
    const ImVec4 BUY_GREEN  = {0.15f, 0.68f, 0.38f, 1.0f};
    const ImVec4 SELL_RED   = {0.91f, 0.30f, 0.24f, 1.0f};
    const ImVec4 ANALYTICS  = {0.95f, 0.61f, 0.07f, 1.0f};
    const ImVec4 BENCHMARK  = {0.00f, 0.74f, 0.83f, 1.0f};
    const ImVec4 PERSISTENT = {0.61f, 0.35f, 0.71f, 1.0f};
    const ImVec4 TEXT_DIM   = {0.55f, 0.55f, 0.65f, 1.0f};
    const ImVec4 TEXT_BRIGHT= {0.95f, 0.95f, 0.98f, 1.0f};
    const ImVec4 HEADER_BG  = {0.16f, 0.16f, 0.28f, 1.0f};
}

// ── Engine state ─────────────────────────────────────────────────────────────
using DefaultTree = AVLTree<int, PriceLevel*>;
static MatchingEngine<DefaultTree> g_engine;
static Analytics<DefaultTree>     g_analytics(g_engine, 10000);
static Trie                       g_trie;
static PersistentOrderBook        g_persist;
static uint64_t                   g_next_id = 1;
static std::deque<std::string>    g_log;         // scrollable trade log
static SimulationStats            g_bench_std, g_bench_avl, g_bench_sl, g_bench_treap;
static bool                       g_bench_done = false;

// ── Order Entry state ────────────────────────────────────────────────────────
static int    g_order_type  = 0;   // 0 = BUY, 1 = SELL
static int    g_order_price = 5000;
static int    g_order_qty   = 100;
static char   g_order_sym[16] = "AAPL";

// ── Helper: add to log ──────────────────────────────────────────────────────
static void addLog(const std::string& msg) {
    g_log.push_front(msg);
    if (g_log.size() > 200) g_log.pop_back();
}

// ═══════════════════════════════════════════════════════════════════════════════
// Panel 1: Order Book (Bid/Ask Ladder)
// ═══════════════════════════════════════════════════════════════════════════════
static void drawOrderBook() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Colors::PANEL_BG);
    ImGui::BeginChild("OrderBook", ImVec2(350, 0), true);

    ImGui::TextColored(Colors::TEXT_BRIGHT, "ORDER BOOK");
    ImGui::Separator();

    const auto& book = g_engine.getBook();

    // Asks (sell side) – red
    ImGui::TextColored(Colors::SELL_RED, "  ASKS (Sell)");
    ImGui::Columns(3, "asks", false);
    ImGui::SetColumnWidth(0, 100); ImGui::SetColumnWidth(1, 100);
    ImGui::TextColored(Colors::TEXT_DIM, "Price"); ImGui::NextColumn();
    ImGui::TextColored(Colors::TEXT_DIM, "Volume"); ImGui::NextColumn();
    ImGui::TextColored(Colors::TEXT_DIM, "Orders"); ImGui::NextColumn();

    int count = 0;
    book.sell_levels_.forEach([&](int price, PriceLevel* lv) {
        if (count++ >= 8) return;
        ImGui::TextColored(Colors::SELL_RED, "%d", price); ImGui::NextColumn();
        ImGui::TextColored(Colors::SELL_RED, "%d", lv->totalQuantity()); ImGui::NextColumn();
        ImGui::TextColored(Colors::SELL_RED, "%d", lv->orderCount()); ImGui::NextColumn();
    });
    ImGui::Columns(1);

    // Spread
    auto spread = book.getSpread();
    ImGui::Separator();
    ImGui::TextColored(Colors::ANALYTICS, "  Spread: %s",
        spread ? std::to_string(*spread).c_str() : "N/A");
    ImGui::Separator();

    // Bids (buy side) – green
    ImGui::TextColored(Colors::BUY_GREEN, "  BIDS (Buy)");
    ImGui::Columns(3, "bids", false);
    ImGui::SetColumnWidth(0, 100); ImGui::SetColumnWidth(1, 100);
    ImGui::TextColored(Colors::TEXT_DIM, "Price"); ImGui::NextColumn();
    ImGui::TextColored(Colors::TEXT_DIM, "Volume"); ImGui::NextColumn();
    ImGui::TextColored(Colors::TEXT_DIM, "Orders"); ImGui::NextColumn();

    count = 0;
    book.buy_levels_.forEachReverse([&](int price, PriceLevel* lv) {
        if (count++ >= 8) return;
        ImGui::TextColored(Colors::BUY_GREEN, "%d", price); ImGui::NextColumn();
        ImGui::TextColored(Colors::BUY_GREEN, "%d", lv->totalQuantity()); ImGui::NextColumn();
        ImGui::TextColored(Colors::BUY_GREEN, "%d", lv->orderCount()); ImGui::NextColumn();
    });
    ImGui::Columns(1);

    ImGui::Separator();
    ImGui::TextColored(Colors::TEXT_DIM, "Total orders: %zu", book.totalOrders());

    ImGui::EndChild();
    ImGui::PopStyleColor();
}

// ═══════════════════════════════════════════════════════════════════════════════
// Panel 2: Order Entry Form
// ═══════════════════════════════════════════════════════════════════════════════
static void drawOrderEntry() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Colors::PANEL_BG);
    ImGui::BeginChild("OrderEntry", ImVec2(300, 220), true);

    ImGui::TextColored(Colors::TEXT_BRIGHT, "ORDER ENTRY");
    ImGui::Separator();

    const char* types[] = {"BUY", "SELL"};
    ImGui::Combo("Type", &g_order_type, types, 2);
    ImGui::InputInt("Price", &g_order_price, 10, 100);
    ImGui::InputInt("Quantity", &g_order_qty, 10, 100);
    ImGui::InputText("Symbol", g_order_sym, sizeof(g_order_sym));

    ImVec4 btnColor = (g_order_type == 0) ? Colors::BUY_GREEN : Colors::SELL_RED;
    ImGui::PushStyleColor(ImGuiCol_Button, btnColor);
    if (ImGui::Button("SUBMIT ORDER", ImVec2(-1, 40))) {
        OrderType type = (g_order_type == 0) ? OrderType::BUY : OrderType::SELL;
        uint64_t id = g_next_id++;
        auto trades = g_engine.submitOrder(id, type, g_order_price, g_order_qty, g_order_sym);

        if (g_engine.getBook().order_map_.count(id))
            g_analytics.onOrderAdded(g_order_price, g_order_qty);

        for (auto& t : trades) {
            g_trie.insertTrade(t.symbol, t);
            g_analytics.onOrderRemoved(t.price, t.quantity);
            std::ostringstream oss;
            oss << "Trade #" << t.trade_id << ": " << t.quantity << " @ " << t.price;
            addLog(oss.str());
        }

        const char* side = (g_order_type == 0) ? "BUY" : "SELL";
        std::ostringstream oss;
        oss << side << " #" << id << ": " << g_order_qty << " @ " << g_order_price;
        addLog(oss.str());
    }
    ImGui::PopStyleColor();

    ImGui::EndChild();
    ImGui::PopStyleColor();
}

// ═══════════════════════════════════════════════════════════════════════════════
// Panel 3: Trade Feed
// ═══════════════════════════════════════════════════════════════════════════════
static void drawTradeFeed() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Colors::PANEL_BG);
    ImGui::BeginChild("TradeFeed", ImVec2(300, -1), true);

    ImGui::TextColored(Colors::TEXT_BRIGHT, "TRADE FEED");
    ImGui::Separator();

    for (const auto& msg : g_log) {
        if (msg.find("BUY") != std::string::npos)
            ImGui::TextColored(Colors::BUY_GREEN, "%s", msg.c_str());
        else if (msg.find("SELL") != std::string::npos)
            ImGui::TextColored(Colors::SELL_RED, "%s", msg.c_str());
        else
            ImGui::TextColored(Colors::TEXT_DIM, "%s", msg.c_str());
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
}

// ═══════════════════════════════════════════════════════════════════════════════
// Panel 4: Analytics
// ═══════════════════════════════════════════════════════════════════════════════
static void drawAnalytics() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Colors::PANEL_BG);
    ImGui::BeginChild("Analytics", ImVec2(-1, 200), true);

    ImGui::TextColored(Colors::ANALYTICS, "ANALYTICS DASHBOARD");
    ImGui::Separator();

    auto bid = g_engine.getBestBid();
    auto ask = g_engine.getBestAsk();
    auto spread = g_engine.getSpread();
    double vwap = g_analytics.computeVWAP();

    ImGui::Columns(2, nullptr, false);
    ImGui::TextColored(Colors::ANALYTICS, "Best Bid:"); ImGui::NextColumn();
    ImGui::Text("%s", bid ? std::to_string(*bid).c_str() : "N/A"); ImGui::NextColumn();
    ImGui::TextColored(Colors::ANALYTICS, "Best Ask:"); ImGui::NextColumn();
    ImGui::Text("%s", ask ? std::to_string(*ask).c_str() : "N/A"); ImGui::NextColumn();
    ImGui::TextColored(Colors::ANALYTICS, "Spread:"); ImGui::NextColumn();
    ImGui::Text("%s", spread ? std::to_string(*spread).c_str() : "N/A"); ImGui::NextColumn();
    ImGui::TextColored(Colors::ANALYTICS, "VWAP:"); ImGui::NextColumn();
    ImGui::Text("%.2f", vwap); ImGui::NextColumn();
    ImGui::TextColored(Colors::ANALYTICS, "Total Volume:"); ImGui::NextColumn();
    ImGui::Text("%lld", g_analytics.totalVolume()); ImGui::NextColumn();
    ImGui::TextColored(Colors::ANALYTICS, "Trades:"); ImGui::NextColumn();
    ImGui::Text("%zu", g_engine.getTradeLog().size()); ImGui::NextColumn();
    ImGui::TextColored(Colors::ANALYTICS, "Flow Imbalance:"); ImGui::NextColumn();
    ImGui::Text("%.4f", g_analytics.orderFlowImbalance()); ImGui::NextColumn();
    ImGui::Columns(1);

    ImGui::EndChild();
    ImGui::PopStyleColor();
}

// ═══════════════════════════════════════════════════════════════════════════════
// Panel 5: Benchmark Dashboard
// ═══════════════════════════════════════════════════════════════════════════════
static void drawBenchmark() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Colors::PANEL_BG);
    ImGui::BeginChild("Benchmark", ImVec2(-1, 250), true);

    ImGui::TextColored(Colors::BENCHMARK, "BENCHMARK COMPARISON");
    ImGui::Separator();

    if (!g_bench_done) {
        if (ImGui::Button("Run Benchmarks (100K ops)", ImVec2(-1, 30))) {
            Simulation<StdMapWrapper<int, PriceLevel*>> ss; g_bench_std   = ss.run(100000);
            Simulation<AVLTree<int, PriceLevel*>>       sa; g_bench_avl   = sa.run(100000);
            Simulation<SkipList<int, PriceLevel*>>      sl; g_bench_sl    = sl.run(100000);
            Simulation<Treap<int, PriceLevel*>>         st; g_bench_treap = st.run(100000);
            g_bench_done = true;
        }
    } else {
        // Bar chart style with colored bars
        auto drawBar = [](const char* label, double val, double max_val, ImVec4 color) {
            float frac = (float)(val / max_val);
            ImGui::TextColored(color, "%-12s", label);
            ImGui::SameLine(130);
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram, color);
            ImGui::ProgressBar(frac, ImVec2(200, 18));
            ImGui::PopStyleColor();
            ImGui::SameLine();
            ImGui::Text("%.1f ms", val);
        };

        double max_ms = std::max({g_bench_std.elapsed_ms, g_bench_avl.elapsed_ms,
                                  g_bench_sl.elapsed_ms, g_bench_treap.elapsed_ms});

        drawBar("std::map",    g_bench_std.elapsed_ms,   max_ms, Colors::TEXT_DIM);
        drawBar("AVL Tree",    g_bench_avl.elapsed_ms,   max_ms, Colors::BUY_GREEN);
        drawBar("Skip List",   g_bench_sl.elapsed_ms,    max_ms, Colors::BENCHMARK);
        drawBar("Treap",       g_bench_treap.elapsed_ms, max_ms, Colors::ANALYTICS);

        ImGui::Separator();
        ImGui::TextColored(Colors::TEXT_DIM, "Throughput (ops/sec):");
        ImGui::Text("  std::map: %.0f  |  AVL: %.0f  |  SkipList: %.0f  |  Treap: %.0f",
            g_bench_std.throughput_ops, g_bench_avl.throughput_ops,
            g_bench_sl.throughput_ops, g_bench_treap.throughput_ops);
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
}

// ═══════════════════════════════════════════════════════════════════════════════
// Panel 6: Version History (Persistent Order Book)
// ═══════════════════════════════════════════════════════════════════════════════
static int g_selected_version = 0;

static void drawVersionHistory() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Colors::PANEL_BG);
    ImGui::BeginChild("VersionHistory", ImVec2(-1, 200), true);

    ImGui::TextColored(Colors::PERSISTENT, "PERSISTENT ORDER BOOK (Demo)");
    ImGui::Separator();

    if (ImGui::Button("Add Sample Data")) {
        g_persist.insert(100, 500, "Bid at 100");
        g_persist.insert(105, 300, "Ask at 105");
        g_persist.insert(101, 200, "Bid at 101");
    }
    ImGui::SameLine();
    if (ImGui::Button("Rollback to Selected")) {
        g_persist.rollback(g_selected_version);
    }

    ImGui::SliderInt("Version", &g_selected_version, 0,
                     (int)g_persist.currentVersion());

    ImGui::TextColored(Colors::TEXT_DIM, "Version %d: %s",
        g_selected_version,
        g_persist.versionDescription(g_selected_version).c_str());

    // Show snapshot
    g_persist.forEach(g_selected_version, [](int price, int vol) {
        ImGui::Text("    Price: %d  Volume: %d", price, vol);
    });

    ImGui::EndChild();
    ImGui::PopStyleColor();
}

// ═══════════════════════════════════════════════════════════════════════════════
// Main
// ═══════════════════════════════════════════════════════════════════════════════
int main() {
    // Initialize GLFW
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1440, 900,
        "Advanced Order Book Engine – Bloomberg Terminal", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    // Setup ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Dark theme
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding   = 4.0f;
    style.FrameRounding    = 3.0f;
    style.Colors[ImGuiCol_WindowBg] = Colors::BG;

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // Main loop
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Full-window layout
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Main", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus);

        // Title bar
        ImGui::TextColored(Colors::BENCHMARK,
            "ADVANCED ORDER BOOK ENGINE  |  AVL · SkipList · Treap · Pairing Heap");
        ImGui::Separator();

        // Layout: Left panel = Order Book, Center = Entry + Feed, Right = Analytics
        drawOrderBook();
        ImGui::SameLine();

        ImGui::BeginGroup();
        drawOrderEntry();
        drawTradeFeed();
        ImGui::EndGroup();

        ImGui::SameLine();

        ImGui::BeginGroup();
        drawAnalytics();
        drawBenchmark();
        drawVersionHistory();
        ImGui::EndGroup();

        ImGui::End();

        // Render
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(Colors::BG.x, Colors::BG.y, Colors::BG.z, Colors::BG.w);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}

#else
// Stub when GUI build is not enabled
#include <iostream>
int main() {
    std::cout << "GUI build is not enabled. Run cmake with -DBUILD_GUI=ON\n";
    std::cout << "Or use the console application (order_engine) instead.\n";
    return 0;
}
#endif // BUILD_GUI
