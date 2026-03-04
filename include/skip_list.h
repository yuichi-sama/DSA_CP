/*******************************************************************************
 * skip_list.h – Randomized Skip List (manually implemented)
 *
 * Probabilistic alternative to balanced BSTs.  Provides expected O(log n)
 * operations with simpler code than AVL rotations.
 *
 * Uses geometric distribution with p = 0.5 to assign levels.
 *
 * Complexity (expected):
 *   insert     – O(log n)
 *   erase      – O(log n)
 *   find       – O(log n)
 *   getMinKey  – O(1)         (first node at level 0)
 *   getMaxKey  – O(log n)     (traverse highest levels)
 *   forEach    – O(n)
 *
 * Space: O(n) expected  (n·(1/(1-p)) ≈ 2n forward pointers)
 ******************************************************************************/
#pragma once

#include <algorithm>
#include <cstddef>
#include <utility>
#include <random>
#include <vector>

template <typename Key, typename Value>
class SkipList {
    static constexpr int MAX_LEVEL = 24;   // supports ~16 million entries
    static constexpr double PROB   = 0.5;

    // ── Node ─────────────────────────────────────────────────────────────────
    struct Node {
        Key    key;
        Value  value;
        std::vector<Node*> forward;   // forward[i] = next node at level i

        // Sentinel constructor
        explicit Node(int level) : forward(level, nullptr) {}

        // Data constructor
        Node(const Key& k, const Value& v, int level)
            : key(k), value(v), forward(level, nullptr) {}
    };

    Node*   header_;
    int     level_  = 1;   // current max level in use
    size_t  size_   = 0;

    std::mt19937 gen_{std::random_device{}()};

    // ── Random level generation (geometric distribution, p = 0.5) ────────────
    int randomLevel() {
        int lvl = 1;
        std::uniform_real_distribution<double> dis(0.0, 1.0);
        while (dis(gen_) < PROB && lvl < MAX_LEVEL) ++lvl;
        return lvl;
    }

    // ── Destroy all nodes ────────────────────────────────────────────────────
    void destroy() {
        Node* cur = header_->forward[0];
        while (cur) {
            Node* next = cur->forward[0];
            delete cur;
            cur = next;
        }
        delete header_;
    }

public:
    SkipList()  : header_(new Node(MAX_LEVEL)) {}
    ~SkipList() { destroy(); }

    SkipList(const SkipList&)            = delete;
    SkipList& operator=(const SkipList&) = delete;

    SkipList(SkipList&& o) noexcept
        : header_(o.header_), level_(o.level_), size_(o.size_), gen_(std::move(o.gen_))
    {
        o.header_ = new Node(MAX_LEVEL);
        o.level_  = 1;
        o.size_   = 0;
    }
    SkipList& operator=(SkipList&& o) noexcept {
        if (this != &o) {
            destroy();
            header_ = o.header_; level_ = o.level_; size_ = o.size_;
            gen_ = std::move(o.gen_);
            o.header_ = new Node(MAX_LEVEL); o.level_ = 1; o.size_ = 0;
        }
        return *this;
    }

    // ── Insert or update ─────────────────────────────────────────────────────
    void insert(const Key& key, const Value& value) {
        Node* update[MAX_LEVEL];
        Node* cur = header_;

        for (int i = level_ - 1; i >= 0; --i) {
            while (cur->forward[i] && cur->forward[i]->key < key)
                cur = cur->forward[i];
            update[i] = cur;
        }

        cur = cur->forward[0];
        if (cur && !(cur->key < key) && !(key < cur->key)) {
            cur->value = value;   // key exists → update
            return;
        }

        int newLvl = randomLevel();
        if (newLvl > level_) {
            for (int i = level_; i < newLvl; ++i)
                update[i] = header_;
            level_ = newLvl;
        }

        Node* nn = new Node(key, value, newLvl);
        for (int i = 0; i < newLvl; ++i) {
            nn->forward[i]     = update[i]->forward[i];
            update[i]->forward[i] = nn;
        }
        ++size_;
    }

    // ── Erase ────────────────────────────────────────────────────────────────
    bool erase(const Key& key) {
        Node* update[MAX_LEVEL];
        Node* cur = header_;

        for (int i = level_ - 1; i >= 0; --i) {
            while (cur->forward[i] && cur->forward[i]->key < key)
                cur = cur->forward[i];
            update[i] = cur;
        }

        cur = cur->forward[0];
        if (!cur || cur->key < key || key < cur->key)
            return false;   // not found

        for (int i = 0; i < level_; ++i) {
            if (update[i]->forward[i] != cur) break;
            update[i]->forward[i] = cur->forward[i];
        }
        delete cur;

        while (level_ > 1 && !header_->forward[level_ - 1])
            --level_;
        --size_;
        return true;
    }

    // ── Find ─────────────────────────────────────────────────────────────────
    Value find(const Key& key) const {
        Node* cur = header_;
        for (int i = level_ - 1; i >= 0; --i) {
            while (cur->forward[i] && cur->forward[i]->key < key)
                cur = cur->forward[i];
        }
        cur = cur->forward[0];
        if (cur && !(cur->key < key) && !(key < cur->key))
            return cur->value;
        return Value{};
    }

    // ── Min / Max ────────────────────────────────────────────────────────────
    std::pair<bool, Key> getMinKey() const {
        if (!header_->forward[0]) return std::make_pair(false, Key{});
        return std::make_pair(true, header_->forward[0]->key);
    }

    std::pair<bool, Key> getMaxKey() const {
        Node* cur = header_;
        for (int i = level_ - 1; i >= 0; --i)
            while (cur->forward[i])
                cur = cur->forward[i];
        if (cur == header_) return std::make_pair(false, Key{});
        return std::make_pair(true, cur->key);
    }

    Value getMinValue() const {
        return header_->forward[0] ? header_->forward[0]->value : Value{};
    }
    Value getMaxValue() const {
        Node* cur = header_;
        for (int i = level_ - 1; i >= 0; --i)
            while (cur->forward[i]) cur = cur->forward[i];
        return cur == header_ ? Value{} : cur->value;
    }

    bool   empty() const { return size_ == 0; }
    size_t size()  const { return size_; }

    // ── Traversal ────────────────────────────────────────────────────────────
    template <typename Func>
    void forEach(Func fn) const {
        Node* cur = header_->forward[0];
        while (cur) { fn(cur->key, cur->value); cur = cur->forward[0]; }
    }

    template <typename Func>
    void forEachReverse(Func fn) const {
        // Collect then reverse (skip lists don't have backward pointers)
        std::vector<std::pair<Key, Value>> items;
        items.reserve(size_);
        Node* cur = header_->forward[0];
        while (cur) { items.emplace_back(cur->key, cur->value); cur = cur->forward[0]; }
        for (auto it = items.rbegin(); it != items.rend(); ++it)
            fn(it->first, it->second);
    }
};
