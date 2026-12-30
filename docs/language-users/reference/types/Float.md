# Language Reference: `Float` Type

`Float` is a 64-bit IEEE-754 floating-point value. It is declared as `Float`.

- `Float` values are never NaN, Infinity, or negative zero.
- Write `Float` literals in decimal form with a decimal point and at least one digit on each side, such as `3.14` or `0.5`.

## Operations
- The `/` operator always returns a `Float`.
- The `+`, `-`, `*`, and `**` operators return a `Float` when either operand is a `Float`.
- Mixed `Integer` and `Float` arithmetic is described in [Operators](../operators.md).
- A `Float` result is always finite. An operation that would produce a non-finite result raises a runtime error.

## Rounding
- `round()` returns the nearest `Integer`, with ties away from zero.
- `round_banker()` returns the nearest `Integer`, with ties to the nearest even value.
- `round_float()` and `round_float_banker()` return a `Float` rounded to a decimal precision.
- `floor()` and `ceil()` return the `Integer` below or above the value.
- See [Functions](../functions.md) for the full rules and error conditions.

## Conversions
- `(String)` converts a `Float` to its shortest decimal text.
- `(Integer)` is not a valid conversion. Use `round()`, `floor()`, or `ceil()` instead. See [Explicit Casts](casts.md).
