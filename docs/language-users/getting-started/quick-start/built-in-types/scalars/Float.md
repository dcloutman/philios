# `Float` Data Type

`Float` stores a finite 64-bit floating-point number. Write values in decimal form with a decimal point and at least one digit on each side, as in `3.14` or `0.5`.

```philios
function main (): Integer:
    let half: Float = 1 / 2
    let total: Float = 1 + 0.5
    let rounded: Integer = round(2.5)
    return rounded
```

An `Integer` and a `Float` can be used together in arithmetic. The result is a `Float`.

The `/` operator always returns a `Float`. The `+`, `-`, `*`, and `**` operators return a `Float` when either operand is a `Float`. Use `%` with `Integer` values to find a remainder. A `Float` result is always finite.

`round()` rounds to the nearest `Integer`, with ties away from zero. `round_banker()` also returns an `Integer`, but ties round to the nearest even value. `round_float()` and `round_float_banker()` return a `Float` rounded to the requested decimal precision. `floor()` and `ceil()` return `Integer` values.

For the full rules, see the [Float reference](../../../../reference/types/Float.md).

