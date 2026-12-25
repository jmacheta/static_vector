# static_vector

**The `std::vector` you know, without the heap.**

[![CI](https://github.com/jmacheta/static_vector/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/jmacheta/static_vector/actions/workflows/ci.yml)
[![Coverage](https://img.shields.io/endpoint?url=https://raw.githubusercontent.com/jmacheta/static_vector/badges/coverage.json)](https://github.com/jmacheta/static_vector/actions/workflows/coverage_badge.yml)
[![Release](https://img.shields.io/github/v/release/jmacheta/static_vector)](https://github.com/jmacheta/static_vector/releases/latest)
[![C++20](https://img.shields.io/badge/C%2B%2B-20%20%7C%2023%20%7C%2026-blue?logo=cplusplus)](https://en.cppreference.com/w/cpp/20)
[![Platforms](https://img.shields.io/badge/platforms-Linux%20%7C%20Windows%20%7C%20macOS%20%7C%20bare%20metal-lightgrey)](https://github.com/jmacheta/static_vector#tested-everywhere)
[![Compiler Explorer](https://img.shields.io/badge/try%20it-Compiler%20Explorer-67c52a?logo=compilerexplorer)](https://godbolt.org/z/s6YKhcYP4)
[![License: MIT](https://img.shields.io/github/license/jmacheta/static_vector)](LICENSE.txt)

`ecpp::static_vector<T, N>` stores up to `N` elements right inside the object. Same members, same iterators, same results as
`std::vector`, but no allocation, ever. One header, no dependencies, at home on a Cortex-M0 and on a server.

```cpp
#include <ecpp/static_vector.hpp>

ecpp::static_vector<int, 8> values{1, 2, 3}; // space for 8 elements, 3 in use

values.push_back(4);
values.insert(values.begin(), 0);
values.append_range(std::array{5, 6});
erase_if(values, [](int value) { return value % 2 != 0; }); // 0 2 4 6
```

**[▶ Try it on Compiler Explorer](https://godbolt.org/z/s6YKhcYP4)**: a short program that runs, ends itself on any use of `operator new`
and compiles with GCC, Clang, MSVC and for a Cortex-M0. On x86-64 this function from it becomes
`mov eax, 3; ret`:

```cpp
int last_of_three() {
  ecpp::static_vector<int, 8> values{1, 2};
  values.push_back(3);
  return values.back();
}
```

## Why static_vector?

- **Nothing new to learn.** Every member of the C++23 `std::vector` except the allocator. Swap the type, keep the code.
- **No heap.** Memory use is known at compile time, and the only overhead is a counter of the smallest
  type that fits: one byte up to 255 elements.
- **Full is not fatal.** `push_back` throws and leaves the elements unchanged; `try_push_back` returns an empty optional.
- **`constexpr` all the way.** Every operation works in constant expressions. Lookup tables of trivially destructible elements can be
  `constexpr` variables.
- **Ready for embedded.** No exceptions or RTTI needed, and empty static containers need no run-time initialization.
- **Tested against the real thing.** One test suite runs on both containers, and a fuzzer compares them operation by operation.

| | `std::array` | `std::vector` | `std::inplace_vector` | `ecpp::static_vector` |
| --- | :---: | :---: | :---: | :---: |
| No heap | ✅ | ❌ | ✅ | ✅ |
| Variable size | ❌ | ✅ | ✅ | ✅ |
| Works in C++20 | ✅ | ✅ | ❌ | ✅ |
| Grows beyond a fixed capacity | ❌ | ✅ | ❌ | ❌ |

## Installation

Pick your way. All but the last need CMake 3.25 or newer.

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

## When the container is full

```cpp
values.push_back(42); // throws std::length_error; calls std::abort() in builds without exceptions

if(!values.try_push_back(42)) {
  // full, nothing was added
}

values.unchecked_push_back(42); // the caller guarantees the space
```

The `try_` and `unchecked_` functions are those of `std::inplace_vector` of C++26, and code that uses them does not compile with
`std::vector`. The `try_` functions return `ecpp::optional_reference<T>`: that is `std::optional<T &>` where the standard library has
it, and a small class with the main part of its interface everywhere else.

To turn calls that may exceed the capacity into compile errors, define `ECPP_STATIC_VECTOR_NO_THROWING_MEMBERS`, or set the CMake
option `STATIC_VECTOR_NO_THROWING_MEMBERS`. It removes `push_back`, `emplace_back`, `append_range`, `insert`, `insert_range`,
`emplace`, `assign`, `assign_range`, `resize`, `reserve` and `at`. Constructors and `values = {1, 2, 3}` remain, and still fail
with more elements than the capacity.

Compile all files of a program either with exceptions or without them. The linker keeps one copy of each function, so in a mixed
program an error may call `std::abort()` even in a file that expects an exception.

## Errors

There are no modes to choose: every compiler and every build type checks the same.

| Error | Result |
| --- | --- |
| More elements than the capacity | `std::length_error` |
| `at` with a bad index | `std::out_of_range` |
| Bad index or position, `front`, `back` or `pop_back` of an empty container | `std::abort()` |
| Any of these in a constant expression | The code does not compile |
| `unchecked_push_back`, `unchecked_emplace_back` of a full container | Undefined behavior, caught by `assert` |

Builds without exceptions call `std::abort()` in the first two cases too. On bare metal, define your own `abort()` to decide what
happens then. Where the check of `values[i]` costs too much, iterate or use `values.data()`.

## Differences from std::vector

| Subject | `ecpp::static_vector` |
| --- | --- |
| Capacity | Always the template argument; `reserve` only checks it and `shrink_to_fit` does nothing |
| Move and swap | Element by element: linear time, iterators and references do not follow the elements; `noexcept` only if the operations of `T` are |
| Allocator | None: no `allocator_type`, no `get_allocator()`, no constructors that take one |
| `std::erase`, `std::erase_if` | Call `erase(values, x)` and `erase_if(values, predicate)` without `std::`, which works with `std::vector` too; the standard forbids adding overloads to `std` |
| Element type | Must be complete where the container is declared, and swappable to swap containers or insert several elements at once |
| Constant expressions | An element type with a trivial destructor needs a `constexpr` default constructor or, up to a capacity of 256, a trivial copy constructor; for a `constexpr` variable that default constructor must initialize every member. GCC 16 accepts more, other compilers do not |
| Iterators | Plain pointers, so `values.erase(0)` compiles (and is an error) where a `std::vector` with class iterators rejects it |
| Global containers | Take their full size: `constexpr` ones in flash, others in RAM, and in flash too if they start with elements known at compile time |
| Class template argument deduction | Not available, the capacity cannot be deduced |
| `static_vector<bool, N>` | An ordinary container of `bool`, not a bit set |
| Violated preconditions | Checked in every build, for example `values[values.size()]` or `values.erase(values.end())`, as the section above says |

The range members (`append_range`, `insert_range`, `assign_range`) work in C++20 too. The `std::from_range` constructor needs a
standard library that has the tag.

To switch between static and dynamic storage, use an alias:

```cpp
inline constexpr std::size_t use_dynamic_storage = std::numeric_limits<std::size_t>::max();

template <typename T, std::size_t Capacity>
using maybe_static_vector = std::conditional_t<Capacity == use_dynamic_storage, std::vector<T>,
                                               ecpp::static_vector<T, Capacity == use_dynamic_storage ? 0 : Capacity>>;
```

## Tested everywhere

| Target | Compilers |
| --- | --- |
| Linux x86-64 | GCC 12 and newer, Clang 16 and newer with libstdc++, Clang 18 and newer with libc++ |
| Windows x64, ARM64 | MSVC; on x64 also clang-cl and MinGW-w64 |
| macOS (Apple silicon) | Apple Clang |
| FreeBSD | Clang, in the weekly run |
| AArch64 (also big-endian), 32-bit Arm, RISC-V 32 and 64 | GCC, tests run in QEMU |
| Bare metal: Cortex-M0, RV32IMC | GCC, compile-time tests |

Every pull request also passes AddressSanitizer and UndefinedBehaviorSanitizer, fuzzing, mutation testing and clang-tidy.

## Migrating from 1.0

The header and the target keep their names. What may need attention:

- `static_vector<int, N>(n)` now sets the elements to zero, as `std::vector` does.
- A container that was moved from is empty.
- `values[i]` with a bad index calls `std::abort()` in release builds too.
- `storage_container_type` and the macro `ECPP_STATIC_VECTOR_THROW` are gone.
- `emplace` in the middle, `insert` of an element of the same container, `swap` of types such as `std::string`, and the result
  of `erase(values, x)` were wrong in 1.0 and are fixed.
- CMake 3.25 is required, and the installed package moved to `lib/cmake/static_vector`.

## Documentation and contributing

Bug reports and pull requests are welcome. [AGENTS.md](AGENTS.md) describes how to build, test and change the library.

To generate the API reference with Doxygen:

```sh
cmake --preset native-gcc -DSTATIC_VECTOR_DOC=ON
cmake --build --preset native-gcc-debug --target static_vector_doc
```

## License

[MIT](LICENSE.txt)
