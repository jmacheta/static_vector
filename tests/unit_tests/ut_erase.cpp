#include "test_support.hpp"

#include <gtest/gtest.h>

#include <string>

using test_support::long_string;
using test_support::tracked;
using numbers = vector_under_test<int, 8>;
using strings = vector_under_test<std::string, 8>;

namespace {
struct non_const_equality {
  int value;
  friend bool operator==(non_const_equality &lhs, int rhs) { return lhs.value == rhs; }
};
} // namespace

TEST(erase, value_compares_non_const_elements) {
  vector_under_test<non_const_equality, 4> values;
  values.push_back({1});
  values.push_back({2});
  EXPECT_EQ(erase(values, 1), 1U);
  EXPECT_EQ(values.front().value, 2);
}

TEST(erase, one_element) {
  strings values{long_string('a'), long_string('b'), long_string('c')};
  auto const next = values.erase(values.cbegin() + 1);
  EXPECT_EQ(*next, long_string('c'));
  EXPECT_EQ(values, (strings{long_string('a'), long_string('c')}));
  auto const past_last = values.erase(values.begin() + 1);
  EXPECT_EQ(past_last, values.end());
  EXPECT_EQ(values, (strings{long_string('a')}));
}

TEST(erase, range) {
  numbers values{1, 2, 3, 4, 5};
  auto const next = values.erase(values.begin() + 1, values.begin() + 3);
  EXPECT_EQ(next - values.begin(), 1);
  EXPECT_EQ(values, (numbers{1, 4, 5}));
  auto const past_last = values.erase(values.begin() + 1, values.end());
  EXPECT_EQ(past_last, values.end());
  EXPECT_EQ(values, (numbers{1}));
}

TEST(erase, empty_range_changes_nothing) {
  tracked::reset();
  vector_under_test<tracked, 8> values{1, 2, 3};
  auto const next = values.erase(values.begin() + 1, values.begin() + 1);
  EXPECT_EQ(next - values.begin(), 1);
  EXPECT_EQ(values, (vector_under_test<tracked, 8>{1, 2, 3}));
}

TEST(erase, pop_back) {
  numbers values{1, 2};
  values.pop_back();
  EXPECT_EQ(values, (numbers{1}));
}

TEST(erase, by_value_and_predicate) {
  numbers values{1, 2, 1, 3, 1};
  EXPECT_EQ(erase(values, 1), 3U);
  EXPECT_EQ(values, (numbers{2, 3}));
  EXPECT_EQ(erase(values, 7), 0U);
  EXPECT_EQ(erase_if(values, [](int value) { return value > 2; }), 1U);
  EXPECT_EQ(values, (numbers{2}));
}

TEST(erase, every_element_is_destroyed_once) {
  tracked::reset();
  {
    vector_under_test<tracked, 8> values{1, 2, 3, 4, 5};
    values.erase(values.begin());
    EXPECT_EQ(tracked::alive, 4);
    values.erase(values.begin() + 1, values.begin() + 3);
    EXPECT_EQ(tracked::alive, 2);
  }
  EXPECT_EQ(tracked::alive, 0);
}
