/*******************************************************************************
 * treap.h – Randomized Treap (BST on key, max-heap on random priority)
 *
 * Each node receives a uniformly random integer priority at insertion.
 * BST property is maintained on keys; max-heap property on priorities.
 * The resulting tree shape is equivalent to a random BST ⇒ expected O(log n).
 *
 * Uses rotations (not split/merge) to maintain heap property, which is
 * analogous to AVL and makes comparison more meaningful.
 *
 * Complexity (expected):
 *   insert     – O(log n)
 *   erase      – O(log n)
 *   find       – O(log n)
 *   getMinKey  – O(log n)
 *   getMaxKey  – O(log n)
 *   forEach    – O(n)
 *
 * Space: O(n)
 ******************************************************************************/
#pragma once

#include <cstddef>
#include <functional>
#include <utility>
#include <random>

template <typename Key, typename Value>
class Treap {
    // ── Node ─────────────────────────────────────────────────────────────────
    struct Node {
        Key    key;
        Value  value;
        int    priority;      // random heap priority (higher = closer to root)
        Node*  left  = nullptr;
        Node*  right = nullptr;

        Node(const Key& k, const Value& v, int p)
            : key(k), value(v), priority(p) {}
    };

    Node*  root_ = nullptr;
    size_t size_ = 0;

    std::mt19937 gen_{std::random_device{}()};
    std::uniform_int_distribution<int> dist_{0, std::numeric_limits<int>::max()};

    // ── Rotations ────────────────────────────────────────────────────────────
    static Node* rotateRight(Node* t) {
        Node* s  = t->left;
        t->left  = s->right;
        s->right = t;
        return s;
    }

    static Node* rotateLeft(Node* t) {
        Node* s  = t->right;
        t->right = s->left;
        s->left  = t;
        return s;
    }

    // ── Recursive insert ─────────────────────────────────────────────────────
    Node* insertImpl(Node* t, const Key& key, const Value& value, int prio) {
        if (!t) { ++size_; return new Node(key, value, prio); }

        if (key < t->key) {
            t->left = insertImpl(t->left, key, value, prio);
            if (t->left->priority > t->priority)
                t = rotateRight(t);          // restore heap property
        } else if (t->key < key) {
            t->right = insertImpl(t->right, key, value, prio);
            if (t->right->priority > t->priority)
                t = rotateLeft(t);
        } else {
            t->value = value;                // key exists → update
        }
        return t;
    }

    // ── Recursive erase ──────────────────────────────────────────────────────
    // Rotate the target node downward until it becomes a leaf, then delete.
    Node* eraseImpl(Node* t, const Key& key, bool& erased) {
        if (!t) return nullptr;

        if (key < t->key) {
            t->left  = eraseImpl(t->left,  key, erased);
        } else if (t->key < key) {
            t->right = eraseImpl(t->right, key, erased);
        } else {
            erased = true;
            // Leaf → just delete
            if (!t->left && !t->right) { delete t; return nullptr; }
            // Rotate so the child with higher priority becomes parent
            if (!t->left || (t->right && t->right->priority > t->left->priority)) {
                t = rotateLeft(t);
                t->left  = eraseImpl(t->left,  key, erased);
            } else {
                t = rotateRight(t);
                t->right = eraseImpl(t->right, key, erased);
            }
        }
        return t;
    }

    // ── Helpers ──────────────────────────────────────────────────────────────
    static Node* minNode(Node* n) { while (n && n->left)  n = n->left;  return n; }
    static Node* maxNode(Node* n) { while (n && n->right) n = n->right; return n; }

    void destroy(Node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    template <typename Func>
    void inOrder(Node* n, Func& fn) const {
        if (!n) return;
        inOrder(n->left, fn);
        fn(n->key, n->value);
        inOrder(n->right, fn);
    }

    template <typename Func>
    void reverseInOrder(Node* n, Func& fn) const {
        if (!n) return;
        reverseInOrder(n->right, fn);
        fn(n->key, n->value);
        reverseInOrder(n->left, fn);
    }

public:
    Treap()  = default;
    ~Treap() { destroy(root_); }

    Treap(const Treap&)            = delete;
    Treap& operator=(const Treap&) = delete;

    Treap(Treap&& o) noexcept
        : root_(o.root_), size_(o.size_), gen_(std::move(o.gen_)), dist_(o.dist_)
    { o.root_ = nullptr; o.size_ = 0; }

    Treap& operator=(Treap&& o) noexcept {
        if (this != &o) {
            destroy(root_);
            root_ = o.root_; size_ = o.size_;
            gen_ = std::move(o.gen_); dist_ = o.dist_;
            o.root_ = nullptr; o.size_ = 0;
        }
        return *this;
    }

    // ── Public interface ─────────────────────────────────────────────────────
    void insert(const Key& key, const Value& value) {
        root_ = insertImpl(root_, key, value, dist_(gen_));
    }

    bool erase(const Key& key) {
        bool erased = false;
        root_ = eraseImpl(root_, key, erased);
        if (erased) --size_;
        return erased;
    }

    Value find(const Key& key) const {
        Node* cur = root_;
        while (cur) {
            if (key < cur->key)       cur = cur->left;
            else if (cur->key < key)  cur = cur->right;
            else                      return cur->value;
        }
        return Value{};
    }

    std::pair<bool, Key> getMinKey() const {
        Node* m = minNode(root_);
        return m ? std::make_pair(true, m->key) : std::make_pair(false, Key{});
    }
    std::pair<bool, Key> getMaxKey() const {
        Node* m = maxNode(root_);
        return m ? std::make_pair(true, m->key) : std::make_pair(false, Key{});
    }
    Value getMinValue() const { Node* m = minNode(root_); return m ? m->value : Value{}; }
    Value getMaxValue() const { Node* m = maxNode(root_); return m ? m->value : Value{}; }

    bool   empty() const { return size_ == 0; }
    size_t size()  const { return size_; }

    template <typename Func>
    void forEach(Func fn) const { inOrder(root_, fn); }

    template <typename Func>
    void forEachReverse(Func fn) const { reverseInOrder(root_, fn); }
};
