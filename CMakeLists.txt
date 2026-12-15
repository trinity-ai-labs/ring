cmake_minimum_required(VERSION 3.20)

project(ring VERSION 0.1.0 LANGUAGES CXX)
set(RING_VERSION "${PROJECT_VERSION}")

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(ring INTERFACE)
add_library(ring::ring ALIAS ring)
target_include_directories(ring INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(ring INTERFACE cxx_std_20)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(RING_INSTALL_DEFAULT ON)
else()
    set(RING_INSTALL_DEFAULT OFF)
endif()
option(RING_INSTALL "Generate install rules for ring" ${RING_INSTALL_DEFAULT})

if(RING_INSTALL)
    set(RING_CMAKE_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/ring")
    install(TARGETS ring EXPORT ring-targets)
    install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
    install(EXPORT ring-targets NAMESPACE ring:: DESTINATION ${RING_CMAKE_INSTALL_DIR})
    configure_package_config_file(cmake/ring-config.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/ring-config.cmake"
        INSTALL_DESTINATION ${RING_CMAKE_INSTALL_DIR})
    write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/ring-config-version.cmake"
        VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion ARCH_INDEPENDENT)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/ring-config.cmake"
                  "${CMAKE_CURRENT_BINARY_DIR}/ring-config-version.cmake"
            DESTINATION ${RING_CMAKE_INSTALL_DIR})
endif()

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
    include(RingTools)
    enable_testing()

    # Catch2 v3, pinned to a named release and hash-verified.
    include(FetchContent)
    set(CATCH_INSTALL_DOCS OFF)
    set(CATCH_INSTALL_EXTRAS OFF)
    set(CATCH_BUILD_TESTING OFF)
    FetchContent_Declare(Catch2
        URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz
        URL_HASH SHA256=d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
    include(Catch)

    add_subdirectory(tests)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/example/CMakeLists.txt")
        add_subdirectory(example)
    endif()
endif()
