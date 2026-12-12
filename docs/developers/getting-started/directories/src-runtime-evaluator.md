# `src/runtime/evaluator/`

The `src/runtime/evaluator/` directory contains the code that runs a program by walking its abstract syntax tree. The `Module` class runs the lexer, parser, and validator on a source file. The `runMain` function then calls the program's `main` function and turns its result into an exit status. The evaluator passes an execution context explicitly to every step instead of using global state. That context holds the recursion limits and the destination for `echo` output.

## Related Pages
- Parent directory: [`src/runtime/`](src-runtime.md)
- [Directory Structure](../directory-structure.md)
