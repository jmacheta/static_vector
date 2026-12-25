# Each file must fail to compile, with an error that matches the pattern.
function (add_compile_fail_test name pattern)
  add_library(compile_fail_${name} OBJECT EXCLUDE_FROM_ALL ${name}.cpp)
  target_link_libraries(compile_fail_${name} PRIVATE ecpp::static_vector)
  set_target_properties(compile_fail_${name} PROPERTIES EXPORT_COMPILE_COMMANDS OFF)
  add_test(NAME compile_fail.${name} COMMAND ${CMAKE_COMMAND} --build ${PROJECT_BINARY_DIR} --config $<CONFIG> --target compile_fail_${name})
  set_tests_properties(compile_fail.${name} PROPERTIES PASS_REGULAR_EXPRESSION "error.*${pattern}" RESOURCE_LOCK build_directory)
endfunction ()

add_compile_fail_test(const_element "requires a non-const")
add_compile_fail_test(removed_push_back "push_back")
add_compile_fail_test(ignored_try_push_back "try_push_back")
target_compile_definitions(compile_fail_removed_push_back PRIVATE ECPP_STATIC_VECTOR_NO_THROWING_MEMBERS)
set_target_properties(compile_fail_ignored_try_push_back PROPERTIES COMPILE_WARNING_AS_ERROR ON)
