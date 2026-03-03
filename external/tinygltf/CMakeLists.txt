# tinygltf/CMakeLists.txt
# Designed to be used with add_subdirectory() from a top-level project.
# Top-level project should set cmake_minimum_required(...) and project(...).

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# Default to C++11 requirement for targets that need it.
set(_TINYGLTF_REQUIRED_CXX_STD 11 CACHE STRING "Required C++ standard for tinygltf targets")

option(TINYGLTF_BUILD_LOADER_EXAMPLE "Build loader_example(load glTF and dump infos)" ON)
option(TINYGLTF_BUILD_GL_EXAMPLES "Build GL examples (requires glfw, OpenGL, etc)" OFF)
option(TINYGLTF_BUILD_VALIDATOR_EXAMPLE "Build validator example" OFF)
option(TINYGLTF_BUILD_BUILDER_EXAMPLE "Build glTF builder example" OFF)
option(TINYGLTF_HEADER_ONLY "On: header-only mode. Off: create tinygltf library (No TINYGLTF_IMPLEMENTATION required in your project)" OFF)
option(TINYGLTF_INSTALL "Install tinygltf files during install step. Usually set to OFF if you include tinygltf through add_subdirectory()" ON)

if (TINYGLTF_BUILD_LOADER_EXAMPLE)
  add_executable(loader_example loader_example.cc)
  target_compile_features(loader_example PRIVATE cxx_std_${_TINYGLTF_REQUIRED_CXX_STD})
  target_include_directories(loader_example PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
endif()

if (TINYGLTF_BUILD_GL_EXAMPLES)
  add_subdirectory(examples/gltfutil)
  add_subdirectory(examples/glview)
endif()

if (TINYGLTF_BUILD_VALIDATOR_EXAMPLE)
  add_subdirectory(examples/validator)
endif()

if (TINYGLTF_BUILD_BUILDER_EXAMPLE)
  add_subdirectory(examples/build-gltf)
endif()

#
# Library / header-only target
#
if (TINYGLTF_HEADER_ONLY)
  add_library(tinygltf INTERFACE)

  target_include_directories(tinygltf INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
  )

  # Require C++ standard on consumers that request it
  target_compile_features(tinygltf INTERFACE cxx_std_${_TINYGLTF_REQUIRED_CXX_STD})

else()
  add_library(tinygltf STATIC ${CMAKE_CURRENT_SOURCE_DIR}/tiny_gltf.cc)

  target_include_directories(tinygltf PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
  )

  target_compile_features(tinygltf PUBLIC cxx_std_${_TINYGLTF_REQUIRED_CXX_STD})
endif()

# Alias for convenient use
add_library(tinygltf::tinygltf ALIAS tinygltf)

#
# Installation and package config
#
if (TINYGLTF_INSTALL)
  install(TARGETS tinygltf EXPORT tinygltfTargets
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  )

  install(EXPORT tinygltfTargets
    NAMESPACE tinygltf::
    FILE TinyGLTFTargets.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tinygltf
  )

  # Configure and install config file
  configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/TinyGLTFConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/TinyGLTFConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tinygltf
  )
  install(FILES ${CMAKE_CURRENT_BINARY_DIR}/TinyGLTFConfig.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tinygltf)

  # Install headers and any extra sources variable if provided
  if (NOT DEFINED TINYGLTF_EXTRA_SOURCES)
    set(TINYGLTF_EXTRA_SOURCES "")
  endif()

  install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/json.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/stb_image.h
    ${CMAKE_CURRENT_SOURCE_DIR}/stb_image_write.h
    ${CMAKE_CURRENT_SOURCE_DIR}/tiny_gltf.h
    ${TINYGLTF_EXTRA_SOURCES}
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  )
endif()