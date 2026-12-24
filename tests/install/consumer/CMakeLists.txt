cmake_minimum_required(VERSION 3.25)
project(static_vector_consumer LANGUAGES CXX)

find_package(static_vector 2.0 REQUIRED)

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE ecpp::static_vector)
