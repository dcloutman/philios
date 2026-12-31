# Language Reference: Types

Every value in Philios is an object. Philios has no primitive types.

The declarable type names and the runtime values that each one accepts are listed in the [Built-In Types](../getting-started/quick-start/built-in-types/index.md) quick start page.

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
