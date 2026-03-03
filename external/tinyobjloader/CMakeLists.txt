# tinyobjloader/CMakeLists.txt
# Subdirectory-friendly CMake file for tinyobjloader.
# Top-level project should set cmake_minimum_required(...) and project(...).

# Project versioning variables (kept for compatibility)
set(TINYOBJLOADER_SOVERSION 2)
set(TINYOBJLOADER_VERSION 2.0.0-rc.10)

# Optional double precision support
option(TINYOBJLOADER_USE_DOUBLE "Build library with double precision instead of single (float)" OFF)

# Folder shortcuts
set(TINYOBJLOADEREXAMPLES_DIR ${CMAKE_CURRENT_SOURCE_DIR}/examples)

set(tinyobjloader-Source
  ${CMAKE_CURRENT_SOURCE_DIR}/tiny_obj_loader.cc
  ${CMAKE_CURRENT_SOURCE_DIR}/tiny_obj_loader.h
)

set(tinyobjloader-Example-Source
  ${CMAKE_CURRENT_SOURCE_DIR}/loader_example.cc
)

set(tinyobjloader-examples-objsticher
  ${TINYOBJLOADEREXAMPLES_DIR}/obj_sticher/obj_writer.h
  ${TINYOBJLOADEREXAMPLES_DIR}/obj_sticher/obj_writer.cc
  ${TINYOBJLOADEREXAMPLES_DIR}/obj_sticher/obj_sticher.cc
)

# Install destinations
include(GNUInstallDirs)

set(TINYOBJLOADER_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/tinyobjloader/cmake)
set(TINYOBJLOADER_DOC_DIR ${CMAKE_INSTALL_DOCDIR})
set(TINYOBJLOADER_INCLUDE_DIR ${CMAKE_INSTALL_INCLUDEDIR})
set(TINYOBJLOADER_LIBRARY_DIR ${CMAKE_INSTALL_LIBDIR})
set(TINYOBJLOADER_PKGCONFIG_DIR ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
set(TINYOBJLOADER_RUNTIME_DIR ${CMAKE_INSTALL_BINDIR})

option(TINYOBJLOADER_BUILD_TEST_LOADER "Build Example Loader Application" OFF)

#
# Create a stable library target named "tinyobjloader"
# (Top-level will reference this stable name)
#
add_library(tinyobjloader
  ${tinyobjloader-Source}
)

# Double precision - controlled by compile definition (does NOT change target name)
if (TINYOBJLOADER_USE_DOUBLE)
  target_compile_definitions(tinyobjloader PUBLIC TINYOBJLOADER_USE_DOUBLE)
endif()

# Version properties
set_target_properties(tinyobjloader PROPERTIES
  VERSION ${TINYOBJLOADER_VERSION}
  SOVERSION ${TINYOBJLOADER_SOVERSION}
)

# Windows: if building shared libs, export all symbols automatically
if (BUILD_SHARED_LIBS)
  set_target_properties(tinyobjloader PROPERTIES
    WINDOWS_EXPORT_ALL_SYMBOLS ON
  )
endif()

# Include directories (consumers)
target_include_directories(tinyobjloader PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:${TINYOBJLOADER_INCLUDE_DIR}>
)

# Require C++11 (modern CMake)
target_compile_features(tinyobjloader PUBLIC cxx_std_11)

# Optional namespaced alias for convenience (ALIAS is read-only)
if (NOT TARGET tinyobjloader::tinyobjloader)
  add_library(tinyobjloader::tinyobjloader ALIAS tinyobjloader)
endif()

#
# Export file for backward compatibility (generates a targets file in source dir)
# Note: export(...) writes a file at configure time; keep if consumers/scripts expect it.
#
export(TARGETS tinyobjloader FILE ${PROJECT_NAME}-targets.cmake)

#
# Examples / tests
#
if (TINYOBJLOADER_BUILD_TEST_LOADER)
  add_executable(test_loader ${tinyobjloader-Example-Source})
  target_link_libraries(test_loader PRIVATE tinyobjloader)
endif()

option(TINYOBJLOADER_BUILD_OBJ_STICHER "Build OBJ Sticher Application" OFF)
if (TINYOBJLOADER_BUILD_OBJ_STICHER)
  add_executable(obj_sticher ${tinyobjloader-examples-objsticher})
  target_link_libraries(obj_sticher PRIVATE tinyobjloader)

  install(TARGETS obj_sticher
    RUNTIME DESTINATION ${TINYOBJLOADER_RUNTIME_DIR}
  )
endif()

#
# Package config and pkg-config
#
include(CMakePackageConfigHelpers)

# Use explicit template files named tinyobjloader-config.cmake.in and tinyobjloader.pc.in
# Ensure those files exist in this directory.

configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/tinyobjloader-config.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/tinyobjloader-config.cmake
  INSTALL_DESTINATION ${TINYOBJLOADER_CMAKE_DIR}
  PATH_VARS TINYOBJLOADER_INCLUDE_DIR TINYOBJLOADER_LIBRARY_DIR
  NO_CHECK_REQUIRED_COMPONENTS_MACRO
)

write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/tinyobjloader-config-version.cmake
  VERSION ${TINYOBJLOADER_VERSION}
  COMPATIBILITY SameMajorVersion
)

# pkg-config template -> generate ${LIBNAME}.pc in build dir
set(LIBNAME tinyobjloader)  # used in tinyobjloader.pc.in as @LIBNAME@
configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/tinyobjloader.pc.in
  ${CMAKE_CURRENT_BINARY_DIR}/${LIBNAME}.pc
  @ONLY
)

#
# Fuzzing target (optional)
#
if (DEFINED ENV{LIB_FUZZING_ENGINE})
  add_executable(fuzz_ParseFromString fuzzer/fuzz_ParseFromString.cc)
  target_link_libraries(fuzz_ParseFromString PRIVATE tinyobjloader $ENV{LIB_FUZZING_ENGINE})
endif()

#
# Installation
#
install(TARGETS tinyobjloader
  EXPORT ${PROJECT_NAME}-targets
  ARCHIVE DESTINATION ${TINYOBJLOADER_LIBRARY_DIR}
  LIBRARY DESTINATION ${TINYOBJLOADER_LIBRARY_DIR}
  RUNTIME DESTINATION ${TINYOBJLOADER_RUNTIME_DIR}
  PUBLIC_HEADER DESTINATION ${TINYOBJLOADER_INCLUDE_DIR}
)

install(EXPORT ${PROJECT_NAME}-targets
  NAMESPACE tinyobjloader::
  DESTINATION ${TINYOBJLOADER_CMAKE_DIR}
)

install(FILES
  ${CMAKE_CURRENT_SOURCE_DIR}/tiny_obj_loader.h
  DESTINATION ${TINYOBJLOADER_INCLUDE_DIR}
)

install(FILES
  ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE
  DESTINATION ${TINYOBJLOADER_DOC_DIR}
)

install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/tinyobjloader-config.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/tinyobjloader-config-version.cmake"
  DESTINATION ${TINYOBJLOADER_CMAKE_DIR}
)

install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/${LIBNAME}.pc"
  DESTINATION ${TINYOBJLOADER_PKGCONFIG_DIR}
)

#
# Uninstall target helper
#
if (NOT TARGET uninstall)
  configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake_uninstall.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake IMMEDIATE @ONLY)

  add_custom_target(uninstall
    COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake)
endif()

#
# If built standalone, provide minimal project metadata
#
if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  cmake_minimum_required(VERSION 3.2)
  project(tinyobjloader VERSION ${TINYOBJLOADER_VERSION} LANGUAGES CXX)
  enable_testing()
endif()
