// Tests by static_assert of ECPP_STATIC_VECTOR_NO_THROWING_MEMBERS, which the build defines for this file.
#include <array>
#include <cstddef>
#include <initializer_list>
#include <utility>

#include <ecpp/static_vector.hpp>

namespace {

using ecpp::static_vector;

// Has a destructor, so its container uses the other storage.
struct resource {
  int value = 0;

  constexpr resource() = default;
  constexpr resource(int initial) : value(initial) {}
  constexpr resource(resource const &) = default;
  constexpr resource(resource &&) = default;
  constexpr resource &operator=(resource const &) = default;
  constexpr resource &operator=(resource &&) = default;
  constexpr ~resource() {} // NOLINT(modernize-use-equals-default)

  constexpr bool operator==(resource const &) const = default;
};

template <typename Vector, typename T = typename Vector::value_type>
concept has_throwing_member =
    requires(Vector vector, T const &value) { vector.push_back(value); } ||
    requires(Vector vector, T value) { vector.push_back(std::move(value)); } || requires(Vector vector) { vector.emplace_back(); } ||
    requires(Vector vector, std::array<T, 1> range) { vector.append_range(range); } ||
    requires(Vector vector, T const &value) { vector.insert(vector.begin(), value); } ||
    requires(Vector vector, T value) { vector.insert(vector.begin(), std::move(value)); } ||
    requires(Vector vector, std::size_t count, T const &value) { vector.insert(vector.begin(), count, value); } ||
    requires(Vector vector, T const *iterator) { vector.insert(vector.begin(), iterator, iterator); } ||
    requires(Vector vector, std::initializer_list<T> values) { vector.insert(vector.begin(), values); } ||
    requires(Vector vector, std::array<T, 1> range) { vector.insert_range(vector.begin(), range); } ||
    requires(Vector vector) { vector.emplace(vector.begin()); } ||
    requires(Vector vector, std::size_t count, T const &value) { vector.assign(count, value); } ||
    requires(Vector vector, T const *iterator) { vector.assign(iterator, iterator); } ||
    requires(Vector vector, std::initializer_list<T> values) { vector.assign(values); } ||
    requires(Vector vector, std::array<T, 1> range) { vector.assign_range(range); } || requires(Vector vector) { vector.resize(std::size_t{1}); } ||
    requires(Vector vector, T const &value) { vector.resize(std::size_t{1}, value); } || requires { Vector::reserve(std::size_t{1}); } ||
    requires(Vector vector) { vector.at(std::size_t{0}); } || requires(Vector const vector) { vector.at(std::size_t{0}); };

static_assert(!has_throwing_member<static_vector<int, 4>>);
static_assert(!has_throwing_member<static_vector<resource, 4>>);
static_assert(!has_throwing_member<static_vector<int, 0>>);

template <typename T> constexpr bool other_members_work() {
  static_vector<T, 4> values = {T(1), T(2)};
  values = {T(3), T(4), T(5)};
  bool const added = values.try_push_back(T(6)).has_value();
  bool const full = !values.try_emplace_back(7);
  values.erase(values.begin());
  values.pop_back();
  values.unchecked_push_back(T(8));
  values.unchecked_emplace_back(9);

  static_vector<T, 4> copy(values);
  static_vector<T, 4> other(std::size_t{2}, T(1));
  static_vector<T, 4> range(copy.begin(), copy.end());
  swap(copy, other);
  copy = other;
  copy = std::move(other);
  erase(copy, T(4));
  erase_if(range, [](T const &value) { return value == T(5); });
  other.clear();
  return added && full && values == static_vector<T, 4>{T(4), T(5), T(8), T(9)} && copy == static_vector<T, 4>{T(5), T(8), T(9)} &&
         range == static_vector<T, 4>{T(4), T(8), T(9)} && other.empty() && copy.front() == T(5) && copy.back() == T(9) && copy[1] == T(8);
}
static_assert(other_members_work<int>());
static_assert(other_members_work<resource>());

} // namespace
