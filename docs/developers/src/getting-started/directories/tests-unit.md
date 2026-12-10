# `tests/unit/`

The `tests/unit/` directory contains the Catch2 unit tests. Its layout mirrors `src/`. For example, the tests for `src/frontend/lexer/` live in `tests/unit/frontend/lexer/`. All unit tests build into a single `philios_tests` executable. A local `.clang-tidy` file turns off one check that Catch2's test registration would otherwise trigger.

## Related Pages
- Parent directory: [`tests/`](tests.md)
- Subdirectory: [`tests/unit/analysis/`](tests-unit-analysis.md)
- Subdirectory: [`tests/unit/cli/`](tests-unit-cli.md)
- Subdirectory: [`tests/unit/common/`](tests-unit-common.md)
- Subdirectory: [`tests/unit/frontend/`](tests-unit-frontend.md)
- Subdirectory: [`tests/unit/runtime/`](tests-unit-runtime.md)
- Subdirectory: [`tests/unit/sample-programs/`](tests-unit-sample-programs.md)
- Subdirectory: [`tests/unit/support/`](tests-unit-support.md)
- [Unit Tests](../../cpp-guidelines/unit-tests.md)
- [Directory Structure](../directory-structure.md)
