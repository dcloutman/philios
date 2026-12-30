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

## Built-In Types

- [`Integer`](types/Integer.md)
- [`Float`](types/Float.md)
- [`String`](types/String.md)
- [`Boolean`](types/Boolean.md)
- [`Symbol`](types/Symbol.md)
- [`Function`](types/Function.md)
- [`Object`](types/Object.md)
- [`null` and nullable types](types/null.md)
- [Explicit casts and conversion rules](types/casts.md)

## Reserved, Non-declarable Type Names
`ImmutableObject`, `NullObject`, and `UnsignedInteger` are reserved words, but they are not valid declared types in this version.
