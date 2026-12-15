# Build and tooling

- `CMakeLists.txt` reads the version from `trinity.json` and defines the INTERFACE library `ring` with alias `ring::ring`, exposing `include/` and requiring C++20. A missing `version` field only warns.
- When ring is the top-level project, it includes [`cmake/RingTools.cmake`](../../../../cmake/RingTools.cmake), fetches Catch2 v3.16.1 with `FetchContent`, and adds `tests/` (and `example/` if present).
- `RingTools.cmake` finds `clang-format` and `clang-tidy`. `-DRING_LLVM_ROOT=<prefix>` is searched first; otherwise Homebrew LLVM directories and `PATH`. Configure fails with an error when a tool is missing.
- `format-check` runs `clang-format --dry-run --Werror` over `include/`, `tests/` and `example/`.
- `ring_enable_tidy(target)` turns on clang-tidy for one target; the checks live in [`.clang-tidy`](../../../../.clang-tidy) with warnings as errors.
- `ring::buffer<T, N>` in [`include/ring/buffer.hpp`](../../../../include/ring/buffer.hpp) currently exposes `capacity()`; `N` must be greater than zero.
