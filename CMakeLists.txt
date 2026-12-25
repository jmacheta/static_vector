cmake_minimum_required(VERSION 3.25)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION.txt" PROJECT_VERSION)
project(static_vector VERSION ${PROJECT_VERSION} LANGUAGES CXX)

option(STATIC_VECTOR_TESTS "Configure test cases" ${PROJECT_IS_TOP_LEVEL})
option(STATIC_VECTOR_FUZZ "Build the libFuzzer executable (Clang only); on in the native-fuzz preset" OFF)
option(STATIC_VECTOR_DOC "Configure the static_vector_doc target (needs Doxygen)" OFF)
option(STATIC_VECTOR_NO_THROWING_MEMBERS "Remove the members that throw for users of the library (its own tests need them)" OFF)
option(STATIC_VECTOR_INSTALL "Install the header and the CMake package (find_package(static_vector))" ON)

include(cmake/requirements.cmake)

add_subdirectory(src)

if (STATIC_VECTOR_INSTALL)
  include(cmake/install.cmake)
endif ()

if (STATIC_VECTOR_TESTS)
  include(CTest)
  add_subdirectory(tests)
endif ()

if (STATIC_VECTOR_DOC)
  add_subdirectory(doc)
endif ()
