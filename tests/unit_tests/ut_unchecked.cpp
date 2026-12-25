#include "test_support.hpp"

#include <gtest/gtest.h>

#include <string>
#include <utility>

using test_support::long_string;
using strings = ecpp::static_vector<std::string, 2>;

TEST(try_push_back, returns_the_element_or_null) {
  strings values;
  std::string const copied = long_string('a');
  auto const *const first = values.try_push_back(copied);
  auto const *const second = values.try_push_back(long_string('b'));
  EXPECT_EQ(first, values.data());
  EXPECT_EQ(second, values.data() + 1);
  EXPECT_EQ(values.try_push_back(copied), nullptr);
  EXPECT_EQ(values, (strings{long_string('a'), long_string('b')}));
}

TEST(try_push_back, a_rejected_value_is_not_moved) {
  strings values{"a", "b"};
  std::string value = long_string('c');
  EXPECT_EQ(values.try_push_back(std::move(value)), nullptr);
  EXPECT_EQ(value, long_string('c'));
  EXPECT_EQ(values.try_emplace_back(std::move(value)), nullptr);
  EXPECT_EQ(value, long_string('c'));
}

namespace {
struct no_address {
  int value;
  void operator&() const = delete;
};
} // namespace

TEST(try_push_back, elements_that_overload_the_address_operator) {
  ecpp::static_vector<no_address, 4> values;
  EXPECT_EQ(values.try_push_back({2})->value, 2);
  values.insert(values.begin(), no_address{1});
  EXPECT_EQ(values.front().value, 1);
}

TEST(try_emplace_back, constructs_in_place) {
  strings values;
  auto *const element = values.try_emplace_back(40U, 'a');
  ASSERT_NE(element, nullptr);
  EXPECT_EQ(*element, std::string(40, 'a'));
}

TEST(unchecked_push_back, returns_the_element) {
  strings values;
  std::string const copied = long_string('a');
  auto const &first = values.unchecked_push_back(copied);
  auto const &second = values.unchecked_push_back(long_string('b'));
  EXPECT_EQ(&first, values.data());
  EXPECT_EQ(&second, values.data() + 1);
  EXPECT_EQ(values, (strings{long_string('a'), long_string('b')}));
  values.clear();
  EXPECT_EQ(values.unchecked_emplace_back(40U, 'c'), std::string(40, 'c'));
}
