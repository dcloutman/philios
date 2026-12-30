# Language Reference: `null` and Nullable Types

`null` is the only value of type `null`. It is declared as `null`.

- A parameter or return type with `?` accepts `null` plus the base type.
- `?null` is invalid syntax.
- `NullObject` is reserved and cannot be used as a declared type, but it is valid as a cast target: `(NullObject) expr` evaluates to `null`. See [Explicit Casts](casts.md).

## Nullable Types
Regularly typed constants and instances must be initialized when they are declared. However, in some cases it is advantageous to allow a declared variable or constant hold a `null` value at their time of declaration. Sometimes a variable may also need to hold a null value to indicate program state, even if it generally can hold another type. This is done through nullable types. Any type can be made nullable by prefacing the type name with a question mark (`?`).

Example:
```philios
function main (): Integer:
    let str1: String = "First"
    let str2: ?String
    echo(typeof(str1))
    echo(typeof(str2))
    return 0
```

This program writes `Stringnull` and exits with status 0.
