#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>

// As windows.h does. The standard headers come first, because those of libstdc++ do not support it.
#define min(lhs, rhs) (((lhs) < (rhs)) ? (lhs) : (rhs)) // NOLINT(readability-identifier-naming)
#define max(lhs, rhs) (((lhs) > (rhs)) ? (lhs) : (rhs)) // NOLINT(readability-identifier-naming)
#include <ecpp/static_vector.hpp>
#undef min
#undef max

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
  bool const full = values.try_emplace_back(4) == std::nullopt;
  values.clear();
  bool const added = values.try_push_back(move_only(1)).has_value();
  values.unchecked_push_back(move_only(2));
  values.unchecked_emplace_back(3);
  static_vector<move_only, 3> const target(std::move(values));
  return full && added && target.size() == 3 && target[1].value == 2;
}
static_assert(move_only_elements());

constexpr bool run_time_default_constructor() {
  static_vector<run_time_default, 4> values;
  values.emplace_back(42);
  return values.size() == 1 && values[0].value == 42;
}
static_assert(run_time_default_constructor());

struct no_default {
  int value;
  constexpr explicit no_default(int initial) : value(initial) {}
};
// The constructor must run once, with the arguments as they are.
struct ticket {
  int number;
  constexpr explicit ticket(int &next) : number(next++) {}
};
constexpr bool constructors_run_once() {
  int next = 1;
  static_vector<ticket, 4> tickets;
  tickets.emplace_back(next);
  tickets.emplace_back(next);
  return next == 3 && tickets[0].number == 1 && tickets[1].number == 2;
}
static_assert(constructors_run_once());

// Such elements work up to a capacity of 256.
constexpr bool largest_without_default() {
  static_vector<no_default, 256> values;
  values.emplace_back(1);
  values.emplace_back(2);
  return values.back().value == 2;
}
static_assert(largest_without_default());

#if defined(__cpp_constexpr_exceptions) && defined(__cpp_lib_constexpr_exceptions)
constexpr bool errors_are_caught() {
  static_vector<int, 2> values{1, 2};
  try {
    values.push_back(3);
  } catch(std::length_error const &) {
    return values.size() == 2;
  }
  return false;
}
static_assert(errors_are_caught());
#endif

struct explicit_default {
  int value = 2;
  explicit explicit_default() = default;
  constexpr explicit_default(explicit_default &&) = default;
};
constexpr bool explicit_default_constructor() {
  static_vector<explicit_default, 2000> values;
  values.resize(2);
  return values[1].value == 2;
}
static_assert(explicit_default_constructor());

struct aggregate {
  int first;
  int second;
};
constexpr static_vector<no_default, 4> no_default_table{no_default{1}, no_default{2}};
static_assert(no_default_table.size() == 2 && no_default_table[1].value == 2);
constexpr static_vector<aggregate, 4> aggregate_table{aggregate{.first = 1, .second = 2}};
static_assert(aggregate_table[0].second == 2);
constexpr static_vector<std::array<int, 3>, 4> array_table{{1, 2, 3}};
static_assert(array_table[0][2] == 3);
constexpr static_vector<int, 20000> large_table{1, 2, 3};
static_assert(large_table.back() == 3);

// Inside the enclosing class the compiler does not know the default member initializers yet.
struct enclosing {
  struct nested {
    int value = 7;
  };
  struct member {
    nested inner;
  };
  struct derived : nested {};
  static_vector<nested, 4> values;
  static_vector<member, 4> members;
  static_vector<derived, 4> bases;
  static_vector<std::array<nested, 2>, 4> arrays;
};
static_assert(std::is_default_constructible_v<enclosing::nested> && std::is_default_constructible_v<enclosing::member>);
static_assert(std::is_trivially_destructible_v<enclosing>);
constexpr static_vector<enclosing::nested, 4> nested_table{enclosing::nested{3}};
static_assert(nested_table[0].value == 3);

constexpr bool nested_elements() {
  enclosing object;
  object.values.resize(2);
  return object.values.size() == 2 && object.values[1].value == 7;
}
static_assert(nested_elements());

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
static_assert(!std::is_nothrow_swappable_v<static_vector<throwing_move, 3>>);
static_assert(!std::is_nothrow_move_assignable_v<static_vector<throwing_move, 3>>);
static_assert(std::is_nothrow_move_constructible_v<static_vector<throwing_move, 0>>);

// Errors end the constant evaluation, so they are errors of the compiler.
template <auto Function>
concept constant = requires { typename std::bool_constant<(Function(), true)>; };

static_assert(constant<[] { static_vector<int, 2>{1}.push_back(2); }>);
static_assert(!constant<[] { static_vector<int, 2>{1, 2}.push_back(3); }>);
static_assert(!constant<[] { static_vector<resource, 2>{1, 2}.push_back(3); }>);
static_assert(!constant<[] { static_vector<int, 2>{1, 2}.resize(3); }>);
static_assert(!constant<[] { static_vector<int, 2>{1, 2, 3}.clear(); }>);
static_assert(!constant<[] { static_cast<void>(static_vector<int, 2>{1}.at(1)); }>);
static_assert(!constant<[] { static_cast<void>(static_vector<int, 2>{1}[1]); }>);
static_assert(!constant<[] { static_cast<void>(static_vector<int, 2>{}.back()); }>);
static_assert(!constant<[] { static_vector<int, 2>{}.pop_back(); }>);

static_assert(!std::is_convertible_v<std::size_t, static_vector<int, 3>>, "the size constructor is explicit");
static_assert(!std::is_constructible_v<static_vector<int, 3>, void *, void *>, "only iterators form a range");

// The counter takes no more bytes than it needs.
static_assert(sizeof(static_vector<std::byte, 64>) == 65 && sizeof(static_vector<std::byte, 255>) == 256);
static_assert(sizeof(static_vector<std::byte, 256>) == 258 && sizeof(static_vector<std::byte, 65536>) == 65540);
static_assert(sizeof(static_vector<int, 0>) == 1);

constexpr bool counts_to_capacity() {
  static_vector<char, 255> small(255);
  static_vector<char, 256> large(256);
  bool const full = !small.try_push_back('a') && !large.try_push_back('a');
  small.pop_back();
  large.resize(255);
  return full && small.size() == 254 && large.size() == 255;
}
static_assert(counts_to_capacity());

// Files compiled for C++20 and C++26 can be linked together only if both types look the same.
static_assert(sizeof(ecpp::optional_reference<resource>) == sizeof(resource *) && alignof(ecpp::optional_reference<resource>) == alignof(resource *));
static_assert(std::is_trivially_copyable_v<ecpp::optional_reference<resource>> && std::is_standard_layout_v<ecpp::optional_reference<resource>>);
static_assert(!std::is_convertible_v<ecpp::optional_reference<int>, bool>);

// With C++26 these run on std::optional<T &> if the library has it, so they prove that the replacement behaves the same.
template <typename T, typename... Args>
concept implicitly_constructible = requires(void (*function)(T), Args &&...args) { function({std::forward<Args>(args)...}); };

static_assert(std::is_constructible_v<ecpp::optional_reference<int>, std::in_place_t, int &>);
static_assert(!implicitly_constructible<ecpp::optional_reference<int>, std::in_place_t, int &>);
static_assert(!std::is_constructible_v<ecpp::optional_reference<int const>, std::in_place_t, int>);
static_assert(!std::is_constructible_v<ecpp::optional_reference<int>, std::in_place_t, int const &>);
static_assert(std::is_nothrow_convertible_v<std::nullopt_t, ecpp::optional_reference<int>>);
static_assert(!std::is_constructible_v<ecpp::optional_reference<int>, std::nullptr_t>);
static_assert(std::is_same_v<ecpp::optional_reference<int const>::value_type, int const>);
static_assert(std::is_same_v<decltype(*std::declval<ecpp::optional_reference<int> const &>()), int &>);
static_assert(std::is_same_v<decltype(std::declval<ecpp::optional_reference<int> const &>().value()), int &>);

constexpr bool assignment_changes_the_target_only() {
  int first = 1;
  int second = 2;
  ecpp::optional_reference<int> reference(std::in_place, first);
  reference = ecpp::optional_reference<int>(std::in_place, second);
  *reference = 3;
  bool const assigned = first == 1 && second == 3 && reference.value() == 3;
  reference = std::nullopt;
  return assigned && !reference && second == 3;
}
static_assert(assignment_changes_the_target_only());

} // namespace

// Optimized GCC builds used to warn here that the elements do not fit.
template <typename Vector> void use(Vector &values);

template <typename T, std::size_t Capacity> struct no_warnings {
  using vector = static_vector<T, Capacity>;

  static void erase_value(T value) {
    vector values(Capacity, T(1));
    values[Capacity - 1] = value;
    erase(values, value);
    use(values);
  }

  static void swap_with_empty(vector &other) {
    vector values;
    values.swap(other);
    use(values);
  }

  static void swap_unknown() {
    vector lhs;
    use(lhs);
    vector rhs;
    use(rhs);
    lhs.swap(rhs);
    use(lhs);
  }

  static void append_and_erase(T value) {
    vector values(1, value);
    if(!values.try_push_back(value)) {
      use(values);
    }
    values.erase(values.begin(), values.end());
  }
};
template struct no_warnings<unsigned char, 1>;
template struct no_warnings<unsigned char, 8>;
template struct no_warnings<unsigned char, 100>;
template struct no_warnings<int, 1>;
template struct no_warnings<int, 8>;

// Compiles every member, used or not.
template class ecpp::static_vector<int, 3>;
template class ecpp::static_vector<resource, 3>;
template class ecpp::static_vector<int, 0>;

std::size_t static_vector_global_sizes();
std::size_t static_vector_global_sizes() { return global_resources.size() + global_bytes.size(); }
