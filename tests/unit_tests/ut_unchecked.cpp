#include "test_support.hpp"

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

using test_support::long_string;
using strings = ecpp::static_vector<std::string, 2>;

TEST(try_push_back, returns_the_element_or_nothing) {
  strings values;
  std::string const copied = long_string('a');
  auto const first = values.try_push_back(copied);
  auto const second = values.try_push_back(long_string('b'));
  ASSERT_TRUE(first && second);
  EXPECT_EQ(std::addressof(*first), values.data());
  EXPECT_EQ(std::addressof(second.value()), values.data() + 1);
  EXPECT_EQ(second->size(), 64U);
  auto const nothing = values.try_push_back(copied);
  EXPECT_FALSE(nothing.has_value());
  EXPECT_TRUE(nothing == std::nullopt);
#ifdef __cpp_exceptions
  EXPECT_THROW(static_cast<void>(nothing.value()), std::bad_optional_access);
#endif
  EXPECT_EQ(values, (strings{long_string('a'), long_string('b')}));
}

TEST(try_push_back, a_rejected_value_is_not_moved) {
  strings values{"a", "b"};
  std::string value = long_string('c');
  EXPECT_FALSE(values.try_push_back(std::move(value)));
  EXPECT_EQ(value, long_string('c'));
  EXPECT_FALSE(values.try_emplace_back(std::move(value)));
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
  auto const element = values.try_emplace_back(40U, 'a');
  ASSERT_TRUE(element);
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
