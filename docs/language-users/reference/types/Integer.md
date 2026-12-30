# Language Reference: `Integer` Type

`Integer` is a signed 64-bit whole number. It is declared as `Integer`.

## Literals
- Positive integer literals range from `0` to `9223372036854775807`.
- Negative integer literals range from `-9223372036854775808` to `-1`.
- `-0` is invalid.

## Operations
- `Integer` arithmetic operators are documented in [Operators](../operators.md).
- Division with `/` always produces a `Float`.
- `intdiv()` performs floor division on two `Integer` values and returns an `Integer`. See [Functions](../functions.md).
- `round()`, `round_banker()`, `floor()`, and `ceil()` convert a `Float` to an `Integer`. See [Functions](../functions.md).
- Mixed `Integer` and `Float` arithmetic is described in [Operators](../operators.md).

## Conversions
- `(String)` converts an `Integer` to its base-10 text.
- `(Float)` converts an `Integer` to the nearest `Float`.
- Other casts from `Integer` are runtime errors. See [Explicit Casts](casts.md).
