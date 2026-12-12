# `tests/unit/runtime/`

The `tests/unit/runtime/` directory contains unit tests for `src/runtime/`. Its subdirectories cover environments, the evaluator, the numeric code, and the object model. Evaluator tests run small programs and capture their `echo` output in memory. Numeric tests call the arithmetic and rounding functions directly with boundary values, such as the largest and smallest `Integer`.

## Related Pages
- Parent directory: [`tests/unit/`](tests-unit.md)
- Code under test: [`src/runtime/`](src-runtime.md)
- [Directory Structure](../directory-structure.md)
