# `src/common/`

The `src/common/` directory holds code that every interpreter stage shares. It currently contains the error types and the code that formats diagnostic messages. Every Philios language error records the line and column where it occurred. Separate error types cover failures to read input at startup and internal failures inside the interpreter. Keeping these types in one place lets the lexer, parser, validator, and runtime report errors in one consistent format.

## Related Pages
- Parent directory: [`src/`](src.md)
- Unit tests: [`tests/unit/common/`](tests-unit-common.md)
- [Directory Structure](../directory-structure.md)
