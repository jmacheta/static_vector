// Runs the operations that the input encodes on static_vector and on std::vector, and aborts when they disagree.
#include <ecpp/static_vector.hpp>

#include <algorithm>
#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <list>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// Set by fuzz_driver.cpp when it runs a stored finding.
extern bool print_operations;
bool print_operations = false;

namespace {

constexpr std::size_t capacity = 12;

void check(bool condition, char const *message) {
  if(!condition) {
    std::fputs(message, stderr);
    std::abort();
  }
}

class input {
  std::uint8_t const *position;
  std::uint8_t const *end;

public:
  input(std::uint8_t const *data, std::size_t size) : position(data), end(data + size) {}
  bool exhausted() const { return position == end; }
  std::uint8_t byte() { return exhausted() ? std::uint8_t{0} : *position++; }
  std::size_t up_to(std::size_t limit) { return byte() % (limit + 1); }
};

// Owns memory, so AddressSanitizer sees every missing or repeated destructor call; can throw when copied.
class element {
  std::unique_ptr<int> content;

public:
#ifdef __cpp_exceptions
  static inline int copies_until_failure = 0;
  struct copy_failure {};
#endif

  element() : content(std::make_unique<int>(0)) {}
  explicit element(int value) : content(std::make_unique<int>(value)) {}
  element(element const &other) : content(copy(other)) {}
  element(element &&other) noexcept = default;
  element &operator=(element const &other) {
    content = copy(other);
    return *this;
  }
  element &operator=(element &&other) noexcept = default;
  ~element() = default;

  int value() const { return content == nullptr ? -1 : *content; }
  friend bool operator==(element const &lhs, element const &rhs) { return lhs.value() == rhs.value(); }
  friend std::strong_ordering operator<=>(element const &lhs, element const &rhs) { return lhs.value() <=> rhs.value(); }

private:
  static std::unique_ptr<int> copy(element const &other) {
#ifdef __cpp_exceptions
    if(copies_until_failure != 0 && --copies_until_failure == 0) {
      throw copy_failure{};
    }
#endif
    return std::make_unique<int>(other.value());
  }
};

// What step() does, by operation number. "source" holds 0, 1, ..., amount - 1.
constexpr std::array<char const *, 24> operation_names{
    "insert(begin() + index, value)",
    "insert(begin() + index, T(value))",
    "insert(begin() + index, amount, value)",
    "insert(begin() + index, source.begin(), source.end())",
    "insert(begin() + index, self[amount % size()]), nothing if empty",
    "insert(begin() + index, amount, self.back()), nothing if empty",
    "emplace(begin() + index, 5)",
    "emplace_back(value)",
    "erase(begin() + index % size()), nothing if empty",
    "erase(begin() + index, begin() + index + amount % (size() - index + 1))",
    "erase(self, value)",
    "erase_if(self, less than value)",
    "resize(amount)",
    "resize(amount, value)",
    "assign(amount, value)",
    "assign(source.begin(), source.end())",
    "pop_back(), nothing if empty",
    "swap with a container of source, then move back if amount is even",
    "copy, compare, move-assign the copy",
    "clear()",
    "try_push_back(value)",
    "insert(begin(), source.begin(), source.end()), copy number index + 1 throws",
    "insert(begin(), amount, value), copy number index + 1 throws",
    "copy-assign a container of one value, copy number index + 1 throws",
};

int number(int value) { return value; }
int number(element const &value) { return value.value(); }

// A function, so that the operation comes before begin(), which std::vector may change.
template <typename Container> std::ptrdiff_t index_in(Container &container, typename Container::iterator position) {
  return position - container.begin();
}

template <typename T> class differential {
  using subject_type = ecpp::static_vector<T, capacity>;
  using reference_type = std::vector<T>;

  subject_type subject;
  reference_type reference;

  void compare() const {
    check(subject.size() == reference.size(), "sizes differ\n");
    check(std::equal(subject.begin(), subject.end(), reference.begin(), reference.end()), "elements differ\n");
    check(std::equal(subject.rbegin(), subject.rend(), reference.rbegin(), reference.rend()), "reversed elements differ\n");
  }

  // Applies the operation to both containers. The reference is not touched if the result would exceed the capacity.
  template <typename Operation> void apply(std::size_t new_size, Operation operation) {
    if(new_size > capacity) {
#ifdef __cpp_exceptions
      bool thrown = false;
      try {
        operation(subject);
      } catch(std::length_error const &) {
        thrown = true;
      }
      check(thrown, "exceeded capacity was not reported\n");
#endif
      return;
    }
    auto const subject_result = operation(subject);
    auto const reference_result = operation(reference);
    check(subject_result == reference_result, "results differ\n");
  }

  // A failed copy leaves both containers valid, but not always equal.
  template <typename Operation> void apply_with_failing_copies(int copies, Operation operation) {
#ifdef __cpp_exceptions
    if constexpr(std::is_same_v<T, element>) {
      element::copies_until_failure = copies;
      try {
        operation(subject);
      } catch(element::copy_failure const &) {
      }
      element::copies_until_failure = 0;
      reference.assign(subject.begin(), subject.end());
    }
#else
    static_cast<void>(copies);
    static_cast<void>(operation);
#endif
  }

public:
  void step(input &bytes) {
    auto const operation = bytes.up_to(operation_names.size() - 1);
    auto const size = reference.size();
    auto const index = static_cast<std::ptrdiff_t>(bytes.up_to(size));
    auto const amount = bytes.up_to(capacity + 2);
    T const value(static_cast<int>(bytes.byte()));
    if(print_operations) {
      std::fputs("{", stderr);
      for(T const &present : reference) {
        std::fprintf(stderr, " %d", number(present));
      }
      std::fprintf(stderr, " } index=%d amount=%d value=%d: %s\n", static_cast<int>(index), static_cast<int>(amount), number(value),
                   operation_names[operation]);
    }
    std::list<T> source;
    for(std::size_t i = 0; i != amount; ++i) {
      source.emplace_back(static_cast<int>(i));
    }

    switch(operation) {
    case 0:
      apply(size + 1, [&](auto &target) { return index_in(target, target.insert(target.begin() + index, value)); });
      break;
    case 1:
      apply(size + 1, [&](auto &target) { return index_in(target, target.insert(target.begin() + index, T(value))); });
      break;
    case 2:
      apply(size + amount, [&](auto &target) { return index_in(target, target.insert(target.begin() + index, amount, value)); });
      break;
    case 3:
      apply(size + amount, [&](auto &target) { return index_in(target, target.insert(target.begin() + index, source.begin(), source.end())); });
      break;
    case 4:
      if(size != 0) {
        apply(size + 1, [&](auto &target) { return index_in(target, target.insert(target.begin() + index, target[amount % size])); });
      }
      break;
    case 5:
      if(size != 0) {
        apply(size + amount, [&](auto &target) { return index_in(target, target.insert(target.begin() + index, amount, target.back())); });
      }
      break;
    case 6:
      apply(size + 1, [&](auto &target) { return index_in(target, target.emplace(target.begin() + index, 5)); });
      break;
    case 7:
      apply(size + 1, [&](auto &target) {
        auto const &appended = target.emplace_back(value);
        return &appended == &target.back();
      });
      break;
    case 8:
      if(size != 0) {
        apply(size, [&](auto &target) { return index_in(target, target.erase(target.begin() + (index % static_cast<std::ptrdiff_t>(size)))); });
      }
      break;
    case 9: {
      auto const last = index + static_cast<std::ptrdiff_t>(amount % (size - static_cast<std::size_t>(index) + 1));
      apply(size, [&](auto &target) { return index_in(target, target.erase(target.begin() + index, target.begin() + last)); });
      break;
    }
    case 10:
      apply(size, [&](auto &target) { return erase(target, value); });
      break;
    case 11:
      apply(size, [&](auto &target) { return erase_if(target, [&](T const &candidate) { return candidate < value; }); });
      break;
    case 12:
      apply(amount, [&](auto &target) {
        target.resize(amount);
        return target.empty();
      });
      break;
    case 13:
      apply(amount, [&](auto &target) {
        target.resize(amount, value);
        return target.empty();
      });
      break;
    case 14:
      apply(amount, [&](auto &target) {
        target.assign(amount, value);
        return target.empty();
      });
      break;
    case 15:
      apply(amount, [&](auto &target) {
        target.assign(source.begin(), source.end());
        return target.empty();
      });
      break;
    case 16:
      if(size != 0) {
        apply(size, [&](auto &target) {
          target.pop_back();
          return target.empty();
        });
      }
      break;
    case 17:
      apply(amount, [&](auto &target) {
        std::remove_reference_t<decltype(target)> other(source.begin(), source.end());
        target.swap(other);
        bool const smaller = target < other;
        if(amount % 2 == 0) {
          target = std::move(other);
        }
        return smaller;
      });
      break;
    case 18:
      apply(size, [&](auto &target) {
        auto copy = target;
        bool const equal = copy == target;
        target = std::move(copy);
        return equal && copy.empty();
      });
      break;
    case 19:
      apply(size, [&](auto &target) {
        target.clear();
        return target.empty();
      });
      break;
    case 20:
      check((subject.try_push_back(value) != nullptr) == (size < capacity), "try_push_back is wrong\n");
      if(size < capacity) {
        reference.push_back(value);
      }
      break;
    case 21:
      if(size + amount <= capacity) {
        apply_with_failing_copies(static_cast<int>(index) + 1, [&](auto &target) { target.insert(target.begin(), source.begin(), source.end()); });
      }
      break;
    case 22:
      if(size + amount <= capacity) {
        apply_with_failing_copies(static_cast<int>(index) + 1, [&](auto &target) { target.insert(target.begin(), amount, value); });
      }
      break;
    default:
      apply_with_failing_copies(static_cast<int>(index) + 1, [&](auto &target) {
        auto const other = std::remove_reference_t<decltype(target)>(1, value);
        target = other;
      });
      break;
    }
    compare();
  }
};

template <typename T> void run(input &bytes) {
  differential<T> containers;
  while(!bytes.exhausted()) {
    containers.step(bytes);
  }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(std::uint8_t const *data, std::size_t size);

extern "C" int LLVMFuzzerTestOneInput(std::uint8_t const *data, std::size_t size) {
  input bytes(data, size);
  bool const use_int = bytes.up_to(1) == 0;
  if(print_operations) {
    std::fprintf(stderr, "T = %s, capacity %d\n", use_int ? "int" : "element (owns memory, copies can throw)", static_cast<int>(capacity));
  }
  if(use_int) {
    run<int>(bytes);
  } else {
    run<element>(bytes);
  }
  return 0;
}
