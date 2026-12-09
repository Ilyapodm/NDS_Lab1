#include "models/student_streams.hpp"
#include "set/set_streams.hpp"
#include "tree/tree_streams.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <functional>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
using IntTree = AVLTree<int, int>;
using ErrorCode = serialization::DeserializeErrorCode;
}  // namespace

TEST(Serialization, TreeRoundTripPreservesShapeAndValues) {
    IntTree tree;
    for (int key : {2, 1, 3}) {
        tree.insert(key, key * 10);
    }
    EXPECT_EQ(tree.serialize(), "AVL1 N 2 20 N 1 10 # # N 3 30 # #");
    auto restored = IntTree::deserialize(tree.serialize());
    ASSERT_TRUE(restored);
    EXPECT_EQ(restored->serialize(), tree.serialize());
    EXPECT_EQ(restored->size(), 3u);
    ASSERT_TRUE(restored->find(2));
    EXPECT_EQ(restored->find(2)->get(), 20);
    EXPECT_TRUE(restored->erase(1));
    EXPECT_TRUE(tree.contains(1));

    auto empty = IntTree::deserialize("  AVL1 # \n");
    ASSERT_TRUE(empty);
    EXPECT_TRUE(empty->empty());
    EXPECT_EQ(empty->serialize(), "AVL1 #");
}

TEST(Serialization, PreservesStringsWithSpecialCharacters) {
    using Tree = AVLTree<std::string, std::string>;
    Tree tree;
    for (const std::string value : {"", "#", "hello world", "a\"b\\c", "line\nbreak"}) {
        tree.insert(value, "payload:" + value);
    }
    const auto restored = Tree::deserialize(tree.serialize());
    ASSERT_TRUE(restored);
    EXPECT_EQ(restored->serialize(), tree.serialize());
    tree.for_each(TraversalOrder::LKP, [&](const std::string& key, const std::string& value) {
        const auto found = restored->find(key);
        ASSERT_TRUE(found);
        EXPECT_EQ(found->get(), value);
    });
}

TEST(Serialization, InvalidInputReturnsErrorCodeAndPosition) {
    const std::pair<std::string, ErrorCode> cases[] = {
        {"", ErrorCode::unexpected_end},
        {"2 20 # #", ErrorCode::unsupported_version},
        {"AVL1 X", ErrorCode::invalid_marker},
        {"AVL1 N wrong 20 # #", ErrorCode::invalid_value},
        {"AVL1 N 2 20 #", ErrorCode::unexpected_end},
        {"AVL1 # extra", ErrorCode::trailing_data},
        {"AVL1 N 2 20 N 3 30 # # #", ErrorCode::invalid_order},
        {"AVL1 N 2 20 N 2 99 # # #", ErrorCode::invalid_order},
        {"AVL1 N 1 10 # N 2 20 # N 3 30 # #", ErrorCode::invalid_balance}
    };
    for (const auto& [text, code] : cases) {
        SCOPED_TRACE(text);
        const auto result = IntTree::deserialize(text);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, code);
        EXPECT_LE(result.error().position, text.size());
        EXPECT_FALSE(result.error().message().empty());
    }
}

TEST(Serialization, SetRoundTripUsesKeyOnlyFormat) {
    Set<int> source;
    for (int value : {2, 1, 3}) {
        source.insert(value);
    }
    EXPECT_EQ(source.serialize(), "SET1 N 2 N 1 # # N 3 # #");
    auto restored = Set<int>::deserialize(source.serialize());
    ASSERT_TRUE(restored);
    EXPECT_EQ(*restored, source);
    EXPECT_EQ(restored->serialize(), source.serialize());
    EXPECT_TRUE(restored->erase(1));
    EXPECT_TRUE(source.contains(1));

    const auto empty = Set<int>::deserialize("SET1 #");
    ASSERT_TRUE(empty);
    EXPECT_TRUE(empty->empty());
    const auto wrong_format = Set<int>::deserialize("AVL1 #");
    ASSERT_FALSE(wrong_format);
    EXPECT_EQ(wrong_format.error().code, ErrorCode::unsupported_version);
}

TEST(Serialization, UsesExplicitComparatorWhenRestoring) {
    IntTree tree(std::greater<int>{});
    for (int key : {2, 1, 3}) {
        tree.insert(key, key * 10);
    }
    const auto restored = IntTree::deserialize(tree.serialize(), std::greater<int>{});
    ASSERT_TRUE(restored);
    EXPECT_EQ(restored->serialize(), tree.serialize());
    EXPECT_TRUE(restored->contains(1));
    const auto wrong_order = IntTree::deserialize(tree.serialize());
    ASSERT_FALSE(wrong_order);
    EXPECT_EQ(wrong_order.error().code, ErrorCode::invalid_order);
}

TEST(Serialization, PreservesFloatingPointPrecisionAndRejectsInfinity) {
    using Tree = AVLTree<int, double>;
    Tree tree;
    const double precise = std::nextafter(1.0, 2.0);
    tree.insert(1, 0.1);
    tree.insert(2, precise);
    const auto restored = Tree::deserialize(tree.serialize());
    ASSERT_TRUE(restored);
    ASSERT_TRUE(restored->find(1));
    ASSERT_TRUE(restored->find(2));
    EXPECT_EQ(restored->find(1)->get(), 0.1);
    EXPECT_EQ(restored->find(2)->get(), precise);
    tree.insert(3, std::numeric_limits<double>::infinity());
    EXPECT_THROW(tree.serialize(), std::invalid_argument);
    const auto invalid = Tree::deserialize("AVL1 N 1 nan # #");
    ASSERT_FALSE(invalid);
    EXPECT_EQ(invalid.error().code, ErrorCode::invalid_value);
}

TEST(Student, StreamRoundTripAndFailedReadPreserveDestination) {
    const Student original{17, "Ivan \"I\"", "Petrov \\ #", 2005, 4.75};
    std::stringstream stream;
    stream << original;
    Student restored;
    stream >> restored;
    ASSERT_FALSE(stream.fail());
    EXPECT_EQ(restored, original);
    for (const std::string record : {
            "0 \"Ivan\" \"Petrov\" 2005 4.5",
            "17 Ivan \"Petrov\" 2005 4.5",
            "17 \"Ivan\" \"Petrov\" 2005"}) {
        SCOPED_TRACE(record);
        std::istringstream input(record);
        input >> restored;
        EXPECT_TRUE(input.fail());
        EXPECT_EQ(restored, original);
    }
}

TEST(Serialization, PreservesCompleteStudentRecordsAndIndependentTreeKey) {
    const Student original{17, "Anna Maria", "# \"Smith\"", 2005, 4.75};
    AVLTree<int, Student> tree;
    tree.insert(99, original);
    const auto restored_tree = decltype(tree)::deserialize(tree.serialize());
    ASSERT_TRUE(restored_tree);
    ASSERT_TRUE(restored_tree->find(99));
    EXPECT_EQ(restored_tree->find(99)->get(), original);
    EXPECT_FALSE(restored_tree->contains(17));

    Set<Student> set;
    set.insert(original);
    const auto restored_set = Set<Student>::deserialize(set.serialize());
    ASSERT_TRUE(restored_set);
    ASSERT_TRUE(restored_set->find(original));
    EXPECT_EQ(restored_set->find(original)->get(), original);
}

TEST(Serialization, DisplayOutputDiffersFromStorageFormat) {
    IntTree tree;
    Set<int> set(std::greater<int>{});
    std::ostringstream output;
    output << tree << ' ' << set;
    EXPECT_EQ(output.str(), "[] {}");
    for (int key : {2, 3, 1}) {
        tree.insert(key, key * 10);
        set.insert(key);
    }
    output.str("");
    output << tree << ' ' << set;
    EXPECT_EQ(output.str(), "[1: 10, 2: 20, 3: 30] {3, 2, 1}");
}
