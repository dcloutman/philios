# Language Reference: Operators

Philios currently supports these operators: `!`, `==`, `!=`, `<`, `<=`, `>`, `>=`, `.`, `+`, `-` (binary and unary), `*`, `/`, `%`, `**`, and the ternary form `if <cond> then <a> else <b>`.

## Logical NOT `!`
`!` is a prefix operator on `Boolean` values.

- `!true` is `false`.
- `!false` is `true`.
- If static checking cannot prove the operand is `Boolean`, runtime checks enforce it.
- `!!x` and `! !x` are syntax errors with the message `repeated ! is not allowed` at the second `!`.

## Equality `==`
`a == b` compares values by runtime class and equality rules.

- If runtime classes differ, the result is `false`.
- `Integer`, `Float`, `String`, and `Boolean` compare by value.
- `null == null` is `true`.
- `Function`, `Symbol`, and other reference-like values compare by identity.
- Chains are left-associative: `a == b == c` means `((a == b) == c)`.

## Inequality `!=`
`a != b` is always the opposite of `a == b`.

- It has the same precedence as `==`.
- It may be mixed in the same chain: `a == b != c` parses as `((a == b) != c)`.

## Comparisons `<`, `<=`, `>`, `>=`
These operators accept `Integer` and `Float` operands only.

- They compare exact mathematical values for mixed `Integer`/`Float` pairs.
- Chains are not allowed: `a < b < c` is a syntax error (`comparison operators cannot be chained`).
- A statically invalid operand is a declaration error: `operand of <op> must be Integer or Float`.
- A runtime-checked operand with the wrong class raises runtime `operand type does not match operator`.

## Concatenation `.`
`.` accepts two `String` operands and returns their concatenation.

- A statically invalid operand is a declaration error: `operand of . must be String`.
- A runtime-checked operand with the wrong class raises runtime `operand type does not match operator`.
- `.` is left-associative.

## Ternary expression
The ternary form is:

```text
if condition then valueA else valueB
```

- The condition must be `Boolean`.
- Only the selected branch is evaluated.
- An ungrouped ternary cannot be used as an operand of another operator.
- Branching ternaries are strongly discouraged!!!!!!

## Cast operator
Cast syntax is:

```text
(TypeName) expression
```

- Same-type casts are no-ops.
- Supported conversions are:
  - `(String) <Integer>`
  - `(String) <Float>`
  - `(Float) <Integer>`
  - `(NullObject) <any-value>` (result is `null`)
- `(Object)`, `(ImmutableObject)`, `(UnsignedInteger)`, and nullable cast types like `(?Integer)` are syntax errors: `invalid cast type`.
- A cast that is syntactically valid but unsupported for the runtime value raises `value cannot be cast to <T>`.
- A cast cannot be used directly as the exponent operand of `**`.

## Evaluation order
Operands are evaluated strictly left to right.

- The left operand is fully evaluated before the right operand.
- If the left operand fails, the right operand is not evaluated.
- Assignment follows the same ordering rule: check target, evaluate right-hand side, then store.
- For a ternary, the condition is evaluated first, then exactly one branch.

## Precedence in this version
From tighter to looser:

| Level | Operators | Associativity |
|---|---|---|
| 2 | `**` | Right: `2 ** 3 ** 2` is `2 ** (3 ** 2)` |
| 5 | cast `(T)`, `!`, unary `-` | Prefix, applied right to left |
| 6 | `*`, `/`, `%` | Left |
| 7 | `+`, binary `-`, `.` | Left |
| 8 | `<`, `<=`, `>`, `>=` | Non-associative (chaining is not allowed) |
| 9 | `==`, `!=` | Left |
| 12 | ternary `if ... then ... else ...` | Right |

The level numbers come from the language's long-term operator table; the levels in between are not implemented yet. A group `( expression )` binds tighter than every operator.

Assignment (`=`) is not an expression operator in this version; it is a statement.

## Grouping parentheses
`( expression )` is a grouping operand unless it starts a cast type. It is not a call argument list.

- Use grouping to override precedence and associativity.
- `(-2) ** 2` is valid and evaluates to `4`.
- `0 - (2 ** 2)` evaluates to `-4`.

A `(` directly after an identifier or pseudo-function keyword still starts call/pseudo-call arguments.

## Arithmetic operators
- `+`, `-`, `*`, `/`, and `**` accept `Integer` and `Float` operands.
- `%` accepts `Integer` operands only.
- Mixed `Integer`/`Float` arithmetic produces `Float` (except `%`, which rejects `Float`).

### Result classes

| Operator | `Integer`, `Integer` | `Integer` and `Float`, either order | `Float`, `Float` |
|---|---|---|---|
| `+`, `-`, `*` | `Integer` (wraps) | `Float` | `Float` |
| `/` | `Float` | `Float` | `Float` |
| `%` | `Integer` | error | error |
| `**` | `Integer` if the exponent is ≥ 0; `Float` if it is < 0 | `Float` | `Float` |

- In a mixed operation, the `Integer` operand is converted to the nearest `Float` first. Integers above 2^53 in magnitude may lose precision: `9007199254740993 + 0.0` is `9007199254740992.0`.
- `typeof(1 + 1)` is `"Integer"`, `typeof(1 / 1)` is `"Float"`, `typeof(2 ** 2)` is `"Integer"`, and `typeof(2 ** -1)` is `"Float"`.
- Arithmetic does not change equality: `1 + 0.0 == 1` and `1 / 1 == 1` are `false`; `1 / 1 == 1.0` is `true`.

### Operand checks
- An operand whose type can never be accepted, is nullable (`?Integer`, `?Float`, `?Object`), or is a bare symbol is a declaration error at the operand: `operand of <op> must be Integer or Float`, or `operand of % must be Integer`. Examples: `1 + "a"`, `1 + null`, `true * 2`, `1.5 % 2`, `5 % 2.0`.
- An operand that might be accepted (for example an `Object` parameter) is checked when it is evaluated. A wrong class is the runtime error `operand type does not match operator` at the operand.
- The left operand is evaluated and checked before the right operand is evaluated. A computation error is reported at the operator.

### `+`, `-`, and `*`
- On two `Integer` operands, the result wraps modulo 2^64 (two's complement): `9223372036854775807 + 1` is `-9223372036854775808`, `-9223372036854775808 - 1` is `9223372036854775807`, and `9223372036854775807 * 2` is `-2`.
- With a `Float` operand, the result is the IEEE-754 result, rounded to nearest. `0.5 + 0.25` is `0.75`; `1.5 * 2` is `3.0`; `0.1 + 0.2 == 0.3` is `false`.
- A `Float` result that would be infinite is the runtime error `result is not a finite number`.
- A `Float` zero result is always `0.0`, never negative zero: `0.0 * -1.0` is `0.0`.

### `/` division
- `/` always returns a `Float`, even for two `Integer` operands: `7 / 2` is `3.5`, `6 / 3` is `2.0`, and `-7 / 2` is `-3.5`.
- A zero divisor (`0` or `0.0`) is the runtime error `division by zero`. This is checked first, so `0 / 0`, `0.0 / 0.0`, and `1.0 / 0.0` are all this error.
- `-9223372036854775808 / -1` is `9223372036854775808.0`.
- A result that would be infinite is the runtime error `result is not a finite number`.

### `%` remainder
- `%` takes `Integer` operands only and returns an `Integer`.
- The result has the sign of the dividend (the left operand): `7 % 3` is `1`, `-7 % 3` is `-1`, `7 % -3` is `1`, and `-7 % -3` is `-1`.
- A zero divisor is the runtime error `division by zero`.
- `-9223372036854775808 % -1` is `0`.
- For floor division, use the `intdiv` pseudo-function. See [Functions](functions.md).

### `**` power
- Right-associative: `2 ** 3 ** 2` is `2 ** (3 ** 2)`.
- Negative literal tokens cannot be a `**` base: `-2 ** 2` is a syntax error. Write `(-2) ** 2`.
- `Integer ** Integer` with an exponent of `0` or more is an `Integer` that wraps modulo 2^64: `0 ** 0` is `1`, `2 ** 10` is `1024`, `2 ** 63` is `-9223372036854775808`, and `2 ** 64` is `0`.
- `Integer ** Integer` with a negative exponent is a `Float`: `2 ** -3` is `0.125`. A base of `0` with a negative exponent is the runtime error `division by zero`.
- With a `Float` operand, the result is a `Float`: `2.0 ** 3` is `8.0` and `4.0 ** 0.5` is `2.0`. A base of `0.0` with a negative exponent is the runtime error `division by zero`.
- A result that is not a real, finite number (for example a negative base with a fractional exponent, or overflow such as `10.0 ** 309`) is the runtime error `result is not a finite number`.
- A `Float` result of `**` may differ in its last bit between platforms.

## Unary minus
A `-` where an operand is expected is unary minus (level 5 with `!`).

- `-(2 ** 2)` is `-4`.
- In an exponent, unary minus applies to the exponent: `2 ** -x` is `2 ** (-x)`, and `2 ** - (1 + 1)` is `0.25`.
- `- -x` is valid unary minus applied twice.
- `- 4.0` and `-/*c*/1` are valid unary minus forms.
- Unary plus is not supported (`+x` is a syntax error).
- Unary minus on `Integer` wraps (`-INT64_MIN` is `INT64_MIN`).
- Unary minus on `Float` never produces negative zero.
- `- 9223372036854775808` is out of range (lexical error `integer literal out of range`). Write `-9223372036854775808` as one negative literal.
- The operand must be an `Integer` or a `Float`. Otherwise it is the declaration error `operand of unary - must be Integer or Float`, or, for an operand checked when it is evaluated, the runtime error `operand type does not match operator`.

A unary minus before an ungrouped `**` base is a syntax error:

`unary minus cannot be applied to the base of **; use parentheses, as in -(x ** 2) or (-x) ** 2`

Use `-(x ** 2)` or `(-x) ** 2`.

## Reserved `--`
Two adjacent `-` characters are one reserved token, not decrement.

- `--` is currently always a syntax error.
- `5--1` must be written `5 - -1`.
