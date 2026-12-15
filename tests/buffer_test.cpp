#include <catch2/catch_test_macros.hpp>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <ring/buffer.hpp>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "test_types.hpp"

namespace {

using ring_test::values;

using Ints = std::vector<int>;
using IntBuffer = ring::buffer<int, 3>;
using SmallBuffer = ring::buffer<int, 2>;
using MoveOnlyBuffer = ring::buffer<std::unique_ptr<int>, 2>;
using FourInts = ring::buffer<int, 4>;

} // namespace

TEST_CASE("push on a full buffer fails and changes nothing") {
    IntBuffer buf;
    REQUIRE(buf.push(1));
    REQUIRE(buf.push(2));
    REQUIRE(buf.push(3));
    REQUIRE(buf.full());

    REQUIRE_FALSE(buf.push(4));
    REQUIRE_FALSE(buf.emplace(5));
    REQUIRE(buf.size() == 3);
    REQUIRE(values(buf) == Ints{1, 2, 3});
}

TEST_CASE("push_overwrite returns the evicted oldest element only when full") {
    SmallBuffer buf;
    REQUIRE(buf.push_overwrite(1) == std::nullopt);
    REQUIRE(buf.push_overwrite(2) == std::nullopt);
    REQUIRE(buf.push_overwrite(3) == std::optional<int>{1});
    REQUIRE(buf.push_overwrite(4) == std::optional<int>{2});
    REQUIRE(values(buf) == Ints{3, 4});
}

TEST_CASE("iteration runs oldest to newest across the wrap-around") {
    IntBuffer buf;
    REQUIRE(buf.push(1));
    REQUIRE(buf.push(2));
    REQUIRE(buf.push(3));
    buf.pop();
    buf.pop();
    REQUIRE(buf.push(4));
    REQUIRE(buf.push(5));

    Ints seen;
    for (const int element : buf) {
        seen.push_back(element);
    }
    REQUIRE(seen == Ints{3, 4, 5});
    REQUIRE(buf.front() == 3);
    REQUIRE(buf.back() == 5);
}

TEST_CASE("copies and moves hold the same contents") {
    IntBuffer source;
    REQUIRE(source.push(1));
    REQUIRE(source.push(2));
    REQUIRE(source.push(3));
    source.pop();
    REQUIRE(source.push(4));

    const IntBuffer copy{source};
    REQUIRE(values(copy) == Ints{2, 3, 4});

    const IntBuffer moved{std::move(source)};
    REQUIRE(values(moved) == Ints{2, 3, 4});
}

TEST_CASE("the type's properties hold at compile time") {
    using ConstFourInts = const FourInts;
    STATIC_REQUIRE(std::ranges::forward_range<FourInts>);
    STATIC_REQUIRE(std::ranges::forward_range<ConstFourInts>);
    STATIC_REQUIRE_FALSE(std::ranges::random_access_range<FourInts>);
    STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<MoveOnlyBuffer>);
    STATIC_REQUIRE_FALSE(std::is_copy_assignable_v<MoveOnlyBuffer>);
    STATIC_REQUIRE(std::is_move_constructible_v<MoveOnlyBuffer>);
    STATIC_REQUIRE(std::is_nothrow_move_constructible_v<SmallBuffer>);
    STATIC_REQUIRE(std::is_convertible_v<FourInts::iterator, FourInts::const_iterator>);

    constexpr std::size_t capacity = FourInts::capacity();
    STATIC_REQUIRE(capacity == 4);
}

TEST_CASE("push_overwrite accepts an element of the buffer itself") {
    const std::string first(40, 'a');
    ring::buffer<std::string, 2> buf;
    REQUIRE(buf.push(first));
    REQUIRE(buf.push(std::string(40, 'b')));

    const auto evicted = buf.push_overwrite(buf.front());
    REQUIRE(evicted == std::optional<std::string>{first});
    REQUIRE(buf.back() == first);
}
