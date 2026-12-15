add_executable(ring_tests smoke_test.cpp buffer_test.cpp buffer_lifetime_test.cpp)
target_link_libraries(ring_tests PRIVATE ring::ring Catch2::Catch2WithMain)
ring_enable_tidy(ring_tests)
catch_discover_tests(ring_tests)
