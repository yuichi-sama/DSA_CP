/*******************************************************************************
 * persistent_order_book.h – Persistent (versioned) BST for order book snapshots
 *
 * Implements path-copying persistence: every insert/erase creates a new root
 * while sharing unchanged subtrees with previous versions.
 *
 * This is a SEPARATE DEMO MODULE (not integrated into the live matching engine)
 * to demonstrate the persistent data structure concept.
 *
 * Complexity:
 *   insert   – O(log n)   (creates O(log n) new nodes via path copy)
 *   erase    – O(log n)
 *   query    – O(log n)
 *   rollback – O(1)       (just index into version array)
 *
 * Space: O(n · log n) across all versions (shared subtrees)
 ******************************************************************************/
#pragma once

#include <vector>
#include <utility>
#include <functional>
#include <iostream>
#include <iomanip>
#include <string>

class PersistentOrderBook {
    // ── Immutable BST node (shared across versions via path copying) ─────────
    struct Node {
        int   price;
        int   volume;
        Node* left;
        Node* right;

        Node(int p, int v, Node* l = nullptr, Node* r = nullptr)
            : price(p), volume(v), left(l), right(r) {}
    };

    std::vector<Node*>      versions_;       // root of each version
    std::vector<std::string> descriptions_;  // human-readable version labels
    std::vector<Node*>      allocated_;      // all nodes (for cleanup)

    // ── Path-copying insert ──────────────────────────────────────────────────
    Node* insertImpl(Node* root, int price, int volume) {
        if (!root) {
            Node* n = new Node(price, volume);
            allocated_.push_back(n);
            return n;
        }
        if (price < root->price) {
            Node* n = new Node(root->price, root->volume,
                               insertImpl(root->left, price, volume),
                               root->right);
            allocated_.push_back(n);
            return n;
        }
        if (price > root->price) {
            Node* n = new Node(root->price, root->volume,
                               root->left,
                               insertImpl(root->right, price, volume));
            allocated_.push_back(n);
            return n;
        }
        // Price exists → update volume (new node, preserving children)
        Node* n = new Node(root->price, volume, root->left, root->right);
        allocated_.push_back(n);
        return n;
    }

    // ── Path-copying erase ───────────────────────────────────────────────────
    Node* findMin(Node* n) const {
        while (n && n->left) n = n->left;
        return n;
    }

    Node* eraseImpl(Node* root, int price) {
        if (!root) return nullptr;
        if (price < root->price) {
            Node* n = new Node(root->price, root->volume,
                               eraseImpl(root->left, price),
                               root->right);
            allocated_.push_back(n);
            return n;
        }
        if (price > root->price) {
            Node* n = new Node(root->price, root->volume,
                               root->left,
                               eraseImpl(root->right, price));
            allocated_.push_back(n);
            return n;
        }
        // Found the node to delete
        if (!root->left)  return root->right;
        if (!root->right) return root->left;

        Node* succ = findMin(root->right);
        Node* n = new Node(succ->price, succ->volume,
                           root->left,
                           eraseImpl(root->right, succ->price));
        allocated_.push_back(n);
        return n;
    }

    // ── Query helpers ────────────────────────────────────────────────────────
    std::pair<bool, int> queryImpl(Node* root, int price) const {
        if (!root) return std::make_pair(false, 0);
        if (price < root->price) return queryImpl(root->left, price);
        if (price > root->price) return queryImpl(root->right, price);
        return std::make_pair(true, root->volume);
    }

    void inOrder(Node* n, std::function<void(int, int)>& fn) const {
        if (!n) return;
        inOrder(n->left, fn);
        fn(n->price, n->volume);
        inOrder(n->right, fn);
    }

public:
    PersistentOrderBook() {
        versions_.push_back(nullptr);   // version 0 = empty
        descriptions_.push_back("Initial empty state");
    }

    ~PersistentOrderBook() {
        for (auto* n : allocated_) delete n;
    }

    PersistentOrderBook(const PersistentOrderBook&)            = delete;
    PersistentOrderBook& operator=(const PersistentOrderBook&) = delete;

    // ── Mutators (create new version) ────────────────────────────────────────

    /// Insert or update a price level. Returns the new version number.
    size_t insert(int price, int volume, const std::string& desc = "") {
        Node* newRoot = insertImpl(versions_.back(), price, volume);
        versions_.push_back(newRoot);
        descriptions_.push_back(desc.empty()
            ? "Insert price=" + std::to_string(price) + " vol=" + std::to_string(volume)
            : desc);
        return versions_.size() - 1;
    }

    /// Erase a price level. Returns the new version number.
    size_t erase(int price, const std::string& desc = "") {
        Node* newRoot = eraseImpl(versions_.back(), price);
        versions_.push_back(newRoot);
        descriptions_.push_back(desc.empty()
            ? "Erase price=" + std::to_string(price)
            : desc);
        return versions_.size() - 1;
    }

    // ── Queries ──────────────────────────────────────────────────────────────

    /// Query volume at a price in a specific version.
    std::pair<bool, int> query(int price, size_t version) const {
        if (version >= versions_.size()) return std::make_pair(false, 0);
        return queryImpl(versions_[version], price);
    }

    /// Query in the latest version.
    std::pair<bool, int> query(int price) const {
        return queryImpl(versions_.back(), price);
    }

    // ── Rollback ─────────────────────────────────────────────────────────────

    /// Rollback to a previous version (creates a new version pointing to old root).
    size_t rollback(size_t version) {
        if (version >= versions_.size()) version = versions_.size() - 1;
        versions_.push_back(versions_[version]);
        descriptions_.push_back("Rollback to version " + std::to_string(version));
        return versions_.size() - 1;
    }

    // ── Version info ─────────────────────────────────────────────────────────
    size_t currentVersion()  const { return versions_.size() - 1; }
    size_t versionCount()    const { return versions_.size(); }

    const std::string& versionDescription(size_t v) const {
        return descriptions_.at(v);
    }

    // ── Print version snapshot ───────────────────────────────────────────────
    void printVersion(size_t version) const {
        if (version >= versions_.size()) {
            std::cout << "  Invalid version\n";
            return;
        }
        std::cout << "  Version " << version << ": " << descriptions_[version] << "\n";
        std::function<void(int, int)> printer = [](int price, int vol) {
            std::cout << "    Price: " << std::setw(6) << price
                      << "  Volume: " << vol << "\n";
        };
        inOrder(versions_[version], printer);
        if (!versions_[version])
            std::cout << "    (empty)\n";
    }

    // ── Traverse a specific version ──────────────────────────────────────────
    void forEach(size_t version, std::function<void(int, int)> fn) const {
        if (version >= versions_.size()) return;
        inOrder(versions_[version], fn);
    }
};
