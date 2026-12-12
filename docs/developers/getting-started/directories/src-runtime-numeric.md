# `src/runtime/numeric/`

The `src/runtime/numeric/` directory contains the arithmetic and rounding code that plan 0004 added. Its functions are `noexcept` and work only on plain C++ values such as `std::int64_t` and `double`. Each function returns either a result or an error code, such as the code for division by zero. The evaluator converts an error code into a Philios runtime error at the matching source location. The code avoids C++ undefined behavior, such as signed integer overflow, by doing wrapping `Integer` arithmetic on unsigned values.

## Related Pages
- Parent directory: [`src/runtime/`](src-runtime.md)
- [Directory Structure](../directory-structure.md)
