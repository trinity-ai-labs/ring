#pragma once

#include <array>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <memory>
#include <new>
#include <optional>
#include <type_traits>
#include <utility>

namespace ring {

/// A fixed-capacity FIFO ring buffer of `N` elements of type `T`.
///
/// Storage is a single inline block of `N * sizeof(T)` bytes: nothing is allocated, and `T` needs
/// no default constructor. An element is constructed in place when it is pushed and destroyed
/// exactly once when it is popped, overwritten, cleared or when the buffer is destroyed.
///
/// Exception safety:
/// - `push`, `emplace` and `push_overwrite` onto a buffer that is not full give the strong
///   guarantee: if constructing the element throws, the buffer is unchanged.
/// - `push_overwrite` onto a full buffer gives the basic guarantee: the oldest element has already
///   been handed out when its replacement is moved into place, so if that move throws, the
///   buffer holds one element fewer and the evicted element is lost. A throw while building the
///   replacement from the argument leaves the buffer unchanged.
/// - A copy or move construction that throws leaves nothing behind. Assignment clears the target
///   first, so a throw leaves it empty.
///
/// Iterators are forward iterators, oldest element first. `push`, `emplace`, `push_overwrite`,
/// `pop`, `clear` and assignment invalidate every iterator, as the first element or the end moves.
/// References to elements other than the one removed stay valid until the buffer changes.
///
/// A moved-from buffer keeps its elements in their moved-from state; clear it before reuse if that
/// matters. The buffer is not thread-safe and is not usable in constant expressions, apart from
/// `capacity()`.
template <class T, std::size_t N> class buffer {
    static_assert(N > 0, "ring::buffer needs a capacity of at least one");
    static_assert(std::is_nothrow_destructible_v<T>, "ring::buffer needs a nothrow destructor");

    template <bool Const> class basic_iterator;

  public:
    using value_type = T;
    using size_type = std::size_t;
    using iterator = basic_iterator<false>;
    using const_iterator = basic_iterator<true>;

    buffer() = default;

    buffer(const buffer &other)
        requires std::copy_constructible<T>
    {
        append_copies(other);
    }

    buffer(buffer &&other) noexcept(std::is_nothrow_move_constructible_v<T>)
        requires std::move_constructible<T>
    {
        append_moves(other);
    }

    buffer &operator=(const buffer &other)
        requires std::copy_constructible<T>
    {
        if (this != &other) {
            clear();
            append_copies(other);
        }
        return *this;
    }

    // NOLINTNEXTLINE(bugprone-exception-escape): noexcept only when T's move constructor is.
    buffer &operator=(buffer &&other) noexcept(std::is_nothrow_move_constructible_v<T>)
        requires std::move_constructible<T>
    {
        if (this != &other) {
            clear();
            append_moves(other);
        }
        return *this;
    }

    ~buffer() { clear(); }

    static constexpr std::size_t capacity() noexcept { return N; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] bool full() const noexcept { return size_ == N; }

    /// Appends a copy of `value`. Returns false, changing nothing, when the buffer is full.
    [[nodiscard]] bool push(const T &value) { return emplace(value); }

    /// Appends `value` by moving it. Returns false, changing nothing, when the buffer is full.
    [[nodiscard]] bool push(T &&value) { return emplace(std::move(value)); }

    /// Constructs an element in place at the back. Returns false, changing nothing, when full.
    template <class... Args>
    [[nodiscard]] bool emplace(Args &&...args)
        requires std::constructible_from<T, Args...>
    {
        if (full()) {
            return false;
        }
        construct_back(std::forward<Args>(args)...);
        return true;
    }

    /// Appends a copy of `value`; when full, the oldest element is evicted and returned.
    std::optional<T> push_overwrite(const T &value) { return overwrite(value); }

    /// Appends `value` by moving it; when full, the oldest element is evicted and returned.
    std::optional<T> push_overwrite(T &&value) { return overwrite(std::move(value)); }

    /// Removes the oldest element. The buffer must not be empty.
    void pop() noexcept {
        assert(size_ > 0);
        std::destroy_at(slot(0));
        head_ = (head_ + 1) % N;
        --size_;
    }

    /// Destroys every element.
    void clear() noexcept {
        while (size_ > 0) {
            pop();
        }
        head_ = 0;
    }

    /// The oldest element. The buffer must not be empty.
    [[nodiscard]] T &front() noexcept {
        assert(!empty());
        return *slot(0);
    }
    [[nodiscard]] const T &front() const noexcept {
        assert(!empty());
        return *slot(0);
    }

    /// The newest element. The buffer must not be empty.
    [[nodiscard]] T &back() noexcept {
        assert(!empty());
        return *slot(size_ - 1);
    }
    [[nodiscard]] const T &back() const noexcept {
        assert(!empty());
        return *slot(size_ - 1);
    }

    [[nodiscard]] iterator begin() noexcept { return iterator{this, 0}; }
    [[nodiscard]] iterator end() noexcept { return iterator{this, size_}; }
    [[nodiscard]] const_iterator begin() const noexcept { return const_iterator{this, 0}; }
    [[nodiscard]] const_iterator end() const noexcept { return const_iterator{this, size_}; }
    [[nodiscard]] const_iterator cbegin() const noexcept { return begin(); }
    [[nodiscard]] const_iterator cend() const noexcept { return end(); }

  private:
    // Address of the slot holding the logical element `logical` (0 is the oldest). The slot may be
    // empty, so no object is assumed to live there.
    [[nodiscard]] std::byte *raw_slot(std::size_t logical) noexcept {
        return storage_.data() + ((head_ + logical) % N) * sizeof(T);
    }
    [[nodiscard]] const std::byte *raw_slot(std::size_t logical) const noexcept {
        return storage_.data() + ((head_ + logical) % N) * sizeof(T);
    }

    // The live element at `logical`, which must be below size_.
    [[nodiscard]] T *slot(std::size_t logical) noexcept {
        return std::launder(reinterpret_cast<T *>(raw_slot(logical)));
    }
    [[nodiscard]] const T *slot(std::size_t logical) const noexcept {
        return std::launder(reinterpret_cast<const T *>(raw_slot(logical)));
    }

    // Constructs at the back, counting the element only once it exists, so a throw changes nothing.
    template <class... Args> void construct_back(Args &&...args) {
        std::construct_at(reinterpret_cast<T *>(raw_slot(size_)), std::forward<Args>(args)...);
        ++size_;
    }

    template <class U> std::optional<T> overwrite(U &&value) {
        if (!full()) {
            construct_back(std::forward<U>(value));
            return std::nullopt;
        }
        // Build the replacement first: `value` may refer to an element of this buffer, which the
        // eviction below would otherwise move from and destroy before it is read.
        T replacement(std::forward<U>(value));
        std::optional<T> evicted{std::move(front())};
        pop();
        construct_back(std::move(replacement));
        return evicted;
    }

    void append_copies(const buffer &other) {
        try {
            for (std::size_t i = 0; i < other.size_; ++i) {
                construct_back(*other.slot(i));
            }
        } catch (...) {
            clear();
            throw;
        }
    }

    void append_moves(buffer &other) noexcept(std::is_nothrow_move_constructible_v<T>) {
        try {
            for (std::size_t i = 0; i < other.size_; ++i) {
                construct_back(std::move(*other.slot(i)));
            }
        } catch (...) {
            clear();
            throw;
        }
    }

    template <bool Const> class basic_iterator {
        using buffer_pointer = std::conditional_t<Const, const buffer *, buffer *>;

      public:
        using iterator_category = std::forward_iterator_tag;
        using iterator_concept = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<Const, const T *, T *>;
        using reference = std::conditional_t<Const, const T &, T &>;

        basic_iterator() = default;

        // An iterator converts to a const_iterator, never the other way.
        template <bool OtherConst>
            requires(Const && !OtherConst)
        basic_iterator(const basic_iterator<OtherConst> &other) noexcept
            : buffer_(other.buffer_), index_(other.index_) {}

        [[nodiscard]] reference operator*() const noexcept { return *buffer_->slot(index_); }
        [[nodiscard]] pointer operator->() const noexcept { return buffer_->slot(index_); }

        basic_iterator &operator++() noexcept {
            ++index_;
            return *this;
        }
        basic_iterator operator++(int) noexcept {
            basic_iterator previous = *this;
            ++index_;
            return previous;
        }

        friend bool operator==(const basic_iterator &lhs, const basic_iterator &rhs) noexcept {
            return lhs.buffer_ == rhs.buffer_ && lhs.index_ == rhs.index_;
        }

      private:
        friend class buffer;
        template <bool> friend class basic_iterator;

        basic_iterator(buffer_pointer owner, std::size_t index) noexcept
            : buffer_(owner), index_(index) {}

        buffer_pointer buffer_ = nullptr;
        std::size_t index_ = 0;
    };

    alignas(T) std::array<std::byte, N * sizeof(T)> storage_;
    std::size_t head_ = 0;
    std::size_t size_ = 0;
};

} // namespace ring
