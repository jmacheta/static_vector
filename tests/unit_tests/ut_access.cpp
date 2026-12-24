#include "test_support.hpp"

#include <gtest/gtest.h>

#include <utility>

using numbers = vector_under_test<int, 4>;

TEST(access, by_index) {
  numbers values{1, 2, 3};
  values[1] = 5;
  values.at(2) = 6;
  EXPECT_EQ(values, (numbers{1, 5, 6}));
  EXPECT_EQ(std::as_const(values)[1], 5);
  EXPECT_EQ(std::as_const(values).at(2), 6);
}

TEST(access, at_checks_the_size_and_not_the_capacity) {
  numbers values{1, 2, 3};
  EXPECT_OUT_OF_RANGE(static_cast<void>(values.at(3)));
  EXPECT_OUT_OF_RANGE(static_cast<void>(std::as_const(values).at(3)));
}

TEST(access, front_and_back) {
  numbers values{1, 2, 8};
  EXPECT_EQ(std::as_const(values).front(), 1);
  EXPECT_EQ(std::as_const(values).back(), 8);
  values.front() = 7;
  values.back() = 9;
  EXPECT_EQ(values, (numbers{7, 2, 9}));
}

TEST(access, data_is_contiguous) {
  numbers values{1, 2, 3};
  for(numbers::size_type i = 0; i != values.size(); ++i) {
    EXPECT_EQ(values.data() + i, &values[i]);
    EXPECT_EQ(std::as_const(values).data() + i, &values[i]);
  }
}
