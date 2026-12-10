# `tests/unit/analysis/`

The `tests/unit/analysis/` directory contains unit tests for `src/analysis/`. Its `semantic_analyzer/` subdirectory tests the validator. These tests parse small programs in memory and check that the validator accepts valid code and rejects invalid code with the expected error and location. Plan 0004 added tests for the static types of the arithmetic operators and the numeric functions.

## Related Pages
- Parent directory: [`tests/unit/`](tests-unit.md)
- Code under test: [`src/analysis/`](src-analysis.md)
- [Directory Structure](../directory-structure.md)
