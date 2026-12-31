# Built-In Types
**Philios** is a strongly typed language, which mean that you must declare the type of every variable or constant before you can use it. For instance, if one needs to declare a countable number in a program, one declares an `Integer` data type, but if one wants to declare data in a human-readable format one declares a variable as a `String`.

Example:
```philios
function main (): Integer:
    let myNumber: Integer = 42
    let myString: String = "The quick brown fox..."
    return 0
```

Philios has an extensible type system through class declarations, but these are generally constructed out of the built-in types. There are two kinds of built-in types, *scalars* which contain the most basic kinds of data, and *data structures* which group data together.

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

## Table of Contents
- [Scalars](scalars/index.md)
  - [Integer](scalars/Integer.md)
  - [Float](scalars/Float.md)
  - [String](scalars/String.md)
- [Data Structures](data-structures/index.md)
  - Array
  - List
  - Dictionary
  - Set
  - Tuple
