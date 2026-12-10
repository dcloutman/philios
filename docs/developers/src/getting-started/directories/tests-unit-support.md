# `tests/unit/support/`

The `tests/unit/support/` directory contains helpers that several unit test files share. A capturing output writer records `echo` output so that tests can check the exact bytes written. Other helpers build AST nodes, run the lexer and parser on in-memory source, capture standard error, and safely unwrap a `std::optional` value. Shipped code never includes these helpers.

## Related Pages
- Parent directory: [`tests/unit/`](tests-unit.md)
- [Unit Tests](../../cpp-guidelines/unit-tests.md)
- [Directory Structure](../directory-structure.md)
