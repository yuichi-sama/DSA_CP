/*******************************************************************************
 * avl_tree.h – Self-balancing AVL Tree (manually implemented)
 *
 * Template sorted container used as the primary price-level index in the
 * order book.  Guarantees O(log n) insert, erase, find, min, max.
 *
 * Complexity:
 *   insert     – O(log n)       (with at most 2 rotations)
 *   erase      – O(log n)       (with at most O(log n) rotations)
 *   find       – O(log n)
 *   getMinKey  – O(log n)       (could be O(1) with augmented pointer)
 *   getMaxKey  – O(log n)
 *   forEach    – O(n)
 *
 * Space: O(n)
 ******************************************************************************/
#pragma once

#include <algorithm>
#include <functional>
#include <utility>
#include <cstddef>

template <typename Key, typename Value>
class AVLTree {
    // ── Node ─────────────────────────────────────────────────────────────────
    struct Node {
        Key    key;
        Value  value;
        Node*  left   = nullptr;
        Node*  right  = nullptr;
        int    height = 1;

        Node(const Key& k, const Value& v) : key(k), value(v) {}
    };

    Node*  root_ = nullptr;
    size_t size_ = 0;

    // ── Height & balance helpers ─────────────────────────────────────────────
    static int height(const Node* n) { return n ? n->height : 0; }

    static int balanceFactor(const Node* n) {
        return n ? height(n->left) - height(n->right) : 0;
    }

    static void fixHeight(Node* n) {
        n->height = 1 + std::max(height(n->left), height(n->right));
    }

    // ── Rotations ────────────────────────────────────────────────────────────
    //
    //     y              x
    //    / \    right    / \
    //   x   C  ──────► A   y
    //  / \                / \
    // A   B              B   C
    //
    static Node* rotateRight(Node* y) {
        Node* x  = y->left;
        Node* B  = x->right;
        x->right = y;
        y->left  = B;
        fixHeight(y);
        fixHeight(x);
        return x;
    }

    //     x              y
    //    / \    left     / \
    //   A   y  ──────► x   C
    //      / \        / \
    //     B   C      A   B
    //
    static Node* rotateLeft(Node* x) {
        Node* y  = x->right;
        Node* B  = y->left;
        y->left  = x;
        x->right = B;
        fixHeight(x);
        fixHeight(y);
        return y;
    }

    // ── Rebalance after insert / erase ───────────────────────────────────────
    static Node* balance(Node* n) {
        if (!n) return nullptr;
        fixHeight(n);
        int bf = balanceFactor(n);

        if (bf > 1) {                        // left-heavy
            if (balanceFactor(n->left) < 0)  // left-right case
                n->left = rotateLeft(n->left);
            return rotateRight(n);           // left-left case
        }
        if (bf < -1) {                       // right-heavy
            if (balanceFactor(n->right) > 0) // right-left case
                n->right = rotateRight(n->right);
            return rotateLeft(n);            // right-right case
        }
        return n;                            // already balanced
    }

    // ── Recursive insert ─────────────────────────────────────────────────────
    Node* insertImpl(Node* n, const Key& key, const Value& value) {
        if (!n) { ++size_; return new Node(key, value); }
        if (key < n->key)
            n->left  = insertImpl(n->left,  key, value);
        else if (n->key < key)
            n->right = insertImpl(n->right, key, value);
        else
            n->value = value;   // key already exists → update value
        return balance(n);
    }

    // ── Find subtree minimum ─────────────────────────────────────────────────
    static Node* minNode(Node* n) {
        while (n && n->left) n = n->left;
        return n;
    }

    static Node* maxNode(Node* n) {
        while (n && n->right) n = n->right;
        return n;
    }

    // ── Recursive erase ──────────────────────────────────────────────────────
    Node* eraseImpl(Node* n, const Key& key, bool& erased) {
        if (!n) return nullptr;

        if (key < n->key) {
            n->left  = eraseImpl(n->left,  key, erased);
        } else if (n->key < key) {
            n->right = eraseImpl(n->right, key, erased);
        } else {
            erased = true;
            if (!n->left || !n->right) {
                Node* child = n->left ? n->left : n->right;
                delete n;
                return child;               // may be nullptr (leaf case)
            }
            // Two children: replace with in-order successor
            Node* succ = minNode(n->right);
            n->key   = succ->key;
            n->value = succ->value;
            bool dummy = false;
            n->right = eraseImpl(n->right, succ->key, dummy);
        }
        return balance(n);
    }

    // ── Recursive destroy ────────────────────────────────────────────────────
    void destroy(Node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    // ── In-order traversal helpers ───────────────────────────────────────────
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
    // ── Rule of five (move only) ─────────────────────────────────────────────
    AVLTree() = default;
    ~AVLTree() { destroy(root_); }

    AVLTree(const AVLTree&)            = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    AVLTree(AVLTree&& o) noexcept : root_(o.root_), size_(o.size_) {
        o.root_ = nullptr;  o.size_ = 0;
    }
    AVLTree& operator=(AVLTree&& o) noexcept {
        if (this != &o) { destroy(root_); root_ = o.root_; size_ = o.size_; o.root_ = nullptr; o.size_ = 0; }
        return *this;
    }

    // ── Public interface ─────────────────────────────────────────────────────
    void insert(const Key& key, const Value& value) {
        root_ = insertImpl(root_, key, value);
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
        return Value{};     // not found → default (nullptr for pointers)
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

    /// In-order traversal: fn(const Key&, Value&)
    template <typename Func>
    void forEach(Func fn) const { inOrder(root_, fn); }

    /// Reverse in-order traversal (descending keys)
    template <typename Func>
    void forEachReverse(Func fn) const { reverseInOrder(root_, fn); }
};
