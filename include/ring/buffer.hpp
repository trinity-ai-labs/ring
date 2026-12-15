#pragma once

#include <cstddef>

namespace ring {

template <class T, std::size_t N> class buffer {
    static_assert(N > 0, "ring::buffer needs a capacity of at least one");

  public:
    static constexpr std::size_t capacity() noexcept { return N; }
};

} // namespace ring
