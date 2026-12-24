#ifndef ECPP_STATIC_VECTOR_HPP
#define ECPP_STATIC_VECTOR_HPP

#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdlib>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>

/// Namespace of the ecpp libraries.
namespace ecpp {

/// Implementation details of static_vector, not part of its API.
namespace static_vector_detail {

template <typename T, std::size_t Capacity> class storage;

/// An iterator that std::vector takes in its iterator-pair functions.
template <typename It>
concept legacy_input_iterator = requires { typename std::iterator_traits<It>::iterator_category; } &&
                                std::convertible_to<typename std::iterator_traits<It>::iterator_category, std::input_iterator_tag>;

/// A range whose elements convert to T.
template <typename Range, typename T>
concept compatible_range = std::ranges::input_range<Range> && std::convertible_to<std::ranges::range_reference_t<Range>, T>;

/// A type that the relational operators of std::vector accept: it has operator<=> or at least operator<.
template <typename T>
concept ordered = std::three_way_comparable<T> || requires(T const &value) {
  { value < value } -> std::convertible_to<bool>;
};

/// A type whose value-initialization is a constant expression.
template <typename T>
concept constexpr_default_constructible = requires { typename std::bool_constant<(static_cast<void>(T()), true)>; };

[[noreturn]] inline void throw_length_error();
[[noreturn]] inline void throw_out_of_range();

} // namespace static_vector_detail

/// Container with the interface of std::vector that keeps up to Capacity elements inside the object and never allocates memory at run time.
///
/// Every member function of std::vector that is not listed below behaves as described in the C++ standard, with these differences:
/// - capacity() is always Capacity. An operation that would exceed it throws std::length_error and leaves the elements unchanged.
/// - Moving and swapping work element by element, so they take linear time and invalidate iterators, pointers and references.
/// - There is no allocator, and T must be a complete type.
/// - In builds without exceptions, errors call std::abort().
///
/// The range members of C++23 are available in C++20 too. The try_ and unchecked_ members come from std::inplace_vector (C++26).
/// Violated preconditions are caught by assert, so only in builds without NDEBUG.
///
/// @tparam T type of the elements
/// @tparam Capacity largest number of elements, may be 0
template <typename T, std::size_t Capacity> class static_vector {
  static_assert(std::is_object_v<T> && std::same_as<T, std::remove_cv_t<T>>, "static_vector requires a non-const, non-volatile object type");

public:
  using value_type = T;                                                 ///< Type of the elements
  using size_type = std::size_t;                                        ///< Unsigned type of sizes and indices
  using difference_type = std::ptrdiff_t;                               ///< Signed type of iterator distances
  using reference = value_type &;                                       ///< Reference to an element
  using const_reference = value_type const &;                           ///< Reference to a const element
  using pointer = value_type *;                                         ///< Pointer to an element
  using const_pointer = value_type const *;                             ///< Pointer to a const element
  using iterator = pointer;                                             ///< Contiguous iterator
  using const_iterator = const_pointer;                                 ///< Contiguous iterator over const elements
  using reverse_iterator = std::reverse_iterator<iterator>;             ///< Reverse iterator
  using const_reverse_iterator = std::reverse_iterator<const_iterator>; ///< Reverse iterator over const elements

  /// Constructs an empty container.
  constexpr static_vector() noexcept = default;

  /// Constructs the container with value-initialized elements.
  /// @param[in] count number of elements
  /// @throws std::length_error if count > capacity()
  constexpr explicit static_vector(size_type count);

  /// Constructs the container with copies of a value.
  /// @param[in] count number of elements
  /// @param[in] value value to copy
  /// @throws std::length_error if count > capacity()
  constexpr static_vector(size_type count, const_reference value);

  /// Constructs the container with the elements of [first, last).
  /// @param[in] first start of the range
  /// @param[in] last end of the range
  /// @throws std::length_error if the range has more than capacity() elements
  template <static_vector_detail::legacy_input_iterator InputIt> constexpr static_vector(InputIt first, InputIt last);

#if defined(__cpp_lib_containers_ranges) || defined(__cpp_lib_ranges_to_container)
  /// Constructs the container with the elements of a range. Available when the standard library has std::from_range (C++23).
  /// @param[in] range source of the elements
  /// @throws std::length_error if the range has more than capacity() elements
  template <static_vector_detail::compatible_range<T> Range> constexpr static_vector(std::from_range_t /*tag*/, Range &&range);
#endif

  /// Constructs the container with the elements of an initializer list.
  /// @param[in] values source of the elements
  /// @throws std::length_error if the list has more than capacity() elements
  constexpr static_vector(std::initializer_list<value_type> values);

  /// Constructs the container with copies of the elements of another one.
  /// @param[in] other source of the elements
  constexpr static_vector(static_vector const &other);

  /// Constructs the container by moving the elements of another one, which is empty afterwards.
  /// @param[in,out] other source of the elements
  constexpr static_vector(static_vector &&other) noexcept(Capacity == 0 || std::is_nothrow_move_constructible_v<T>);

  /// Destroys the elements. Trivial if the destructor of T is and T is default constructible.
  constexpr ~static_vector() = default;

  /// Replaces the elements with copies of the elements of another container.
  /// @param[in] other source of the elements
  /// @return *this
  constexpr static_vector &operator=(static_vector const &other);

  /// Replaces the elements by moving the elements of another container, which is empty afterwards.
  /// @param[in,out] other source of the elements
  /// @return *this
  constexpr static_vector &operator=(static_vector &&other) noexcept(Capacity == 0 || std::is_nothrow_move_constructible_v<T>);

  /// Replaces the elements with the elements of an initializer list.
  /// @param[in] values source of the elements
  /// @return *this
  /// @throws std::length_error if the list has more than capacity() elements
  constexpr static_vector &operator=(std::initializer_list<value_type> values);

  /// Replaces the elements with copies of a value.
  /// @param[in] count new number of elements
  /// @param[in] value value to copy, may be an element of this container
  /// @throws std::length_error if count > capacity()
  constexpr void assign(size_type count, const_reference value);

  /// Replaces the elements with the elements of [first, last).
  /// @param[in] first start of the range, not an iterator into this container
  /// @param[in] last end of the range, not an iterator into this container
  /// @throws std::length_error if the range has more than capacity() elements. A single-pass range leaves the container empty then.
  template <static_vector_detail::legacy_input_iterator InputIt> constexpr void assign(InputIt first, InputIt last);

  /// Replaces the elements with the elements of an initializer list.
  /// @param[in] values source of the elements
  /// @throws std::length_error if the list has more than capacity() elements
  constexpr void assign(std::initializer_list<value_type> values);

  /// Replaces the elements with the elements of a range.
  /// @param[in] range source of the elements, does not overlap this container
  /// @throws std::length_error if the range has more than capacity() elements. A single-pass range leaves the container empty then.
  template <static_vector_detail::compatible_range<T> Range> constexpr void assign_range(Range &&range);

  /// Returns the element at an index, with bounds checking.
  /// @param[in] index index of the element
  /// @return Reference to the element
  /// @throws std::out_of_range if index >= size()
  [[nodiscard]] constexpr reference at(size_type index);

  /// @copydoc at(size_type)
  [[nodiscard]] constexpr const_reference at(size_type index) const;

  /// Returns the element at an index.
  /// @param[in] index index of the element
  /// @return Reference to the element
  /// @pre index < size()
  [[nodiscard]] constexpr reference operator[](size_type index) noexcept;

  /// @copydoc operator[](size_type)
  [[nodiscard]] constexpr const_reference operator[](size_type index) const noexcept;

  /// Returns the first element.
  /// @return Reference to the element
  /// @pre !empty()
  [[nodiscard]] constexpr reference front() noexcept;

  /// @copydoc front()
  [[nodiscard]] constexpr const_reference front() const noexcept;

  /// Returns the last element.
  /// @return Reference to the element
  /// @pre !empty()
  [[nodiscard]] constexpr reference back() noexcept;

  /// @copydoc back()
  [[nodiscard]] constexpr const_reference back() const noexcept;

  /// Returns a pointer to the elements.
  /// @return Pointer such that [data(), data() + size()) is a valid range
  [[nodiscard]] constexpr pointer data() noexcept;

  /// @copydoc data()
  [[nodiscard]] constexpr const_pointer data() const noexcept;

  /// Returns an iterator to the first element.
  /// @return Iterator equal to end() if the container is empty
  [[nodiscard]] constexpr iterator begin() noexcept;

  /// @copydoc begin()
  [[nodiscard]] constexpr const_iterator begin() const noexcept;

  /// @copydoc begin()
  [[nodiscard]] constexpr const_iterator cbegin() const noexcept;

  /// Returns an iterator past the last element.
  /// @return Past-the-end iterator
  [[nodiscard]] constexpr iterator end() noexcept;

  /// @copydoc end()
  [[nodiscard]] constexpr const_iterator end() const noexcept;

  /// @copydoc end()
  [[nodiscard]] constexpr const_iterator cend() const noexcept;

  /// Returns a reverse iterator to the last element.
  /// @return Iterator equal to rend() if the container is empty
  [[nodiscard]] constexpr reverse_iterator rbegin() noexcept;

  /// @copydoc rbegin()
  [[nodiscard]] constexpr const_reverse_iterator rbegin() const noexcept;

  /// @copydoc rbegin()
  [[nodiscard]] constexpr const_reverse_iterator crbegin() const noexcept;

  /// Returns a reverse iterator past the first element.
  /// @return Past-the-end reverse iterator
  [[nodiscard]] constexpr reverse_iterator rend() noexcept;

  /// @copydoc rend()
  [[nodiscard]] constexpr const_reverse_iterator rend() const noexcept;

  /// @copydoc rend()
  [[nodiscard]] constexpr const_reverse_iterator crend() const noexcept;

  /// Checks whether the container has no elements.
  /// @return true if size() == 0
  [[nodiscard]] constexpr bool empty() const noexcept;

  /// Returns the number of elements.
  /// @return Number of elements
  [[nodiscard]] constexpr size_type size() const noexcept;

  /// Returns the largest possible number of elements.
  /// @return Capacity
  [[nodiscard]] static constexpr size_type max_size() noexcept;

  /// Returns the number of elements the container has space for.
  /// @return Capacity
  [[nodiscard]] static constexpr size_type capacity() noexcept;

  /// Checks that a number of elements fits; the capacity never changes.
  /// @param[in] new_capacity required number of elements
  /// @throws std::length_error if new_capacity > capacity()
  static constexpr void reserve(size_type new_capacity);

  /// Does nothing, the capacity never changes.
  static constexpr void shrink_to_fit() noexcept;

  /// Destroys all elements.
  constexpr void clear() noexcept;

  /// Inserts a copy of a value.
  /// @param[in] position iterator to insert before
  /// @param[in] value value to copy, may be an element of this container
  /// @return Iterator to the new element
  /// @throws std::length_error if size() == capacity()
  constexpr iterator insert(const_iterator position, const_reference value);

  /// Inserts a value by moving it.
  /// @param[in] position iterator to insert before
  /// @param[in] value value to move from
  /// @return Iterator to the new element
  /// @throws std::length_error if size() == capacity()
  constexpr iterator insert(const_iterator position, value_type &&value);

  /// Inserts copies of a value.
  /// @param[in] position iterator to insert before
  /// @param[in] count number of copies
  /// @param[in] value value to copy, may be an element of this container
  /// @return Iterator to the first new element, or position if count == 0
  /// @throws std::length_error if size() + count > capacity()
  constexpr iterator insert(const_iterator position, size_type count, const_reference value);

  /// Inserts the elements of [first, last).
  /// @param[in] position iterator to insert before
  /// @param[in] first start of the range, not an iterator into this container
  /// @param[in] last end of the range, not an iterator into this container
  /// @return Iterator to the first new element, or position if the range is empty
  /// @throws std::length_error if the elements do not fit
  template <static_vector_detail::legacy_input_iterator InputIt> constexpr iterator insert(const_iterator position, InputIt first, InputIt last);

  /// Inserts the elements of an initializer list.
  /// @param[in] position iterator to insert before
  /// @param[in] values source of the elements
  /// @return Iterator to the first new element, or position if the list is empty
  /// @throws std::length_error if the elements do not fit
  constexpr iterator insert(const_iterator position, std::initializer_list<value_type> values);

  /// Inserts the elements of a range.
  /// @param[in] position iterator to insert before
  /// @param[in] range source of the elements, does not overlap this container
  /// @return Iterator to the first new element, or position if the range is empty
  /// @throws std::length_error if the elements do not fit
  template <static_vector_detail::compatible_range<T> Range> constexpr iterator insert_range(const_iterator position, Range &&range);

  /// Inserts an element constructed from arguments.
  /// @param[in] position iterator to insert before
  /// @param[in] args constructor arguments, may refer to elements of this container
  /// @return Iterator to the new element
  /// @throws std::length_error if size() == capacity()
  template <typename... Args> constexpr iterator emplace(const_iterator position, Args &&...args);

  /// Removes an element.
  /// @param[in] position iterator to the element
  /// @return Iterator to the element that followed the removed one
  constexpr iterator erase(const_iterator position);

  /// Removes the elements of [first, last).
  /// @param[in] first iterator to the first element to remove
  /// @param[in] last iterator past the last element to remove
  /// @return Iterator to the element that followed the removed ones
  constexpr iterator erase(const_iterator first, const_iterator last);

  /// Appends a copy of a value.
  /// @param[in] value value to copy, may be an element of this container
  /// @throws std::length_error if size() == capacity()
  constexpr void push_back(const_reference value);

  /// Appends a value by moving it.
  /// @param[in] value value to move from
  /// @throws std::length_error if size() == capacity()
  constexpr void push_back(value_type &&value);

  /// Appends an element constructed from arguments.
  /// @param[in] args constructor arguments, may refer to elements of this container
  /// @return Reference to the new element
  /// @throws std::length_error if size() == capacity()
  template <typename... Args> constexpr reference emplace_back(Args &&...args);

  /// Appends the elements of a range.
  /// @param[in] range source of the elements, does not overlap this container
  /// @throws std::length_error if the elements do not fit
  template <static_vector_detail::compatible_range<T> Range> constexpr void append_range(Range &&range);

  /// Appends a copy of a value if there is space.
  /// @param[in] value value to copy
  /// @return Pointer to the new element, or nullptr if the container is full
  [[nodiscard]] constexpr pointer try_push_back(const_reference value);

  /// Appends a value by moving it if there is space. The value is left alone if the container is full.
  /// @param[in] value value to move from
  /// @return Pointer to the new element, or nullptr if the container is full
  [[nodiscard]] constexpr pointer try_push_back(value_type &&value);

  /// Appends an element constructed from arguments if there is space.
  /// @param[in] args constructor arguments, left alone if the container is full
  /// @return Pointer to the new element, or nullptr if the container is full
  template <typename... Args> [[nodiscard]] constexpr pointer try_emplace_back(Args &&...args);

  /// Appends a copy of a value without checking the capacity.
  /// @param[in] value value to copy
  /// @return Reference to the new element
  /// @pre size() < capacity()
  constexpr reference unchecked_push_back(const_reference value);

  /// Appends a value by moving it, without checking the capacity.
  /// @param[in] value value to move from
  /// @return Reference to the new element
  /// @pre size() < capacity()
  constexpr reference unchecked_push_back(value_type &&value);

  /// Appends an element constructed from arguments without checking the capacity.
  /// @param[in] args constructor arguments
  /// @return Reference to the new element
  /// @pre size() < capacity()
  template <typename... Args> constexpr reference unchecked_emplace_back(Args &&...args);

  /// Removes the last element.
  /// @pre !empty()
  constexpr void pop_back() noexcept;

  /// Changes the number of elements. New elements are value-initialized.
  /// @param[in] count new number of elements
  /// @throws std::length_error if count > capacity()
  constexpr void resize(size_type count);

  /// Changes the number of elements. New elements are copies of a value.
  /// @param[in] count new number of elements
  /// @param[in] value value to copy, may be an element of this container
  /// @throws std::length_error if count > capacity()
  constexpr void resize(size_type count, const_reference value);

  /// Exchanges the elements with another container, element by element.
  /// @param[in,out] other container to swap with
  constexpr void swap(static_vector &other) noexcept(Capacity == 0 || (std::is_nothrow_swappable_v<T> && std::is_nothrow_move_constructible_v<T>));

private:
  static_vector_detail::storage<T, Capacity> elements;

  /// Throws if the given number of additional elements does not fit.
  constexpr void require_space(size_type additional) const;

  /// Destroys all elements from the given index on.
  constexpr void truncate(size_type new_size) noexcept;

  /// Appends [first, first + additional); the space must have been checked.
  template <typename It> constexpr void append_counted(It first, size_type additional);

  template <typename It> constexpr void append_iterators(It first, It last);
  template <typename Range> constexpr void append_elements(Range &&range);
  template <typename It, typename Sentinel> constexpr void append_single_pass(It first, Sentinel last);

  /// Appends elements constructed from the same arguments: none or one value. Has no effects if a constructor throws.
  template <typename... Args> constexpr void append_copies(size_type additional, Args const &...args);

  /// Moves the elements from the index first_new to the end in front of position.
  constexpr iterator rotate_into_place(difference_type position, size_type first_new);
};

/// Checks whether two containers have equal elements.
/// @param[in] lhs first container
/// @param[in] rhs second container
/// @return true if the sizes and all elements are equal
template <typename T, std::size_t Capacity>
  requires requires(T const &value) {
    { value == value } -> std::convertible_to<bool>;
  }
[[nodiscard]] constexpr bool operator==(static_vector<T, Capacity> const &lhs, static_vector<T, Capacity> const &rhs);

/// Compares two containers lexicographically. Elements without operator<=> are compared with operator<.
/// @param[in] lhs first container
/// @param[in] rhs second container
/// @return Ordering of the first pair of elements that differ, or of the sizes
template <static_vector_detail::ordered T, std::size_t Capacity>
[[nodiscard]] constexpr auto operator<=>(static_vector<T, Capacity> const &lhs, static_vector<T, Capacity> const &rhs);

/// Exchanges the elements of two containers.
/// @param[in,out] lhs first container
/// @param[in,out] rhs second container
template <typename T, std::size_t Capacity>
constexpr void swap(static_vector<T, Capacity> &lhs, static_vector<T, Capacity> &rhs) noexcept(noexcept(lhs.swap(rhs)));

/// Removes all elements that compare equal to a value.
/// @param[in,out] container container to remove from
/// @param[in] value value to remove, not an element of the container
/// @return Number of removed elements
template <typename T, std::size_t Capacity, typename U = T> constexpr std::size_t erase(static_vector<T, Capacity> &container, U const &value);

/// Removes all elements that satisfy a predicate.
/// @param[in,out] container container to remove from
/// @param[in] predicate unary predicate that returns true for the elements to remove
/// @return Number of removed elements
template <typename T, std::size_t Capacity, typename Predicate>
constexpr std::size_t erase_if(static_vector<T, Capacity> &container, Predicate predicate);

/// @cond
namespace static_vector_detail {

/// Elements and their number, for types without a trivial destructor. Constant evaluation cannot construct elements one by one in an
/// inactive array, so it takes memory from std::allocator, which never happens at run time.
template <typename T, std::size_t Capacity> class storage {
  union {
    T elements[Capacity];
    T *allocated;
  };

public:
  std::size_t count = 0;

  constexpr storage() noexcept : allocated(nullptr) {}
  storage(storage const &) = delete;
  storage(storage &&) = delete;
  storage &operator=(storage const &) = delete;
  storage &operator=(storage &&) = delete;
  constexpr ~storage() {
    std::destroy(data(), data() + count);
    if(std::is_constant_evaluated()) {
      if(allocated != nullptr) {
        std::allocator<T>{}.deallocate(allocated, Capacity);
      }
    }
  }

  /// Must run before the first element is constructed.
  constexpr void prepare() {
    if(std::is_constant_evaluated()) {
      if(allocated == nullptr) {
        allocated = std::allocator<T>{}.allocate(Capacity);
      }
    }
  }
  constexpr T *data() noexcept {
    if(std::is_constant_evaluated()) {
      return allocated;
    }
    return elements;
  }
  [[nodiscard]] constexpr T const *data() const noexcept {
    if(std::is_constant_evaluated()) {
      return allocated;
    }
    return elements;
  }
};

/// Elements and their number, for types that need no destruction. Constant evaluation starts with value-initialized elements, so a constexpr variable
/// can hold the container.
template <typename T, std::size_t Capacity>
  requires(Capacity != 0 && std::is_trivially_destructible_v<T> && constexpr_default_constructible<T>)
class storage<T, Capacity> {
  struct uninitialized {};
  struct initialized {};
  union buffer {
    unsigned char none;
    T elements[Capacity];
    constexpr explicit buffer(uninitialized /*tag*/) noexcept : none{} {}
    constexpr explicit buffer(initialized /*tag*/) : elements() {}
  };
  buffer slots = std::is_constant_evaluated() ? buffer(initialized{}) : buffer(uninitialized{});

public:
  std::size_t count = 0;

  constexpr void prepare() noexcept {}
  constexpr T *data() noexcept { return slots.elements; }
  [[nodiscard]] constexpr T const *data() const noexcept { return slots.elements; }
};

template <typename T> class storage<T, 0> {
public:
  std::size_t count = 0;

  constexpr void prepare() noexcept {}
  constexpr T *data() noexcept { return nullptr; }
  [[nodiscard]] constexpr T const *data() const noexcept { return nullptr; }
};

inline void throw_length_error() {
#ifdef __cpp_exceptions
  throw std::length_error("static_vector capacity exceeded");
#else
  std::abort();
#endif
}

inline void throw_out_of_range() {
#ifdef __cpp_exceptions
  throw std::out_of_range("static_vector index out of range");
#else
  std::abort();
#endif
}

struct synth_three_way {
  template <typename T> constexpr auto operator()(T const &lhs, T const &rhs) const {
    if constexpr(std::three_way_comparable<T>) {
      return lhs <=> rhs;
    } else {
      if(lhs < rhs) {
        return std::weak_ordering::less;
      }
      return rhs < lhs ? std::weak_ordering::greater : std::weak_ordering::equivalent;
    }
  }
};

} // namespace static_vector_detail

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::require_space(size_type additional) const {
  if(additional > Capacity - elements.count) {
    static_vector_detail::throw_length_error();
  }
}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::truncate(size_type new_size) noexcept {
  if constexpr(!std::is_trivially_destructible_v<T>) {
    std::destroy(begin() + new_size, end());
  }
  elements.count = new_size;
}

template <typename T, std::size_t Capacity>
template <typename... Args>
constexpr auto static_vector<T, Capacity>::unchecked_emplace_back(Args &&...args) -> reference {
  assert(elements.count < Capacity);
  elements.prepare();
  auto *const element = std::construct_at(elements.data() + elements.count, std::forward<Args>(args)...);
  ++elements.count;
  return *element;
}

template <typename T, std::size_t Capacity>
template <typename It>
constexpr void static_vector<T, Capacity>::append_counted(It first, size_type additional) {
  if(std::is_constant_evaluated()) {
    for(; additional != 0; --additional, ++first) {
      unchecked_emplace_back(*first);
    }
  } else {
    std::uninitialized_copy_n(std::move(first), additional, end());
    elements.count += additional;
  }
}

template <typename T, std::size_t Capacity>
template <typename It, typename Sentinel>
constexpr void static_vector<T, Capacity>::append_single_pass(It first, Sentinel last) {
  auto const old_size = elements.count;
  for(; first != last; ++first) {
    if(elements.count == Capacity) {
      truncate(old_size);
      static_vector_detail::throw_length_error();
    }
    unchecked_emplace_back(*first);
  }
}

template <typename T, std::size_t Capacity> template <typename It> constexpr void static_vector<T, Capacity>::append_iterators(It first, It last) {
  using category = typename std::iterator_traits<It>::iterator_category;
  if constexpr(std::derived_from<category, std::forward_iterator_tag>) {
    auto const additional = static_cast<size_type>(std::distance(first, last));
    require_space(additional);
    append_counted(first, additional);
  } else {
    append_single_pass(std::move(first), std::move(last));
  }
}

template <typename T, std::size_t Capacity> template <typename Range> constexpr void static_vector<T, Capacity>::append_elements(Range &&range) {
  if constexpr(std::ranges::sized_range<Range> || std::ranges::forward_range<Range>) {
    auto const additional = static_cast<size_type>(std::ranges::distance(range));
    require_space(additional);
    auto first = std::ranges::begin(range);
    for(size_type i = 0; i != additional; ++i, ++first) {
      unchecked_emplace_back(*first);
    }
  } else {
    append_single_pass(std::ranges::begin(range), std::ranges::end(range));
  }
}

template <typename T, std::size_t Capacity>
template <typename... Args>
constexpr void static_vector<T, Capacity>::append_copies(size_type additional, Args const &...args) {
  require_space(additional);
  struct rollback {
    static_vector *target;
    size_type size;
    constexpr ~rollback() { target->truncate(size); }
  } guard{this, elements.count};
  for(; additional != 0; --additional) {
    unchecked_emplace_back(args...);
  }
  guard.size = elements.count;
}

// ponytail: about three moves per shifted element; shift with move_backward if insertion in the middle ever shows up in a profile
template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::rotate_into_place(difference_type position, size_type first_new) -> iterator {
  std::rotate(begin() + position, begin() + first_new, end());
  return begin() + position;
}

template <typename T, std::size_t Capacity> constexpr static_vector<T, Capacity>::static_vector(size_type count) : static_vector() {
  append_copies(count);
}

template <typename T, std::size_t Capacity>
constexpr static_vector<T, Capacity>::static_vector(size_type count, const_reference value) : static_vector() {
  append_copies(count, value);
}

template <typename T, std::size_t Capacity>
template <static_vector_detail::legacy_input_iterator InputIt>
constexpr static_vector<T, Capacity>::static_vector(InputIt first, InputIt last) : static_vector() {
  append_iterators(std::move(first), std::move(last));
}

#if defined(__cpp_lib_containers_ranges) || defined(__cpp_lib_ranges_to_container)
template <typename T, std::size_t Capacity>
template <static_vector_detail::compatible_range<T> Range>
constexpr static_vector<T, Capacity>::static_vector(std::from_range_t /*tag*/, Range &&range) : static_vector() {
  append_elements(range);
}
#endif

template <typename T, std::size_t Capacity>
constexpr static_vector<T, Capacity>::static_vector(std::initializer_list<value_type> values) : static_vector(values.begin(), values.end()) {}

template <typename T, std::size_t Capacity>
constexpr static_vector<T, Capacity>::static_vector(static_vector const &other) : static_vector(other.begin(), other.end()) {}

template <typename T, std::size_t Capacity>
constexpr static_vector<T, Capacity>::static_vector(static_vector &&other) noexcept(Capacity == 0 || std::is_nothrow_move_constructible_v<T>)
    : static_vector() {
  append_counted(std::make_move_iterator(other.begin()), other.elements.count);
  other.clear();
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::operator=(static_vector const &other) -> static_vector & {
  if(this != std::addressof(other)) {
    clear();
    append_counted(other.begin(), other.elements.count);
  }
  return *this;
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::operator=(static_vector &&other) noexcept(Capacity == 0 || std::is_nothrow_move_constructible_v<T>)
    -> static_vector & {
  if(this != std::addressof(other)) {
    clear();
    append_counted(std::make_move_iterator(other.begin()), other.elements.count);
    other.clear();
  }
  return *this;
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::operator=(std::initializer_list<value_type> values) -> static_vector & {
  assign(values);
  return *this;
}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::assign(size_type count, const_reference value) {
  reserve(count);
  std::fill(begin(), begin() + std::min(elements.count, count), value);
  resize(count, value);
}

template <typename T, std::size_t Capacity>
template <static_vector_detail::legacy_input_iterator InputIt>
constexpr void static_vector<T, Capacity>::assign(InputIt first, InputIt last) {
  if constexpr(std::derived_from<typename std::iterator_traits<InputIt>::iterator_category, std::forward_iterator_tag>) {
    reserve(static_cast<size_type>(std::distance(first, last)));
  }
  clear();
  append_iterators(std::move(first), std::move(last));
}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::assign(std::initializer_list<value_type> values) {
  assign(values.begin(), values.end());
}

template <typename T, std::size_t Capacity>
template <static_vector_detail::compatible_range<T> Range>
constexpr void static_vector<T, Capacity>::assign_range(Range &&range) {
  if constexpr(std::ranges::sized_range<Range> || std::ranges::forward_range<Range>) {
    reserve(static_cast<size_type>(std::ranges::distance(range)));
  }
  clear();
  append_elements(range);
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::at(size_type index) -> reference {
  if(index >= elements.count) {
    static_vector_detail::throw_out_of_range();
  }
  return data()[index];
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::at(size_type index) const -> const_reference {
  if(index >= elements.count) {
    static_vector_detail::throw_out_of_range();
  }
  return data()[index];
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::operator[](size_type index) noexcept -> reference {
  assert(index < elements.count);
  return data()[index];
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::operator[](size_type index) const noexcept -> const_reference {
  assert(index < elements.count);
  return data()[index];
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::front() noexcept -> reference { return (*this)[0]; }

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::front() const noexcept -> const_reference {
  return (*this)[0];
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::back() noexcept -> reference {
  return (*this)[elements.count - 1];
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::back() const noexcept -> const_reference {
  return (*this)[elements.count - 1];
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::data() noexcept -> pointer { return elements.data(); }

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::data() const noexcept -> const_pointer {
  return elements.data();
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::begin() noexcept -> iterator { return data(); }

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::begin() const noexcept -> const_iterator { return data(); }

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::cbegin() const noexcept -> const_iterator { return data(); }

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::end() noexcept -> iterator { return data() + elements.count; }

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::end() const noexcept -> const_iterator {
  return data() + elements.count;
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::cend() const noexcept -> const_iterator {
  return data() + elements.count;
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::rbegin() noexcept -> reverse_iterator {
  return reverse_iterator(end());
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::rbegin() const noexcept -> const_reverse_iterator {
  return const_reverse_iterator(end());
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::crbegin() const noexcept -> const_reverse_iterator {
  return const_reverse_iterator(end());
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::rend() noexcept -> reverse_iterator {
  return reverse_iterator(begin());
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::rend() const noexcept -> const_reverse_iterator {
  return const_reverse_iterator(begin());
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::crend() const noexcept -> const_reverse_iterator {
  return const_reverse_iterator(begin());
}

template <typename T, std::size_t Capacity> constexpr bool static_vector<T, Capacity>::empty() const noexcept { return elements.count == 0; }

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::size() const noexcept -> size_type { return elements.count; }

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::max_size() noexcept -> size_type { return Capacity; }

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::capacity() noexcept -> size_type { return Capacity; }

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::reserve(size_type new_capacity) {
  if(new_capacity > Capacity) {
    static_vector_detail::throw_length_error();
  }
}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::shrink_to_fit() noexcept {}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::clear() noexcept { truncate(0); }

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::insert(const_iterator position, const_reference value) -> iterator {
  return emplace(position, value);
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::insert(const_iterator position, value_type &&value) -> iterator {
  return emplace(position, std::move(value));
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::insert(const_iterator position, size_type count, const_reference value) -> iterator {
  auto const index = position - cbegin();
  auto const old_size = elements.count;
  append_copies(count, value);
  return rotate_into_place(index, old_size);
}

template <typename T, std::size_t Capacity>
template <static_vector_detail::legacy_input_iterator InputIt>
constexpr auto static_vector<T, Capacity>::insert(const_iterator position, InputIt first, InputIt last) -> iterator {
  auto const index = position - cbegin();
  auto const old_size = elements.count;
  append_iterators(std::move(first), std::move(last));
  return rotate_into_place(index, old_size);
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::insert(const_iterator position, std::initializer_list<value_type> values) -> iterator {
  return insert(position, values.begin(), values.end());
}

template <typename T, std::size_t Capacity>
template <static_vector_detail::compatible_range<T> Range>
constexpr auto static_vector<T, Capacity>::insert_range(const_iterator position, Range &&range) -> iterator {
  auto const index = position - cbegin();
  auto const old_size = elements.count;
  append_elements(range);
  return rotate_into_place(index, old_size);
}

template <typename T, std::size_t Capacity>
template <typename... Args>
constexpr auto static_vector<T, Capacity>::emplace(const_iterator position, Args &&...args) -> iterator {
  auto const index = position - cbegin();
  auto const old_size = elements.count;
  emplace_back(std::forward<Args>(args)...);
  return rotate_into_place(index, old_size);
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::erase(const_iterator position) -> iterator {
  return erase(position, position + 1);
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::erase(const_iterator first, const_iterator last) -> iterator {
  auto const target = begin() + (first - cbegin());
  if(first != last) {
    auto *const new_end = std::move(begin() + (last - cbegin()), end(), target);
    truncate(static_cast<size_type>(new_end - begin()));
  }
  return target;
}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::push_back(const_reference value) { emplace_back(value); }

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::push_back(value_type &&value) {
  emplace_back(std::move(value));
}

template <typename T, std::size_t Capacity>
template <typename... Args>
constexpr auto static_vector<T, Capacity>::emplace_back(Args &&...args) -> reference {
  require_space(1);
  return unchecked_emplace_back(std::forward<Args>(args)...);
}

template <typename T, std::size_t Capacity>
template <static_vector_detail::compatible_range<T> Range>
constexpr void static_vector<T, Capacity>::append_range(Range &&range) {
  append_elements(range);
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::try_push_back(const_reference value) -> pointer {
  return try_emplace_back(value);
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::try_push_back(value_type &&value) -> pointer {
  return try_emplace_back(std::move(value));
}

template <typename T, std::size_t Capacity>
template <typename... Args>
constexpr auto static_vector<T, Capacity>::try_emplace_back(Args &&...args) -> pointer {
  if(elements.count == Capacity) {
    return nullptr;
  }
  return std::addressof(unchecked_emplace_back(std::forward<Args>(args)...));
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::unchecked_push_back(const_reference value) -> reference {
  return unchecked_emplace_back(value);
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::unchecked_push_back(value_type &&value) -> reference {
  return unchecked_emplace_back(std::move(value));
}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::pop_back() noexcept {
  assert(elements.count != 0);
  truncate(elements.count - 1);
}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::resize(size_type count) {
  if(count < elements.count) {
    truncate(count);
  } else {
    append_copies(count - elements.count);
  }
}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::resize(size_type count, const_reference value) {
  if(count < elements.count) {
    truncate(count);
  } else {
    append_copies(count - elements.count, value);
  }
}

template <typename T, std::size_t Capacity>
constexpr void static_vector<T, Capacity>::swap(static_vector &other) noexcept(Capacity == 0 || (std::is_nothrow_swappable_v<T> &&
                                                                                                 std::is_nothrow_move_constructible_v<T>)) {
  if(this == std::addressof(other)) {
    return;
  }
  auto &shorter = elements.count < other.elements.count ? *this : other;
  auto &longer = elements.count < other.elements.count ? other : *this;
  auto const common = shorter.elements.count;
  std::swap_ranges(shorter.begin(), shorter.end(), longer.begin());
  shorter.append_counted(std::make_move_iterator(longer.begin() + common), longer.elements.count - common);
  longer.truncate(common);
}

template <typename T, std::size_t Capacity>
  requires requires(T const &value) {
    { value == value } -> std::convertible_to<bool>;
  }
constexpr bool operator==(static_vector<T, Capacity> const &lhs, static_vector<T, Capacity> const &rhs) {
  return std::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <static_vector_detail::ordered T, std::size_t Capacity>
constexpr auto operator<=>(static_vector<T, Capacity> const &lhs, static_vector<T, Capacity> const &rhs) {
  return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(), static_vector_detail::synth_three_way{});
}

template <typename T, std::size_t Capacity>
constexpr void swap(static_vector<T, Capacity> &lhs, static_vector<T, Capacity> &rhs) noexcept(noexcept(lhs.swap(rhs))) {
  lhs.swap(rhs);
}

template <typename T, std::size_t Capacity, typename U> constexpr std::size_t erase(static_vector<T, Capacity> &container, U const &value) {
  return erase_if(container, [&value](T const &element) -> bool { return element == value; });
}

template <typename T, std::size_t Capacity, typename Predicate>
constexpr std::size_t erase_if(static_vector<T, Capacity> &container, Predicate predicate) {
  auto const old_size = container.size();
  container.erase(std::remove_if(container.begin(), container.end(), std::move(predicate)), container.end());
  return old_size - container.size();
}

/// @endcond

} // namespace ecpp

#endif
