#include <catch2/catch_test_macros.hpp>
#include <ring/buffer.hpp>

TEST_CASE("capacity is the template argument") { REQUIRE(ring::buffer<int, 4>::capacity() == 4); }
