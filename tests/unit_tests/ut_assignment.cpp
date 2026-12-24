#include "test_support.hpp"

#include <gtest/gtest.h>

#include <list>
#include <string>
#include <utility>

using test_support::long_string;
using test_support::tracked;
using numbers = vector_under_test<int, 8>;
using strings = vector_under_test<std::string, 8>;

TEST(assignment, copy_to_longer_and_shorter) {
  strings const source{long_string('a'), long_string('b')};
  strings target{"x", "y", "z"};
  target = source;
  EXPECT_EQ(target, source);
  strings empty;
  empty = source;
  EXPECT_EQ(empty, source);
}

TEST(assignment, move) {
  strings source{long_string('a')};
  strings target{"x", "y"};
  target = std::move(source);
  EXPECT_EQ(target, (strings{long_string('a')}));
  EXPECT_TRUE(source.empty());
}

TEST(assignment, self_copy_keeps_the_elements) {
  strings values{long_string('a'), long_string('b')};
  auto const &alias = values;
  values = alias;
  EXPECT_EQ(values, (strings{long_string('a'), long_string('b')}));
}

TEST(assignment, initializer_list) {
  numbers values{9, 9, 9};
  values = {1, 2};
  EXPECT_EQ(values, (numbers{1, 2}));
  values.assign({3, 4, 5});
  EXPECT_EQ(values, (numbers{3, 4, 5}));
}

TEST(assignment, count_and_value) {
  numbers values{1, 2, 3};
  values.assign(5, 4);
  EXPECT_EQ(values, (numbers{4, 4, 4, 4, 4}));
  values.assign(2, 6);
  EXPECT_EQ(values, (numbers{6, 6}));
}

TEST(assignment, iterators) {
  std::list<int> const source{1, 2, 3};
  numbers values{9};
  values.assign(source.begin(), source.end());
  EXPECT_EQ(values, (numbers{1, 2, 3}));
  int position = 4;
  values.assign(test_support::single_pass_iterator(position, 6), test_support::single_pass_iterator{});
  EXPECT_EQ(values, (numbers{4, 5}));
}

TEST(assignment, every_element_is_destroyed_once) {
  tracked::reset();
  {
    vector_under_test<tracked, 8> first{1, 2, 3};
    vector_under_test<tracked, 8> second{4};
    second = first;
    EXPECT_EQ(tracked::alive, 6);
    first = std::move(second);
    first.assign(2, tracked(1));
  }
  EXPECT_EQ(tracked::alive, 0);
}

TEST(swap, different_sizes) {
  strings first{long_string('a'), "b", long_string('c')};
  strings second{"d"};
  first.swap(second);
  EXPECT_EQ(first, (strings{"d"}));
  EXPECT_EQ(second, (strings{long_string('a'), "b", long_string('c')}));
  swap(first, second);
  EXPECT_EQ(first, (strings{long_string('a'), "b", long_string('c')}));
  EXPECT_EQ(second, (strings{"d"}));
}

TEST(swap, equal_sizes) {
  strings first{long_string('a'), "b"};
  strings second{"c", long_string('d')};
  first.swap(second);
  EXPECT_EQ(first, (strings{"c", long_string('d')}));
  EXPECT_EQ(second, (strings{long_string('a'), "b"}));
}

TEST(swap, with_empty_and_itself) {
  strings first{"a", "b"};
  strings second;
  first.swap(second);
  EXPECT_TRUE(first.empty());
  EXPECT_EQ(second, (strings{"a", "b"}));
  second.swap(second);
  EXPECT_EQ(second, (strings{"a", "b"}));
}

TEST(swap, every_element_is_destroyed_once) {
  tracked::reset();
  {
    vector_under_test<tracked, 8> first{1, 2, 3};
    vector_under_test<tracked, 8> second{4};
    first.swap(second);
    EXPECT_EQ(tracked::alive, 4);
  }
  EXPECT_EQ(tracked::alive, 0);
}
