#include "test_support.hpp"

#include <gtest/gtest.h>

#include <list>
#include <memory>
#include <string>
#include <utility>

using test_support::long_string;
using test_support::tracked;
using numbers = vector_under_test<int, 16>;
using strings = vector_under_test<std::string, 16>;

namespace {
struct not_swappable {
  int value;
  friend void swap(not_swappable &, not_swappable &) = delete;
};
} // namespace

TEST(insert, one_value_needs_no_swap) {
  vector_under_test<not_swappable, 4> values;
  values.push_back({2});
  values.insert(values.begin(), not_swappable{1});
  not_swappable const last{3};
  values.insert(values.end(), last);
  EXPECT_EQ(values[0].value, 1);
  EXPECT_EQ(values[1].value, 2);
  EXPECT_EQ(values[2].value, 3);
}

TEST(insert, iterators_that_overload_the_comma) {
  int const source[]{1, 2, 3};
  test_support::no_comma_iterator const first(source);
  test_support::no_comma_iterator const last(source + 3);
  numbers values(first, last);
  values.insert(values.begin(), first, last);
  EXPECT_EQ(values, (numbers{1, 2, 3, 1, 2, 3}));
  values.assign(first, last);
  EXPECT_EQ(values, (numbers{1, 2, 3}));
}

TEST(insert, one_value_at_every_position) {
  for(int position = 0; position <= 3; ++position) {
    numbers values{0, 1, 2};
    int const value = 9;
    auto const inserted = values.insert(values.cbegin() + position, value);
    EXPECT_EQ(inserted - values.begin(), position);
    numbers expected;
    for(int i = 0; i != 4; ++i) {
      expected.push_back(i < position ? i : i == position ? 9 : i - 1);
    }
    EXPECT_EQ(values, expected);
  }
}

TEST(insert, moves_an_rvalue) {
  strings values{"a", "c"};
  std::string value = long_string('b');
  auto const inserted = values.insert(values.begin() + 1, std::move(value));
  EXPECT_EQ(*inserted, long_string('b'));
  EXPECT_EQ(values, (strings{"a", long_string('b'), "c"}));

  vector_under_test<std::unique_ptr<int>, 4> pointers;
  pointers.insert(pointers.begin(), std::make_unique<int>(2));
  pointers.insert(pointers.begin(), std::make_unique<int>(1));
  EXPECT_EQ(*pointers[0], 1);
  EXPECT_EQ(*pointers[1], 2);
}

TEST(insert, value_from_the_container) {
  strings values{long_string('a'), long_string('b'), long_string('c')};
  values.insert(values.begin(), values[2]);
  EXPECT_EQ(values, (strings{long_string('c'), long_string('a'), long_string('b'), long_string('c')}));
  values.insert(values.begin() + 1, 2, values[2]);
  EXPECT_EQ(values, (strings{long_string('c'), long_string('b'), long_string('b'), long_string('a'), long_string('b'), long_string('c')}));
  values.emplace(values.begin(), values.back());
  EXPECT_EQ(values.front(), long_string('c'));
}

TEST(insert, copies_at_every_position) {
  for(int position = 0; position <= 4; ++position) {
    for(int additional = 0; additional <= 6; ++additional) {
      numbers values{1, 2, 3, 4};
      auto const inserted = values.insert(values.begin() + position, static_cast<numbers::size_type>(additional), 7);
      EXPECT_EQ(inserted - values.begin(), position);
      numbers expected;
      for(int i = 0; i != 4 + additional; ++i) {
        expected.push_back(i < position ? i + 1 : i < position + additional ? 7 : i - additional + 1);
      }
      EXPECT_EQ(values, expected);
    }
  }
}

TEST(insert, count_is_not_an_iterator) {
  numbers values{1};
  values.insert(values.begin(), 2, 3);
  EXPECT_EQ(values, (numbers{3, 3, 1}));
}

TEST(insert, iterators) {
  std::list<int> const source{7, 8};
  numbers values{1, 2};
  auto const inserted = values.insert(values.begin() + 1, source.begin(), source.end());
  EXPECT_EQ(inserted - values.begin(), 1);
  EXPECT_EQ(values, (numbers{1, 7, 8, 2}));
  int position = 4;
  values.insert(values.begin() + 1, test_support::single_pass_iterator(position, 6), test_support::single_pass_iterator{});
  EXPECT_EQ(values, (numbers{1, 4, 5, 7, 8, 2}));
}

TEST(insert, initializer_list) {
  numbers values{1, 2};
  auto const inserted = values.insert(values.begin(), {8, 9});
  EXPECT_EQ(inserted, values.begin());
  EXPECT_EQ(values, (numbers{8, 9, 1, 2}));
}

TEST(insert, emplace) {
  strings values{"a", "c"};
  auto const inserted = values.emplace(values.begin() + 1, 40U, 'b');
  EXPECT_EQ(inserted - values.begin(), 1);
  EXPECT_EQ(values, (strings{"a", std::string(40, 'b'), "c"}));
}

TEST(insert, append) {
  strings values;
  std::string const copied = long_string('a');
  values.push_back(copied);
  values.push_back(long_string('b'));
  std::string &emplaced = values.emplace_back(40U, 'c');
  EXPECT_EQ(&emplaced, &values.back());
  values.push_back(values[0]);
  values.emplace_back(values[1]);
  EXPECT_EQ(values, (strings{long_string('a'), long_string('b'), std::string(40, 'c'), long_string('a'), long_string('b')}));
}

TEST(insert, rvalues_are_not_copied) {
  tracked::reset();
  vector_under_test<tracked, 16> values;
  values.reserve(16);
  values.push_back(tracked(1));
  values.insert(values.begin(), tracked(2));
  values.emplace(values.begin(), 3);
  EXPECT_EQ(tracked::copies, 0);
  EXPECT_EQ(values, (vector_under_test<tracked, 16>{3, 2, 1}));
}

TEST(insert, every_element_is_destroyed_once) {
  tracked::reset();
  {
    vector_under_test<tracked, 16> values{1, 2, 3};
    values.insert(values.begin(), tracked(4));
    values.insert(values.begin() + 1, 3, tracked(5));
    values.emplace(values.begin() + 2, 6);
    EXPECT_EQ(tracked::alive, 8);
  }
  EXPECT_EQ(tracked::alive, 0);
}
