# `tests/unit/frontend/`

The `tests/unit/frontend/` directory contains unit tests for `src/frontend/`. Its `ast/`, `lexer/`, and `parser/` subdirectories mirror the source directories that they test. Lexer tests check the tokens produced from short source strings, including `Float` literals and arithmetic operators. Parser tests check the shape of the resulting tree, operator precedence, and the nesting limits.

## Related Pages
- Parent directory: [`tests/unit/`](tests-unit.md)
- Code under test: [`src/frontend/`](src-frontend.md)
- [Directory Structure](../directory-structure.md)
