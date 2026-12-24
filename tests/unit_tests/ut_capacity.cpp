#include "test_support.hpp"

#include <gtest/gtest.h>

#include <string>

using test_support::long_string;
using test_support::tracked;
using numbers = vector_under_test<int, 8>;
using strings = vector_under_test<std::string, 8>;

namespace {
struct not_assignable {
  int const value = 3;
};

#ifdef __cpp_exceptions
// Throws on the construction that brings the countdown to zero.
struct fragile {
  struct failure {};
  static inline int alive = 0;
  static inline int countdown = 0;

  fragile() { construct(); }
  fragile(fragile const & /*other*/) { construct(); }
  fragile &operator=(fragile const &) = default;
  ~fragile() { --alive; }

private:
  static void construct() {
    if(--countdown == 0) {
      throw failure{};
    }
    ++alive;
  }
};
#endif
} // namespace

TEST(capacity, size_and_empty) {
  numbers values;
  EXPECT_TRUE(values.empty());
  values.push_back(1);
  EXPECT_FALSE(values.empty());
  EXPECT_EQ(values.size(), 1U);
}

TEST(capacity, reserve_and_shrink_keep_the_elements) {
  numbers values{1, 2};
  values.reserve(8);
  EXPECT_GE(values.capacity(), 8U);
  values.shrink_to_fit();
  EXPECT_EQ(values, (numbers{1, 2}));
}

TEST(capacity, resize) {
  numbers values{1, 2, 3};
  values.resize(5);
  EXPECT_EQ(values, (numbers{1, 2, 3, 0, 0}));
  values.resize(2);
  EXPECT_EQ(values, (numbers{1, 2}));
  values.resize(4, 9);
  EXPECT_EQ(values, (numbers{1, 2, 9, 9}));
  values.resize(1, 9);
  EXPECT_EQ(values, (numbers{1}));
  values.resize(1);
  EXPECT_EQ(values, (numbers{1}));
}

TEST(capacity, resize_with_a_value_from_the_container) {
  strings values{long_string('a'), long_string('b')};
  values.resize(4, values[0]);
  EXPECT_EQ(values, (strings{long_string('a'), long_string('b'), long_string('a'), long_string('a')}));
}

TEST(capacity, resize_needs_no_assignment) {
  vector_under_test<not_assignable, 4> values(3);
  values.resize(1);
  values.resize(2);
  EXPECT_EQ(values.back().value, 3);
}

#ifdef __cpp_exceptions
TEST(capacity, resize_that_throws_has_no_effects) {
  {
    fragile const value;
    vector_under_test<fragile, 8> values;
    values.reserve(8);
    values.resize(2);
    fragile::countdown = 3;
    EXPECT_THROW(values.resize(6), fragile::failure);
    EXPECT_EQ(values.size(), 2U);
    fragile::countdown = 3;
    EXPECT_THROW(values.resize(6, value), fragile::failure);
    EXPECT_EQ(values.size(), 2U);
    EXPECT_EQ(fragile::alive, 3);
  }
  EXPECT_EQ(fragile::alive, 0);
}
#endif

TEST(capacity, resize_and_clear_destroy_the_elements) {
  tracked::reset();
  vector_under_test<tracked, 8> values{1, 2, 3, 4};
  values.resize(3);
  EXPECT_EQ(tracked::alive, 3);
  values.pop_back();
  EXPECT_EQ(tracked::alive, 2);
  values.clear();
  EXPECT_EQ(tracked::alive, 0);
  EXPECT_TRUE(values.empty());
}
