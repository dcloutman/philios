# `tests/unit/cli/`

The `tests/unit/cli/` directory contains unit tests for `src/cli/`. They test the top-level error handler, the safe loading of `main.phil`, and the rejection of a terminal device named `main.phil`. Some tests capture standard error to check the exact text of a report. These tests may use POSIX calls that the shipped code is not allowed to use.

## Related Pages
- Parent directory: [`tests/unit/`](tests-unit.md)
- Code under test: [`src/cli/`](src-cli.md)
- [Directory Structure](../directory-structure.md)
