add_executable(ring_tests smoke_test.cpp buffer_test.cpp buffer_lifetime_test.cpp)
target_link_libraries(ring_tests PRIVATE ring::ring Catch2::Catch2WithMain)
ring_enable_tidy(ring_tests)
catch_discover_tests(ring_tests)

if(RING_INSTALL)
    add_test(NAME install_consume
        COMMAND ${CMAKE_COMMAND}
            -DBUILD_DIR=${CMAKE_BINARY_DIR} -DSOURCE_DIR=${CMAKE_SOURCE_DIR}
            -DGENERATOR=${CMAKE_GENERATOR} -DCXX=${CMAKE_CXX_COMPILER}
            "-DCXX_FLAGS=${CMAKE_CXX_FLAGS}"
            -DINCLUDEDIR=${CMAKE_INSTALL_INCLUDEDIR} -DLIBDIR=${CMAKE_INSTALL_LIBDIR}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/install_consume.cmake)
endif()
