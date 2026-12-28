# Language Reference: Types

Every value in Philios is an object. Philios has no primitive types.

## Declarable Types
These names may be used as parameter types, return types, `let` declarations, and `const` declarations.

| Declared type | Accepts runtime values of class |
|---|---|
| `Integer` | `Integer` |
| `String` | `String` |
| `Function` | `Function` |
| `Boolean` | `Boolean` |
| `Symbol` | `Symbol` |
| `Float` | `Float` |
| `Object` | `Integer`, `String`, `Function`, `Boolean`, `Symbol`, `Float` (every non-`null` value) |
| `null` | `NullObject` (`null`) only |
| `?Integer` | `Integer` or `null` |
| `?String` | `String` or `null` |
| `?Function` | `Function` or `null` |
| `?Boolean` | `Boolean` or `null` |
| `?Symbol` | `Symbol` or `null` |
| `?Float` | `Float` or `null` |
| `?Object` | `Integer`, `String`, `Function`, `Boolean`, `Symbol`, `Float`, or `null` |

Philios checks argument types at call time and return types when a function returns. Philios does not perform implicit conversions.

## Explicit Casts
Philios supports explicit casts with `(TypeName) expression`.

- Same-type casts are no-ops.
- Supported conversions are:
  - `(String) <Integer>`
  - `(String) <Float>`
  - `(Float) <Integer>`
  - `(NullObject) <any-value>` (result is `null`)
- `(Object)`, `(ImmutableObject)`, `(UnsignedInteger)`, and nullable cast types such as `(?Integer)` are syntax errors: `invalid cast type`.
- A cast that is syntactically valid but unsupported for the runtime value raises runtime `value cannot be cast to <T>`.

### Conversion Rules
A cast evaluates its operand once, completely, and then converts the value according to the operand's runtime class:

| Operand class and cast | Result |
|---|---|
| Same type (`(Integer)` on an `Integer`, `(Function)` on a `Function`, and so on) | The same object. Identity is kept, so `(Function) f == f` and `(Symbol) s == s` are `true`. |
| `(String)` on an `Integer` | A new `String` with the base-10 text of the value: a leading `-` for negative values only, no `+`, no leading zeros, and no separators. `(String) 0` is `"0"`, `(String) 42` is `"42"`, and `(String) -9223372036854775808` is `"-9223372036854775808"`. |
| `(String)` on a `Float` | A new `String` with the shortest decimal digits that read back as exactly the same value. The text never uses an exponent, always has a `.` with at least one digit on each side, and has a leading `-` for negative values only. It is always a valid `Float` literal. Examples: `1.0`, `-1.5`, `0.1`, `0.30000000000000004` (for `0.1 + 0.2`), and `1000000000000000000000.0` (for `1e21`). Extreme values give long text. |
| `(Float)` on an `Integer` | A new `Float` with the nearest representable value, ties to even. `(Float) 1` is `1.0`, `(Float) -3` is `-3.0`, `(Float) 0` is `0.0`, and `(Float) 9007199254740993` is `9007199254740992.0`. |
| `(NullObject)` on any value | `null`. This cast accepts any operand of any type, never fails because of the operand's class, and has the static type `null`. |
| Every other combination | The runtime error `value cannot be cast to <T>` at the operand's first byte, where `<T>` is the cast type. Examples: `(Integer) 1.5`, `(Integer) "1"`, `(Float) "1.0"`, `(String) true`, `(Boolean) 1`, `(String) null`, `(Integer) f` for a function `f`, and `(Float) s` for a symbol `s`. To convert a `Float` to an `Integer`, use `round()`, `floor()`, or `ceil()`. |

- The cast types are `Integer`, `Float`, `String`, `Boolean`, `Symbol`, `Function`, and `NullObject`.
- `(ImmutableObject)` and `(UnsignedInteger)` are rejected before the program runs with the syntax error `invalid cast type`, as are `(Object)` and nullable types such as `(?Integer)`.
- The validator doesn't reject a cast because of its type pair. `(Integer) "a"` passes validation and fails when it runs.
- A cast's static type is its cast type, so `let s: String = (String) n` needs no runtime check, and `let i: Integer = (String) n` is the declaration error `type mismatch`.
- A bare symbol name as a cast operand is the declaration error `symbol not allowed here`.
- Philios has no implicit conversions to or from `String`, `Boolean`, `Symbol`, `Function`, or `null`. An initializer, assignment, argument, return value, condition, concatenation operand, or `echo` argument is never converted; use a cast. The only numeric exception is mixed `Integer`/`Float` arithmetic, described in [Operators](operators.md). Comparisons compare exact values without converting.

## `Integer`
- `Integer` is a signed 64-bit whole number.
- Positive integer literals range from `0` to `9223372036854775807`.
- Negative integer literals range from `-9223372036854775808` to `-1`.
- `-0` is invalid.
- `Integer` arithmetic operators are documented in [Operators](operators.md).

## `String`
- A `String` holds text.
- A `String` is immutable.

## `Function`
- Every declared function is a `Function` value.
- `Function` means "any function"; it does not encode signature details.

## `Float`
- `Float` is a 64-bit IEEE-754 floating-point value.
- `Float` values are never NaN, Infinity, or negative zero.

## `Boolean`
- A `Boolean` value is either `true` or `false`.
- A `Boolean` is immutable.

## `Symbol`
- A `Symbol` value is created by a `symbol` declaration.
- Symbols compare by identity.

## `Object`
- `Object` accepts any non-`null` runtime value.
- In this version, no plain `Object` instance can be created directly.

## `null` and Nullable Types
- `null` is the only value of type `null`.
- A parameter or return type with `?` accepts `null` plus the base type.
- `?null` is invalid syntax.

`NullObject` is reserved and cannot be used as a declared type, but it is valid as a cast target: `(NullObject) expr` evaluates to `null`.

## Reserved, Non-declarable Type Names
`ImmutableObject`, `NullObject`, and `UnsignedInteger` are reserved words, but they are not valid declared types in this version.
