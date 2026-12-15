#include <ring/buffer.hpp>

#include <cstdio>
#include <memory>
#include <optional>

int main() {
    // A buffer of three ints: push refuses when full, push_overwrite evicts the oldest.
    ring::buffer<int, 3> numbers;
    for (int i = 1; i <= 3; ++i) {
        if (!numbers.push(i)) {
            return 1;
        }
    }
    if (numbers.push(4)) {
        return 2;
    }
    const std::optional<int> evicted = numbers.push_overwrite(4);
    if (!evicted || *evicted != 1) {
        return 3;
    }
    int expected = 2;
    for (const int value : numbers) { // oldest to newest: 2, 3, 4
        std::printf("%d\n", value);
        if (value != expected++) {
            return 4;
        }
    }

    // Move-only elements work too.
    ring::buffer<std::unique_ptr<int>, 2> owners;
    if (!owners.push(std::make_unique<int>(10)) || !owners.emplace(new int(20))) {
        return 5;
    }
    if (*owners.front() != 10 || *owners.back() != 20) {
        return 6;
    }
    owners.pop();
    return owners.size() == 1 ? 0 : 7;
}
