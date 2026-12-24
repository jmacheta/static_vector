add_library(static_vector_test_support INTERFACE)
target_sources(static_vector_test_support INTERFACE FILE_SET HEADERS BASE_DIRS include FILES include/test_support.hpp)
target_link_libraries(static_vector_test_support INTERFACE ecpp::static_vector)

# Tests by static_assert: compiling them is running them, on bare metal too.
add_library(static_vector_compile_time_tests OBJECT compile_time_tests.cpp)
target_link_libraries(static_vector_compile_time_tests PRIVATE ecpp::static_vector)

if (NOT CMAKE_SYSTEM_NAME STREQUAL "Generic")
  add_subdirectory(unit_tests)
  add_subdirectory(fuzz)
  if (STATIC_VECTOR_INSTALL)
    add_subdirectory(install)
  endif ()
endif ()
