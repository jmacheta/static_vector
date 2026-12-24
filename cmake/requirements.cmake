include(${CMAKE_CURRENT_LIST_DIR}/CPM.cmake)

if (STATIC_VECTOR_TESTS AND NOT CMAKE_SYSTEM_NAME STREQUAL "Generic")
  CPMAddPackage(NAME googletest GITHUB_REPOSITORY google/googletest VERSION 1.17.0 SYSTEM YES)
  target_compile_options(gtest PUBLIC $<$<CXX_COMPILER_ID:GNU,Clang>:-Wno-null-dereference>)
  # -DCMAKE_COMPILE_WARNING_AS_ERROR=ON is for our code: new compilers warn about GoogleTest and its headers.
  set_target_properties(gtest gtest_main PROPERTIES COMPILE_WARNING_AS_ERROR OFF)
  # GoogleTest builds itself with /WX under clang-cl, where it uses __int64 and -Wpedantic flags it.
  target_compile_options(gtest PRIVATE $<$<AND:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>>:-Wno-language-extension-token>)
endif ()
