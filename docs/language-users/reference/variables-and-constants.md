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
Philios has module scope and function scope.

- Function scope contains parameters plus function-scope `let`, `const`, and `symbol` names.
- A function-scope declaration becomes visible in the following statement.
- A use before declaration is a declaration error.
- All declarations in a scope share one namespace; duplicates are declaration errors.
- Function-scope names may not reuse any module-level declaration name (function, `const`, or `symbol`).
- Inside a function body, if a name exists in function scope it resolves there; otherwise it resolves to module scope.
