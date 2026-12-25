#include "test_support.hpp"

#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <ranges>
#include <sstream>
#include <string>
#include <utility>

using test_support::long_string;
using test_support::single_pass_iterator;
using numbers = ecpp::static_vector<int, 4>;
using strings = ecpp::static_vector<std::string, 4>;

namespace {
constexpr std::array<int, 5> too_many{1, 2, 3, 4, 5};
constexpr auto huge = std::numeric_limits<std::size_t>::max();
} // namespace

TEST(static_capacity, is_the_template_argument) {
  EXPECT_EQ(numbers{}.capacity(), 4U);
  EXPECT_EQ(numbers{}.max_size(), 4U);
}

TEST(static_capacity, exactly_full_is_allowed) {
  EXPECT_EQ(numbers(4).size(), 4U);
  EXPECT_EQ(numbers(4, 1).size(), 4U);
  EXPECT_EQ(numbers(too_many.begin(), too_many.begin() + 4).size(), 4U);
  int position = 0;
  EXPECT_EQ(numbers(single_pass_iterator(position, 4), single_pass_iterator{}).size(), 4U);
  numbers values{1, 2, 3};
  values.reserve(4);
  values.push_back(4);
  EXPECT_EQ(values, (numbers{1, 2, 3, 4}));
}

TEST(static_capacity, constructors_throw) {
  EXPECT_LENGTH_ERROR(numbers(5));
  EXPECT_LENGTH_ERROR(numbers(5, 1));
  EXPECT_LENGTH_ERROR(numbers(too_many.begin(), too_many.end()));
  EXPECT_LENGTH_ERROR((numbers{1, 2, 3, 4, 5}));
  int position = 0;
  EXPECT_LENGTH_ERROR(numbers(single_pass_iterator(position, 5), single_pass_iterator{}));
}

TEST(static_capacity, failed_assignment_keeps_the_elements) {
  numbers values{1, 2};
  EXPECT_LENGTH_ERROR(values.assign(5, 7));
  EXPECT_LENGTH_ERROR(values.assign(too_many.begin(), too_many.end()));
  EXPECT_LENGTH_ERROR(values.assign_range(too_many));
  EXPECT_LENGTH_ERROR((values = {1, 2, 3, 4, 5}));
  EXPECT_EQ(values, (numbers{1, 2}));
}

TEST(static_capacity, failed_insertion_keeps_the_elements) {
  strings values{long_string('a'), long_string('b'), long_string('c')};
  auto const before = values;
  std::array<std::string, 2> const additional{"x", "y"};
  EXPECT_LENGTH_ERROR(values.insert(values.begin(), 2, "x"));
  EXPECT_LENGTH_ERROR(values.insert(values.begin(), huge, "x"));
  EXPECT_LENGTH_ERROR(values.insert(values.begin(), additional.begin(), additional.end()));
  EXPECT_LENGTH_ERROR(values.insert_range(values.begin(), additional));
  EXPECT_LENGTH_ERROR(values.append_range(additional));
  std::istringstream input("x y");
  EXPECT_LENGTH_ERROR(values.append_range(std::ranges::istream_view<std::string>(input)));
  EXPECT_EQ(values, before);
}

TEST(static_capacity, single_pass_assignment_that_fails_leaves_nothing) {
  numbers values{1, 2};
  int position = 0;
  EXPECT_LENGTH_ERROR(values.assign(single_pass_iterator(position, 5), single_pass_iterator{}));
#ifdef __cpp_exceptions
  EXPECT_TRUE(values.empty());
#endif
  std::istringstream input("1 2 3 4 5");
  EXPECT_LENGTH_ERROR(values.assign_range(std::ranges::istream_view<int>(input)));
#ifdef __cpp_exceptions
  EXPECT_TRUE(values.empty());
#endif
}

// Iterators of iota are random access, but their C++17 category is only input.
TEST(static_capacity, failed_assignment_from_view_iterators_keeps_the_elements) {
  auto const range = std::views::iota(0, 5);
  numbers values{1, 2};
  EXPECT_LENGTH_ERROR(values.assign(range.begin(), range.end()));
  EXPECT_EQ(values, (numbers{1, 2}));
  values.assign(range.begin(), range.begin() + 3);
  EXPECT_EQ(values, (numbers{0, 1, 2}));
}

TEST(static_capacity, single_pass_insertion_that_fails_keeps_the_elements) {
  numbers values{1, 2};
  int position = 0;
  EXPECT_LENGTH_ERROR(values.insert(values.begin(), single_pass_iterator(position, 3), single_pass_iterator{}));
  std::istringstream input("1 2 3");
  EXPECT_LENGTH_ERROR(values.insert_range(values.begin(), std::ranges::istream_view<int>(input)));
  EXPECT_EQ(values, (numbers{1, 2}));
}

// On 32-bit targets std::size_t cannot represent this length: its lower half is 2.
TEST(static_capacity, longer_than_size_type) {
  auto const range = std::views::iota(0LL, 0x1'0000'0002LL);
  ecpp::static_vector<long long, 4> values{1, 2};
  auto const before = values;
  EXPECT_LENGTH_ERROR(values.append_range(range));
  EXPECT_LENGTH_ERROR(values.assign_range(range));
  EXPECT_LENGTH_ERROR(values.insert_range(values.begin(), range));
  EXPECT_EQ(values, before);
}

TEST(static_capacity, full_container_rejects_elements) {
  numbers values{1, 2, 3, 4};
  int const value = 5;
  EXPECT_LENGTH_ERROR(values.push_back(value));
  EXPECT_LENGTH_ERROR(values.push_back(5));
  EXPECT_LENGTH_ERROR(values.emplace_back(5));
  EXPECT_LENGTH_ERROR(values.insert(values.begin(), value));
  EXPECT_LENGTH_ERROR(values.emplace(values.begin(), 5));
  EXPECT_LENGTH_ERROR(values.resize(5));
  EXPECT_LENGTH_ERROR(values.resize(5, 1));
  EXPECT_LENGTH_ERROR(values.reserve(5));
  EXPECT_EQ(values, (numbers{1, 2, 3, 4}));
}

// The standard lets std::vector reject this one, and the one of MSVC does.
TEST(static_capacity, assign_value_from_the_container) {
  strings values{long_string('a'), long_string('b'), long_string('c')};
  values.assign(4, values[1]);
  EXPECT_EQ(values, strings(4, long_string('b')));
  values.assign(1, values[3]);
  EXPECT_EQ(values, (strings{long_string('b')}));
}

TEST(static_capacity, zero) {
  using nothing = ecpp::static_vector<std::string, 0>;
  nothing values;
  nothing other(values);
  values = std::move(other);
  values.swap(other);
  EXPECT_TRUE(values.empty());
  EXPECT_EQ(values.begin(), values.end());
  EXPECT_LENGTH_ERROR(values.push_back("a"));
  EXPECT_FALSE(values.try_push_back("a"));
  EXPECT_EQ(values, nothing{});
}

TEST(static_capacity, erase_from_a_full_container) {
  numbers values{1, 2, 3, 4};
  values.erase(values.begin());
  EXPECT_EQ(values, (numbers{2, 3, 4}));
}

// GCC used to warn about null pointers here, in optimized builds.
TEST(static_capacity, zero_of_a_trivial_type) {
  ecpp::static_vector<int, 0> values;
  auto *const after = values.erase(values.begin(), values.end());
  EXPECT_EQ(after, values.end());
  EXPECT_LENGTH_ERROR(values.insert(values.begin(), 1));
  EXPECT_LENGTH_ERROR(values.insert(values.begin(), 2, 1));
  EXPECT_TRUE(values.empty());
}

#ifdef GTEST_HAS_DEATH_TEST
TEST(static_capacity_death, violated_preconditions_are_caught) {
  numbers values;
  EXPECT_DEATH(static_cast<void>(values[0]), "");
  EXPECT_DEATH(static_cast<void>(std::as_const(values)[0]), "");
  EXPECT_DEATH(static_cast<void>(values.front()), "");
  EXPECT_DEATH(static_cast<void>(values.back()), "");
  EXPECT_DEATH(values.pop_back(), "");
  values.assign(4, 1);
#ifndef NDEBUG
  EXPECT_DEATH(values.unchecked_push_back(1), "");
#endif
  values.assign(2, 1);
  EXPECT_DEATH(values.erase(values.end()), "");
  EXPECT_DEATH(values.erase(values.begin() + 1, values.begin()), "");
  EXPECT_DEATH(values.erase(values.begin(), values.begin() + 3), "");
  EXPECT_DEATH(values.insert(values.begin() + 3, 1), "");
  EXPECT_DEATH(values.insert(values.begin() + 3, 2, 1), "");
  ecpp::static_vector<int, 0> zero;
  EXPECT_DEATH(zero.erase(zero.begin()), "");
}

// The standard library decides about its own type.
#if !defined(__cpp_lib_optional) || __cpp_lib_optional < 202506L
TEST(static_capacity_death, access_to_an_empty_reference_is_caught) {
  ecpp::optional_reference<std::string> const nothing;
  EXPECT_DEATH(static_cast<void>(*nothing), "");
  EXPECT_DEATH(static_cast<void>(nothing.operator->()), "");
}
#endif
#endif
