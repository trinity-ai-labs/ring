#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <ring/buffer.hpp>
#include <stdexcept>
#include <utility>
#include <vector>

#include "test_types.hpp"

namespace {

using ring_test::Counted;
using ring_test::NoDefault;
using ring_test::Throwing;
using ring_test::values;

using Ints = std::vector<int>;

// The guard of every lifetime case: each element made was destroyed exactly once.
void require_no_leak_and_no_double_destroy() {
    REQUIRE(Counted::live_objects.empty());
    REQUIRE(Counted::double_destroys == 0);
}

} // namespace

TEST_CASE("elements are destroyed once when a buffer wraps around and is destroyed") {
    Counted::reset();
    {
        ring::buffer<Counted, 3> buf;
        for (int i = 1; i <= 3; ++i) {
            REQUIRE(buf.emplace(i));
        }
        buf.pop();
        buf.pop();
        REQUIRE(buf.emplace(4));
        REQUIRE(buf.emplace(5));
        REQUIRE(values(buf) == Ints{3, 4, 5});
    }
    require_no_leak_and_no_double_destroy();
}

TEST_CASE("push_overwrite destroys the evicted element once") {
    Counted::reset();
    {
        ring::buffer<Counted, 2> buf;
        REQUIRE(buf.emplace(1));
        REQUIRE(buf.emplace(2));
        {
            const auto evicted = buf.push_overwrite(Counted{3});
            REQUIRE(evicted.has_value());
        }
        REQUIRE(values(buf) == Ints{2, 3});
    }
    require_no_leak_and_no_double_destroy();
}

TEST_CASE("clear destroys every element and the buffer is reusable") {
    Counted::reset();
    {
        ring::buffer<Counted, 3> buf;
        REQUIRE(buf.emplace(1));
        REQUIRE(buf.emplace(2));
        buf.pop();
        REQUIRE(buf.emplace(3));
        REQUIRE(buf.emplace(4));
        buf.clear();
        REQUIRE(Counted::live_objects.empty());
        REQUIRE(buf.emplace(5));
        REQUIRE(values(buf) == Ints{5});
    }
    require_no_leak_and_no_double_destroy();
}

TEST_CASE("copying a buffer copies each element and destroys each copy once") {
    Counted::reset();
    {
        ring::buffer<Counted, 3> source;
        REQUIRE(source.emplace(1));
        REQUIRE(source.emplace(2));
        REQUIRE(source.emplace(3));
        source.pop();
        REQUIRE(source.emplace(4));

        ring::buffer<Counted, 3> copy{source};
        ring::buffer<Counted, 3> assigned;
        REQUIRE(assigned.emplace(9));
        assigned = copy;
        REQUIRE(values(copy) == Ints{2, 3, 4});
        REQUIRE(values(assigned) == Ints{2, 3, 4});
        REQUIRE(Counted::live_objects.size() == 9);
    }
    require_no_leak_and_no_double_destroy();
}

TEST_CASE("moving a buffer moves each element and destroys each one once") {
    Counted::reset();
    {
        ring::buffer<Counted, 3> source;
        REQUIRE(source.emplace(1));
        REQUIRE(source.emplace(2));

        ring::buffer<Counted, 3> moved{std::move(source)};
        REQUIRE(values(moved) == Ints{1, 2});
        // The source keeps its moved-from elements, so both buffers hold live objects.
        REQUIRE(Counted::live_objects.size() == 4);

        ring::buffer<Counted, 3> assigned;
        REQUIRE(assigned.emplace(9));
        assigned = std::move(moved);
        REQUIRE(values(assigned) == Ints{1, 2});
    }
    require_no_leak_and_no_double_destroy();
}

TEST_CASE("a throwing push leaves the buffer as it was") {
    Throwing::reset();
    {
        ring::buffer<Throwing, 3> buf;
        REQUIRE(buf.emplace(1));
        REQUIRE(buf.emplace(2));
        const Throwing extra{3};

        Throwing::arm(1);
        REQUIRE_THROWS_AS(buf.push(extra), std::runtime_error);
        REQUIRE(values(buf) == Ints{1, 2});

        Throwing::arm(1);
        REQUIRE_THROWS_AS(buf.emplace(4), std::runtime_error);
        REQUIRE(values(buf) == Ints{1, 2});
        REQUIRE(Throwing::live == 3);
    }
    REQUIRE(Throwing::live == 0);
}

TEST_CASE("move-only elements are pushed, popped, overwritten and moved with the buffer") {
    ring::buffer<std::unique_ptr<int>, 2> buf;
    REQUIRE(buf.push(std::make_unique<int>(1)));
    REQUIRE(buf.push(std::make_unique<int>(2)));
    buf.pop();
    REQUIRE(buf.push(std::make_unique<int>(3)));

    const auto evicted = buf.push_overwrite(std::make_unique<int>(4));
    const bool evicted_two = evicted.has_value() && **evicted == 2;
    REQUIRE(evicted_two);

    const ring::buffer<std::unique_ptr<int>, 2> moved{std::move(buf)};
    REQUIRE(*moved.front() == 3);
    REQUIRE(*moved.back() == 4);
}

TEST_CASE("elements without a default constructor are held") {
    ring::buffer<NoDefault, 2> buf;
    REQUIRE(buf.emplace(1));
    REQUIRE(buf.emplace(2));
    buf.pop();
    REQUIRE(buf.emplace(3));
    REQUIRE(buf.front().number == 2);
    REQUIRE(buf.back().number == 3);
}

TEST_CASE("a copy that throws partway leaves nothing behind") {
    Throwing::reset();
    {
        ring::buffer<Throwing, 3> source;
        REQUIRE(source.emplace(1));
        REQUIRE(source.emplace(2));

        Throwing::arm(2);
        const auto copy_it = [&source] { return ring::buffer<Throwing, 3>{source}.size(); };
        REQUIRE_THROWS_AS(copy_it(), std::runtime_error);
        REQUIRE(Throwing::live == 2);
        REQUIRE(values(source) == Ints{1, 2});
    }
    REQUIRE(Throwing::live == 0);
}

TEST_CASE("assigning a buffer to itself changes nothing") {
    ring::buffer<int, 3> buf;
    REQUIRE(buf.push(1));
    REQUIRE(buf.push(2));
    auto &alias = buf;
    buf = alias;
    REQUIRE(values(buf) == Ints{1, 2});
}

namespace {

using FullBuffer = ring::buffer<Throwing, 3>;

void fill_123(FullBuffer &buf) {
    REQUIRE(buf.emplace(1));
    REQUIRE(buf.emplace(2));
    REQUIRE(buf.emplace(3));
}

// After a failed assignment: the target is empty and usable, and the source still holds
// its elements.
void require_failed_assignment_left_target_empty(FullBuffer &target, const FullBuffer &source) {
    REQUIRE(target.empty());
    REQUIRE(values(source) == Ints{1, 2, 3});
    REQUIRE(Throwing::live == static_cast<int>(source.size()));
    REQUIRE(target.push(Throwing{9}));
    REQUIRE(values(target) == Ints{9});
}

} // namespace

TEST_CASE("push_overwrite that throws while building the replacement leaves the buffer as it was") {
    Throwing::reset();
    {
        FullBuffer buf;
        fill_123(buf);
        const Throwing extra{4};
        const int before = Throwing::live;

        Throwing::arm(1);
        REQUIRE_THROWS_AS(buf.push_overwrite(extra), std::runtime_error);
        REQUIRE(values(buf) == Ints{1, 2, 3});
        REQUIRE(buf.full());
        REQUIRE(Throwing::live == before);
    }
    REQUIRE(Throwing::live == 0);
}

TEST_CASE("push_overwrite that throws moving the evicted element out leaves the buffer as it was") {
    Throwing::reset();
    {
        FullBuffer buf;
        fill_123(buf);
        const Throwing extra{4};
        const int before = Throwing::live;

        Throwing::arm(2);
        REQUIRE_THROWS_AS(buf.push_overwrite(extra), std::runtime_error);
        REQUIRE(values(buf) == Ints{1, 2, 3});
        REQUIRE(buf.full());
        REQUIRE(Throwing::live == before);
    }
    REQUIRE(Throwing::live == 0);
}

TEST_CASE("push_overwrite that throws moving the replacement in loses the evicted element") {
    Throwing::reset();
    {
        FullBuffer buf;
        fill_123(buf);
        {
            const Throwing extra{4};
            Throwing::arm(3);
            REQUIRE_THROWS_AS(buf.push_overwrite(extra), std::runtime_error);
        }
        REQUIRE(buf.size() == 2);
        REQUIRE(values(buf) == Ints{2, 3});
        REQUIRE(Throwing::live == static_cast<int>(buf.size()));

        REQUIRE(buf.push(Throwing{5}));
        REQUIRE(values(buf) == Ints{2, 3, 5});
    }
    REQUIRE(Throwing::live == 0);
}

TEST_CASE("a copy assignment that throws leaves the target empty and usable") {
    Throwing::reset();
    {
        FullBuffer source;
        fill_123(source);
        FullBuffer target;
        REQUIRE(target.emplace(7));
        REQUIRE(target.emplace(8));

        Throwing::arm(2);
        REQUIRE_THROWS_AS(target = source, std::runtime_error);
        // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
        require_failed_assignment_left_target_empty(target, source);
    }
    REQUIRE(Throwing::live == 0);
}

TEST_CASE("a move assignment that throws leaves the target empty and usable") {
    Throwing::reset();
    {
        FullBuffer source;
        fill_123(source);
        FullBuffer target;
        REQUIRE(target.emplace(7));
        REQUIRE(target.emplace(8));

        Throwing::arm(2);
        REQUIRE_THROWS_AS(target = std::move(source), std::runtime_error);
        // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
        require_failed_assignment_left_target_empty(target, source);
    }
    REQUIRE(Throwing::live == 0);
}
