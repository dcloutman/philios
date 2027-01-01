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
- A statement that starts with `-` (`-1`, `-x`, or `- 1` alone on a line), or `pass -1`.
- `?` outside a type.
- `?` separated from the next token (`? Integer`, `?/*c*/Integer`).
- `?null` or `?` before an invalid nullable base.
- `ImmutableObject`, `NullObject`, or `UnsignedInteger` used as a type.
- `echo` or `typeof` used as a name, or not followed by `(`.
- `echo` or `typeof` argument count not equal to one.
- `echo` with an integer literal (positive/negative) or `null` literal argument.
- Nesting above 256, including pseudo-call argument lists.

### Declaration (`65`)
- `main` annotated with any type other than `Integer` (including `?Integer`, `Object`, `?Object`).
- Bare `return` in an `Object`, `Integer`, `String`, `Function`, `Boolean`, `Symbol`, or `Float` function.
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
| A declaration without `let` or `const` (`x: Integer = 1`) (message `expected let or const before declaration`) | the `:` |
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

## Plan 0004 conditions by class

### Lexical (`65`)

| Condition | Location | Message |
|---|---|---|
| `Float` literal with no digit after `.` (`1.`, `1.x`, `1. 5`) | first byte of the literal | `float literal requires a digit after the decimal point` |
| `Float` literal whose whole part has a leading zero (`00.5`, `007.5`, `-00.5`, `-07.5`, and the `000.0` in `1,000.0`) | first byte of the literal (the `-` if negative) | `float literal has a leading zero` |
| `Float` literal followed directly by an identifier character (`1.5abc`, `1.5e3`, `-1.5x`) | first byte of the literal | `digit sequence immediately followed by an identifier` |
| `Float` literal whose value is not finite, or that has a non-zero digit but rounds to zero | first byte of the literal | `float literal out of range` |
| Negative literal whose digits are all zero (`-0.0`, `-0.000`) | the `-` | `negative zero literal` |
| `.` outside a `Float` literal lexes as the concatenation token (`.5` lexes as `.`, `5`; `1 .5` lexes as `1`, `.`, `5`; `1.5.2` lexes as `1.5`, `.`, `2`) | the `.` token | no lexical error from `.` itself |
| A negative literal after `+`, `-`, `*`, `/`, `%`, or `**` that breaks a negative-literal rule (`1 - -0`, `2 * -007`, `x - -0.0`) | the `-` | the message for that rule (for example `integer literal has a leading zero` or `negative zero literal`) |

### Syntax (`65`)

| Condition | Location | Message |
|---|---|---|
| `round`, `round_banker`, `round_float`, `round_float_banker`, `floor`, `ceil`, or `intdiv` not followed by `(`, or used as a function, parameter, `let`, `const`, or `symbol` name | the word | as for `echo` and `typeof` (for example `expected pseudo-call argument list`) |
| `round()`, `round_banker()`, `floor()`, or `ceil()` without exactly one argument; `round_float()` or `round_float_banker()` without one or two; `intdiv()` without exactly two | the keyword | `pseudo-call requires exactly one argument`, `pseudo-call requires one or two arguments`, or `pseudo-call requires exactly two arguments` |
| `echo` with a `Float` literal argument (`echo(1.5)`, `echo(-1.5)`), also inside grouping parentheses | the literal's first byte | `echo does not accept this literal` |
| A `+` where an operand is expected (`+1.1`, `+x`, `+(1)`, `- +1`); there is no unary plus | the `+` | `invalid expression` |
| Unary minus before an ungrouped `**` base (`-x ** 2`, `- 2 ** 2`, `-f() ** 2`, `-(x) ** 2`, `x * -y ** 2`, `2 ** -x ** 2`) | the last unary `-` before the base | `unary minus cannot be applied to the base of **; use parentheses, as in -(x ** 2) or (-x) ** 2` |
| Two adjacent `-` characters outside strings and comments, in any position (`--x`, `--1`, `---x`, `5--1`, `x--`); `5 - -1` and `- -x` are valid | the first `-` of the pair | `-- is not an operator; put a space between the two - signs` |
| A statement that starts with a single `-` (`-1`, `-x`, `- 1` alone on a line), or `pass -1` | the `-` | existing message for this statement form |
| An arithmetic operator or unary minus with no following operand (`1 +` at end of line, `1 + * 2`, `1 ** ** 2`, `2 ** !b`, `return -` at end of line, `f(-)`) | where the operand is expected (for `return -` at end of line, the newline) | `invalid expression` |
| A statement-start identifier, call, or literal followed by an arithmetic operator (`a + b`, `f() + 1`, `1 + 2` alone on a line) | the operator, or the literal | as for other invalid statements |
| A negative literal directly followed by `**` (`-2 ** 2`, `-2.0 ** 2`, `x ** -2 ** 2`, `(-2 ** 2)`); `(-2) ** 2` is valid | the literal's `-` | `negative literal cannot be the base of **; use parentheses, as in (-2) ** 2` |
| Empty grouping parentheses `()` where an operand is expected (`return ()`, `1 + ()`, `f(())`) | the `)` | `invalid expression` |
| A grouping `(` with no matching `)` before the end of the expression (`return (1 + 2` at end of line or file, `return ((1)`, `return (1, 2)`) | where `)` is expected (the newline, end of file, or `,`) | `expected ) after expression` |
| An unmatched `)` (`return 1)`, `return (1))`), or a `(` after a complete operand (`(f)(1)`, `(1)(2)`) | that `)` or `(` | the enclosing rule's message (for example `expected newline after return`) |
| A statement that starts with a grouping `(` (`(a + b) * c`, `(f())` alone on a line) | the `(` | `invalid statement` |
| `UnsignedInteger` used as a type | the word | existing non-declarable type message |
| Nesting above 256, also counting arithmetic operators, unary minus, numeric pseudo-call argument lists, and grouping parentheses | the token that would open level 257 (for a group, its `(`; for unary minus, its `-`) | `nesting exceeds parser limit` |
| Block level plus expression height above 256, with each group counting one level | the operator, `!`, unary `-`, or `(` that would exceed it | `nesting exceeds parser limit` |

### Declaration (`65`)

| Condition | Location | Message |
|---|---|---|
| A static type that can never match the expected type, including `Integer` against `Float`, `Float` against `Integer`, and an arithmetic result against a non-numeric type (`let a: Float = 1`, `let i: Integer = 1.0`, `let s: String = round(1.5)`, `let f: Float = 1 + 1`, `let s: String = 2 ** 3`) | first byte of the expression | `type mismatch` |
| A numeric pseudo-call (`round`, `round_banker`, `round_float`, `round_float_banker`, `floor`, `ceil`, or `intdiv`) in a module-level initializer | the keyword | `not allowed in a module-level initializer` |
| An operand of `+`, `-`, `*`, `/`, or `**` whose static type can't be `Integer` or `Float`, is nullable, or is a bare symbol | first byte of the operand | `operand of <op> must be Integer or Float` |
| An operand of `%` whose static type can't be `Integer`, is nullable, or is a bare symbol | first byte of the operand | `operand of % must be Integer` |
| Operand of unary minus is not `Integer` or `Float`, is nullable, or is a bare symbol (`-"a"`, `-null`, `-true`, `-q` with `q: ?Integer`, `-!b`) | first byte of the operand | `operand of unary - must be Integer or Float` |
| The operand of `!` is a unary minus expression (`!-x`) | the `-` | `operand of ! must be Boolean` |
| The operand of `!` is an arithmetic expression (`!a ** b` with numeric `a` and `b`) | first byte of the operand | `operand of ! must be Boolean` |

### Runtime (`70`)

| RuntimeErrorKind | Condition | Location | Message |
|---|---|---|---|
| `ArgumentType` | A numeric pseudo-call argument has the wrong class: the value of `round`, `round_banker`, `round_float`, `round_float_banker`, `floor`, or `ceil` is not a `Float`; a `precision` is not an `Integer`; an `intdiv` argument is not an `Integer` (including `null`) | first byte of the argument | `argument type does not match parameter type` |
| `OperandType` | A runtime-checked arithmetic operand, including the operand of unary minus, is not an `Integer` or `Float` (for `%`, not an `Integer`) | first byte of the operand | `operand type does not match operator` |
| `IntegerRange` | `round()`, `round_banker()`, `floor()`, `ceil()`, or `intdiv()` produces a value outside `-9223372036854775808` … `9223372036854775807` | the keyword | `result out of Integer range` |
| `NonFiniteResult` | A `Float` result would be NaN or infinite: `round_float()` or `round_float_banker()` overflows; `+`, `-`, `*`, `/`, or `**` overflows; `**` would be NaN | the keyword, or the operator | `result is not a finite number` |
| `DivisionByZero` | A zero divisor: `/` or `%` with a divisor of `0` or `0.0`; `intdiv()` with divisor `0`; `**` with a zero base and a negative exponent | the operator, or the `intdiv` keyword | `division by zero` |
| `AssignmentType`, `ReturnType` | A runtime-checked `Float`/`Integer` mismatch in an initializer, assignment, argument, or return value, including an arithmetic result (`let i: Integer = 2 ** -1`) | as for other values | the existing message for that kind |

## Current control-flow, cast, comparison, and concatenation conditions by class

### Lexical (`65`)
- No new lexical error class is introduced.
- `<`, `<=`, `>`, and `>=` are operator tokens.
- `.` is the concatenation token when it is not part of a `Float` literal.
- The `Float` literal errors are unchanged: a `.` directly after a digit run still starts a `Float` literal.
- `then`, `while`, and `bound` are reserved words. Using one as a name is a syntax error.

### Syntax (`65`)

| Condition | Location | Message |
|---|---|---|
| Condition not followed by `:` in `if`, `elseif`, or `while` | where `:` is expected | `expected : after condition` |
| `else` not followed by `:` | token after `else` | `expected : after else` |
| `bound` not followed by `:` | token after `bound` | `expected : after bound` |
| Token after suite `:` on the same line | that token | `expected newline after :` |
| `elseif` without matching `if` chain | `elseif` | `elseif without if` |
| `else` without matching `if` chain | `else` | `else without if` |
| Ternary missing `then` | where `then` is expected | `expected then in conditional expression` |
| Ternary missing `else` | where `else` is expected | `expected else in conditional expression` |
| Invalid cast target type (`(?Integer)`, `(Object)`, `(ImmutableObject)`, `(UnsignedInteger)`) | cast type token | `invalid cast type` |
| Cast type not followed by `)` | where `)` is expected | `expected ) after cast type` |
| Chained comparison operators (`a < b < c`) | second comparison operator | `comparison operators cannot be chained` |
| `then`, `while`, or `bound` used as a function, parameter, `let`, `const`, or `symbol` name | the word | the existing message for that name position (for example `expected declaration name`) |
| `if`, `elseif`, or `while` with no condition (`if:`, `while` at end of line) | where the condition is expected | `invalid expression` |
| A condition not followed by `:`, including a ternary used as a statement (`if c then f() else g()`) | the token where `:` is expected | `expected : after condition` |
| `else if c:` | the `if` | `expected : after else` |
| No indented block after a suite header | where the indented block is expected | `expected indented block` |
| An empty suite | as for an empty function body | `empty block` |
| `elseif` or `else` that does not directly follow an `if` or `elseif` suite at the same indentation, including after an `else` suite | the keyword | `elseif without if` or `else without if` |
| `if`, `while`, `bound`, `elseif`, or `else` at module level | the keyword | `invalid module item` |
| A ternary with `elseif` (`if a then 1 elseif b then 2 else 3`) | the `elseif` | `expected else in conditional expression` |
| A ternary part missing (`if c then else 2`, `if c then 1 else` at end of line) | where the part is expected | `invalid expression` |
| An ungrouped ternary as the operand of an operator or a cast (`1 + if c then 2 else 3`, `!if …`, `-if …`, `(String) if …`, `2 ** if …`, `a < if …`, `s . if …`) | the `if` | `invalid expression` |
| `then` anywhere other than in a ternary | the `then` | the enclosing rule's existing message |
| A cast with no operand (`return (Integer)` at end of line, `f((Integer))`) | where the operand is expected | `invalid expression` |
| A cast in the exponent of `**` (`2 ** (Float) x`) | the `(` | `invalid expression` |
| A statement that starts with a cast (`(String) x` alone on a line) | the `(` | `invalid statement` |
| A comparison or `.` with a missing operand (`return 1 <`, `return . "a"`, `return .5`) | where the operand is expected | `invalid expression` |
| A comparison or `.` expression alone on a line (`a < b`) | as for `a + b` alone on a line | the existing message for that statement form |
| Nesting above 256, also counting suites, ternaries, casts, comparisons, and `.` | the token that would open level 257 (a suite's indented block, a ternary's `if`, a cast's `(`, or the operator) | `nesting exceeds parser limit` |
| Block level plus expression height above 256, with ternaries, casts, comparisons, and `.` as nodes | the `if`, `(`, or operator of the node that would exceed it | `nesting exceeds parser limit` |

### Declaration (`65`)

| Condition | Location | Message |
|---|---|---|
| Condition static type is not `Boolean` | condition first byte | `condition must be Boolean` |
| Comparison operand static type can never be numeric, is nullable, or is a bare symbol | operand first byte | `operand of <op> must be Integer or Float` |
| Concatenation operand static type can never be `String`, is nullable, or is a bare symbol | operand first byte | `operand of . must be String` |
| A condition of `if`, `elseif`, `while`, or a ternary whose static type is `?Boolean`, `Object`, `?Object`, or dynamic | condition first byte | `condition must be Boolean` |
| A bare symbol name as a condition, a ternary branch, or a cast operand | the name | `symbol not allowed here` |
| A use of a name outside the suite that declares it | the use | `undefined identifier` |
| A second declaration of a name in the same block | the second name | `duplicate declaration` |
| A block-scope name that matches a module-level declaration | the name | `name must not match a module-level declaration` |
| A block-scope name that matches a name visible from an enclosing block or the function scope, including a parameter | the inner name | `duplicate declaration` |
| A statement after `return` in the same block, in any suite | the statement | `statement after return` |
| A write to a nullable constant that is definitely assigned on every path before the write | the target | `cannot assign to constant` |
| A ternary, cast, comparison, or `.` whose static type is disjoint from its target (`let i: Integer = (String) n`) | expression first byte | `type mismatch` |
| A module-level initializer containing something already forbidden there (for example a call), including inside a ternary, cast, comparison, or `.` | first byte of the construct | `not allowed in a module-level initializer` |

### Runtime (`70`)

| Kind | Condition | Location | Message |
|---|---|---|---|
| `ConditionType` | Condition value is not `Boolean` | condition first byte | `condition must be Boolean` |
| `CastType` | A syntactically valid cast is unsupported for the runtime value | cast operand first byte | `value cannot be cast to <T>` |
| `OperandType` | Runtime-checked comparison or concatenation operand has the wrong class | operand first byte | `operand type does not match operator` |
| `ConstantReassignment` | A nullable constant that may already be assigned (for example, written in a loop or in only some branches) is written again while it holds a value | assignment target | `cannot assign to constant` |
| `AssignmentType`, `ArgumentType`, `ReturnType`, `OperandType` | A ternary's selected value fails the check of the context that uses it | as for other values (for an initializer or assignment, the ternary's `if`) | the existing message for that kind |
| `EvaluationDepthExceeded` | Nested evaluation exceeds the limit; ternaries, casts, comparisons, and `.` each count one step | as for other expressions | `evaluation nested too deeply (limit 10000)` |

A `.` result too large to allocate stops the program with `philios: internal error: out of memory` and exit status 70.

## Limits
These limits are fixed.

| Limit | Value | Error |
|---|---|---|
| Source file size | 2,097,152 bytes (2 MiB) | `startup` |
| Nesting of blocks and suites, call argument lists (including numeric pseudo-calls), ternaries, casts, expression operators (binary and unary), grouping parentheses, comparisons, and `.`; also block level plus expression tree height | 256 levels | `syntax` |
| Active function calls, including `main` | 1,000 | `runtime` |
| Nested evaluation steps | 10,000 | `runtime` |

Pseudo-call argument lists (`echo(...)`, `typeof(...)`, and numeric pseudo-calls) count toward the same 256 nesting limit.
Expression operators (binary and unary) and grouping parentheses also count toward that parser limit and expression tree height.

## Running Time and Security
Philios does not limit runtime. Stop long-running programs with Ctrl-C.

Philios treats scripts like `python` or `php` CLI scripts and does not sandbox them.
