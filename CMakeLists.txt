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

    # Catch2 v3: use an installed copy when present, else fetch the pinned,
    # hash-verified release at configure time.
    find_package(Catch2 3 QUIET)
    if(NOT Catch2_FOUND)
        set(RING_CATCH2_ARCHIVE "${CMAKE_BINARY_DIR}/_deps/Catch2-v3.16.1.tar.gz")
        set(RING_CATCH2_SRC "${CMAKE_BINARY_DIR}/_deps/catch2-src")
        if(NOT EXISTS "${RING_CATCH2_SRC}/CMakeLists.txt")
            file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/_deps")
            file(DOWNLOAD
                https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz
                "${RING_CATCH2_ARCHIVE}"
                EXPECTED_HASH SHA256=d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d
                STATUS RING_CATCH2_STATUS)
            list(GET RING_CATCH2_STATUS 0 RING_CATCH2_CODE)
            if(NOT RING_CATCH2_CODE EQUAL 0)
                message(FATAL_ERROR "Could not download Catch2 v3.16.1: ${RING_CATCH2_STATUS}")
            endif()
            file(REMOVE_RECURSE "${CMAKE_BINARY_DIR}/_deps/extract" "${RING_CATCH2_SRC}")
            file(ARCHIVE_EXTRACT INPUT "${RING_CATCH2_ARCHIVE}"
                DESTINATION "${CMAKE_BINARY_DIR}/_deps/extract")
            file(GLOB RING_CATCH2_EXTRACTED "${CMAKE_BINARY_DIR}/_deps/extract/Catch2-*")
            list(GET RING_CATCH2_EXTRACTED 0 RING_CATCH2_EXTRACTED)
            file(RENAME "${RING_CATCH2_EXTRACTED}" "${RING_CATCH2_SRC}")
        endif()
        set(CATCH_INSTALL_DOCS OFF)
        set(CATCH_INSTALL_EXTRAS OFF)
        set(CATCH_BUILD_TESTING OFF)
        add_subdirectory("${RING_CATCH2_SRC}" "${CMAKE_BINARY_DIR}/_deps/catch2-build" EXCLUDE_FROM_ALL)
        list(APPEND CMAKE_MODULE_PATH "${RING_CATCH2_SRC}/extras")
    endif()
    include(Catch)

    add_subdirectory(tests)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/example/CMakeLists.txt")
        add_subdirectory(example)
    endif()
endif()
