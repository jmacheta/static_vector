#include "test_support.hpp"

#include <gtest/gtest.h>

#ifdef __cpp_exceptions

#include <array>
#include <utility>

namespace {

struct construction_failure {};

// Throws construction_failure on the copy or default construction that brings the countdown to zero.
struct fragile {
  static inline int alive = 0;
  static inline int countdown = 0;
  int value = 0;

  fragile() { count_down(); }
  fragile(int initial) : value(initial) { ++alive; }
  fragile(fragile const &other) : value(other.value) { count_down(); }
  fragile &operator=(fragile const &other) = default;
  ~fragile() { --alive; }

private:
  static void count_down() {
    if(--countdown == 0) {
      throw construction_failure{};
    }
    ++alive;
  }
};

using container = ecpp::static_vector<fragile, 8>;

class exceptions : public testing::Test {
protected:
  void SetUp() override {
    fragile::alive = 0;
    fragile::countdown = 0;
  }
  void TearDown() override { EXPECT_EQ(fragile::alive, 0); }
};

} // namespace

TEST_F(exceptions, constructors_destroy_what_they_built) {
  std::array<fragile, 3> const source{1, 2, 3};
  fragile::countdown = 3;
  EXPECT_THROW(container(source.begin(), source.end()), construction_failure);
  fragile::countdown = 3;
  EXPECT_THROW(container(4, source[0]), construction_failure);
  EXPECT_EQ(fragile::alive, 3);
}

TEST_F(exceptions, assignment_leaves_a_valid_container) {
  std::array<fragile, 3> const elements{1, 2, 3};
  fragile::countdown = 0;
  container const source(elements.begin(), elements.end());
  container target(source);
  fragile::countdown = 2;
  EXPECT_THROW(target = source, construction_failure);
  EXPECT_EQ(fragile::alive, static_cast<int>(elements.size() + source.size() + target.size()));
}

TEST_F(exceptions, append_and_insert_leave_a_valid_container) {
  std::array<fragile, 3> const elements{1, 2, 3};
  container values(elements.begin(), elements.end());
  fragile::countdown = 1;
  EXPECT_THROW(values.push_back(elements[0]), construction_failure);
  EXPECT_EQ(values.size(), 3U);
  fragile::countdown = 2;
  EXPECT_THROW(values.insert(values.begin(), elements.begin(), elements.end()), construction_failure);
  EXPECT_EQ(values.size(), 3U);
  fragile::countdown = 2;
  EXPECT_THROW(values.insert(values.begin(), 3, elements[0]), construction_failure);
  EXPECT_EQ(fragile::alive, static_cast<int>(elements.size() + values.size()));
}

// The standard requires this of std::vector too, but libc++ keeps the elements that were built.
TEST_F(exceptions, resize_has_no_effects) {
  std::array<fragile, 2> const elements{1, 2};
  container values(elements.begin(), elements.end());
  fragile::countdown = 3;
  EXPECT_THROW(values.resize(6), construction_failure);
  EXPECT_EQ(values.size(), 2U);
  fragile::countdown = 3;
  EXPECT_THROW(values.resize(6, elements[0]), construction_failure);
  EXPECT_EQ(values.size(), 2U);
  EXPECT_EQ(fragile::alive, static_cast<int>(elements.size() + values.size()));
}

#endif
