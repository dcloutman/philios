# `src/frontend/ast/`

The `src/frontend/ast/` directory defines the abstract syntax tree, or AST, which is the in-memory form of a parsed program. Each kind of statement or expression has its own node class, such as the `FloatLiteral` and `NumericCall` nodes that plan 0004 added. Operators are values of an enumeration inside a node rather than separate node classes. Nodes own their children through `std::unique_ptr`. The tree is destroyed with a loop instead of recursion, which keeps a deeply nested program from overflowing the C++ stack.

## Related Pages
- Parent directory: [`src/frontend/`](src-frontend.md)
- [Directory Structure](../directory-structure.md)
