# Language Reference: Errors and Limits

This page describes how the interpreter reports errors and which limits it enforces.

## How Philios Checks a Program
The interpreter processes `main.phil` in these phases:

1. **Loading** reads the file.
2. **Lexing** splits text into tokens.
3. **Parsing** checks grammar.
4. **Validation** checks declarations and static typing.
5. **Module initialization** runs module-level `const` and `symbol` declarations in source order.
6. **Evaluation** calls `main`.

The program runs only if the first four phases succeed.

## Error Messages
Diagnostics are written to standard error. Program output from `echo(...)` is written to standard output.

Source-code errors use:

```text
main.phil:<line>:<column>: <class> error: <message>
```

Other errors use:

```text
philios: usage error: philios takes no arguments
philios: startup error: main.phil: <reason>
philios: internal error: <message>
```

## Error Classes and Exit Statuses

| Class | Phase | Exit Status |
|---|---|---|
| `usage` | Startup | 64 |
| `startup` | Loading | 66 |
| `lexical` | Lexing | 65 |
| `syntax` | Parsing | 65 |
| `declaration` | Validation | 65 |
| `runtime` | Module initialization or evaluation | 70 |
| `internal` | Any | 70 |

## Plan 0002 conditions by class

### Lexical (`65`)
- Negative literal with a leading zero (`-0`, `-00`, `-007`, `-0abc`).
- Negative literal magnitude above `9223372036854775808`.
- Negative literal followed by an identifier character (`-1abc`).

### Syntax (`65`)
- A `-` that does not begin a valid negative literal (`- 1`, `--1`, `-x`, `a-1`, `f(1)-1`, `pass -1`).
- `?` outside a type.
- `?` separated from the next token (`? Integer`, `?/*c*/Integer`).
- `?null` or `?` before an invalid nullable base.
- `ImmutableObject`, `NullObject`, `UnsignedInteger`, or `Float` used as a type.
- `echo` or `typeof` used as a name, or not followed by `(`.
- Pseudo-call argument count not equal to one.
- `echo` with an integer literal (positive/negative) or `null` literal argument.
- Nesting above 256, including pseudo-call argument lists.

### Declaration (`65`)
- `main` annotated with any type other than `Integer` (including `?Integer`, `Object`, `?Object`).
- Bare `return` in an `Object`, `Integer`, `String`, or `Function` function.
  (`?T` functions allow bare `return` and treat it as `return null`.)

### Runtime (`70`)
- `echo` argument evaluates to a non-`String` value (argument-type runtime error).
- Writing or flushing standard output fails, including broken pipe, full device, or closed descriptor (output-write runtime error).
- Argument or return value not accepted by declared type.
- `Object` or `?T` function falls off the end without a `return`.

A lexical, syntax, or declaration error prevents evaluation, so stdout stays empty. After a runtime error, bytes already written by earlier `echo` calls remain on stdout.

## Plan 0003 conditions by class

### Lexical (`65`)

| Condition | Location | Message |
|---|---|---|
| A word that matches `[A-Za-z_][A-Za-z0-9_]*`, is not reserved, and does not match `_*[A-Za-z][A-Za-z0-9_]*` (`_`, `__`, `_1count`) | first byte of the word | `invalid identifier` |
| A negative literal after `return`, `(`, `,`, `=`, `==`, `!=`, or `!` that breaks the numeric rules (`-0`, `-007`, out of range, followed by identifier text) | first byte of `-` | plan 0002 lexical message |

### Syntax (`65`)

| Condition | Location |
|---|---|
| A new reserved word (`let`, `const`, `true`, `false`, `symbol`, `Boolean`, `Symbol`) where a name is required | the word |
| `let` at module level | `let` |
| Any module-level token that does not start `function`, `const`, or `symbol` | that token |
| Missing declaration pieces (`name`, `:`, type, or initializer after `=`) | where missing part is expected |
| Invalid `symbol` declaration tail (`symbol x = 1`, `symbol x: Symbol`) | the unexpected token |
| `=` inside an expression (`echo(a = 1)`, `return a = 1`) | that `=` |
| A second `=` in assignment forms (`a = b = 1`, `let x: Integer = y = 1`, `a = = b`, `a === b`, `a !== b`) | that second `=` |
| A statement-start identifier followed by something other than `(` or `=` (`a == b`, `a`) | that token |
| A statement-start identifier that forms a call and is then followed by `=` (`f() = 1`) | that `=` |
| A statement starting with `!`, `true`, `false`, or a literal | that token |
| `!` or `==`/`!=` with no following operand | where the operand is expected |
| `!` directly followed by `!` (`!!x`, `! !x`) (message `repeated ! is not allowed`) | second `!` |
| Nesting over parser limit 256 | token that would open level 257 |
| `? Boolean`, `?null`, or a non-declarable type word in a declaration type | as in existing type parsing rules |
| `echo(true)` or `echo(false)` | argument's first byte |

### Declaration (`65`)

| Condition | Location | Message |
|---|---|---|
| `let` or `const` with a non-nullable type and no initializer | `let`/`const` keyword | `initializer required` |
| Duplicate declaration name in the same scope | second declaration name | `duplicate declaration` |
| Function-scope name matches a module-level declaration (function, const, symbol) | function-scope name | `name must not match a module-level declaration` |
| Use or assignment before declaration (including own initializer), or module-initializer use of a later module constant/symbol | identifier | `used before declaration` |
| Disallowed module initializer construct (`call`, `echo`/`typeof`, function name as a value) | first byte of construct | `not allowed in a module-level initializer` |
| Undefined identifier | identifier | `undefined identifier` |
| Invalid `main` use as parameter/variable/constant/symbol name, or assignment target | name | `main may be used only as its declaration name` |
| Assignment to a function name or a symbol | target | `cannot assign to this name` |
| Assignment to a non-nullable constant, already-assigned nullable constant, or module-level constant from a function | target | `cannot assign to constant` |
| Static type disjoint from expected type in initializer or assignment | expression first byte | `type mismatch` |
| Statically nullable value used for a non-nullable target | expression first byte | `nullable value for non-nullable target` |
| Nullable-constant write with statically nullable value, including literal `null` assignment | expression first byte | `constant value must not be null` |
| `!` operand statically not `Boolean`, nullable, or bare symbol | operand first byte | `operand of ! must be Boolean` |
| Bare symbol outside allowed contexts (initializer/assignment to `Symbol`/`?Symbol`, or equality operands) | symbol name | `symbol not allowed here` |

### Runtime (`70`)

| RuntimeErrorKind | Condition | Location | Message |
|---|---|---|---|
| `AssignmentType` | Runtime-checked initializer or assignment value is not accepted by target type | right-hand side first byte | `assignment value type does not match target type` |
| `OperandType` | Runtime-checked `!` operand is not `Boolean` | operand first byte | `operand type does not match operator` |
| `ConstantReassignment` | Write to a constant that already holds a non-null value | assignment target | `cannot assign to constant` |
| `ConstantNullWrite` | Runtime-checked nullable-constant write produces `null` | right-hand side first byte | `constant value must not be null` |

A lexical, syntax, or declaration error prevents module initialization and evaluation, so stdout stays empty. A runtime error during module initialization stops the program before `main` is called.

## Limits
These limits are fixed.

| Limit | Value | Error |
|---|---|---|
| Source file size | 2,097,152 bytes (2 MiB) | `startup` |
| Nesting of blocks, call argument lists, and expression operators (`!`, `==`, `!=`) | 256 levels | `syntax` |
| Active function calls, including `main` | 1,000 | `runtime` |
| Nested evaluation steps | 10,000 | `runtime` |

Pseudo-call argument lists (`echo(...)`, `typeof(...)`) count toward the same 256 nesting limit.
Expression operators now also count toward that same parser limit.

## Running Time and Security
Philios does not limit runtime. Stop long-running programs with Ctrl-C.

Philios treats scripts like `python` or `php` CLI scripts and does not sandbox them.
