#include "test_support.hpp"

#include <gtest/gtest.h>

#include <compare>
#include <limits>
#include <type_traits>

using numbers = vector_under_test<int, 4>;

namespace {
struct only_less {
  int value;
  friend bool operator<(only_less lhs, only_less rhs) { return lhs.value < rhs.value; }
};
} // namespace

TEST(comparison, equality) {
  numbers const values{1, 2};
  EXPECT_TRUE(values == (numbers{1, 2}));
  EXPECT_FALSE(values == (numbers{1, 3}));
  EXPECT_FALSE(values == (numbers{1}));
  EXPECT_TRUE(values != (numbers{1, 2, 3}));
}

TEST(comparison, order) {
  EXPECT_TRUE((numbers{1, 2}) < (numbers{1, 3}));
  EXPECT_TRUE((numbers{1, 2}) < (numbers{1, 2, 0}));
  EXPECT_TRUE((numbers{2}) > (numbers{1, 9}));
  EXPECT_EQ((numbers{1, 2}) <=> (numbers{1, 2}), std::strong_ordering::equal);
}

TEST(comparison, category_follows_the_element) {
  using floats = vector_under_test<double, 4>;
  static_assert(std::is_same_v<decltype(floats{} <=> floats{}), std::partial_ordering>);
  floats const undefined{std::numeric_limits<double>::quiet_NaN()};
  EXPECT_EQ(undefined <=> undefined, std::partial_ordering::unordered);
}

TEST(comparison, elements_with_less_only) {
  using container = vector_under_test<only_less, 4>;
  container const small{only_less{1}, only_less{2}};
  container const large{only_less{1}, only_less{3}};
  EXPECT_TRUE(small < large);
  EXPECT_TRUE(large > small);
  EXPECT_EQ(small <=> small, std::weak_ordering::equivalent);
}
