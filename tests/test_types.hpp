#pragma once

#include <array>
#include <cstddef>
#include <cstdlib>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace ring_test {

// Tracks every live object by address, so a leak shows as a leftover entry and a destruction of an
// object that is not live (a double destroy) is counted instead of being lost.
// Fixed-size, non-allocating registry of live addresses; safe to use from noexcept paths.
class CountedRegistry {
  public:
    void insert(const void *object) noexcept {
        if (count_ == slots_.size()) {
            std::abort();
        }
        slots_[count_++] = object;
    }
    bool erase(const void *object) noexcept {
        for (std::size_t index = 0; index < count_; ++index) {
            if (slots_[index] == object) {
                slots_[index] = slots_[--count_];
                return true;
            }
        }
        return false;
    }
    [[nodiscard]] bool empty() const noexcept { return count_ == 0; }
    [[nodiscard]] std::size_t size() const noexcept { return count_; }
    void clear() noexcept { count_ = 0; }

  private:
    std::array<const void *, 64> slots_{};
    std::size_t count_ = 0;
};

class Counted {
  public:
    static inline CountedRegistry live_objects;
    static inline int double_destroys = 0;

    static void reset() {
        live_objects.clear();
        double_destroys = 0;
    }

    explicit Counted(int value) : value_(value) { live_objects.insert(this); }
    Counted(const Counted &other) : value_(other.value_) { live_objects.insert(this); }
    Counted(Counted &&other) noexcept : value_(other.value_) { live_objects.insert(this); }
    Counted &operator=(const Counted &) = delete;
    Counted &operator=(Counted &&) = delete;
    ~Counted() {
        if (live_objects.erase(this) == 0) {
            ++double_destroys;
        }
    }

    [[nodiscard]] int value() const { return value_; }

  private:
    int value_;
};

// Throws from the Nth construction after `arm(N)`, whether by value, copy or move.
class Throwing {
  public:
    static inline int live = 0;
    static inline int countdown = 0;

    static void arm(int constructions) { countdown = constructions; }
    static void reset() {
        live = 0;
        countdown = 0;
    }

    explicit Throwing(int value) : value_(value) { arrive(); }
    Throwing(const Throwing &other) : value_(other.value_) { arrive(); }
    Throwing(Throwing &&other) noexcept(false) : value_(other.value_) { arrive(); }
    Throwing &operator=(const Throwing &) = delete;
    Throwing &operator=(Throwing &&) = delete;
    ~Throwing() { --live; }

    [[nodiscard]] int value() const { return value_; }

  private:
    static void arrive() {
        if (countdown > 0) {
            --countdown;
            if (countdown == 0) {
                throw std::runtime_error("Throwing: construction failed");
            }
        }
        ++live;
    }

    int value_;
};

// Has no default constructor.
struct NoDefault {
    explicit NoDefault(int number) : number(number) {}
    int number;
};

// The values held by `buf`, oldest first, for comparing contents in one assertion.
template <class Buffer> std::vector<int> values(const Buffer &buf) {
    std::vector<int> out;
    // Deliberately called on moved-from buffers in the failure-path tests.
    for (const auto &element : buf) { // NOLINT(clang-analyzer-cplusplus.Move)
        if constexpr (std::is_integral_v<std::remove_cvref_t<decltype(element)>>) {
            out.push_back(element);
        } else {
            out.push_back(element.value());
        }
    }
    return out;
}

} // namespace ring_test
