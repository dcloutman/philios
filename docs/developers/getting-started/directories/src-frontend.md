# `src/frontend/`

The `src/frontend/` directory turns the raw bytes of a source file into a structured program. The lexer first splits the text into tokens such as names, numbers, and operators. The parser then arranges those tokens into an abstract syntax tree, a structure in which each node represents one part of the program. The frontend never runs Philios code and does not depend on anything in `src/runtime/`.

## Related Pages
- Parent directory: [`src/`](src.md)
- Subdirectory: [`src/frontend/ast/`](src-frontend-ast.md)
- Subdirectory: [`src/frontend/lexer/`](src-frontend-lexer.md)
- Subdirectory: [`src/frontend/parser/`](src-frontend-parser.md)
- Unit tests: [`tests/unit/frontend/`](tests-unit-frontend.md)
- [Directory Structure](../directory-structure.md)
