# `bin/`

The `bin/` directory is reserved as the destination for distributable `philios` binaries. The repository tracks only an empty `.gitkeep` file here. Git ignores every other file in the directory. The current CMake build does not write to this directory. Each build places the `philios` executable in its own build directory, such as `build/` or `build-release/`.

## Related Pages
- [Building `philios`](../compiling-philios.md)
- [Directory Structure](../directory-structure.md)
