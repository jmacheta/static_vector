#include "test_support.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <utility>

using numbers = vector_under_test<int, 4>;

TEST(iterators, forward) {
  numbers values{1, 2, 3};
  std::array<int, 3> const expected{1, 2, 3};
  EXPECT_TRUE(std::equal(values.begin(), values.end(), expected.begin(), expected.end()));
  EXPECT_TRUE(std::equal(values.cbegin(), values.cend(), expected.begin(), expected.end()));
  EXPECT_TRUE(std::equal(std::as_const(values).begin(), std::as_const(values).end(), expected.begin(), expected.end()));
}

TEST(iterators, reverse) {
  numbers values{1, 2, 3};
  std::array<int, 3> const expected{3, 2, 1};
  EXPECT_TRUE(std::equal(values.rbegin(), values.rend(), expected.begin(), expected.end()));
  EXPECT_TRUE(std::equal(values.crbegin(), values.crend(), expected.begin(), expected.end()));
  EXPECT_TRUE(std::equal(std::as_const(values).rbegin(), std::as_const(values).rend(), expected.begin(), expected.end()));
}

TEST(iterators, write_through) {
  numbers values{1, 2, 3};
  for(int &value : values) {
    value *= 2;
  }
  *values.rbegin() = 0;
  EXPECT_EQ(values, (numbers{2, 4, 0}));
}

TEST(iterators, empty_range) {
  numbers const values;
  EXPECT_EQ(values.begin(), values.end());
  EXPECT_EQ(values.rbegin(), values.rend());
}
