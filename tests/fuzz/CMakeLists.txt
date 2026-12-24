# Runs the fuzz target on fixed random inputs with every compiler, and prints the operations of a finding.
add_executable(static_vector_fuzz_driver fuzz_differential.cpp fuzz_driver.cpp)
target_link_libraries(static_vector_fuzz_driver PRIVATE ecpp::static_vector)
add_test(NAME fuzz.random_operations COMMAND static_vector_fuzz_driver)

if (STATIC_VECTOR_FUZZ)
  add_executable(static_vector_fuzzer fuzz_differential.cpp)
  target_link_libraries(static_vector_fuzzer PRIVATE ecpp::static_vector)
  target_link_options(static_vector_fuzzer PRIVATE -fsanitize=fuzzer)
endif ()
