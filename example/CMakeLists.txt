add_executable(ring_example main.cpp)
target_link_libraries(ring_example PRIVATE ring::ring)
ring_enable_tidy(ring_example)
add_test(NAME example COMMAND ring_example)
