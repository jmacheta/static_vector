add_library(static_vector INTERFACE)
add_library(ecpp::static_vector ALIAS static_vector)

target_compile_features(static_vector INTERFACE cxx_std_20)

target_sources(static_vector INTERFACE FILE_SET HEADERS BASE_DIRS include FILES include/ecpp/static_vector.hpp)
