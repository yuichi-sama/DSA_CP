/*******************************************************************************
 * trie.h – Trie (prefix tree) for trade history indexing by stock symbol
 *
 * Stores executed trades indexed by their stock symbol string.
 * Supports exact lookup and prefix search (e.g., "AA" → "AAPL", "AAL").
 *
 * Complexity:
 *   insertTrade    – O(L)   where L = length of symbol
 *   findTrades     – O(L)
 *   searchByPrefix – O(L + number of matching symbols)
 *
 * Space: O(total characters across all symbols · alphabet size)
 ******************************************************************************/
#pragma once

#include "order.h"

#include <string>
#include <vector>
#include <unordered_map>
#include <functional>

class Trie {
    struct Node {
        std::unordered_map<char, Node*> children;
        bool is_end = false;
        std::vector<Trade> trades;   // trades for this exact symbol

        ~Node() {
            for (auto it = children.begin(); it != children.end(); ++it)
                delete it->second;
        }
    };

    Node* root_ = new Node();

    // ── Collect all symbols under a subtree ──────────────────────────────────
    void collectSymbols(Node* node, std::string& prefix,
                        std::vector<std::string>& results) const {
        if (node->is_end)
            results.push_back(prefix);
        for (auto it = node->children.begin(); it != node->children.end(); ++it) {
            prefix.push_back(it->first);
            collectSymbols(it->second, prefix, results);
            prefix.pop_back();
        }
    }

public:
    Trie()  = default;
    ~Trie() { delete root_; }

    Trie(const Trie&)            = delete;
    Trie& operator=(const Trie&) = delete;

    // ── Insert a trade under its symbol ──────────────────────────────────────
    void insertTrade(const std::string& symbol, const Trade& trade) {
        Node* cur = root_;
        for (char c : symbol) {
            if (!cur->children[c])
                cur->children[c] = new Node();
            cur = cur->children[c];
        }
        cur->is_end = true;
        cur->trades.push_back(trade);
    }

    // ── Find all trades for an exact symbol ──────────────────────────────────
    const std::vector<Trade>* findTrades(const std::string& symbol) const {
        Node* cur = root_;
        for (char c : symbol) {
            auto it = cur->children.find(c);
            if (it == cur->children.end()) return nullptr;
            cur = it->second;
        }
        return cur->is_end ? &cur->trades : nullptr;
    }

    // ── Prefix search: all symbols starting with prefix ──────────────────────
    std::vector<std::string> searchByPrefix(const std::string& prefix) const {
        Node* cur = root_;
        for (char c : prefix) {
            auto it = cur->children.find(c);
            if (it == cur->children.end()) return {};
            cur = it->second;
        }
        std::vector<std::string> results;
        std::string buf = prefix;
        collectSymbols(cur, buf, results);
        return results;
    }

    // ── Count total trades stored ────────────────────────────────────────────
    size_t totalTrades() const {
        size_t count = 0;
        std::function<void(Node*)> walk = [&](Node* n) {
            count += n->trades.size();
            for (auto it = n->children.begin(); it != n->children.end(); ++it)
                walk(it->second);
        };
        walk(root_);
        return count;
    }

    // ── Get all stored symbols ───────────────────────────────────────────────
    std::vector<std::string> allSymbols() const {
        std::vector<std::string> results;
        std::string buf;
        collectSymbols(root_, buf, results);
        return results;
    }
};
