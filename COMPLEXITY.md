# Complexity Analysis

## Time Complexity Summary

| Operation | StdMap | AVL Tree | Skip List | Treap |
|-----------|--------|----------|-----------|-------|
| Insert | O(log n) | O(log n) worst | O(log n) expected | O(log n) expected |
| Delete | O(log n) | O(log n) worst | O(log n) expected | O(log n) expected |
| Search | O(log n) | O(log n) worst | O(log n) expected | O(log n) expected |
| Min/Max | O(log n) | O(log n) worst | O(1) min / O(log n) max | O(log n) expected |
| Traverse | O(n) | O(n) | O(n) | O(n) |

---

## Per Data Structure

### AVL Tree (`avl_tree.h`)
| Operation | Time | Space | Notes |
|-----------|------|-------|-------|
| Insert | O(log n) | O(1) extra | At most 2 rotations per insert |
| Delete | O(log n) | O(1) extra | At most O(log n) rotations |
| Search | O(log n) | O(1) | Standard BST search |
| Min/Max | O(log n) | O(1) | Left/right spine traversal |
| **Total Space** | | **O(n)** | One node per key |

**Balance invariant:** |height(left) − height(right)| ≤ 1 at every node.

### Skip List (`skip_list.h`)
| Operation | Expected | Worst Case | Space |
|-----------|----------|------------|-------|
| Insert | O(log n) | O(n) | O(log n) new pointers |
| Delete | O(log n) | O(n) | frees O(log n) pointers |
| Search | O(log n) | O(n) | O(1) |
| Min | O(1) | O(1) | head→forward[0] |
| **Total Space** | | **O(n)** expected | ~2n forward pointers (p=0.5) |

**Probabilistic guarantee:** With p=0.5, expected height = O(log n). Worst case is O(n) but astronomically unlikely.

### Treap (`treap.h`)
| Operation | Expected | Worst Case | Notes |
|-----------|----------|------------|-------|
| Insert | O(log n) | O(n) | Random priority → random BST shape |
| Delete | O(log n) | O(n) | Rotate down to leaf, delete |
| Search | O(log n) | O(n) | Standard BST search |
| **Total Space** | | **O(n)** | |

**Key insight:** Random priorities make the tree shape equivalent to a random BST, which has expected depth O(log n).

### Pairing Heap (`pairing_heap.h`)
| Operation | Amortized | Worst Case | Notes |
|-----------|-----------|------------|-------|
| Insert | O(1) | O(1) | Just merge with root |
| Find-min/max | O(1) | O(1) | Root element |
| Delete-min/max | O(log n) | O(n) | Two-pass pairing |
| Merge | O(1) | O(1) | Compare roots |
| **Total Space** | | **O(n)** | |

**vs Fibonacci Heap:** Same amortized bounds, much simpler implementation. Fibonacci has O(1) amortized decrease-key (theoretical advantage) but Pairing Heap is faster in practice.

### Segment Tree (`segment_tree.h`)
| Operation | Time | Space | Notes |
|-----------|------|-------|-------|
| Build | O(P) | O(4P) | P = max price range |
| Point Update | O(log P) | O(1) | Update volume at a price |
| Range Query | O(log P) | O(1) | Sum volume in [lo, hi] |

### Trie (`trie.h`)
| Operation | Time | Space |
|-----------|------|-------|
| Insert | O(L) | O(L) new nodes | L = symbol length |
| Exact Search | O(L) | O(1) |
| Prefix Search | O(L + K) | O(K) results | K = matching symbols |
| **Total Space** | | **O(Σ L_i)** | Sum of all symbol lengths |

### Persistent Order Book (`persistent_order_book.h`)
| Operation | Time | Space per op |
|-----------|------|--------------|
| Insert /Update | O(log n) | O(log n) new nodes (path copy) |
| Delete | O(log n) | O(log n) new nodes |
| Query version | O(log n) | O(1) |
| Rollback | O(1) | O(1) pointer copy |
| **Total Space** | | **O(n + m·log n)** | m = total mutations |

**Path-copying persistence:** Only nodes on the root-to-target path are copied; all other subtrees are shared across versions.

---

## Order Book Composite Operations

| Operation | Complexity | Breakdown |
|-----------|------------|-----------|
| Submit order (no match) | O(log n) | Tree insert + HashMap insert + DLL append |
| Submit order (k fills) | O(k · log n) | k price levels × (DLL ops + tree erase) |
| Cancel order | O(log n) | HashMap lookup O(1) + DLL remove O(1) + tree erase O(log n) |
| Best bid/ask | O(log n) | Tree min/max (or O(1) with augmented pointer) |
| Range volume query | O(log P) | Segment tree query |

---

## Space Complexity Summary

| Component | Space |
|-----------|-------|
| Order Book (one side) | O(n) orders + O(p) price levels |
| HashMap | O(n) entries |
| Segment Tree | O(P) where P = max price |
| Trie | O(Σ symbol lengths) |
| Persistent versions | O(m · log n) across m updates |
| **Total** | **O(n + P + m·log n)** |
