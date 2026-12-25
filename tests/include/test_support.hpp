#ifndef STATIC_VECTOR_TEST_SUPPORT_HPP
#define STATIC_VECTOR_TEST_SUPPORT_HPP

#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>

// The same tests run on static_vector and, with STATIC_VECTOR_TEST_REFERENCE, on std::vector, which proves the expectations right.
#ifdef STATIC_VECTOR_TEST_REFERENCE
#include <vector>
template <typename T, std::size_t Capacity> using vector_under_test = std::vector<T>;
#else
#include <ecpp/static_vector.hpp>
template <typename T, std::size_t Capacity> using vector_under_test = ecpp::static_vector<T, Capacity>;
#endif

// Without exceptions the library aborts.
#ifdef __cpp_exceptions
#define EXPECT_LENGTH_ERROR(statement) EXPECT_THROW(statement, std::length_error)
#define EXPECT_OUT_OF_RANGE(statement) EXPECT_THROW(statement, std::out_of_range)
#else
#define EXPECT_LENGTH_ERROR(statement) EXPECT_DEATH(statement, "")
#define EXPECT_OUT_OF_RANGE(statement) EXPECT_DEATH(statement, "")
#endif

namespace test_support {

// Longer than any small-string buffer, so that sanitizers see lost or doubly freed strings.
inline std::string long_string(char letter) { return std::string(64, letter); }

// Counts live objects and marks the ones that were moved from.
struct tracked {
  static inline int alive = 0;
  static inline int copies = 0;
  static constexpr int moved_from = -1;
  int value = 0;

  static void reset() {
    alive = 0;
    copies = 0;
  }

  tracked() { ++alive; }
  tracked(int initial) : value(initial) { ++alive; }
  tracked(tracked const &other) : value(other.value) {
    ++alive;
    ++copies;
  }
  tracked(tracked &&other) noexcept : value(std::exchange(other.value, moved_from)) { ++alive; }
  tracked &operator=(tracked const &other) {
    value = other.value;
    ++copies;
    return *this;
  }
  tracked &operator=(tracked &&other) noexcept {
    value = std::exchange(other.value, moved_from);
    return *this;
  }
  ~tracked() { --alive; }
  friend bool operator==(tracked const &lhs, tracked const &rhs) { return lhs.value == rhs.value; }
};

// Single-pass iterator that counts up; copies share the position, as those of std::istream_iterator do.
class single_pass_iterator {
  int *position = nullptr;

public:
  using iterator_category = std::input_iterator_tag;
  using value_type = int;
  using difference_type = std::ptrdiff_t;
  using pointer = int const *;
  using reference = int;

  int limit = 0;

  single_pass_iterator() = default;
  single_pass_iterator(int &start, int end) : position(&start), limit(end) {}
  int operator*() const { return *position; }
  single_pass_iterator &operator++() {
    ++*position;
    return *this;
  }
  void operator++(int) { ++*position; }
  friend bool operator==(single_pass_iterator const &lhs, single_pass_iterator const &rhs) { return lhs.at_end() == rhs.at_end(); }

private:
  bool at_end() const { return position == nullptr || *position == limit; }
};

// Forward iterator over an array of int that no expression may put next to a comma.
class no_comma_iterator {
  int const *position = nullptr;

public:
  using iterator_category = std::forward_iterator_tag;
  using value_type = int;
  using difference_type = std::ptrdiff_t;
  using pointer = int const *;
  using reference = int const &;

  no_comma_iterator() = default;
  explicit no_comma_iterator(int const *start) : position(start) {}
  int const &operator*() const { return *position; }
  no_comma_iterator &operator++() {
    ++position;
    return *this;
  }
  no_comma_iterator operator++(int) { return no_comma_iterator(position++); }
  friend bool operator==(no_comma_iterator const &lhs, no_comma_iterator const &rhs) = default;
  template <typename T> friend void operator,(no_comma_iterator const &, T &&) = delete;
  template <typename T> friend void operator,(T &&, no_comma_iterator const &) = delete;
};

} // namespace test_support

#endif
