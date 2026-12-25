# static_vector

[![CI](https://github.com/jmacheta/static_vector/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/jmacheta/static_vector/actions/workflows/ci.yml)
[![Coverage](https://img.shields.io/endpoint?url=https://raw.githubusercontent.com/jmacheta/static_vector/badges/coverage.json)](https://github.com/jmacheta/static_vector/actions/workflows/coverage_badge.yml)
[![Release](https://img.shields.io/github/v/release/jmacheta/static_vector)](https://github.com/jmacheta/static_vector/releases/latest)
[![C++20](https://img.shields.io/badge/C%2B%2B-20%20%7C%2023%20%7C%2026-blue?logo=cplusplus)](https://en.cppreference.com/w/cpp/20)
[![Platforms](https://img.shields.io/badge/platforms-Linux%20%7C%20Windows%20%7C%20macOS%20%7C%20bare%20metal-lightgrey)](https://github.com/jmacheta/static_vector#supported-platforms)
[![Compiler Explorer](https://img.shields.io/badge/try%20it-Compiler%20Explorer-67c52a?logo=compilerexplorer)](https://godbolt.org/z/s6YKhcYP4)
[![License: MIT](https://img.shields.io/github/license/jmacheta/static_vector)](LICENSE.txt)

`ecpp::static_vector<T, N>` is a `std::vector` that keeps up to `N` elements inside the object and never allocates memory. It is one
C++20 header without dependencies, for bare-metal and desktop targets.

```cpp
#include <ecpp/static_vector.hpp>

ecpp::static_vector<int, 8> values{1, 2, 3}; // space for 8 elements, 3 in use

values.push_back(4);
values.insert(values.begin(), 0);
values.append_range(std::array{5, 6});
erase_if(values, [](int value) { return value % 2 != 0; }); // 0 2 4 6
```

[Run an example on Compiler Explorer](https://godbolt.org/z/s6YKhcYP4).

## Properties

- **Interface:** every member of the C++23 `std::vector` except those for allocators, also in C++20. The `try_` and `unchecked_`
  members of `std::inplace_vector` (C++26) are added.
- **Size:** the elements and a counter of the smallest type that fits. `static_vector<std::uint8_t, 64>` takes 65 bytes.
- **Speed:** construction, copying and moving touch only the elements in use. Optimizers see through the container: a function that
  appends to a local one and returns the last element compiles to a constant.
- **Constant expressions:** every member is `constexpr`, and containers of trivially destructible elements can be `constexpr` variables.
- **Embedded use:** neither exceptions nor RTTI are needed. Empty global containers need no run-time initialization.

| | `std::vector` | `std::inplace_vector` | `ecpp::static_vector` |
| --- | --- | --- | --- |
| Storage | Heap | Inside the object | Inside the object |
| Language standard | Any | C++26 | C++20 |
| More elements than the capacity | Allocates | `std::bad_alloc` | `std::length_error` |
| Container after a move | Empty | Not specified | Empty |

## Installation

All ways except the last need CMake 3.25 or newer.

<details open>
<summary><b>CPM.cmake</b></summary>

With [CPM.cmake](https://github.com/cpm-cmake/CPM.cmake) included in your project:

```cmake
CPMAddPackage("gh:jmacheta/static_vector@2.0.0")

target_link_libraries(my_target PRIVATE ecpp::static_vector)
```

</details>

<details>
<summary><b>FetchContent</b></summary>

```cmake
include(FetchContent)
FetchContent_Declare(
  static_vector
  GIT_REPOSITORY https://github.com/jmacheta/static_vector.git
  GIT_TAG v2.0.0
)
FetchContent_MakeAvailable(static_vector)

target_link_libraries(my_target PRIVATE ecpp::static_vector)
```

</details>

<details>
<summary><b>find_package</b></summary>

Install the library once:

```sh
git clone --branch v2.0.0 https://github.com/jmacheta/static_vector.git
cmake -S static_vector -B static_vector/build -DSTATIC_VECTOR_TESTS=OFF
cmake --install static_vector/build --prefix /your/prefix
```

Then, with `/your/prefix` in `CMAKE_PREFIX_PATH`:

```cmake
find_package(static_vector 2.0 REQUIRED)

target_link_libraries(my_target PRIVATE ecpp::static_vector)
```

</details>

<details>
<summary><b>Just the header</b></summary>

Copy [static_vector.hpp](src/include/ecpp/static_vector.hpp) to a directory `ecpp/` on your include path. It needs only the
standard library.

</details>

## Error handling

All compilers and build types make the same checks:

| Error | Result |
| --- | --- |
| More elements than the capacity | `std::length_error`, the elements stay unchanged |
| Bad index in `at` | `std::out_of_range` |
| Bad index or position elsewhere, `front`, `back` or `pop_back` of an empty container | `std::abort()` |
| Any of these in a constant expression | Compile error |
| `unchecked_push_back` or `unchecked_emplace_back` to a full container | Undefined behavior, caught by `assert` |

Only `assign` and `assign_range` from a single-pass range leave the container empty when they exceed the capacity. Iterators and
`data()` are not checked.

```cpp
if(!values.try_push_back(42)) {
  // full, nothing was added
}
```

`try_push_back` and `try_emplace_back` return `ecpp::optional_reference<T>`. It is `std::optional<T &>` where the standard library has
it, and a class with the main part of its interface elsewhere.

**Builds without exceptions** call `std::abort()` instead of throwing. On bare metal, define your own `abort()` to handle errors.
Compile all files of a program with the same setting, because the linker keeps only one copy of each function.

**`ECPP_STATIC_VECTOR_NO_THROWING_MEMBERS`**, or the CMake option `STATIC_VECTOR_NO_THROWING_MEMBERS`, removes the members that throw:
`push_back`, `emplace_back`, `append_range`, `insert`, `insert_range`, `emplace`, `assign`, `assign_range`, `resize`, `reserve` and
`at`. Constructors and `values = {1, 2, 3}` remain, and still fail with more elements than the capacity.

## Differences from std::vector

| Subject | `ecpp::static_vector` |
| --- | --- |
| Capacity | Always `N`; `reserve` only checks it and `shrink_to_fit` does nothing |
| Move and swap | Element by element: linear time, iterators and references do not follow the elements; `noexcept` only if the operations of `T` are |
| Allocator | No `allocator_type`, `get_allocator()` or constructors that take one |
| `std::erase`, `std::erase_if` | Call them without `std::`, which works with `std::vector` too; the standard forbids adding overloads to `std` |
| Element type | Must be complete where the container is declared, and swappable to swap containers or insert several elements at once |
| Constant expressions | An element type with a trivial destructor needs a `constexpr` default constructor or, up to a capacity of 256, a trivial copy constructor; for a `constexpr` variable that default constructor must initialize every member. GCC 16 accepts more, other compilers do not |
| Iterators | Plain pointers, so `values.erase(0)` compiles (and is an error) where a `std::vector` with class iterators rejects it |
| Global containers | Take their full size: `constexpr` ones in flash, others in RAM, and in flash too if they start with elements known at compile time |
| Class template argument deduction | Not available, because the capacity cannot be deduced |
| `static_vector<bool, N>` | An ordinary container of `bool`, not a bit set |

The `std::from_range` constructor needs a standard library that has the tag.

## Supported platforms

Continuous integration tests these on every pull request, except for FreeBSD, which is tested weekly:

| Target | Compilers |
| --- | --- |
| Linux x86-64 | GCC 12 and newer, Clang 16 and newer with libstdc++, Clang 18 and newer with libc++ |
| Windows x64, ARM64 | MSVC; on x64 also clang-cl and MinGW-w64 |
| macOS (Apple silicon) | Apple Clang |
| FreeBSD | Clang |
| AArch64 (also big-endian), 32-bit Arm, RISC-V 32 and 64 | GCC, tests run in QEMU |
| Bare metal: Cortex-M0, RV32IMC | GCC, compile-time tests |

The unit tests of the common interface also run on `std::vector`, which proves their expectations, and a fuzzer compares both
containers operation by operation. AddressSanitizer, UndefinedBehaviorSanitizer, mutation testing and clang-tidy complete the checks.

## Migration from 1.0

- `static_vector<int, N>(n)` sets the elements to zero, as `std::vector` does.
- A container that was moved from is empty.
- `values[i]` with a bad index calls `std::abort()` in release builds too.
- `storage_container_type` and the macro `ECPP_STATIC_VECTOR_THROW` are removed.
- `emplace` in the middle, `insert` of an element of the same container, `swap` of types such as `std::string`, and the result
  of `erase(values, x)` were wrong and are fixed.
- CMake 3.25 is required, and the installed package is in `lib/cmake/static_vector`.

## Development

[AGENTS.md](AGENTS.md) describes how to build, test and change the library. To generate the API reference with Doxygen:

```sh
cmake --preset native-gcc -DSTATIC_VECTOR_DOC=ON
cmake --build --preset native-gcc-debug --target static_vector_doc
```

## License

[MIT](LICENSE.txt)
