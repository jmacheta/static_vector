# AGENTS.md

How to work on this repository. [README.md](README.md) describes the library itself.

## Where things are

| Path | Contents |
| --- | --- |
| `src/include/ecpp/static_vector.hpp` | The library: documented declarations first, details and definitions after them |
| `tests/unit_tests/` | Google Test. The files in `shared_tests` run on `static_vector` and, as `std_vector_ut`, on `std::vector` |
| `tests/compile_time_tests.cpp` | Tests by `static_assert`, which bare-metal builds have too |
| `tests/no_throwing_members_tests.cpp` | The same, with `ECPP_STATIC_VECTOR_NO_THROWING_MEMBERS` |
| `tests/compile_fail/` | Files that must fail to compile, each with the expected error |
| `tests/fuzz/` | Differential fuzz target (`static_vector` against `std::vector`), and a driver that runs it in `ctest` and prints findings |
| `tests/install/` | Installs the package and builds a consumer with `find_package` |
| `cmake/*_presets.json` | Shared presets, and those for QEMU, bare metal and Wine |

## Commands

```sh
cmake --workflow --preset native-gcc     # configure, build and test
ctest --preset native-gcc-debug -R insert
```

Other presets: `native-clang`, `native-clang-libcxx`, `native-asan`, `native-gcc-no-exceptions`, `native-coverage`, `macos-clang`,
`windows-msvc`, `windows-clang-cl`, `windows-mingw`, `cross-*` (QEMU user mode, compilers named as setup-gcc-toolchain installs
them), `bare-*` (build only), and `windows-msvc-wine` and `windows-mingw-wine` for Windows builds on Linux.
Add `-DCMAKE_CXX_STANDARD=23` to the configure step to test another standard; the minimum is C++20.

Fuzzing (Clang):

```sh
cmake --workflow --preset native-fuzz
mkdir -p build/corpus
build/native-fuzz/tests/fuzz/Debug/static_vector_fuzzer build/corpus -max_len=256 -max_total_time=60
```

No fuzzer input goes into the repository: the corpus stays in `build/`, and in CI in the Actions cache. For a finding, print its
operations, write them as a unit test that fails, then fix the bug:

```sh
build/native-fuzz/tests/fuzz/Debug/static_vector_fuzzer -minimize_crash=1 -max_total_time=30 -exact_artifact_path=build/minimized crash-1234
build/native-fuzz/tests/fuzz/Debug/static_vector_fuzz_driver build/minimized
```

Mutation testing with [Mull](https://github.com/mull-project/mull) (`mull.yml`), whose LLVM version must match `clang++`:

```sh
export MULL_PLUGIN=/usr/lib/mull-ir-frontend-20
cmake --preset native-mutation
cmake --build --preset native-mutation-debug --target static_vector_ut
GTEST_FAIL_FAST=1 mull-runner --reporters IDE --mutation-score-threshold 93 build/native-mutation/tests/unit_tests/Debug/static_vector_ut
```

These mutants survive, and no unit test can kill them:

- Removed `prepare()`: it does something only during constant evaluation.
- `<` turned into `<=` in both `resize` functions: with equal sizes both branches do nothing.
- Removed `std::destroy`: Mull reports the instances for types whose leak only AddressSanitizer sees. The `tracked` type covers the
  same lines.
- Removed `require` of a size that fits, in `erase` and `swap`: always true, it only silences GCC warnings.
- Removed `append_counted` in `swap`: Mull reports the instance for capacity 0, which has nothing to append.

## Rules

- A behavior of `std::vector` gets a test in `shared_tests`, so that the reference proves the expectation. If it fails for
  `std::vector` with any standard library, the standard does not guarantee it: move it to `ut_static_capacity.cpp`.
- The arguments of one call are evaluated in any order: do not modify and read a container in the same `EXPECT_EQ`.
- Every member is `constexpr` and works without exceptions and RTTI.
- The code does the same with every compiler and build type: no builtins, no `#if` on the compiler.
- Errors have two functions. `fail` throws what `std::vector` throws, `require` checks a precondition and aborts. Only the
  `unchecked_` members use `assert`.
- Include guards, `snake_case`, template parameters in `CamelCase`, no `_` suffix on members. Every member of `static_vector` is declared with a
  Doxygen comment and defined at the end of the file. Comments are at most two short sentences.
- Doxygen comments of functions, classes, concepts and namespaces are `/** */` blocks, with an empty line before `@param`, `@return` and
  `@throws`. Only fields and type aliases have one-line `///` or `///<` comments, never several lines of them.
- Headers are added with `FILE_SET HEADERS`, not `target_include_directories`. Options are defined only in the top-level
  `CMakeLists.txt`.

## Before finishing

- Run `clang-format -i` (21) on changed C++, `cmake-format -i` on changed CMake files and
  `npx cspell lint --config .cspell.yml "**"`. New words go to `.cspell.yml`.
- Add no clang-tidy findings (`.clang-tidy`, `tests/.clang-tidy`).
- Keep the README true, mainly its table of differences.
- Do not commit unless asked.
