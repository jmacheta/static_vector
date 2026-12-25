#ifndef ECPP_STATIC_VECTOR_HPP
#define ECPP_STATIC_VECTOR_HPP

#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>

/**
 * Namespace of the ecpp libraries.
 */
namespace ecpp {

/**
 * Implementation details of static_vector, not part of its API.
 */
namespace static_vector_detail {

template <typename T, std::size_t Capacity> class storage;

/// Smallest unsigned type that counts to Capacity
template <std::size_t Capacity>
using smallest_size = std::conditional_t<
    (Capacity <= UINT8_MAX), std::uint8_t,
    std::conditional_t<(Capacity <= UINT16_MAX), std::uint16_t, std::conditional_t<(Capacity <= UINT32_MAX), std::uint32_t, std::size_t>>>;

#ifdef ECPP_STATIC_VECTOR_NO_THROWING_MEMBERS
template <typename> inline constexpr bool throwing_members = false;
#else
template <typename> inline constexpr bool throwing_members = true;
#endif

/**
 * Satisfied unless ECPP_STATIC_VECTOR_NO_THROWING_MEMBERS is defined. If it is not, use the try_ or unchecked_ members.
 */
template <typename T>
concept throwing_members_enabled = throwing_members<T>;

/**
 * Reports an error that std::vector reports with an exception. Builds without exceptions call std::abort().
 *
 * @tparam Exception type of the exception
 * @param args its constructor arguments
 */
template <typename Exception, typename... Args> [[noreturn]] constexpr void fail([[maybe_unused]] Args... args) {
#ifdef __cpp_exceptions
  throw Exception(args...);
#else
  std::abort();
#endif
}

/**
 * Checks a precondition in every build. A violation is an error in the program, so it calls std::abort().
 *
 * @param condition the precondition
 */
constexpr void require(bool condition) noexcept {
  if(!condition) {
    std::abort();
  }
}

/**
 * An iterator that std::vector takes in its iterator-pair functions.
 */
template <typename It>
concept legacy_input_iterator = requires { typename std::iterator_traits<It>::iterator_category; } &&
                                std::convertible_to<typename std::iterator_traits<It>::iterator_category, std::input_iterator_tag>;

/**
 * An iterator whose range can be read twice: by its C++17 category or, like the iterators of many views, only by its C++20 concept.
 */
template <typename It>
concept multi_pass_iterator =
    std::forward_iterator<It> || std::derived_from<typename std::iterator_traits<It>::iterator_category, std::forward_iterator_tag>;

/**
 * A range whose elements convert to T.
 */
template <typename Range, typename T>
concept compatible_range = std::ranges::input_range<Range> && std::convertible_to<std::ranges::range_reference_t<Range>, T>;

/**
 * A type that the relational operators of std::vector accept: it has operator<=> or at least operator<.
 */
template <typename T>
concept ordered = std::three_way_comparable<T> || requires(T const &value) {
  { value < value } -> std::convertible_to<bool>;
};

/**
 * Fails to be a constant expression if initializing a T from `{}` is not one.
 *
 * @return true
 */
template <typename T> constexpr bool initializes_from_braces() {
  [[maybe_unused]] T const sample[1]{};
  return true;
}

/**
 * A type that `{}` initializes in constant expressions. Only function bodies may ask: inside a class that encloses T the answer can be
 * wrong or an error.
 */
template <typename T>
concept constexpr_default_constructible =
    requires(void (&function)(T)) { function({}); } && requires { typename std::bool_constant<initializes_from_braces<T>()>; };

/**
 * The same for `T()`, which types with an explicit default constructor need.
 */
template <typename T>
concept constexpr_explicitly_default_constructible = requires { typename std::bool_constant<(static_cast<void>(T()), true)>; };

} // namespace static_vector_detail

#if defined(__cpp_lib_optional) && __cpp_lib_optional >= 202506L
/// Reference to an object or nothing
template <typename T> using optional_reference = std::optional<T &>;
#else
/**
 * Reference to an object or nothing. Where the standard library has std::optional<T &> (C++26), this name is an alias of it.
 *
 * The class has a part of the interface of std::optional<T &> and the same layout, one pointer.
 *
 * @tparam T type of the object
 */
template <typename T> class optional_reference {
  /// The object, or nullptr
  T *object = nullptr;

public:
  using value_type = T; ///< Type of the object

  /**
   * Constructs an empty optional.
   */
  constexpr optional_reference() noexcept = default;

  /**
   * Constructs an empty optional.
   */
  constexpr optional_reference(std::nullopt_t /*tag*/) noexcept {}

  /**
   * Constructs an optional that refers to an object.
   *
   * @param target the object
   */
  constexpr explicit optional_reference(std::in_place_t /*tag*/, std::type_identity_t<T> &target) noexcept : object(std::addressof(target)) {}

  /**
   * Rejects temporary objects.
   */
  optional_reference(std::in_place_t /*tag*/, std::type_identity_t<T> const && /*target*/) = delete;

  /**
   * Checks whether there is an object.
   *
   * @return true if there is one
   */
  [[nodiscard]] constexpr bool has_value() const noexcept { return object != nullptr; }

  /**
   * Checks whether there is an object.
   *
   * @return true if there is one
   */
  [[nodiscard]] constexpr explicit operator bool() const noexcept { return object != nullptr; }

  /**
   * Returns the object, which must exist.
   *
   * @return Reference to the object
   */
  [[nodiscard]] constexpr T &operator*() const noexcept {
    static_vector_detail::require(object != nullptr);
    return *object;
  }

  /**
   * Accesses a member of the object, which must exist.
   *
   * @return Pointer to the object
   */
  [[nodiscard]] constexpr T *operator->() const noexcept {
    static_vector_detail::require(object != nullptr);
    return object;
  }

  /**
   * Returns the object, with a check.
   *
   * @return Reference to the object
   *
   * @throws std::bad_optional_access if there is no object
   */
  [[nodiscard]] constexpr T &value() const {
    if(object == nullptr) {
      static_vector_detail::fail<std::bad_optional_access>();
    }
    return *object;
  }

  /**
   * Checks whether an optional is empty.
   *
   * @param optional the optional
   *
   * @return true if it is empty
   */
  [[nodiscard]] friend constexpr bool operator==(optional_reference optional, std::nullopt_t /*tag*/) noexcept { return !optional.has_value(); }
};
#endif

/**
 * Container with the interface of std::vector that keeps up to Capacity elements inside the object and never allocates memory at run time.
 *
 * The members behave as those of std::vector in the C++ standard, with these differences:
 * - capacity() is always Capacity. An operation that would exceed it throws std::length_error and leaves the elements unchanged,
 *   except for assign() and assign_range() from a single-pass range, which leave the container empty.
 * - Moving and swapping work element by element, so they take linear time and invalidate iterators, pointers and references.
 * - There is no allocator, and T must be a complete type.
 * - Swapping and inserting several elements need a swappable T.
 * - In constant expressions, a T with a trivial destructor needs a constexpr default constructor or, up to a capacity of 256, a trivial
 *   copy constructor. Each append to an empty container then initializes all of the storage.
 * - In builds without exceptions, errors call std::abort().
 * - With the macro ECPP_STATIC_VECTOR_NO_THROWING_MEMBERS, the members that check the capacity or an index do not exist: at, reserve,
 *   resize, and all that assign, insert or append, except for the try_ and unchecked_ ones. Constructors and operator= remain.
 *
 * The range members of C++23 are available in C++20 too. The try_ and unchecked_ members are those of std::inplace_vector (C++26).
 * Bad indices and positions, and access to an empty container, call std::abort() in every build. Only the unchecked_ members rely on
 * the caller, and check with assert.
 *
 * @tparam T type of the elements
 * @tparam Capacity largest number of elements, may be 0
 */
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

  /**
   * Constructs an empty container.
   */
  constexpr static_vector() noexcept;

  /**
   * Constructs the container with value-initialized elements.
   *
   * @param count number of elements
   *
   * @throws std::length_error if count > capacity()
   */
  constexpr explicit static_vector(size_type count);

  /**
   * Constructs the container with copies of a value.
   *
   * @param count number of elements
   * @param value value to copy
   *
   * @throws std::length_error if count > capacity()
   */
  constexpr static_vector(size_type count, const_reference value);

  /**
   * Constructs the container with the elements of [first, last).
   *
   * @param first start of the range
   * @param last end of the range
   *
   * @throws std::length_error if the range has more than capacity() elements
   */
  template <static_vector_detail::legacy_input_iterator InputIt> constexpr static_vector(InputIt first, InputIt last);

#if defined(__cpp_lib_containers_ranges) || defined(__cpp_lib_ranges_to_container)
  /**
   * Constructs the container with the elements of a range. Available when the standard library has std::from_range (C++23).
   *
   * @param range source of the elements
   *
   * @throws std::length_error if the range has more than capacity() elements
   */
  template <static_vector_detail::compatible_range<T> Range> constexpr static_vector(std::from_range_t /*tag*/, Range &&range);
#endif

  /**
   * Constructs the container with the elements of an initializer list.
   *
   * @param values source of the elements
   *
   * @throws std::length_error if the list has more than capacity() elements
   */
  constexpr static_vector(std::initializer_list<value_type> values);

  /**
   * Constructs the container with copies of the elements of another one.
   *
   * @param other source of the elements
   */
  constexpr static_vector(static_vector const &other);

  /**
   * Constructs the container by moving the elements of another one, which is empty afterwards.
   *
   * @param[in,out] other source of the elements
   */
  constexpr static_vector(static_vector &&other) noexcept(Capacity == 0 || std::is_nothrow_move_constructible_v<T>);

  /**
   * Destroys the elements. Trivial if Capacity is 0 or the destructor of T is trivial.
   */
  constexpr ~static_vector() = default;

  /**
   * Replaces the elements with copies of the elements of another container.
   *
   * @param other source of the elements
   *
   * @return *this
   */
  constexpr static_vector &operator=(static_vector const &other);

  /**
   * Replaces the elements by moving the elements of another container, which is empty afterwards.
   *
   * @param[in,out] other source of the elements
   *
   * @return *this
   */
  constexpr static_vector &operator=(static_vector &&other) noexcept(Capacity == 0 || std::is_nothrow_move_constructible_v<T>);

  /**
   * Replaces the elements with the elements of an initializer list.
   *
   * @param values source of the elements
   *
   * @return *this
   *
   * @throws std::length_error if the list has more than capacity() elements
   */
  constexpr static_vector &operator=(std::initializer_list<value_type> values);

  /**
   * Replaces the elements with copies of a value.
   *
   * @param count new number of elements
   * @param value value to copy, may be an element of this container
   *
   * @throws std::length_error if count > capacity()
   */
  constexpr void assign(size_type count, const_reference value)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Replaces the elements with the elements of [first, last).
   *
   * @param first start of the range, not an iterator into this container
   * @param last end of the range, not an iterator into this container
   *
   * @throws std::length_error if the range has more than capacity() elements. A single-pass range leaves the container empty then.
   */
  template <static_vector_detail::legacy_input_iterator InputIt>
  constexpr void assign(InputIt first, InputIt last)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Replaces the elements with the elements of an initializer list.
   *
   * @param values source of the elements
   *
   * @throws std::length_error if the list has more than capacity() elements
   */
  constexpr void assign(std::initializer_list<value_type> values)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Replaces the elements with the elements of a range.
   *
   * @param range source of the elements, does not overlap this container
   *
   * @throws std::length_error if the range has more than capacity() elements. A single-pass range leaves the container empty then.
   */
  template <static_vector_detail::compatible_range<T> Range>
  constexpr void assign_range(Range &&range)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Returns the element at an index, with bounds checking.
   *
   * @param index index of the element
   *
   * @return Reference to the element
   *
   * @throws std::out_of_range if index >= size()
   */
  [[nodiscard]] constexpr reference at(size_type index)
    requires static_vector_detail::throwing_members_enabled<T>;

  /** @copydoc at(size_type) */
  [[nodiscard]] constexpr const_reference at(size_type index) const
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Returns the element at an index.
   *
   * @param index index of the element
   *
   * @return Reference to the element
   *
   * @pre index < size()
   */
  [[nodiscard]] constexpr reference operator[](size_type index) noexcept;

  /** @copydoc operator[](size_type) */
  [[nodiscard]] constexpr const_reference operator[](size_type index) const noexcept;

  /**
   * Returns the first element.
   *
   * @return Reference to the element
   *
   * @pre !empty()
   */
  [[nodiscard]] constexpr reference front() noexcept;

  /** @copydoc front() */
  [[nodiscard]] constexpr const_reference front() const noexcept;

  /**
   * Returns the last element.
   *
   * @return Reference to the element
   *
   * @pre !empty()
   */
  [[nodiscard]] constexpr reference back() noexcept;

  /** @copydoc back() */
  [[nodiscard]] constexpr const_reference back() const noexcept;

  /**
   * Returns a pointer to the elements.
   *
   * @return Pointer such that [data(), data() + size()) is a valid range
   */
  [[nodiscard]] constexpr pointer data() noexcept;

  /** @copydoc data() */
  [[nodiscard]] constexpr const_pointer data() const noexcept;

  /**
   * Returns an iterator to the first element.
   *
   * @return Iterator equal to end() if the container is empty
   */
  [[nodiscard]] constexpr iterator begin() noexcept;

  /** @copydoc begin() */
  [[nodiscard]] constexpr const_iterator begin() const noexcept;

  /** @copydoc begin() */
  [[nodiscard]] constexpr const_iterator cbegin() const noexcept;

  /**
   * Returns an iterator past the last element.
   *
   * @return Past-the-end iterator
   */
  [[nodiscard]] constexpr iterator end() noexcept;

  /** @copydoc end() */
  [[nodiscard]] constexpr const_iterator end() const noexcept;

  /** @copydoc end() */
  [[nodiscard]] constexpr const_iterator cend() const noexcept;

  /**
   * Returns a reverse iterator to the last element.
   *
   * @return Iterator equal to rend() if the container is empty
   */
  [[nodiscard]] constexpr reverse_iterator rbegin() noexcept;

  /** @copydoc rbegin() */
  [[nodiscard]] constexpr const_reverse_iterator rbegin() const noexcept;

  /** @copydoc rbegin() */
  [[nodiscard]] constexpr const_reverse_iterator crbegin() const noexcept;

  /**
   * Returns a reverse iterator past the first element.
   *
   * @return Past-the-end reverse iterator
   */
  [[nodiscard]] constexpr reverse_iterator rend() noexcept;

  /** @copydoc rend() */
  [[nodiscard]] constexpr const_reverse_iterator rend() const noexcept;

  /** @copydoc rend() */
  [[nodiscard]] constexpr const_reverse_iterator crend() const noexcept;

  /**
   * Checks whether the container has no elements.
   *
   * @return true if size() == 0
   */
  [[nodiscard]] constexpr bool empty() const noexcept;

  /**
   * Returns the number of elements.
   *
   * @return Number of elements
   */
  [[nodiscard]] constexpr size_type size() const noexcept;

  /**
   * Returns the largest possible number of elements.
   *
   * @return Capacity
   */
  [[nodiscard]] static constexpr size_type max_size() noexcept;

  /**
   * Returns the number of elements the container has space for.
   *
   * @return Capacity
   */
  [[nodiscard]] static constexpr size_type capacity() noexcept;

  /**
   * Checks that a number of elements fits; the capacity never changes.
   *
   * @param new_capacity required number of elements
   *
   * @throws std::length_error if new_capacity > capacity()
   */
  static constexpr void reserve(size_type new_capacity)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Does nothing, the capacity never changes.
   */
  static constexpr void shrink_to_fit() noexcept;

  /**
   * Destroys all elements.
   */
  constexpr void clear() noexcept;

  /**
   * Inserts a copy of a value.
   *
   * @param position iterator to insert before
   * @param value value to copy, may be an element of this container
   *
   * @return Iterator to the new element
   *
   * @throws std::length_error if size() == capacity()
   */
  constexpr iterator insert(const_iterator position, const_reference value)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Inserts a value by moving it.
   *
   * @param position iterator to insert before
   * @param value value to move from
   *
   * @return Iterator to the new element
   *
   * @throws std::length_error if size() == capacity()
   */
  constexpr iterator insert(const_iterator position, value_type &&value)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Inserts copies of a value.
   *
   * @param position iterator to insert before
   * @param count number of copies
   * @param value value to copy, may be an element of this container
   *
   * @return Iterator to the first new element, or position if count == 0
   *
   * @throws std::length_error if size() + count > capacity()
   */
  constexpr iterator insert(const_iterator position, size_type count, const_reference value)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Inserts the elements of [first, last).
   *
   * @param position iterator to insert before
   * @param first start of the range, not an iterator into this container
   * @param last end of the range, not an iterator into this container
   *
   * @return Iterator to the first new element, or position if the range is empty
   *
   * @throws std::length_error if the elements do not fit
   */
  template <static_vector_detail::legacy_input_iterator InputIt>
  constexpr iterator insert(const_iterator position, InputIt first, InputIt last)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Inserts the elements of an initializer list.
   *
   * @param position iterator to insert before
   * @param values source of the elements
   *
   * @return Iterator to the first new element, or position if the list is empty
   *
   * @throws std::length_error if the elements do not fit
   */
  constexpr iterator insert(const_iterator position, std::initializer_list<value_type> values)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Inserts the elements of a range.
   *
   * @param position iterator to insert before
   * @param range source of the elements, does not overlap this container
   *
   * @return Iterator to the first new element, or position if the range is empty
   *
   * @throws std::length_error if the elements do not fit
   */
  template <static_vector_detail::compatible_range<T> Range>
  constexpr iterator insert_range(const_iterator position, Range &&range)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Inserts an element constructed from arguments.
   *
   * @param position iterator to insert before
   * @param args constructor arguments, may refer to elements of this container
   *
   * @return Iterator to the new element
   *
   * @throws std::length_error if size() == capacity()
   */
  template <typename... Args>
  constexpr iterator emplace(const_iterator position, Args &&...args)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Removes an element.
   *
   * @param position iterator to the element
   *
   * @return Iterator to the element that followed the removed one
   *
   * @pre position != end()
   */
  constexpr iterator erase(const_iterator position);

  /**
   * Removes the elements of [first, last).
   *
   * @param first iterator to the first element to remove
   * @param last iterator past the last element to remove
   *
   * @return Iterator to the element that followed the removed ones
   */
  constexpr iterator erase(const_iterator first, const_iterator last);

  /**
   * Appends a copy of a value.
   *
   * @param value value to copy, may be an element of this container
   *
   * @throws std::length_error if size() == capacity()
   */
  constexpr void push_back(const_reference value)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Appends a value by moving it.
   *
   * @param value value to move from
   *
   * @throws std::length_error if size() == capacity()
   */
  constexpr void push_back(value_type &&value)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Appends an element constructed from arguments.
   *
   * @param args constructor arguments, may refer to elements of this container
   *
   * @return Reference to the new element
   *
   * @throws std::length_error if size() == capacity()
   */
  template <typename... Args>
  constexpr reference emplace_back(Args &&...args)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Appends the elements of a range.
   *
   * @param range source of the elements, does not overlap this container
   *
   * @throws std::length_error if the elements do not fit
   */
  template <static_vector_detail::compatible_range<T> Range>
  constexpr void append_range(Range &&range)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Appends a copy of a value if there is space.
   *
   * @param value value to copy
   *
   * @return Optional reference to the new element, empty if the container is full
   */
  [[nodiscard]] constexpr optional_reference<value_type> try_push_back(const_reference value);

  /**
   * Appends a value by moving it if there is space. The value is left alone if the container is full.
   *
   * @param value value to move from
   *
   * @return Optional reference to the new element, empty if the container is full
   */
  [[nodiscard]] constexpr optional_reference<value_type> try_push_back(value_type &&value);

  /**
   * Appends an element constructed from arguments if there is space.
   *
   * @param args constructor arguments, left alone if the container is full
   *
   * @return Optional reference to the new element, empty if the container is full
   */
  template <typename... Args> [[nodiscard]] constexpr optional_reference<value_type> try_emplace_back(Args &&...args);

  /**
   * Appends a copy of a value without checking the capacity.
   *
   * @param value value to copy
   *
   * @return Reference to the new element
   *
   * @pre size() < capacity()
   */
  constexpr reference unchecked_push_back(const_reference value);

  /**
   * Appends a value by moving it, without checking the capacity.
   *
   * @param value value to move from
   *
   * @return Reference to the new element
   *
   * @pre size() < capacity()
   */
  constexpr reference unchecked_push_back(value_type &&value);

  /**
   * Appends an element constructed from arguments without checking the capacity.
   *
   * @param args constructor arguments
   *
   * @return Reference to the new element
   *
   * @pre size() < capacity()
   */
  template <typename... Args> constexpr reference unchecked_emplace_back(Args &&...args);

  /**
   * Removes the last element.
   *
   * @pre !empty()
   */
  constexpr void pop_back() noexcept;

  /**
   * Changes the number of elements. New elements are value-initialized.
   *
   * @param count new number of elements
   *
   * @throws std::length_error if count > capacity()
   */
  constexpr void resize(size_type count)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Changes the number of elements. New elements are copies of a value.
   *
   * @param count new number of elements
   * @param value value to copy, may be an element of this container
   *
   * @throws std::length_error if count > capacity()
   */
  constexpr void resize(size_type count, const_reference value)
    requires static_vector_detail::throwing_members_enabled<T>;

  /**
   * Exchanges the elements with another container, element by element.
   *
   * @param[in,out] other container to swap with
   */
  constexpr void swap(static_vector &other) noexcept(Capacity == 0 || (std::is_nothrow_swappable_v<T> && std::is_nothrow_move_constructible_v<T>));

private:
  /// Elements and their number
  static_vector_detail::storage<T, Capacity> elements;

  /**
   * Throws if the given number of additional elements does not fit.
   */
  constexpr void require_space(size_type additional) const;

  /**
   * Destroys all elements from the given index on.
   */
  constexpr void truncate(size_type new_size) noexcept;

  /**
   * Converts the length of a range. Throws if it exceeds Capacity, also when size_type cannot represent it.
   */
  template <typename Length> static constexpr size_type checked_length(Length length);

  /**
   * Converts a position to an index.
   */
  constexpr difference_type index_of(const_iterator position) const noexcept;

  /**
   * Appends [first, first + additional); the space must have been checked.
   */
  template <typename It> constexpr void append_counted(It first, size_type additional);

  /**
   * Appends [first, last).
   */
  template <typename It> constexpr void append_iterators(It first, It last);

  /**
   * Appends the elements of a range.
   */
  template <typename Range> constexpr void append_elements(Range &&range);

  /**
   * Appends [first, last), whose length is known only at the end. Removes the new elements again if they do not fit.
   */
  template <typename It, typename Sentinel> constexpr void append_single_pass(It first, Sentinel last);

  /**
   * Appends elements constructed from the same arguments: none or one value. Has no effects if a constructor throws.
   */
  template <typename... Args> constexpr void append_copies(size_type additional, Args const &...args);

  /**
   * Moves the elements from the index first_new to the end in front of position.
   */
  constexpr iterator rotate_into_place(difference_type position, size_type first_new);
};

/**
 * Checks whether two containers have equal elements.
 *
 * @param lhs first container
 * @param rhs second container
 *
 * @return true if the sizes and all elements are equal
 */
template <typename T, std::size_t Capacity>
  requires requires(T const &value) {
    { value == value } -> std::convertible_to<bool>;
  }
[[nodiscard]] constexpr bool operator==(static_vector<T, Capacity> const &lhs, static_vector<T, Capacity> const &rhs);

/**
 * Compares two containers lexicographically. Elements without operator<=> are compared with operator<.
 *
 * @param lhs first container
 * @param rhs second container
 *
 * @return Ordering of the first pair of elements that differ, or of the sizes
 */
template <static_vector_detail::ordered T, std::size_t Capacity>
[[nodiscard]] constexpr auto operator<=>(static_vector<T, Capacity> const &lhs, static_vector<T, Capacity> const &rhs);

/**
 * Exchanges the elements of two containers.
 *
 * @param[in,out] lhs first container
 * @param[in,out] rhs second container
 */
template <typename T, std::size_t Capacity>
constexpr void swap(static_vector<T, Capacity> &lhs, static_vector<T, Capacity> &rhs) noexcept(noexcept(lhs.swap(rhs)));

/**
 * Removes all elements that compare equal to a value.
 *
 * @param[in,out] container container to remove from
 * @param value value to remove, not an element of the container
 *
 * @return Number of removed elements
 */
template <typename T, std::size_t Capacity, typename U = T> constexpr std::size_t erase(static_vector<T, Capacity> &container, U const &value);

/**
 * Removes all elements that satisfy a predicate.
 *
 * @param[in,out] container container to remove from
 * @param predicate unary predicate that returns true for the elements to remove
 *
 * @return Number of removed elements
 */
template <typename T, std::size_t Capacity, typename Predicate>
constexpr std::size_t erase_if(static_vector<T, Capacity> &container, Predicate predicate);

/** @cond */
namespace static_vector_detail {

/**
 * Elements and their number, for types without a trivial destructor. Constant evaluation cannot construct elements one by one in an
 * inactive array, so it takes memory from std::allocator, which never happens at run time.
 */
template <typename T, std::size_t Capacity> class storage {
  union {
    T elements[Capacity];
    T *allocated;
  };

public:
  smallest_size<Capacity> count = 0;

  // At run time no member is initialized: compilers would clear the whole union.
  constexpr storage() noexcept {
    if(std::is_constant_evaluated()) {
      allocated = nullptr;
    }
  }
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

  /**
   * Must run before the first element is constructed.
   */
  constexpr void prepare() {
    if(std::is_constant_evaluated()) {
      if(allocated == nullptr) {
        allocated = std::allocator<T>{}.allocate(Capacity);
      }
    }
  }
  template <typename... Args> constexpr bool construct_first(Args &&.../*args*/) noexcept { return false; }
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

/**
 * Elements and their number, for types with a trivial destructor. Constant evaluation initializes the whole array with the first element,
 * so a constexpr variable can hold the container.
 */
template <typename T, std::size_t Capacity>
  requires(Capacity != 0 && std::is_trivially_destructible_v<T>)
class storage<T, Capacity> {
  /// Largest capacity filled with copies of the first element; each one takes part in a pack expansion
  static constexpr std::size_t largest_copied = 256;

  struct from_braces {};
  struct from_parentheses {};
  union buffer {
    unsigned char none;
    T elements[Capacity];

    // At run time no member is initialized: compilers would clear the whole union.
    constexpr buffer() noexcept {
      if(std::is_constant_evaluated()) {
        none = 0;
      }
    }
    constexpr explicit buffer(from_braces /*tag*/) : elements{} {}
    constexpr explicit buffer(from_parentheses /*tag*/) : elements() {}
    template <std::size_t... Index>
    constexpr explicit buffer(std::index_sequence<Index...> /*tag*/, T const &value) : elements{(static_cast<void>(Index), value)...} {}
  };
  buffer slots;

public:
  smallest_size<Capacity> count = 0;

  /**
   * Must run before the first element is constructed.
   */
  constexpr void prepare() {
    if(std::is_constant_evaluated()) {
      if(count == 0) {
        if constexpr(constexpr_default_constructible<T>) {
          std::construct_at(&slots, from_braces{});
        } else if constexpr(constexpr_explicitly_default_constructible<T>) {
          std::construct_at(&slots, from_parentheses{});
        }
      }
    }
  }

  /**
   * Constructs the first element during constant evaluation if prepare() cannot: the others become copies of it.
   *
   * @return false if the element is still to be constructed
   */
  template <typename... Args> constexpr bool construct_first(Args &&...args) {
    if constexpr(Capacity <= largest_copied && std::is_trivially_copy_constructible_v<T> && !constexpr_default_constructible<T> &&
                 !constexpr_explicitly_default_constructible<T>) {
      if(std::is_constant_evaluated()) {
        if(count == 0) {
          std::construct_at(&slots, std::make_index_sequence<Capacity>{}, T(std::forward<Args>(args)...));
          return true;
        }
      }
    }
    return false;
  }
  constexpr T *data() noexcept { return slots.elements; }
  [[nodiscard]] constexpr T const *data() const noexcept { return slots.elements; }
};

template <typename T> class storage<T, 0> {
public:
  smallest_size<0> count = 0;

  constexpr void prepare() noexcept {}
  template <typename... Args> constexpr bool construct_first(Args &&.../*args*/) noexcept { return false; }
  constexpr T *data() noexcept { return nullptr; }
  [[nodiscard]] constexpr T const *data() const noexcept { return nullptr; }
};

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
    static_vector_detail::fail<std::length_error>("static_vector capacity exceeded");
  }
}

template <typename T, std::size_t Capacity>
template <typename Length>
constexpr auto static_vector<T, Capacity>::checked_length(Length length) -> size_type {
  auto const converted = static_cast<size_type>(length);
  if(converted > Capacity || static_cast<Length>(converted) != length) {
    static_vector_detail::fail<std::length_error>("static_vector capacity exceeded");
  }
  return converted;
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::index_of(const_iterator position) const noexcept -> difference_type {
  static_vector_detail::require(cbegin() <= position && position <= cend());
  return position - cbegin();
}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::truncate(size_type new_size) noexcept {
  if constexpr(!std::is_trivially_destructible_v<T>) {
    std::destroy(begin() + new_size, end());
  }
  elements.count = static_cast<decltype(elements.count)>(new_size);
}

template <typename T, std::size_t Capacity>
template <typename... Args>
constexpr auto static_vector<T, Capacity>::unchecked_emplace_back(Args &&...args) -> reference {
  assert(elements.count < Capacity);
  elements.prepare();
  auto *const element = elements.data() + elements.count;
  if(!elements.construct_first(std::forward<Args>(args)...)) {
    std::construct_at(element, std::forward<Args>(args)...);
  }
  ++elements.count;
  return *element;
}

template <typename T, std::size_t Capacity>
template <typename It>
constexpr void static_vector<T, Capacity>::append_counted(It first, size_type additional) {
  // With no capacity there is nothing to append, and GCC warns about copying to a null pointer.
  if constexpr(Capacity != 0) {
    if(std::is_constant_evaluated()) {
      for(; additional != 0; --additional) {
        unchecked_emplace_back(*first);
        ++first;
      }
    } else {
      std::uninitialized_copy_n(std::move(first), additional, end());
      elements.count = static_cast<decltype(elements.count)>(elements.count + additional);
    }
  }
}

template <typename T, std::size_t Capacity>
template <typename It, typename Sentinel>
constexpr void static_vector<T, Capacity>::append_single_pass(It first, Sentinel last) {
  auto const old_size = elements.count;
  for(; first != last; ++first) {
    if(elements.count == Capacity) {
      truncate(old_size);
      static_vector_detail::fail<std::length_error>("static_vector capacity exceeded");
    }
    unchecked_emplace_back(*first);
  }
}

template <typename T, std::size_t Capacity> template <typename It> constexpr void static_vector<T, Capacity>::append_iterators(It first, It last) {
  if constexpr(static_vector_detail::multi_pass_iterator<It>) {
    auto const additional = checked_length(std::distance(first, last));
    require_space(additional);
    append_counted(first, additional);
  } else {
    append_single_pass(std::move(first), std::move(last));
  }
}

template <typename T, std::size_t Capacity> template <typename Range> constexpr void static_vector<T, Capacity>::append_elements(Range &&range) {
  if constexpr(std::ranges::sized_range<Range> || std::ranges::forward_range<Range>) {
    auto const additional = checked_length(std::ranges::distance(range));
    require_space(additional);
    auto first = std::ranges::begin(range);
    for(size_type i = 0; i != additional; ++i) {
      unchecked_emplace_back(*first);
      ++first;
    }
  } else {
    append_single_pass(std::ranges::begin(range), std::ranges::end(range));
  }
}

template <typename T, std::size_t Capacity>
template <typename... Args>
constexpr void static_vector<T, Capacity>::append_copies(size_type additional, Args const &...args) {
  require_space(additional);
  struct rollback { // NOLINT(cppcoreguidelines-special-member-functions,hicpp-special-member-functions)
    static_vector *target;
    size_type size;
    constexpr ~rollback() { target->truncate(size); }
  } guard{this, elements.count};
  for(; additional != 0; --additional) {
    unchecked_emplace_back(args...);
  }
  guard.size = elements.count;
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::rotate_into_place(difference_type position, size_type first_new) -> iterator {
  std::rotate(begin() + position, begin() + first_new, end());
  return begin() + position;
}

// Not defaulted: value-initialization would clear all of the storage first, in Clang even if defaulted here.
// NOLINTNEXTLINE(hicpp-use-equals-default,modernize-use-equals-default)
template <typename T, std::size_t Capacity> constexpr static_vector<T, Capacity>::static_vector() noexcept {}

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
  checked_length(std::distance(values.begin(), values.end()));
  clear();
  append_counted(values.begin(), values.size());
  return *this;
}

template <typename T, std::size_t Capacity>
constexpr void static_vector<T, Capacity>::assign(size_type count, const_reference value)
  requires static_vector_detail::throwing_members_enabled<T>
{
  reserve(count);
  std::fill(begin(), begin() + (std::min)(size(), count), value); // parentheses: windows.h defines min as a macro
  resize(count, value);
}

template <typename T, std::size_t Capacity>
template <static_vector_detail::legacy_input_iterator InputIt>
constexpr void static_vector<T, Capacity>::assign(InputIt first, InputIt last)
  requires static_vector_detail::throwing_members_enabled<T>
{
  if constexpr(static_vector_detail::multi_pass_iterator<InputIt>) {
    checked_length(std::distance(first, last));
  }
  clear();
  append_iterators(std::move(first), std::move(last));
}

template <typename T, std::size_t Capacity>
constexpr void static_vector<T, Capacity>::assign(std::initializer_list<value_type> values)
  requires static_vector_detail::throwing_members_enabled<T>
{
  *this = values;
}

template <typename T, std::size_t Capacity>
template <static_vector_detail::compatible_range<T> Range>
constexpr void static_vector<T, Capacity>::assign_range(Range &&range)
  requires static_vector_detail::throwing_members_enabled<T>
{
  if constexpr(std::ranges::sized_range<Range> || std::ranges::forward_range<Range>) {
    checked_length(std::ranges::distance(range));
  }
  clear();
  append_elements(range);
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::at(size_type index) -> reference
  requires static_vector_detail::throwing_members_enabled<T>
{
  if(index >= elements.count) {
    static_vector_detail::fail<std::out_of_range>("static_vector index out of range");
  }
  return data()[index];
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::at(size_type index) const -> const_reference
  requires static_vector_detail::throwing_members_enabled<T>
{
  if(index >= elements.count) {
    static_vector_detail::fail<std::out_of_range>("static_vector index out of range");
  }
  return data()[index];
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::operator[](size_type index) noexcept -> reference {
  static_vector_detail::require(index < elements.count);
  return data()[index];
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::operator[](size_type index) const noexcept -> const_reference {
  static_vector_detail::require(index < elements.count);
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

template <typename T, std::size_t Capacity>
constexpr void static_vector<T, Capacity>::reserve(size_type new_capacity)
  requires static_vector_detail::throwing_members_enabled<T>
{
  if(new_capacity > Capacity) {
    static_vector_detail::fail<std::length_error>("static_vector capacity exceeded");
  }
}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::shrink_to_fit() noexcept {}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::clear() noexcept { truncate(0); }

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::insert(const_iterator position, const_reference value) -> iterator
  requires static_vector_detail::throwing_members_enabled<T>
{
  return emplace(position, value);
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::insert(const_iterator position, value_type &&value) -> iterator
  requires static_vector_detail::throwing_members_enabled<T>
{
  return emplace(position, std::move(value));
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::insert(const_iterator position, size_type count, const_reference value) -> iterator
  requires static_vector_detail::throwing_members_enabled<T>
{
  auto const index = index_of(position);
  auto const old_size = elements.count;
  append_copies(count, value);
  return rotate_into_place(index, old_size);
}

template <typename T, std::size_t Capacity>
template <static_vector_detail::legacy_input_iterator InputIt>
constexpr auto static_vector<T, Capacity>::insert(const_iterator position, InputIt first, InputIt last) -> iterator
  requires static_vector_detail::throwing_members_enabled<T>
{
  auto const index = index_of(position);
  auto const old_size = elements.count;
  append_iterators(std::move(first), std::move(last));
  return rotate_into_place(index, old_size);
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::insert(const_iterator position, std::initializer_list<value_type> values) -> iterator
  requires static_vector_detail::throwing_members_enabled<T>
{
  return insert(position, values.begin(), values.end());
}

template <typename T, std::size_t Capacity>
template <static_vector_detail::compatible_range<T> Range>
constexpr auto static_vector<T, Capacity>::insert_range(const_iterator position, Range &&range) -> iterator
  requires static_vector_detail::throwing_members_enabled<T>
{
  auto const index = index_of(position);
  auto const old_size = elements.count;
  append_elements(range);
  return rotate_into_place(index, old_size);
}

template <typename T, std::size_t Capacity>
template <typename... Args>
constexpr auto static_vector<T, Capacity>::emplace(const_iterator position, Args &&...args) -> iterator
  requires static_vector_detail::throwing_members_enabled<T>
{
  auto const index = index_of(position);
  auto *const last = std::addressof(emplace_back(std::forward<Args>(args)...));
  auto *const target = begin() + index;
  // With no capacity emplace_back has thrown, but GCC still warns about moving to a null pointer.
  if constexpr(Capacity != 0) {
    if(target != last) {
      value_type value(std::move(*last));
      std::move_backward(target, last, end());
      *target = std::move(value);
    }
  }
  return target;
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::erase(const_iterator position) -> iterator {
  static_vector_detail::require(position != cend());
  return erase(position, position + 1);
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::erase(const_iterator first, const_iterator last) -> iterator {
  static_vector_detail::require(first <= last);
  auto *const target = begin() + index_of(first);
  if constexpr(Capacity != 0) {
    // Always true, but GCC would warn about sizes that the counter could hold.
    static_vector_detail::require(size() <= Capacity);
    if(first != last) {
      auto *const new_end = std::move(begin() + index_of(last), end(), target);
      truncate(static_cast<size_type>(new_end - begin()));
    }
  }
  return target;
}

template <typename T, std::size_t Capacity>
constexpr void static_vector<T, Capacity>::push_back(const_reference value)
  requires static_vector_detail::throwing_members_enabled<T>
{
  emplace_back(value);
}

template <typename T, std::size_t Capacity>
constexpr void static_vector<T, Capacity>::push_back(value_type &&value)
  requires static_vector_detail::throwing_members_enabled<T>
{
  emplace_back(std::move(value));
}

template <typename T, std::size_t Capacity>
template <typename... Args>
constexpr auto static_vector<T, Capacity>::emplace_back(Args &&...args) -> reference
  requires static_vector_detail::throwing_members_enabled<T>
{
  require_space(1);
  return unchecked_emplace_back(std::forward<Args>(args)...);
}

template <typename T, std::size_t Capacity>
template <static_vector_detail::compatible_range<T> Range>
constexpr void static_vector<T, Capacity>::append_range(Range &&range)
  requires static_vector_detail::throwing_members_enabled<T>
{
  append_elements(range);
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::try_push_back(const_reference value) -> optional_reference<value_type> {
  return try_emplace_back(value);
}

template <typename T, std::size_t Capacity>
constexpr auto static_vector<T, Capacity>::try_push_back(value_type &&value) -> optional_reference<value_type> {
  return try_emplace_back(std::move(value));
}

template <typename T, std::size_t Capacity>
template <typename... Args>
constexpr auto static_vector<T, Capacity>::try_emplace_back(Args &&...args) -> optional_reference<value_type> {
  if(elements.count == Capacity) {
    return std::nullopt;
  }
  return optional_reference<value_type>(std::in_place, unchecked_emplace_back(std::forward<Args>(args)...));
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::unchecked_push_back(const_reference value) -> reference {
  return unchecked_emplace_back(value);
}

template <typename T, std::size_t Capacity> constexpr auto static_vector<T, Capacity>::unchecked_push_back(value_type &&value) -> reference {
  return unchecked_emplace_back(std::move(value));
}

template <typename T, std::size_t Capacity> constexpr void static_vector<T, Capacity>::pop_back() noexcept {
  static_vector_detail::require(elements.count != 0);
  truncate(elements.count - 1);
}

template <typename T, std::size_t Capacity>
constexpr void static_vector<T, Capacity>::resize(size_type count)
  requires static_vector_detail::throwing_members_enabled<T>
{
  if(count < elements.count) {
    truncate(count);
  } else {
    append_copies(count - elements.count);
  }
}

template <typename T, std::size_t Capacity>
constexpr void static_vector<T, Capacity>::resize(size_type count, const_reference value)
  requires static_vector_detail::throwing_members_enabled<T>
{
  if(count < elements.count) {
    truncate(count);
  } else {
    append_copies(count - elements.count, value);
  }
}

template <typename T, std::size_t Capacity>
// NOLINTNEXTLINE(misc-no-recursion): ends after one step
constexpr void static_vector<T, Capacity>::swap(static_vector &other) noexcept(Capacity == 0 || (std::is_nothrow_swappable_v<T> &&
                                                                                                 std::is_nothrow_move_constructible_v<T>)) {
  if(this == std::addressof(other)) {
    return;
  }
  if(elements.count > other.elements.count) {
    other.swap(*this);
    return;
  }
  size_type const common = elements.count;
  size_type const total = other.elements.count;
  static_vector_detail::require(total <= Capacity); // as in erase
  std::swap_ranges(begin(), begin() + common, other.begin());
  append_counted(std::make_move_iterator(other.begin() + common), total - common);
  other.truncate(common);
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
  return erase_if(container, [&value](T &element) -> bool { return element == value; });
}

template <typename T, std::size_t Capacity, typename Predicate>
constexpr std::size_t erase_if(static_vector<T, Capacity> &container, Predicate predicate) {
  auto const old_size = container.size();
  container.erase(std::remove_if(container.begin(), container.end(), std::move(predicate)), container.end());
  return old_size - container.size();
}

/** @endcond */

} // namespace ecpp

#endif
