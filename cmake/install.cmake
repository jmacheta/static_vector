include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(TARGETS static_vector EXPORT static_vector FILE_SET HEADERS)
install(EXPORT static_vector FILE static_vector-config.cmake NAMESPACE ecpp:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/static_vector)

write_basic_package_version_file(static_vector-config-version.cmake COMPATIBILITY SameMajorVersion ARCH_INDEPENDENT)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/static_vector-config-version.cmake DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/static_vector)
