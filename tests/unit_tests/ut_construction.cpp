#include "test_support.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstring>
#include <list>
#include <memory>
#include <new>
#include <string>
#include <utility>

using test_support::long_string;
using test_support::tracked;
using numbers = vector_under_test<int, 8>;
using strings = vector_under_test<std::string, 8>;

namespace {
// The compiler knows the default member initializers only after the end of the outer class.
struct outer {
  struct aggregate {
    int value = 7;
  };
  struct with_constructors {
    int value = 7;
    with_constructors() = default;
    explicit with_constructors(int initial) : value(initial) {}
  };
  vector_under_test<aggregate, 4> aggregates;
  vector_under_test<with_constructors, 4> others;
};
} // namespace

TEST(construction, elements_of_a_nested_type) {
  outer object;
  object.aggregates.resize(2);
  object.others.resize(2);
  object.others.emplace_back(8);
  EXPECT_EQ(object.aggregates.back().value, 7);
  EXPECT_EQ(object.others.front().value, 7);
  EXPECT_EQ(object.others.back().value, 8);
}

TEST(construction, default_is_empty) {
  numbers const values;
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(values.size(), 0U);
}

TEST(construction, count_value_initializes) {
  alignas(numbers) std::byte memory[sizeof(numbers)];
  std::memset(memory, 0xAA, sizeof(memory));
  auto *const values = ::new(static_cast<void *>(memory)) numbers(5);
  EXPECT_EQ(*values, (numbers{0, 0, 0, 0, 0}));
  std::destroy_at(values);
}

TEST(construction, count_and_value) {
  EXPECT_EQ(numbers(3, 7), (numbers{7, 7, 7}));
  EXPECT_EQ(strings(2, long_string('a')), (strings{long_string('a'), long_string('a')}));
  EXPECT_TRUE(numbers(0, 7).empty());
}

TEST(construction, iterator_pair) {
  std::list<int> const source{1, 2, 3};
  EXPECT_EQ(numbers(source.begin(), source.end()), (numbers{1, 2, 3}));
}

TEST(construction, single_pass_iterators) {
  int position = 1;
  numbers const values(test_support::single_pass_iterator(position, 4), test_support::single_pass_iterator{});
  EXPECT_EQ(values, (numbers{1, 2, 3}));
}

TEST(construction, copy) {
  strings const source{long_string('a'), long_string('b')};
  strings const copy(source);
  EXPECT_EQ(copy, source);
  EXPECT_NE(copy.data(), source.data());
}

TEST(construction, move_empties_the_source) {
  strings source{long_string('a'), long_string('b')};
  strings const moved(std::move(source));
  EXPECT_EQ(moved, (strings{long_string('a'), long_string('b')}));
  EXPECT_TRUE(source.empty());
}

TEST(construction, move_of_move_only_elements) {
  vector_under_test<std::unique_ptr<int>, 4> source;
  source.push_back(std::make_unique<int>(5));
  auto const moved = std::move(source);
  ASSERT_EQ(moved.size(), 1U);
  EXPECT_EQ(*moved[0], 5);
}

TEST(construction, every_element_is_destroyed_once) {
  tracked::reset();
  {
    vector_under_test<tracked, 8> values(3);
    EXPECT_EQ(tracked::alive, 3);
    vector_under_test<tracked, 8> const copy(values);
    EXPECT_EQ(tracked::alive, 6);
    vector_under_test<tracked, 8> const moved(std::move(values));
    EXPECT_EQ(tracked::alive, 6);
  }
  EXPECT_EQ(tracked::alive, 0);
}
