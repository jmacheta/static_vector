if (STATIC_VECTOR_TESTS AND NOT CMAKE_SYSTEM_NAME STREQUAL "Generic")
  include(${CMAKE_CURRENT_LIST_DIR}/CPM.cmake)
  CPMAddPackage("gh:google/googletest@1.17.0")
  target_compile_options(gtest PUBLIC $<$<CXX_COMPILER_ID:GNU,Clang>:-Wno-null-dereference>)
  # -DCMAKE_COMPILE_WARNING_AS_ERROR=ON is for our code: new compilers warn about GoogleTest and its headers.
  set_target_properties(gtest gtest_main PROPERTIES COMPILE_WARNING_AS_ERROR OFF)
  # GoogleTest builds itself with /WX under clang-cl, where it uses __int64 and -Wpedantic flags it.
  if (CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    target_compile_options(gtest PRIVATE -Wno-language-extension-token)
  endif ()
endif ()
