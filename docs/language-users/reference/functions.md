# Language Reference: Functions

A Philios program is currently a set of module-level function declarations, module-level `const` declarations, and module-level `symbol` declarations.

## Declaring a Function
A function declaration has this form:

```text
function name (parameter: Type, other: Type): ReturnType:
    statement
```

- Every function except `main` must declare a return type.
- Available declared types are `Integer`, `String`, `Function`, `Boolean`, `Symbol`, `Float`, `Object`, `null`, `?Integer`, `?String`, `?Function`, `?Boolean`, `?Symbol`, `?Float`, and `?Object`.

## Statements
A function body must contain at least one statement.

| Statement | Example | Meaning |
|---|---|---|
| `return` | `return value` | Ends the function and returns a value. |
| `pass` | `pass` | Does nothing. Use it for an empty body. |
| `if` / `elseif` / `else` | `if ok:` | Conditional execution with suite blocks. |
| `while` | `while count < 10:` | Repeats its suite while the condition is `true`. |
| `bound` | `bound:` | Runs its suite once in a new block scope. |
| `let` declaration | `let count: Integer = 1` | Declares a mutable local variable. |
| `const` declaration | `const label: ?String` | Declares a local constant. |
| `symbol` declaration | `symbol marker` | Declares a local symbol name. |
| Assignment | `count = 2` | Assigns to a parameter, `let`, or an unassigned nullable function-scope constant. |
| Call | `helper(1)` | Calls a function and discards its result. |
| Pseudo-call | `echo("x")` | Calls a built-in pseudo-function. |

## Return Rules (D29)
- `null` functions: `return`, `return null`, and falling off the end all return `null`.
- `?T` functions (`?Integer`, `?String`, `?Function`, `?Boolean`, `?Symbol`, `?Float`, `?Object`):
  - `return` is allowed and behaves exactly as `return null`.
  - `return null` is allowed.
  - Falling off the end is a runtime error (missing return).
- `Integer`, `String`, `Function`, `Boolean`, `Symbol`, `Float`, and `Object` functions:
  - must use `return <expr>`;
  - bare `return` is a declaration error;
  - falling off the end is a runtime error.
- A statement after `return` in the same block is a declaration error.
- `return` inside an `if`, `elseif`, `else`, `while`, or `bound` suite still returns from the enclosing function.

## The `main` Function
Every program must have exactly one `main` function.

- `main` takes no parameters.
- `main`'s return type is omitted or exactly `Integer`.
- A bare `return` in `main` is a declaration error.
- Falling off the end of `main` returns `0`.
- The `Integer` result maps to the process exit status modulo 256.

## Calling Functions
- Arguments are evaluated left to right.
- Argument count and types are checked at runtime.
- A call target that is not a `Function` is a runtime not-callable error.
- Parameters are assignable and checked against their declared types on assignment.

## Pseudo-functions
Philios currently provides nine pseudo-functions: `echo`, `typeof`, `round`, `round_banker`, `round_float`, `round_float_banker`, `floor`, `ceil`, and `intdiv`. A pseudo-function is a built-in part of the language, not a `Function` value.

- A pseudo-function can only be called.
- It cannot be referenced, passed, returned, or used as a type. For example, `return echo`, `apply(typeof, 1)`, and `typeof(echo)` are syntax errors at the bare word.
- `echo` and `typeof` are reserved words, so no function or parameter can use either name.
- `echo`, `typeof`, `round`, `round_banker`, `floor`, and `ceil` take exactly one argument. `echo()`, `echo("a", "b")`, `typeof()`, and `typeof(1, 2)` are syntax errors at the `echo` or `typeof` keyword.
- `round_float` and `round_float_banker` take one or two arguments.
- `intdiv` takes exactly two arguments.
- The argument is checked like any other expression before the program runs. An undefined name or any use of `main` is a declaration error, so `typeof(main)` is a declaration error at `main`.
- A pseudo-call may be a statement on its own line. Its result is then discarded, so `typeof(1)` alone on a line is valid.
- A pseudo-call does not count toward the call depth limit. Its argument list does count toward the nesting limit of 256, like a call's argument list. See [Errors and Limits](errors-and-limits.md).

### `echo(String str): null`
- The argument is evaluated exactly once.
- If the argument (including one wrapped in grouping parentheses) is an integer literal, such as `echo(42)` or `echo(-1)`, a float literal, such as `echo(1.5)` or `echo(-1.5)`, the `null` literal, or a Boolean literal (`echo(true)` or `echo(false)`), the program is rejected with a syntax error at the argument before it runs. A string literal is accepted.
- To print a numeric value, cast it first, for example `echo((String) n)`.
- Any other argument, such as a name or a call, is checked when it is evaluated. If its value is not a `String`, evaluation raises a runtime argument-type error at the argument, and nothing is written.
- On success, `echo` writes the string's bytes exactly to standard output, with no line break added, flushes, and returns `null`.
- If writing or flushing fails, for example because of a broken pipe, a full device, or a closed standard output, evaluation raises a runtime output-write error at the `echo` keyword. Its message contains `standard output`.

### `typeof(expr): String`
- `typeof` takes exactly one argument of any type, including `null`. It accepts integer and `null` literals.
- It returns one of the script-level names: `Integer`, `String`, `Function`, `Boolean`, `Symbol`, `Float`, or `null`.
- It reports the runtime type, not the declared type. For a parameter `x: Object` holding `1`, `typeof(x)` returns `"Integer"`.
- `typeof` has no runtime error of its own. At runtime it can raise only errors from evaluating its argument and the evaluation depth limit error.

This program writes `IntegerStringnull` and exits with status 0:

```philios
function main():
    echo(typeof(1))
    echo(typeof("a"))
    echo(typeof(null))
```


### Numeric pseudo-functions

| Pseudo-function | Return type | Arity |
|---|---|---|
| `round(x)` | `Integer` | 1 |
| `round_banker(x)` | `Integer` | 1 |
| `round_float(x[, precision])` | `Float` | 1 or 2 |
| `round_float_banker(x[, precision])` | `Float` | 1 or 2 |
| `floor(x)` | `Integer` | 1 |
| `ceil(x)` | `Integer` | 1 |
| `intdiv(dividend, divisor)` | `Integer` | 2 |

- These pseudo-functions are always called by keyword; the bare words are syntax errors.
- They are not allowed in module-level initializers.
- `intdiv` floors toward negative infinity.

### `round(Float value): Integer`
- Returns the nearest `Integer` to `value`. A value exactly halfway between two integers rounds away from zero.
- `round(2.5)` is `3`, `round(-2.5)` is `-3`, `round(2.4)` is `2`, and `round(-0.4)` is `0`.
- If the rounded result is outside the `Integer` range, evaluation raises a runtime `IntegerRange` error with the message `result out of Integer range`.

### `round_banker(Float value): Integer`
- Returns the nearest `Integer` to `value`. A value exactly halfway between two integers rounds to the even integer.
- `round_banker(2.5)` is `2`, `round_banker(3.5)` is `4`, and `round_banker(-2.5)` is `-2`.
- The range check is the same as for `round`.

### `round_float(Float value[, Integer precision]): Float`
- Rounds `value` to the nearest multiple of 10 to the power of negative `precision`, and returns a `Float`. The default `precision` is `0`.
- Rounding uses the shortest decimal form of `value`, so a value that looks like a tie in decimal is treated as a tie. A tie rounds away from zero.
- `round_float(3.6)` is `4.0`, `round_float(3.14159, 2)` is `3.14`, `round_float(1234.5, -2)` is `1200.0`, and `round_float(2.675, 2)` is `2.68`.
- `round_float(-0.4)` is `0.0`.
- If the result is not a finite number, evaluation raises a runtime non-finite result error with the message `result is not a finite number`.

### `round_float_banker(Float value[, Integer precision]): Float`
- Works like `round_float`, except that a tie rounds to the even candidate.
- `round_float_banker(2.5)` is `2.0`, `round_float_banker(0.125, 2)` is `0.12`, and `round_float_banker(1.005, 2)` is `1.0`.
- The error conditions are the same as for `round_float`.

### `floor(Float value): Integer`
- Returns the largest `Integer` that is not greater than `value`.
- `floor(2.7)` is `2`, and `floor(-2.1)` is `-3`.
- The range check is the same as for `round`.

### `ceil(Float value): Integer`
- Returns the smallest `Integer` that is not less than `value`.
- `ceil(2.1)` is `3`, and `ceil(-2.7)` is `-2`.
- The range check is the same as for `round`.

### `intdiv(Integer dividend, Integer divisor): Integer`
- Divides `dividend` by `divisor` and returns the quotient rounded toward negative infinity.
- `intdiv(7, 2)` is `3`, and `intdiv(-7, 2)` is `-4`.
- A divisor of `0` raises a runtime division-by-zero error with the message `division by zero`.
- `intdiv(-9223372036854775808, -1)` has a result outside the `Integer` range, so it raises an `IntegerRange` error.

### Pseudo-function Errors

| Condition | Detected | Class | Location | Exit status |
|---|---|---|---|---|
| `echo`, `typeof`, `round`, `round_banker`, `round_float`, `round_float_banker`, `floor`, `ceil`, or `intdiv` not followed by `(`, or used as a function, parameter, `let`, `const`, or `symbol` name | before the program runs (parsing) | syntax | the word | 65 |
| A pseudo-call with the wrong number of arguments: `echo`, `typeof`, `round`, `round_banker`, `floor`, or `ceil` without exactly one; `round_float` or `round_float_banker` without one or two; `intdiv` without exactly two | before the program runs (parsing) | syntax | the pseudo-function keyword | 65 |
| `echo` with an integer literal (positive or negative), a float literal (positive or negative), a Boolean literal, or the `null` literal as its argument, also when the literal is inside grouping parentheses (`echo((1))`) | before the program runs (parsing) | syntax | the literal's first character | 65 |
| Argument lists nested more than 256 deep, counting pseudo-call argument lists | before the program runs (parsing) | syntax | the `(` that opens level 257 | 65 |
| An undefined name, or any use of `main`, in the argument | before the program runs (validation) | declaration | the name | 65 |
| A numeric pseudo-call (`round`, `round_banker`, `round_float`, `round_float_banker`, `floor`, `ceil`, or `intdiv`) in a module-level initializer | before the program runs (validation) | declaration | the keyword | 65 |
| `echo`'s argument evaluates to a value that is not a `String` | while the program runs | runtime (argument type) | the argument's first character | 70 |
| A numeric pseudo-call argument has the wrong class: the value of `round`, `round_banker`, `round_float`, `round_float_banker`, `floor`, or `ceil` is not a `Float`; a `precision` is not an `Integer`; an `intdiv` argument is not an `Integer` | while the program runs | runtime (argument type) | the argument's first character | 70 |
| `round`, `round_banker`, `floor`, `ceil`, or `intdiv` produces a value outside the `Integer` range (message `result out of Integer range`) | while the program runs | runtime (Integer range) | the keyword | 70 |
| `round_float` or `round_float_banker` produces a result that is not finite (message `result is not a finite number`) | while the program runs | runtime (non-finite result) | the keyword | 70 |
| `intdiv` with a divisor of `0` (message `division by zero`) | while the program runs | runtime (division by zero) | the `intdiv` keyword | 70 |
| Writing to or flushing standard output fails | while the program runs | runtime (output write; the message contains `standard output`) | the `echo` keyword | 70 |

A syntax or declaration error stops the program before it runs, so no `echo` call writes anything. After a runtime error, output already written by earlier `echo` calls stays on standard output.
