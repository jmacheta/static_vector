#include <ecpp/static_vector.hpp>

#include <array>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

namespace {

using ecpp::static_vector;

// Has a destructor, so its container uses the storage that allocates during constant evaluation.
struct resource {
  int value = 0;
  constexpr resource() = default;
  constexpr resource(int initial) : value(initial) {}
  constexpr resource(resource const &) = default;
  constexpr resource(resource &&) = default;
  constexpr resource &operator=(resource const &) = default;
  constexpr resource &operator=(resource &&) = default;
  constexpr ~resource() {}
  friend constexpr bool operator==(resource const &, resource const &) = default;
};

struct move_only {
  int value;
  constexpr explicit move_only(int initial) : value(initial) {}
  constexpr move_only(move_only &&) = default;
  constexpr move_only &operator=(move_only &&) = default;
  constexpr ~move_only() {}
};

// Trivially destructible, but only one of its constructors works in constant expressions.
struct run_time_default {
  int value;
  run_time_default() : value(global_default) {}
  constexpr explicit run_time_default(int initial) : value(initial) {}
  static int global_default;
};
int run_time_default::global_default = 0;

struct throwing_move {
  throwing_move() = default;
  throwing_move(throwing_move &&) noexcept(false) {}
};

template <typename T> constexpr bool holds(static_vector<T, 8> const &container, std::initializer_list<int> expected) {
  if(container.size() != expected.size()) {
    return false;
  }
  std::size_t index = 0;
  for(int const value : expected) {
    if(!(container[index] == T(value))) {
      return false;
    }
    ++index;
  }
  return true;
}

template <typename T> constexpr bool modifiers() {
  static_vector<T, 8> values{1, 2, 3};
  values.insert(values.begin(), values[2]);
  bool ok = holds(values, {3, 1, 2, 3});
  values.emplace(values.begin() + 1, 9);
  ok = ok && holds(values, {3, 9, 1, 2, 3});
  values.insert(values.end(), 2, T(7));
  ok = ok && holds(values, {3, 9, 1, 2, 3, 7, 7});
  values.erase(values.begin() + 1, values.begin() + 3);
  ok = ok && holds(values, {3, 2, 3, 7, 7});
  ok = ok && erase(values, T(7)) == 2 && holds(values, {3, 2, 3});
  values.resize(4);
  ok = ok && holds(values, {3, 2, 3, 0});
  values.pop_back();
  values.assign(2, T(5));
  return ok && holds(values, {5, 5});
}
static_assert(modifiers<int>());
static_assert(modifiers<resource>());

template <typename T> constexpr bool whole_container() {
  static_vector<T, 8> first{1, 2, 3};
  static_vector<T, 8> second{4};
  first.swap(second);
  bool ok = holds(first, {4}) && holds(second, {1, 2, 3});
  static_vector<T, 8> const copy(second);
  static_vector<T, 8> const moved(std::move(second));
  ok = ok && copy == moved && holds(copy, {1, 2, 3});
  first = copy;
  ok = ok && holds(first, {1, 2, 3});
  first = static_vector<T, 8>{6, 7};
  ok = ok && holds(first, {6, 7});
  first.clear();
  return ok && first.empty();
}
static_assert(whole_container<int>());
static_assert(whole_container<resource>());

constexpr bool move_only_elements() {
  static_vector<move_only, 3> values;
  values.emplace_back(1);
  values.push_back(move_only(3));
  values.insert(values.begin() + 1, move_only(2));
  bool const full = values.try_emplace_back(4) == nullptr;
  static_vector<move_only, 3> const target(std::move(values));
  return full && target.size() == 3 && target[1].value == 2;
}
static_assert(move_only_elements());

constexpr bool run_time_default_constructor() {
  static_vector<run_time_default, 4> values;
  values.emplace_back(42);
  return values.size() == 1 && values[0].value == 42;
}
static_assert(run_time_default_constructor());

constexpr bool ranges() {
  static_vector<int, 8> values;
  values.append_range(std::views::iota(1, 3));
  values.insert_range(values.begin(), std::views::iota(5, 7));
  bool const ok = holds(values, {5, 6, 1, 2});
  values.assign_range(std::array{8, 9});
  return ok && holds(values, {8, 9});
}
static_assert(ranges());

// Constexpr variables, which std::vector cannot be.
constexpr static_vector<std::string_view, 4> names{"one", "two"};
static_assert(names.size() == 2 && names[1] == "two");
constexpr static_vector<int, 0> nothing;
static_assert(nothing.empty() && nothing.begin() == nothing.end());

// Static objects need no run-time initialization, whatever the element is.
constinit static_vector<resource, 4> global_resources;
constinit static_vector<std::byte, 64> global_bytes;

static_assert(static_vector<int, 3>::capacity() == 3 && static_vector<int, 3>::max_size() == 3);
static_assert(std::ranges::contiguous_range<static_vector<int, 3>> && std::ranges::sized_range<static_vector<int, 3>>);
static_assert(std::is_convertible_v<static_vector<int, 3> &, std::span<int>>);
static_assert(std::is_trivially_destructible_v<static_vector<int, 3>> && !std::is_trivially_destructible_v<static_vector<resource, 3>>);

static_assert(std::is_nothrow_default_constructible_v<static_vector<throwing_move, 3>>);
static_assert(std::is_nothrow_move_constructible_v<static_vector<int, 3>> && std::is_nothrow_move_assignable_v<static_vector<int, 3>>);
static_assert(std::is_nothrow_swappable_v<static_vector<int, 3>>);
static_assert(!std::is_nothrow_move_constructible_v<static_vector<throwing_move, 3>>);
static_assert(!std::is_nothrow_move_assignable_v<static_vector<throwing_move, 3>>);
static_assert(std::is_nothrow_move_constructible_v<static_vector<throwing_move, 0>>);

static_assert(!std::is_convertible_v<std::size_t, static_vector<int, 3>>, "the size constructor is explicit");
static_assert(!std::is_constructible_v<static_vector<int, 3>, void *, void *>, "only iterators form a range");

// One pointer or less beyond the elements and the size.
static_assert(sizeof(static_vector<std::byte, 64>) == 64 + sizeof(std::size_t));

} // namespace

// Compiles every member, used or not.
template class ecpp::static_vector<int, 3>;
template class ecpp::static_vector<resource, 3>;
template class ecpp::static_vector<int, 0>;

std::size_t static_vector_global_sizes();
std::size_t static_vector_global_sizes() { return global_resources.size() + global_bytes.size(); }
