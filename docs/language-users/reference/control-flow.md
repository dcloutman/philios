# Language Reference: Control Flow

This page describes `if`/`elseif`/`else`, `while`, `bound`, suites, and condition rules.

## Conditions
Every condition must be `Boolean`.

- This rule applies to `if`, `elseif`, `while`, and ternary conditions.
- A non-`Boolean` condition is a declaration error: `condition must be Boolean`.
- Runtime also checks condition class as defense in depth and raises the same message if needed.

## `if` / `elseif` / `else`
An `if` statement evaluates conditions top to bottom and runs the first matching suite.

```philios
if ready:
    echo("ready\n")
elseif pending:
    echo("pending\n")
else:
    echo("not ready\n")
```

- `elseif` and `else` belong to the preceding `if` chain at the same indentation level.
- Each suite must start on a new line after `:`.
- Each suite must contain at least one statement.

## `while`
A `while` loop repeats while its condition is `true`.

```philios
while n < 5:
    n = n + 1
```

- The condition is evaluated before each iteration.
- Philios does not enforce a loop-iteration or runtime limit.
- Stop long-running programs with Ctrl-C.

## `bound`
`bound` executes its suite exactly once and introduces a local block scope.

```philios
bound:
    const label: String = "ok"
```

## Suites and block scope
Each suite introduces a new block scope.

- This includes suites of `if`, `elseif`, `else`, `while`, and `bound`.
- Names declared in a suite are visible only inside that suite.
- A suite declaration cannot reuse a visible name from an enclosing scope.
- In a `while` loop, each iteration gets a fresh suite scope.

## Returns in suites
`return` inside any suite returns from the enclosing function.

- A statement after `return` in the same suite block is a declaration error.
