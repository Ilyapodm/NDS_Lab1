#pragma once

#include <stdexcept>
#include <utility>
#include "set.hpp"

template <typename T>
Set<T>::Set(comparator_type comp) : tree_(std::move(comp)) {}

template <typename T>
Set<T>::Set(const Set& other, comparator_type comp) requires (std::is_copy_constructible_v<T>)
    : tree_(other.tree_, std::move(comp)) {}

template <typename T>
Set<T>::Set(tree_type&& tree) noexcept : tree_(std::move(tree)) {}

template <typename T>
void Set<T>::set_comparator(comparator_type comp) {
    tree_.set_comparator(std::move(comp));
}

template <typename T>
const typename Set<T>::comparator_type& Set<T>::key_comp() const noexcept {
    return tree_.key_comp();
}

template <typename T>
void Set<T>::require_comparator() const {
    if (!key_comp()) {
        throw std::logic_error("set has no comparator; call set_comparator after moving");
    }
}

template <typename T>
template <typename U>
    requires std::constructible_from<T, U&&>  // Can construct T from U; the tree normalizes non-T keys once.
bool Set<T>::insert(U&& value) {
    return tree_.insert(std::forward<U>(value), avl_detail::Empty{});
}

template <typename T>
bool Set<T>::erase(const T& key) { return tree_.erase(key); }

template <typename T>
bool Set<T>::contains(const T& key) const { return tree_.contains(key); }

template <typename T>
typename Set<T>::find_result Set<T>::find(const T& key) const { return tree_.find_key(key); }

template <typename T>
std::size_t Set<T>::size() const noexcept { return tree_.size(); }

template <typename T>
bool Set<T>::empty() const noexcept { return tree_.empty(); }

template <typename T>
void Set<T>::clear() noexcept { tree_.clear(); }

template <typename T>
template <typename Visitor> requires std::invocable<Visitor&, const T&>
void Set<T>::for_each(Visitor&& visitor) const {
    tree_.for_each(TraversalOrder::LKP, [&](const T& key, const avl_detail::Empty&) {
        std::invoke(visitor, key);
    });
}

template <typename T>
Set<T> Set<T>::union_with(const Set& other) const requires std::is_copy_constructible_v<T> {
    require_comparator();
    other.require_comparator();
    if (size() >= other.size()) {
        Set result(*this);
        other.for_each([&](const T& value) { result.insert(value); });
        return result;
    }
    Set result(other, key_comp());
    for_each([&](const T& value) {
        // Copying the larger right tree must not change which representative wins.
        result.erase(value);
        result.insert(value);
    });
    return result;
}

template <typename T>
Set<T> Set<T>::intersection_with(const Set& other) const
    requires std::is_copy_constructible_v<T> {
    require_comparator();
    other.require_comparator();
    Set result(key_comp());
    if (size() <= other.size()) {
        for_each([&](const T& value) {
            if (other.contains(value)) {
                result.insert(value);
            }
        });
    } else {
        other.for_each([&](const T& value) {
            if (auto original = find(value)) {
                result.insert(original->get());
            }
        });
    }
    return result;
}

template <typename T>
Set<T> Set<T>::difference(const Set& other) const requires std::is_copy_constructible_v<T> {
    require_comparator();
    other.require_comparator();
    Set result(key_comp());
    for_each([&](const T& value) {
        if (!other.contains(value)) {
            result.insert(value);
        }
    });
    return result;
}

template <typename T>
bool Set<T>::is_subset_of(const Set& other) const {
    require_comparator();
    other.require_comparator();
    if (size() > other.size()) {
        return false;
    }
    return tree_.all_of([&](const T& key, const avl_detail::Empty&) {
        return other.contains(key);
    });
}

template <typename T>
bool Set<T>::operator==(const Set& other) const {
    require_comparator();
    other.require_comparator();
    return size() == other.size() && is_subset_of(other);
}

template <typename T>
bool Set<T>::operator!=(const Set& other) const { return !(*this == other); }

template <typename T>
template <typename Mapper>
    requires (std::is_move_constructible_v<T> || std::is_copy_constructible_v<T>)
          && std::invocable<Mapper&, const T&>
          && std::same_as<std::invoke_result_t<Mapper&, const T&>, T>
Set<T> Set<T>::map(Mapper&& mapper) const {
    require_comparator();
    Set result(key_comp());
    for_each([&](const T& value) {
        T mapped = std::invoke(mapper, value);
        // Reinsertion restores order; the first mapped representative wins collisions.
        result.insert(std::move_if_noexcept(mapped));
    });
    return result;
}

template <typename T>
template <typename Predicate>
    requires std::is_copy_constructible_v<T> && std::predicate<Predicate&, const T&>
Set<T> Set<T>::where(Predicate&& predicate) const {
    return Set(tree_.where([&](const T& key, const avl_detail::Empty&) {
        return std::invoke(predicate, key);
    }));
}

template <typename T>
template <typename Accumulator, typename Reducer>
    requires std::invocable<Reducer&, Accumulator&&, const T&>
          && std::assignable_from<Accumulator&,
               std::invoke_result_t<Reducer&, Accumulator&&, const T&>>
Accumulator Set<T>::reduce(Accumulator initial, Reducer&& reducer) const {
    for_each([&](const T& value) {
        initial = std::invoke(reducer, std::move(initial), value);
    });
    return std::move_if_noexcept(initial);
}

template <typename T>
std::string Set<T>::serialize() const requires serialization::Writable<T> {
    return tree_.serialize();
}

template <typename T>
typename Set<T>::deserialize_result Set<T>::deserialize(std::string_view data, comparator_type comp)
    requires serialization::Readable<T> {
    auto tree = tree_type::deserialize(data, std::move(comp));
    if (!tree) {
        return std::unexpected(tree.error());
    }
    return Set(std::move(*tree));
}

template <typename T>
typename Set<T>::deserialize_result Set<T>::deserialize(std::string_view data)
    requires (serialization::Readable<T> && avl_detail::DefaultOrdered<T>) {
    return deserialize(data, comparator_type{std::less<T>{}});
}
