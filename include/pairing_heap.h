/*******************************************************************************
 * pairing_heap.h – Pairing Heap (simpler alternative to Fibonacci Heap)
 *
 * A self-adjusting heap using the leftmost-child / right-sibling
 * representation.  Achieves the same amortized bounds as Fibonacci heaps
 * for most operations while being far simpler to implement.
 *
 * Convention (matches std::priority_queue):
 *   PairingHeap<T>                     → max-heap  (top() = maximum)
 *   PairingHeap<T, std::greater<T>>    → min-heap  (top() = minimum)
 *
 * Complexity (amortized):
 *   push   – O(1)
 *   top    – O(1)
 *   pop    – O(log n) amortized
 *   merge  – O(1)
 *
 * Space: O(n)
 ******************************************************************************/
#pragma once

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>

template <typename T, typename Compare = std::less<T>>
class PairingHeap {
    // ── Node (leftmost-child / right-sibling) ────────────────────────────────
    struct Node {
        T      value;
        Node*  child   = nullptr;   // leftmost child
        Node*  sibling = nullptr;   // next sibling

        explicit Node(const T& v) : value(v) {}
    };

    Node*    root_ = nullptr;
    size_t   size_ = 0;
    Compare  cmp_;

    // ── Merge two trees ──────────────────────────────────────────────────────
    // The root with "better" (higher priority) value becomes the new root.
    Node* merge(Node* a, Node* b) {
        if (!a) return b;
        if (!b) return a;
        // cmp_(a, b) == true means a has *lower* priority → b should be root
        if (cmp_(a->value, b->value)) std::swap(a, b);
        b->sibling = a->child;
        a->child   = b;
        return a;
    }

    // ── Two-pass pairing (left-to-right pair, then right-to-left merge) ──────
    Node* mergePairs(Node* node) {
        if (!node || !node->sibling) return node;

        Node* a    = node;
        Node* b    = node->sibling;
        Node* rest = b->sibling;

        a->sibling = nullptr;
        b->sibling = nullptr;

        return merge(merge(a, b), mergePairs(rest));
    }

    // ── Recursive destroy ────────────────────────────────────────────────────
    void destroy(Node* n) {
        if (!n) return;
        destroy(n->child);
        destroy(n->sibling);
        delete n;
    }

public:
    PairingHeap()  = default;
    ~PairingHeap() { destroy(root_); }

    PairingHeap(const PairingHeap&)            = delete;
    PairingHeap& operator=(const PairingHeap&) = delete;

    PairingHeap(PairingHeap&& o) noexcept
        : root_(o.root_), size_(o.size_), cmp_(std::move(o.cmp_))
    { o.root_ = nullptr; o.size_ = 0; }

    PairingHeap& operator=(PairingHeap&& o) noexcept {
        if (this != &o) {
            destroy(root_);
            root_ = o.root_; size_ = o.size_; cmp_ = std::move(o.cmp_);
            o.root_ = nullptr; o.size_ = 0;
        }
        return *this;
    }

    // ── Push ─────────────────────────────────────────────────────────────────
    void push(const T& value) {
        root_ = merge(root_, new Node(value));
        ++size_;
    }

    // ── Top (peek at best element) ───────────────────────────────────────────
    const T& top() const {
        if (!root_) throw std::runtime_error("PairingHeap::top() called on empty heap");
        return root_->value;
    }

    // ── Pop (remove best element) ────────────────────────────────────────────
    void pop() {
        if (!root_) throw std::runtime_error("PairingHeap::pop() called on empty heap");
        Node* old = root_;
        root_ = mergePairs(root_->child);
        delete old;
        --size_;
    }

    // ── Merge another heap into this one (destructive) ───────────────────────
    void meld(PairingHeap& other) {
        root_ = merge(root_, other.root_);
        size_ += other.size_;
        other.root_ = nullptr;
        other.size_ = 0;
    }

    // ── Queries ──────────────────────────────────────────────────────────────
    bool   empty() const { return root_ == nullptr; }
    size_t size()  const { return size_; }
};
