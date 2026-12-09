#pragma once

#include "tree/avl_tree.hpp"

#include <concepts>
#include <cstddef>
#include <expected>
#include <functional>
#include <string>
#include <string_view>
#include <type_traits>

template <typename T>
class Set {
    using tree_type = AVLTree<T, avl_detail::Empty>;

public:
    using value_type = T;
    using comparator_type = typename tree_type::comparator_type;
    using find_result = typename tree_type::find_key_result;
    using deserialize_result = std::expected<Set, serialization::DeserializeError>;

    Set() requires avl_detail::DefaultOrdered<T> = default;
    explicit Set(comparator_type comp);
    Set(const Set&) requires std::is_copy_constructible_v<T> = default;
    Set& operator=(const Set&) requires std::is_copy_constructible_v<T> = default;
    Set(Set&&) noexcept = default;
    Set& operator=(Set&&) noexcept = default;

    void set_comparator(comparator_type comp);
    const comparator_type& key_comp() const noexcept;

    template <typename U>
        requires std::constructible_from<T, U&&>
    bool insert(U&& value);
    bool erase(const T& key);
    bool contains(const T& key) const;
    find_result find(const T& key) const;
    std::size_t size() const noexcept;
    bool empty() const noexcept;
    void clear() noexcept;

    template <typename Visitor> requires std::invocable<Visitor&, const T&>
    void for_each(Visitor&& visitor) const;

    template <typename Mapper>
        requires (std::is_move_constructible_v<T> || std::is_copy_constructible_v<T>)
              && std::invocable<Mapper&, const T&>
              && std::same_as<std::invoke_result_t<Mapper&, const T&>, T>
    Set map(Mapper&& mapper) const;

    template <typename Predicate>
        requires std::is_copy_constructible_v<T> && std::predicate<Predicate&, const T&>
    Set where(Predicate&& predicate) const;

    template <typename Accumulator, typename Reducer>
        requires std::invocable<Reducer&, Accumulator&&, const T&>
              && std::assignable_from<Accumulator&,
                   std::invoke_result_t<Reducer&, Accumulator&&, const T&>>
    Accumulator reduce(Accumulator initial, Reducer&& reducer) const;

    std::string serialize() const requires serialization::Writable<T>;
    static deserialize_result deserialize(std::string_view data, comparator_type comp)
        requires serialization::Readable<T>;
    static deserialize_result deserialize(std::string_view data)
        requires (serialization::Readable<T> && avl_detail::DefaultOrdered<T>);

    // Both operands must define the same order and equivalence. On a collision,
    // union/intersection retain the left operand's stored representative.
    Set union_with(const Set& other) const requires std::is_copy_constructible_v<T>;
    Set intersection_with(const Set& other) const requires std::is_copy_constructible_v<T>;
    Set difference(const Set& other) const requires std::is_copy_constructible_v<T>;
    bool is_subset_of(const Set& other) const;
    bool operator==(const Set& other) const;
    bool operator!=(const Set& other) const;

private:
    Set(const Set& other, comparator_type comp) requires (std::is_copy_constructible_v<T>);
    explicit Set(tree_type&& tree) noexcept;
    void require_comparator() const;
    tree_type tree_;
};

#include "set.tpp"
