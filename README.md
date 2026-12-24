# static_vector

[![CI](https://github.com/jmacheta/static_vector/actions/workflows/ci.yml/badge.svg)](https://github.com/jmacheta/static_vector/actions/workflows/ci.yml)

A single-header C++20 container with the interface of `std::vector` that keeps its elements inside the object. It never
allocates memory at run time, so it suits microcontrollers as well as servers.

```cpp
#include <ecpp/static_vector.hpp>

ecpp::static_vector<int, 20> values{1, 2, 3}; // space for 20 elements, 3 in use
values.insert(values.begin(), 0);
values.append_range(std::views::iota(4, 7));
```

## Features

- **The interface of `std::vector`:** every member of C++23 except the allocator, with the same results. CI runs one set of
  tests on both containers, and a fuzzer compares them operation by operation.
- **`constexpr`:** every operation works in constant expressions, with any element type. Containers of trivially
  destructible elements can be `constexpr` variables, and empty static containers need no run-time initialization.
- **No surprises when full:** `push_back` and friends throw `std::length_error` and leave the elements unchanged.
  `try_push_back` returns a null pointer instead.
- **Embedded-friendly:** no heap, and no exceptions or RTTI needed. The size overhead is one `std::size_t`.
- **Portable:** GCC 12+, Clang 16+, Apple Clang, MSVC, clang-cl and MinGW-w64, tested in CI on Linux, Windows and macOS,
  weekly on FreeBSD, and in QEMU on 32-bit and 64-bit Arm (big-endian too) and RISC-V.

## Installation

With [CPM](https://github.com/cpm-cmake/CPM.cmake):

```cmake
CPMAddPackage("gh:jmacheta/static_vector@2.0.0")
target_link_libraries(my_target PRIVATE ecpp::static_vector)
```

With FetchContent:

```cmake
include(FetchContent)
FetchContent_Declare(static_vector GIT_REPOSITORY https://github.com/jmacheta/static_vector.git GIT_TAG v2.0.0)
FetchContent_MakeAvailable(static_vector)
target_link_libraries(my_target PRIVATE ecpp::static_vector)
```

After `cmake --install`, `find_package(static_vector 2.0 REQUIRED)` provides the same target. CMake 3.25 or newer is required.
Without CMake, copy [static_vector.hpp](src/include/ecpp/static_vector.hpp).

## When the container is full

```cpp
values.push_back(42); // throws std::length_error; calls std::abort() in builds without exceptions

if(values.try_push_back(42) == nullptr) {
  // full, nothing was added
}

values.unchecked_push_back(42); // the caller guarantees the space; checked by assert only
```

The `try_` and `unchecked_` functions come from `std::inplace_vector` of C++26. Code that uses them does not compile with
`std::vector`.

## Differences from std::vector

| Subject | `ecpp::static_vector` |
| --- | --- |
| Capacity | Always the template argument; `reserve` only checks it and `shrink_to_fit` does nothing |
| Move and swap | Element by element: linear time, iterators and references do not follow the elements; `noexcept` only if the operations of `T` are |
| Allocator | None: no `allocator_type`, no `get_allocator()`, no constructors that take one |
| `std::erase`, `std::erase_if` | Call `erase(values, x)` and `erase_if(values, predicate)` without `std::` |
| Element type | Must be complete where the container is declared |
| Class template argument deduction | Not available, the capacity cannot be deduced |
| `static_vector<bool, N>` | An ordinary container of `bool`, not a bit set |
| Violated preconditions | Caught by `assert`, for example `values[values.size()]` |

The range members (`append_range`, `insert_range`, `assign_range`) work in C++20 too. The `std::from_range` constructor needs a
standard library that has the tag.

To switch between static and dynamic storage, use an alias:

```cpp
inline constexpr std::size_t use_dynamic_storage = std::numeric_limits<std::size_t>::max();

template <typename T, std::size_t Capacity>
using maybe_static_vector = std::conditional_t<Capacity == use_dynamic_storage, std::vector<T>,
                                               ecpp::static_vector<T, Capacity == use_dynamic_storage ? 0 : Capacity>>;
```

## Migrating from 1.0

The header and the target keep their names. What may need attention:

- `static_vector<int, N>(n)` now sets the elements to zero, as `std::vector` does.
- A container that was moved from is empty.
- `storage_container_type` and the macro `ECPP_STATIC_VECTOR_THROW` are gone.
- `emplace` in the middle, `insert` of an element of the same container, `swap` of types such as `std::string`, and the result
  of `erase(values, x)` were wrong in 1.0 and are fixed.
- CMake 3.25 is required, and the installed package moved to `lib/cmake/static_vector`.

## Documentation and development

`cmake --preset native-gcc -DSTATIC_VECTOR_DOC=ON` adds the target `static_vector_doc`, which generates the API reference with
Doxygen. [AGENTS.md](AGENTS.md) describes how to build, test and change the library.

## License

[MIT](LICENSE.txt)
