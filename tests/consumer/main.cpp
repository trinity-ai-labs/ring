#include <ring/buffer.hpp>

int main() {
    ring::buffer<int, 3> buf;
    if (!buf.push(1) || !buf.push(2) || !buf.push(3)) {
        return 1;
    }
    if (buf.push(4)) {
        return 2;
    }
    buf.pop();
    if (buf.front() != 2 || buf.back() != 3 || buf.size() != 2) {
        return 3;
    }
    return 0;
}
