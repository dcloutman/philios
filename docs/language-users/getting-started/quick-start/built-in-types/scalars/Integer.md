# `Integer` Data Type

`Integer` stores a signed 64-bit whole number. Write integer literals in decimal form without leading zeroes, except for `0`.

```philios
function main (): Integer:
    let count: Integer = 42
    let next: Integer = count + 1
    return next
```

The `+`, `-`, and `*` operators wrap their results to the signed 64-bit range. With `Integer` operands, `**` wraps its result when the exponent is nonnegative. A negative `Integer` exponent produces a `Float`. Division with `/` always produces a `Float`. Use `%` to find the remainder of two `Integer` values.

Use `intdiv()` when you need floor division that returns an `Integer`. Use `round()`, `round_banker()`, `floor()`, or `ceil()` to convert a `Float` result to an `Integer`.

For the full rules, see the [Integer reference](../../../../reference/types/Integer.md).

