# Language Reference: Variables and Constants

This page describes `let`, `const`, `symbol`, and assignment.

## `let`
`let` declares a mutable variable.

```philios
let count: Integer = 0
let name: ?String
```

- A type annotation is required.
- A non-nullable type needs an initializer.
- A nullable type may omit the initializer and starts as `null`.
- `let` is allowed only in function scope.

## `const`
`const` declares a constant.

```philios
const limit: Integer = 10
const tag: ?String
```

- A non-nullable `const` must be initialized.
- A nullable constant (`?T`) may omit the initializer.
- For nullable constants, `null` means "unassigned".
- A nullable constant may receive one non-null assignment later.
- For constants that may be assigned in conditional or loop suites, the interpreter rejects an assignment if execution reaches a write after the constant already holds a value.
- Assigning `null` to a constant after declaration is always an error.
- Once a constant holds a non-null value, any later assignment is an error.

## `symbol`
`symbol name` declares a unique symbol value bound to `name`.

- `symbol` declarations may appear at module scope or in function scope.
- A symbol name is immutable and cannot be assigned.
- Symbols compare by identity.

## Assignment
Assignment is a statement only:

```philios
name = expression
```

- The target must be an assignable name: a `let` variable, a parameter, or an unassigned nullable function-scope constant.
- Assignment to function names, symbol names, module-level constants, or non-nullable constants is a declaration error.
- Assignment checks the target first, then evaluates the right-hand side, then stores the value.

## Module-level declarations and initialization order
At module scope, only these declarations are allowed: `function`, `const`, and `symbol`.

- `let` at module scope is a syntax error.
- After parsing and validation, module-level constants and symbols are initialized once, in source order.
- All module-level function names are bound before any module-level initializer runs.
- If a module-level initializer raises a runtime error, `main` is not called.

## Scope and name resolution
Philios has module scope, function scope, and suite block scope.

- Function scope contains parameters plus function-scope `let`, `const`, and `symbol` names.
- Each `if`, `elseif`, `else`, `while`, and `bound` suite creates a block scope.
- Names declared in a suite are visible only inside that suite.
- In a `while` statement, each iteration executes the suite in a fresh block scope.
- A function-scope declaration becomes visible in the following statement.
- A use before declaration is a declaration error.
- All declarations in a scope share one namespace; duplicates are declaration errors.
- Function-scope names may not reuse any module-level declaration name (function, `const`, or `symbol`).
- Suite names may not reuse any module-level declaration name either. This is the declaration error `name must not match a module-level declaration`.
- A suite declaration may not reuse a name that is visible at that point from an enclosing suite or from the function scope, including a parameter. This is the declaration error `duplicate declaration` at the inner name.
- A name that is not visible at that point may be declared again. Two sibling suites, where neither encloses the other, may declare the same name. A name declared in a suite that has ended may be declared again later in the enclosing scope.
- Inside a function body, a name resolves to the innermost visible declaration. Lookup searches the active suite scopes from the innermost to the outermost, then the function scope, then module scope. A name declared in a suite is therefore visible in the suites nested inside it, and an assignment in a suite can target a `let` variable or parameter from an enclosing suite or the function scope.
- The validator checks the names declared directly in a function body before it checks any statement in the body. It checks each suite the same way: when it reaches a suite, it checks the names declared directly in that suite for duplicates, module-level names, and enclosing names before any statement in the suite. It checks the names declared in a nested suite when it reaches the nested suite. Because validation stops at the first error, this order decides which error is reported.

```philios
function main(): Integer:
    if true:
        let a: Integer = "x"
        let b: Integer = 1
        let b: Integer = 2
```

In this example, the reported error is `duplicate declaration` at the second `b` (line 5, column 13), not `type mismatch` at line 3.
