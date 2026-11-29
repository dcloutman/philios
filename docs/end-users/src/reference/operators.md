# Language Reference: Operators

Philios currently supports these operators: `!`, `==`, and `!=`.

## Logical NOT `!`
`!` is a prefix operator on `Boolean` values.

- `!true` is `false`.
- `!false` is `true`.
- If static checking cannot prove the operand is `Boolean`, runtime checks enforce it.
- `!!x` and `! !x` are syntax errors with the message `repeated ! is not allowed` at the second `!`.

## Equality `==`
`a == b` compares values by runtime class and equality rules.

- If runtime classes differ, the result is `false`.
- `Integer`, `String`, and `Boolean` compare by value.
- `null == null` is `true`.
- `Function`, `Symbol`, and other reference-like values compare by identity.
- Chains are left-associative: `a == b == c` means `((a == b) == c)`.

## Inequality `!=`
`a != b` is always the opposite of `a == b`.

- It has the same precedence as `==`.
- It may be mixed in the same chain: `a == b != c` parses as `((a == b) != c)`.

## Evaluation order
Operands are evaluated strictly left to right.

- The left operand is fully evaluated before the right operand.
- If the left operand fails, the right operand is not evaluated.
- Assignment follows the same ordering rule: check target, evaluate right-hand side, then store.

## Precedence in this version
From tighter to looser:

1. `!`
2. `==` and `!=`

Assignment (`=`) is not an expression operator in this version; it is a statement.
