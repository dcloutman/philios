# `tests/build/`

The `tests/build/` directory contains CMake scripts that check the build configuration itself. They confirm that every file compiles as standard C++20 and that test code is never linked into the shipped binary. They also confirm that `clang-tidy` runs on every project file and that POSIX headers appear only where the project allows them. CTest runs these scripts as ordinary tests.

## Related Pages
- Parent directory: [`tests/`](tests.md)
- [Building `philios`](../compiling-philios.md)
- [Directory Structure](../directory-structure.md)
