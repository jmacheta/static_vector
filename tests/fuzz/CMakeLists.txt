# Runs the committed inputs through the fuzz target without libFuzzer, so every compiler does.
add_executable(static_vector_fuzz_replay fuzz_differential.cpp fuzz_replay.cpp)
target_link_libraries(static_vector_fuzz_replay PRIVATE ecpp::static_vector)
add_test(NAME fuzz.replay COMMAND static_vector_fuzz_replay ${CMAKE_CURRENT_SOURCE_DIR}/corpus)

if (STATIC_VECTOR_FUZZ)
  add_executable(static_vector_fuzzer fuzz_differential.cpp)
  target_link_libraries(static_vector_fuzzer PRIVATE ecpp::static_vector)
  target_link_options(static_vector_fuzzer PRIVATE -fsanitize=fuzzer)
endif ()
