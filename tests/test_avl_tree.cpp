#include "tree/avl_tree.hpp"

#include <gtest/gtest.h>

#include <array>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
using IntTree = AVLTree<int, int>;

IntTree make_tree() {
    IntTree tree;
    for (int key : {4, 2, 6, 1, 3, 5, 7}) {
        tree.insert(key, key * 10);
    }
    return tree;
}

std::vector<int> keys(const IntTree& tree) {
    std::vector<int> result;
    tree.for_each(TraversalOrder::LKP, [&](const int& key, const int&) {
        result.push_back(key);
    });
    return result;
}
}  // namespace

TEST(AvlTree, InsertFindAndRejectDuplicate) {
    AVLTree<int, std::string> tree;
    EXPECT_TRUE(tree.empty());
    EXPECT_EQ(tree.size(), 0u);
    EXPECT_FALSE(tree.find(1));
    EXPECT_FALSE(tree.find_key(1));
    EXPECT_TRUE(tree.insert(2, "second"));
    const std::string first = "first";
    EXPECT_TRUE(tree.insert(1, first));
    EXPECT_FALSE(tree.insert(2, "replacement"));
    EXPECT_EQ(tree.size(), 2u);
    EXPECT_TRUE(tree.contains(1));
    EXPECT_FALSE(tree.contains(3));
    ASSERT_TRUE(tree.find(2));
    EXPECT_EQ(tree.find(2)->get(), "second");
    ASSERT_TRUE(tree.find_key(2));
    EXPECT_EQ(tree.find_key(2)->get(), 2);
}

TEST(AvlTree, ConvertsKeyArgumentsAndDoesNotConsumeReadyDuplicate) {
    AVLTree<std::string, std::string> tree;
    EXPECT_TRUE(tree.insert("name", "original"));
    std::string key = "name";
    std::string value = "replacement";
    EXPECT_FALSE(tree.insert(std::move(key), std::move(value)));
    EXPECT_EQ(key, "name");
    EXPECT_EQ(value, "replacement");
    ASSERT_TRUE(tree.find("name"));
    EXPECT_EQ(tree.find("name")->get(), "original");
}

TEST(AvlTree, EraseLeafOneChildTwoChildrenAndRoot) {
    IntTree tree;
    EXPECT_FALSE(tree.erase(99));
    for (int key : {8, 4, 12, 2, 6, 10, 14, 1}) {
        tree.insert(key, key * 10);
    }
    // These keys initially have one child, no children, and two children.
    for (int key : {2, 6, 12, 8}) {
        EXPECT_TRUE(tree.erase(key));
        EXPECT_FALSE(tree.contains(key));
    }
    EXPECT_EQ(tree.size(), 4u);
    EXPECT_EQ(keys(tree), (std::vector<int>{1, 4, 10, 14}));
    EXPECT_FALSE(tree.erase(99));
    for (int key : {1, 4, 10, 14}) {
        EXPECT_TRUE(tree.erase(key));
    }
    EXPECT_TRUE(tree.empty());
    EXPECT_EQ(tree.size(), 0u);
}

TEST(AvlTree, HandlesAllFourInsertionRotations) {
    const std::array<std::array<int, 3>, 4> orders{{
        {30, 20, 10}, {10, 20, 30}, {30, 10, 20}, {10, 30, 20}
    }};
    for (const auto& order : orders) {
        SCOPED_TRACE(::testing::PrintToString(order));
        IntTree tree;
        for (int key : order) {
            tree.insert(key, key * 10);
        }
        EXPECT_EQ(tree.serialize(), "AVL1 N 20 200 N 10 100 # # N 30 300 # #");
    }
}

TEST(AvlTree, ClearAllowsReuse) {
    auto tree = make_tree();
    tree.clear();
    tree.clear();
    EXPECT_TRUE(tree.empty());
    EXPECT_EQ(tree.size(), 0u);
    EXPECT_FALSE(tree.contains(4));
    EXPECT_TRUE(tree.insert(9, 90));
    EXPECT_EQ(tree.size(), 1u);
}

TEST(AvlTree, CopiesAreIndependent) {
    auto source = make_tree();
    IntTree copy(source);
    IntTree assigned;
    assigned.insert(99, 990);
    assigned = source;
    EXPECT_EQ(copy.serialize(), source.serialize());
    EXPECT_EQ(assigned.serialize(), source.serialize());
    EXPECT_TRUE(copy.erase(2));
    EXPECT_TRUE(assigned.with_value(4, [](int& value) { value = 400; }));
    EXPECT_TRUE(source.contains(2));
    ASSERT_TRUE(source.find(4));
    EXPECT_EQ(source.find(4)->get(), 40);
    EXPECT_FALSE(assigned.contains(99));
}

TEST(AvlTree, MoveTransfersMoveOnlyValuesAndRequiresComparatorRecovery) {
    using Tree = AVLTree<int, std::unique_ptr<int>>;
    Tree source;
    source.insert(1, std::make_unique<int>(42));
    ASSERT_TRUE(source.find(1));
    const int* original = source.find(1)->get().get();
    Tree moved(std::move(source));
    EXPECT_TRUE(source.empty());
    EXPECT_FALSE(source.key_comp());
    EXPECT_THROW(source.contains(1), std::logic_error);
    source.set_comparator(std::less<int>{});
    EXPECT_TRUE(source.insert(2, std::make_unique<int>(20)));
    source = std::move(moved);
    EXPECT_TRUE(moved.empty());
    EXPECT_FALSE(moved.key_comp());
    EXPECT_EQ(source.size(), 1u);
    EXPECT_FALSE(source.contains(2));
    ASSERT_TRUE(source.find(1));
    EXPECT_EQ(source.find(1)->get().get(), original);
    EXPECT_EQ(*source.find(1)->get(), 42);
    EXPECT_THROW(source.set_comparator(std::less<int>{}), std::logic_error);
    EXPECT_THROW((Tree(Tree::comparator_type{})), std::invalid_argument);
}

TEST(AvlTree, WithValueSupportsMutableAndConstCallbacks) {
    AVLTree<int, std::string> tree;
    tree.insert(7, "value");
    EXPECT_TRUE(tree.with_value(7, [](auto& value) { value += "!"; }));
    const auto& read_only = tree;
    std::string observed;
    EXPECT_TRUE(read_only.with_value(7, [&](const auto& value) { observed = value; }));
    EXPECT_EQ(observed, "value!");
    ASSERT_TRUE(tree.find_key(7));
    EXPECT_EQ(tree.find_key(7)->get(), 7);
    bool called = false;
    EXPECT_FALSE(tree.with_value(99, [&](auto&) { called = true; }));
    EXPECT_FALSE(called);
}

TEST(AvlTree, DfsSupportsAllSixOrders) {
    const auto tree = make_tree();
    const std::array orders{
        TraversalOrder::KLP, TraversalOrder::KPL, TraversalOrder::LPK,
        TraversalOrder::LKP, TraversalOrder::PLK, TraversalOrder::PKL
    };
    const std::array<std::vector<int>, 6> expected{{
        {4, 2, 1, 3, 6, 5, 7}, {4, 6, 7, 5, 2, 3, 1},
        {1, 3, 2, 5, 7, 6, 4}, {1, 2, 3, 4, 5, 6, 7},
        {7, 5, 6, 3, 1, 2, 4}, {7, 6, 5, 4, 3, 2, 1}
    }};
    for (std::size_t index = 0; index < orders.size(); ++index) {
        SCOPED_TRACE(index);
        std::vector<int> visited;
        tree.for_each(orders[index], [&](const int& key, const int& value) {
            visited.push_back(key);
            EXPECT_EQ(value, key * 10);
        });
        EXPECT_EQ(visited, expected[index]);
    }
}

TEST(AvlTree, BfsVisitsLevelsAndEmptyTraversalsDoNotCallVisitor) {
    const auto tree = make_tree();
    std::vector<int> visited;
    auto visitor = [&](const int& key, const int&) { visited.push_back(key); };
    tree.for_each_bfs(visitor);
    EXPECT_EQ(visited, (std::vector<int>{4, 2, 6, 1, 3, 5, 7}));
    visited.clear();
    IntTree empty;
    empty.for_each(TraversalOrder::LKP, visitor);
    empty.for_each_bfs(visitor);
    EXPECT_TRUE(visited.empty());
    EXPECT_THROW(empty.for_each(static_cast<TraversalOrder>(99), visitor),
                 std::invalid_argument);
}

TEST(AvlTree, AllOfStopsAtFirstFailure) {
    const auto tree = make_tree();
    EXPECT_TRUE(tree.all_of([](const int& key, const int& value) {
        return value == key * 10;
    }));
    int calls = 0;
    EXPECT_FALSE(tree.all_of([&](const int& key, const int&) {
        ++calls;
        return key < 3;
    }));
    EXPECT_EQ(calls, 3);
    EXPECT_TRUE(IntTree{}.all_of([](const int&, const int&) { return false; }));
}

TEST(AvlTree, RangeIncludesBothBoundsAndRejectsReversedBounds) {
    const auto tree = make_tree();
    std::vector<int> visited;
    auto visitor = [&](const int& key, const int&) { visited.push_back(key); };
    tree.for_each_range(2, 5, visitor);
    EXPECT_EQ(visited, (std::vector<int>{2, 3, 4, 5}));
    visited.clear();
    tree.for_each_range(4, 4, visitor);
    EXPECT_EQ(visited, (std::vector<int>{4}));
    visited.clear();
    tree.for_each_range(20, 30, visitor);
    EXPECT_TRUE(visited.empty());
    EXPECT_THROW(tree.for_each_range(5, 2, visitor), std::invalid_argument);
    EXPECT_TRUE(visited.empty());
}

TEST(AvlTree, CustomComparatorControlsOrderAndRange) {
    IntTree tree(std::greater<int>{});
    for (int key : {1, 2, 3, 4}) {
        tree.insert(key, key * 10);
    }
    EXPECT_EQ(keys(tree), (std::vector<int>{4, 3, 2, 1}));
    std::vector<int> visited;
    tree.for_each_range(3, 1, [&](const int& key, const int&) { visited.push_back(key); });
    EXPECT_EQ(visited, (std::vector<int>{3, 2, 1}));
}

TEST(AvlTree, MapWhereAndReducePreserveSource) {
    const auto tree = make_tree();
    auto mapped = tree.map([](const int&, const int&) { return 0; });
    EXPECT_EQ(keys(mapped), keys(tree));
    EXPECT_EQ(mapped.size(), tree.size());
    EXPECT_TRUE(mapped.all_of([](const int&, const int& value) { return value == 0; }));
    auto even = tree.where([](const int& key, const int&) { return key % 2 == 0; });
    EXPECT_EQ(keys(even), (std::vector<int>{2, 4, 6}));
    EXPECT_EQ(tree.reduce(5, [](int sum, const int&, const int& value) {
        return sum + value;
    }), 285);
    ASSERT_TRUE(tree.find(4));
    EXPECT_EQ(tree.find(4)->get(), 40);
    EXPECT_EQ(tree.size(), 7u);
    EXPECT_EQ(IntTree{}.reduce(5, [](int sum, const int&, const int& value) {
        return sum + value;
    }), 5);
}

TEST(AvlTree, SubtreeIsIndependentAndMissingRootThrows) {
    const auto tree = make_tree();
    auto branch = tree.get_subtree(2);
    EXPECT_EQ(keys(branch), (std::vector<int>{1, 2, 3}));
    EXPECT_EQ(branch.size(), 3u);
    EXPECT_TRUE(branch.erase(1));
    EXPECT_TRUE(tree.contains(1));
    EXPECT_THROW(tree.get_subtree(99), std::out_of_range);
}

TEST(AvlTree, ComparatorExceptionsLeaveContentsUnchanged) {
    bool fail = false;
    IntTree tree([&](int left, int right) {
        if (fail) {
            throw std::runtime_error("comparison failed");
        }
        return left < right;
    });
    tree.insert(2, 20);
    tree.insert(1, 10);
    const auto before = tree.serialize();
    fail = true;
    EXPECT_THROW(tree.insert(3, 30), std::runtime_error);
    EXPECT_THROW(tree.erase(1), std::runtime_error);
    EXPECT_THROW(tree.find(1), std::runtime_error);
    fail = false;
    EXPECT_EQ(tree.serialize(), before);
    EXPECT_EQ(tree.size(), 2u);
}
