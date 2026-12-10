# `src/frontend/parser/`

The `src/frontend/parser/` directory contains the parser, which turns the lexer's tokens into an abstract syntax tree. It is a recursive-descent parser, meaning that each grammar rule is handled by its own function. Operator precedence rules decide how an expression such as `1 + 2 * 3` is grouped. The parser reads long operator chains with loops instead of recursion. It also enforces a nesting limit of 256 levels, which protects the interpreter from deeply nested input.

## Related Pages
- Parent directory: [`src/frontend/`](src-frontend.md)
- [Directory Structure](../directory-structure.md)
