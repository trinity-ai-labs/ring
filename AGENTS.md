<!-- TRINITY-MANAGED-START -->

## Documentation

`ring` is a repo of the ring project, and its root is a package (ring). Trinity generates this section from the project packages and rewrites it whenever they change, so write your own notes outside it.

Its documentation starts at [`.trinity/docs/index.md`](.trinity/docs/index.md), which links every page in these `.trinity/docs/` families:

- `rules/<topic>.md`: the rules every change in the package follows
- `tech-guide/<section>/<chapter>.md`: how the code works

<!-- TRINITY-MANAGED-END -->

## Building and testing

- Tests live under `tests/` as Catch2 v3 `*_test.cpp` files, added to the `ring_tests` target in `tests/CMakeLists.txt`.
- Checks: `cmake -S . -B build -G Ninja && cmake --build build && ctest --test-dir build --output-on-failure`, then `cmake --build build --target format-check`. clang-tidy runs during the build.
- The version's single source is the `version` field of `trinity.json`, read by CMake. Never add a second version literal.
- `-DRING_LLVM_ROOT=<llvm prefix>` locates clang-format and clang-tidy; it is searched before the Homebrew LLVM directories and `PATH`.
