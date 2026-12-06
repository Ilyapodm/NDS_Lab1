#pragma once

#include "avl_tree.hpp"

#include <ostream>

template <typename Key, typename Value>
    requires serialization::Writable<Key> && serialization::Writable<Value>
std::ostream& operator<<(std::ostream& output, const AVLTree<Key, Value>& tree) {
    output << '[';
    bool first = true;
    tree.for_each(TraversalOrder::LKP, [&](const Key& key, const Value& value) {
        if (!first) {
            output << ", ";
        }
        output << key << ": " << value;
        first = false;
    });
    return output << ']';
}
