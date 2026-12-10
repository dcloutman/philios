# `src/analysis/semantic_analyzer/`

The `src/analysis/semantic_analyzer/` directory contains the validator, which checks a whole program before it runs. It resolves every name, checks declared types, and rejects code that the language forbids, such as a call to `round()` in a module-level constant. It also computes the static type of each expression in order to reject an operator whose operand can never be a number. Plan 0004 added the rules for `Float` values, the arithmetic operators, and the numeric functions, including an internal type that means "either `Integer` or `Float`". The validator reports each problem as a declaration error at its exact source location.

## Related Pages
- Parent directory: [`src/analysis/`](src-analysis.md)
- Unit tests: [`tests/unit/analysis/`](tests-unit-analysis.md)
- [Directory Structure](../directory-structure.md)
