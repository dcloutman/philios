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

Philios checks argument types at call time and return types when a function returns. Philios does not convert values.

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

## Reserved, Non-declarable Type Names
`ImmutableObject`, `NullObject`, and `UnsignedInteger` are reserved words, but they are not valid declared types in this version.
