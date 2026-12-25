#include "test_support.hpp"

#include <gtest/gtest.h>

#include <array>
#include <list>
#include <ranges>
#include <sstream>
#include <string>

using numbers = vector_under_test<int, 8>;

#if !defined(STATIC_VECTOR_TEST_REFERENCE) || defined(__cpp_lib_containers_ranges)

TEST(ranges, iterators_that_overload_the_comma) {
  int const source[]{1, 2, 3};
  numbers values;
  values.append_range(std::ranges::subrange(test_support::no_comma_iterator(source), test_support::no_comma_iterator(source + 3)));
  EXPECT_EQ(values, (numbers{1, 2, 3}));
}

TEST(ranges, append) {
  numbers values{1};
  values.append_range(std::list<int>{2, 3});
  values.append_range(std::views::iota(4, 6));
  EXPECT_EQ(values, (numbers{1, 2, 3, 4, 5}));
}

TEST(ranges, append_single_pass) {
  std::istringstream input("4 5 6");
  numbers values{1};
  values.append_range(std::ranges::istream_view<int>(input));
  EXPECT_EQ(values, (numbers{1, 4, 5, 6}));
}

TEST(ranges, insert) {
  numbers values{1, 2};
  auto inserted = values.insert_range(values.begin() + 1, std::array{7, 8});
  EXPECT_EQ(inserted - values.begin(), 1);
  EXPECT_EQ(values, (numbers{1, 7, 8, 2}));
  std::istringstream input("5 6");
  inserted = values.insert_range(values.begin(), std::ranges::istream_view<int>(input));
  EXPECT_EQ(inserted, values.begin());
  EXPECT_EQ(values, (numbers{5, 6, 1, 7, 8, 2}));
}

TEST(ranges, assign) {
  numbers values{1, 2, 3};
  values.assign_range(std::array{7, 8});
  EXPECT_EQ(values, (numbers{7, 8}));
  std::istringstream input("5");
  values.assign_range(std::ranges::istream_view<int>(input));
  EXPECT_EQ(values, (numbers{5}));
}

TEST(ranges, elements_are_converted) {
  vector_under_test<std::string, 4> values;
  values.append_range(std::array{"a", "b"});
  EXPECT_EQ(values, (vector_under_test<std::string, 4>{"a", "b"}));
}

#endif

#ifdef __cpp_lib_ranges_to_container

TEST(ranges, from_range) {
#if !defined(STATIC_VECTOR_TEST_REFERENCE) || defined(__cpp_lib_containers_ranges)
  numbers const values(std::from_range, std::list<int>{1, 2});
  EXPECT_EQ(values, (numbers{1, 2}));
#endif
  EXPECT_EQ(std::ranges::to<numbers>(std::views::iota(1, 4)), (numbers{1, 2, 3}));
}

#endif
