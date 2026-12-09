#include "models/student.hpp"
#include "set/set.hpp"

#include <gtest/gtest.h>

#include <functional>
#include <initializer_list>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
Set<int> make_set(std::initializer_list<int> values) {
    Set<int> result;
    for (int value : values) {
        result.insert(value);
    }
    return result;
}
}  // namespace

TEST(Set, InsertFindEraseAndClear) {
    Set<int> set;
    EXPECT_TRUE(set.empty());
    EXPECT_FALSE(set.find(1));
    EXPECT_FALSE(set.erase(1));
    const int value = 1;
    EXPECT_TRUE(set.insert(value));
    EXPECT_TRUE(set.insert(2));
    EXPECT_FALSE(set.insert(2));
    EXPECT_EQ(set.size(), 2u);
    EXPECT_TRUE(set.contains(1));
    EXPECT_FALSE(set.contains(3));
    ASSERT_TRUE(set.find(2));
    EXPECT_EQ(set.find(2)->get(), 2);
    EXPECT_TRUE(set.erase(1));
    EXPECT_FALSE(set.contains(1));
    EXPECT_EQ(set.size(), 1u);
    set.clear();
    set.clear();
    EXPECT_TRUE(set.empty());
    EXPECT_EQ(set.size(), 0u);
    EXPECT_TRUE(set.insert(3));
}

TEST(Set, UnionIntersectionAndDifference) {
    const auto left = make_set({1, 2, 3});
    const auto right = make_set({3, 4});
    const auto combined = make_set({1, 2, 3, 4});
    const auto common = make_set({3});
    EXPECT_EQ(left.union_with(right), combined);
    EXPECT_EQ(right.union_with(left), combined);
    EXPECT_EQ(left.intersection_with(right), common);
    EXPECT_EQ(right.intersection_with(left), common);
    EXPECT_EQ(left.difference(right), make_set({1, 2}));
    EXPECT_EQ(right.difference(left), make_set({4}));
    EXPECT_EQ(left, make_set({1, 2, 3}));
    EXPECT_EQ(right, make_set({3, 4}));
}

TEST(Set, EmptyDisjointAndSelfOperations) {
    const Set<int> empty;
    const auto set = make_set({1, 2});
    EXPECT_EQ(set.union_with(empty), set);
    EXPECT_EQ(empty.union_with(set), set);
    EXPECT_TRUE(set.intersection_with(empty).empty());
    EXPECT_TRUE(set.intersection_with(make_set({3})).empty());
    EXPECT_EQ(set.difference(empty), set);
    EXPECT_TRUE(empty.difference(set).empty());
    EXPECT_EQ(set.union_with(set), set);
    EXPECT_EQ(set.intersection_with(set), set);
    EXPECT_TRUE(set.difference(set).empty());
}

TEST(Set, SubsetAndEqualityIgnoreInsertionOrder) {
    const auto set = make_set({1, 2, 3});
    const auto same = make_set({3, 1, 2});
    const auto subset = make_set({1, 3});
    EXPECT_EQ(set, same);
    EXPECT_NE(set, subset);
    EXPECT_TRUE(subset.is_subset_of(set));
    EXPECT_FALSE(set.is_subset_of(subset));
    EXPECT_FALSE(make_set({9}).is_subset_of(set));
    EXPECT_TRUE(Set<int>{}.is_subset_of(set));
    EXPECT_EQ(Set<int>{}, Set<int>{});
}

TEST(Set, EquivalentElementsKeepLeftRepresentative) {
    const Student original{2, "Left", "Student", 2005, 4.0};
    Set<Student> left;
    Set<Student> right;
    left.insert(original);
    right.insert(Student{2, "Right", "Student", 2004, 3.0});
    EXPECT_EQ(left, right);
    right.insert(Student{3, "Third", "Student", 2000, 5.0});
    // Exercise both choices of the larger operand used internally.
    for (int pass = 0; pass < 2; ++pass) {
        auto combined = left.union_with(right);
        auto common = left.intersection_with(right);
        ASSERT_TRUE(combined.find(original));
        ASSERT_TRUE(common.find(original));
        EXPECT_EQ(combined.find(original)->get(), original);
        EXPECT_EQ(common.find(original)->get(), original);
        left.insert(Student{4, "Fourth", "Student", 2000, 5.0});
        left.insert(Student{5, "Fifth", "Student", 2000, 5.0});
    }
    ASSERT_TRUE(right.find(original));
    EXPECT_EQ(right.find(original)->get().first_name, "Right");
}

TEST(Set, CopyAndMovePreserveIndependentContents) {
    auto source = make_set({1, 2, 3});
    Set<int> copy(source);
    Set<int> assigned;
    assigned = source;
    EXPECT_TRUE(copy.erase(1));
    EXPECT_TRUE(assigned.erase(2));
    EXPECT_EQ(source, make_set({1, 2, 3}));
    Set<int> moved(std::move(source));
    EXPECT_EQ(moved, make_set({1, 2, 3}));
    EXPECT_TRUE(source.empty());
    EXPECT_FALSE(source.key_comp());
    EXPECT_THROW(source.insert(9), std::logic_error);
    source.set_comparator(std::less<int>{});
    EXPECT_TRUE(source.insert(9));
    source = std::move(moved);
    EXPECT_EQ(source, make_set({1, 2, 3}));
    EXPECT_TRUE(moved.empty());
    EXPECT_FALSE(moved.key_comp());
}

TEST(Set, CustomComparatorControlsTraversalAndResults) {
    Set<int> left(std::greater<int>{});
    Set<int> right(std::greater<int>{});
    left.insert(1);
    right.insert(2);
    right.insert(3);
    const auto combined = left.union_with(right);
    std::vector<int> visited;
    combined.for_each([&](const int& value) { visited.push_back(value); });
    EXPECT_EQ(visited, (std::vector<int>{3, 2, 1}));
    EXPECT_EQ(combined.intersection_with(left), left);
    EXPECT_EQ(combined.difference(right), left);
}

TEST(Set, MapWhereAndReducePreserveSource) {
    const auto source = make_set({1, 2, 3, 4});
    const auto mapped = source.map([](const int& value) { return value % 2; });
    EXPECT_EQ(mapped, make_set({0, 1}));
    const auto even = source.where([](const int& value) { return value % 2 == 0; });
    EXPECT_EQ(even, make_set({2, 4}));
    EXPECT_EQ(source.reduce(5, [](int sum, const int& value) { return sum + value; }), 15);
    EXPECT_EQ(source, make_set({1, 2, 3, 4}));
}

TEST(Set, FunctionalOperationsHandleEmptySet) {
    const Set<int> empty;
    int calls = 0;
    EXPECT_TRUE(empty.map([&](const int& value) { ++calls; return value; }).empty());
    EXPECT_TRUE(empty.where([&](const int&) { ++calls; return true; }).empty());
    EXPECT_EQ(empty.reduce(7, [&](int sum, const int& value) {
        ++calls;
        return sum + value;
    }), 7);
    EXPECT_EQ(calls, 0);
}
