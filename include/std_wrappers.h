/*******************************************************************************
 * std_wrappers.h – MVP wrappers around std::map / std::priority_queue
 *
 * Provides the same interface as AVLTree / SkipList / Treap so that the
 * OrderBook template can be instantiated with standard-library containers
 * first (MVP), before swapping in custom data structures.
 ******************************************************************************/
#pragma once

#include <functional>
#include <map>
#include <utility>
#include <cstddef>

template <typename Key, typename Value>
class StdMapWrapper {
    std::map<Key, Value> map_;

public:
    void insert(const Key& key, const Value& value) { map_[key] = value; }

    bool erase(const Key& key) { return map_.erase(key) > 0; }

    Value find(const Key& key) const {
        auto it = map_.find(key);
        return it != map_.end() ? it->second : Value{};
    }

    std::pair<bool, Key> getMinKey() const {
        if (map_.empty()) return std::make_pair(false, Key{});
        return std::make_pair(true, map_.begin()->first);
    }

    std::pair<bool, Key> getMaxKey() const {
        if (map_.empty()) return std::make_pair(false, Key{});
        return std::make_pair(true, map_.rbegin()->first);
    }

    Value getMinValue() const { return map_.empty() ? Value{} : map_.begin()->second; }
    Value getMaxValue() const { return map_.empty() ? Value{} : map_.rbegin()->second; }

    bool   empty() const { return map_.empty(); }
    size_t size()  const { return map_.size();  }

    template <typename Func>
    void forEach(Func fn) const {
        for (auto it = map_.begin(); it != map_.end(); ++it) fn(it->first, it->second);
    }

    template <typename Func>
    void forEachReverse(Func fn) const {
        for (auto it = map_.rbegin(); it != map_.rend(); ++it)
            fn(it->first, it->second);  // already C++14 compatible
    }
};
