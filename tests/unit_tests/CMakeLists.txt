include(GoogleTest)

set(shared_tests
    ut_access.cpp
    ut_assignment.cpp
    ut_capacity.cpp
    ut_comparison.cpp
    ut_construction.cpp
    ut_erase.cpp
    ut_insert.cpp
    ut_iterators.cpp
    ut_ranges.cpp
)

add_executable(static_vector_ut)
target_sources(static_vector_ut PRIVATE ${shared_tests} ut_exceptions.cpp ut_static_capacity.cpp ut_unchecked.cpp)
target_link_libraries(static_vector_ut PRIVATE static_vector_test_support GTest::gtest_main)
gtest_discover_tests(static_vector_ut)

# The shared tests on std::vector.
add_executable(std_vector_ut)
target_sources(std_vector_ut PRIVATE ${shared_tests})
target_compile_definitions(std_vector_ut PRIVATE STATIC_VECTOR_TEST_REFERENCE)
# GCC 15 warns about the std::vector of its own library in optimized builds.
set_target_properties(std_vector_ut PROPERTIES COMPILE_WARNING_AS_ERROR OFF)
target_link_libraries(std_vector_ut PRIVATE static_vector_test_support GTest::gtest_main)
gtest_discover_tests(std_vector_ut TEST_PREFIX reference.)
