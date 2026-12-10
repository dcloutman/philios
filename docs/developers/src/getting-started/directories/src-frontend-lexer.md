# `src/frontend/lexer/`

The `src/frontend/lexer/` directory contains the lexer, which reads source bytes and produces a list of tokens. A token is the smallest meaningful unit of source text, such as a keyword, a name, a number, or an operator. The lexer also validates UTF-8, tracks indentation, and skips comments. Separate files convert the text of integer and floating-point literals into numbers and reject values that are out of range. Plan 0004 added `Float` literals, the arithmetic operator tokens, and the keywords for the numeric functions.

## Related Pages
- Parent directory: [`src/frontend/`](src-frontend.md)
- [Directory Structure](../directory-structure.md)
