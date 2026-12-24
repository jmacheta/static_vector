# Installs the package, then configures and builds a consumer that finds it with find_package.
set(prefix ${CMAKE_CURRENT_BINARY_DIR}/prefix)
add_test(NAME install.package COMMAND ${CMAKE_COMMAND} --install ${PROJECT_BINARY_DIR} --config $<CONFIG> --prefix ${prefix})
set_tests_properties(install.package PROPERTIES FIXTURES_SETUP installed_package)

set(toolchain_options)
set(forwarded_variables CMAKE_MSVC_RUNTIME_LIBRARY CMAKE_MSVC_DEBUG_INFORMATION_FORMAT)
if (CMAKE_CROSSCOMPILING)
  list(
    APPEND
    forwarded_variables
    CMAKE_SYSTEM_NAME
    CMAKE_SYSTEM_PROCESSOR
    CMAKE_LINKER
    CMAKE_AR
    CMAKE_RC_COMPILER
    CMAKE_MT
  )
endif ()
foreach (variable IN LISTS forwarded_variables)
  if (DEFINED ${variable})
    list(APPEND toolchain_options "-D${variable}=${${variable}}")
  endif ()
endforeach ()

add_test(
  NAME install.consumer
  COMMAND
    ${CMAKE_CTEST_COMMAND} --build-and-test ${CMAKE_CURRENT_SOURCE_DIR}/consumer ${CMAKE_CURRENT_BINARY_DIR}/consumer --build-generator Ninja
    --build-options -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER} -DCMAKE_CXX_FLAGS=${CMAKE_CXX_FLAGS} -DCMAKE_BUILD_TYPE=Debug
    -DCMAKE_EXE_LINKER_FLAGS=${CMAKE_EXE_LINKER_FLAGS} -Dstatic_vector_DIR=${prefix}/${CMAKE_INSTALL_LIBDIR}/cmake/static_vector ${toolchain_options}
)
set_tests_properties(install.consumer PROPERTIES FIXTURES_REQUIRED installed_package)
