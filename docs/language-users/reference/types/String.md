# Language Reference: `String` Type

A `String` holds text. It is declared as `String`.

- A `String` is immutable.
- Equality operators compare the contents of two `String` values.
- A `String` literal is written inside double quotes on one line.

## Escape Sequences

| Sequence | Meaning |
|---|---|
| `\\` | Backslash |
| `\"` | Double quote |
| `\n` | Line break |
| `\t` | Tab |

## Conversions
- `(String)` converts an `Integer` or a `Float` to its text. See [Explicit Casts](casts.md).
- `String` has no implicit conversions to or from other types.
