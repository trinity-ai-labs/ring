# Buffer behaviour

`ring::buffer<T, N>` (`include/ring/buffer.hpp`) is a FIFO with inline storage of `N * sizeof(T)` bytes. It allocates nothing, and `T` needs no default constructor. `N` must be at least one and `T` must have a nothrow destructor; both are `static_assert`s.

## Contracts

- `push` and `emplace` return `false` and change nothing when the buffer is full. Both are `[[nodiscard]]`.
- `push_overwrite` evicts the oldest element when full and returns it as `std::optional<T>`.
- `pop`, `front` and `back` require a non-empty buffer; `pop` asserts it.
- Each element is constructed in place on push and destroyed exactly once on pop, overwrite, clear or buffer destruction.

## Exception safety

- `push`, `emplace` and `push_overwrite` on a non-full buffer give the strong guarantee.
- `push_overwrite` on a full buffer gives the basic guarantee: if moving the replacement into place throws, the oldest element is already handed out and lost.
- A throwing copy or move construction leaves nothing behind. Assignment clears the target first, so a throw leaves it empty.

## Iterators

Forward iterators, oldest first. `push`, `emplace`, `push_overwrite`, `pop`, `clear` and assignment invalidate every iterator. A moved-from buffer keeps its elements in their moved-from state. The buffer is not thread-safe.
