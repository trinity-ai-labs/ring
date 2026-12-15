cmake_minimum_required(VERSION 3.20)

# The version's single source is trinity.json.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/trinity.json" RING_PKG_JSON)
string(JSON RING_PKG_VERSION ERROR_VARIABLE RING_VER_ERR GET "${RING_PKG_JSON}" version)
if(RING_VER_ERR OR RING_PKG_VERSION STREQUAL "")
    message(WARNING "trinity.json has no version field; configuring ring without a version")
    project(ring LANGUAGES CXX)
else()
    project(ring VERSION ${RING_PKG_VERSION} LANGUAGES CXX)
endif()
set(RING_VERSION "${PROJECT_VERSION}")

add_library(ring INTERFACE)
add_library(ring::ring ALIAS ring)
target_include_directories(ring INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(ring INTERFACE cxx_std_20)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
    include(RingTools)
    enable_testing()

    include(FetchContent)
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
