# `tests/`

The `tests/` directory contains every automated test for the interpreter. Unit tests in `unit/` exercise individual C++ components through the Catch2 test framework. Command-line tests in `cli/` run the compiled `philios` program on real source files and check its output and exit status. Build checks in `build/` confirm that the build itself follows project rules. CTest runs all three kinds of test together.

## Related Pages
- Subdirectory: [`tests/build/`](tests-build.md)
- Subdirectory: [`tests/cli/`](tests-cli.md)
- Subdirectory: [`tests/unit/`](tests-unit.md)
- [Unit Tests](../../cpp-guidelines/unit-tests.md)
- [Command-Line Tests](../../cpp-guidelines/functional-tests.md)
- [Directory Structure](../directory-structure.md)
