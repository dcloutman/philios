# Plan 0004 — Architecture Decisions

- **Plan ID:** `0004`
- **Plan:** `plans/0004.md` (revision 6; approved for implementation by the developer; Go from
  the plan-reviewer; the developer waived the secondary architecture and security reviews of
  revision 6. Revision 5 had a Go from the plan, architecture, and security reviewers in round 3,
  2026-12-02)
- **Review:** `plans/0004_review.md` (overall verdict Go)
- **Grill record:** `plans/0004_grill.md` (D1–D10, session 2026-12-02)
- **Developer answers recorded in the plan:** DQ-1 to DQ-23 (plan §4.2.1)
- **Task breakdown:** `plans/0004-implementation-tasks.md`
- **Stage:** implementation-architect (this record and the task breakdown only; no stubs, tests,
  or source changes)
- **Date:** 2026-12-03
- **Revised:** 2026-12-03 (second run): developer answers to DR-1, DR-2, and DR-3 recorded
  verbatim in §8; planning-loop feedback PF-1 and PF-2 recorded in §9.
- **Revised:** 2026-12-03 (third run): plan revision 6 resolves PF-1 and PF-2 (AC-2, §4.8.9,
  §5.2); §7 and §9 marked resolved. No task is blocked. No decision added.

This record lists only decisions that the approved plan, its grill record, its recorded
developer answers (DQ-1 to DQ-23), `AGENTS.md`, or
`.github/instructions/cpp-style-guide.instructions.md` already make. It adds no decision. A bare
`Dn` is a plan 0004 grill decision and a bare `DQ-n` is a plan 0004 developer answer (plan
§4.2.1). Decisions from earlier plans are written "plan 0003 Dn" or "plan 0003 DAn". §6 lists
interface details the plan leaves to later stages (they are not decisions). §7 lists items that
needed the developer's attention before some tasks could start; all are resolved, and no task
is blocked.

## 1. Sources of truth (D1; plan §4.1)
- Plan 0004 is the authority for the numeric rules it defines (D1). Earlier plans do not limit
  it. Its approval replaces, for those rules only, the `AGENTS.md` interim default "None; do not
  implement" for "Remaining numeric semantics".
- The code in `src/` and the documentation linked from `docs/index.md` describe the current
  state. `docs/language_rules.md` is out of date and is **not** edited (plan header, TF1).
- Everything not listed in plan §3 (CH1–CH16) keeps its current behavior.
- Still open after this plan (`AGENTS.md` Open Decisions, plan §7): the `UnsignedInteger` bit
  width, shift behavior, and conversions this plan does not define. `UnsignedInteger` stays a
  reserved, non-declarable type word (D2). No implementation may choose these.

## 2. Approved decisions this plan relies on

### 2.1 Source layout and build (existing layout; plan §8)
- No `include/` directory. Headers sit beside their sources under `src/`; the single include
  root is `src/`. Unit tests mirror `src/` under `tests/unit/`. Shared test helpers live in
  `tests/unit/support/`. CLI fixtures live in `tests/cli/cases/` and are registered in
  `tests/cli/cli_cases.cmake`.
- `CMakeLists.txt` collects `src/*.cpp` and `tests/unit/*.cpp` with `GLOB_RECURSE ...
  CONFIGURE_DEPENDS`. Targets compile with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`, and
  `clang-tidy` runs with `cert-*` and `bugprone-*` and `WarningsAsErrors: '*'`.
- New files are exactly those the plan names (plan §8):
  - `src/frontend/lexer/float_literal.{hpp,cpp}` and
    `tests/unit/frontend/lexer/float_literal_test.cpp` (P1-T1; mirrors `integer_literal.*`)
  - `src/runtime/object_model/float_object.{hpp,cpp}` (P1-T4)
  - `src/runtime/numeric/rounding.{hpp,cpp}` and `tests/unit/runtime/numeric/rounding_test.cpp`
    (P1-T5; P3-T1 extends them)
  - `src/runtime/numeric/arithmetic.{hpp,cpp}` and
    `tests/unit/runtime/numeric/arithmetic_test.cpp` (P2-T4; P4-T1 extends them)
  - `tests/cli/cases/t4_*.phil` (P1-T9, P2-T7, P3-T1, P4-T1)
- No dependency is added (`AGENTS.md` Core Architectural Constraint 4). No fast-math or
  floating-point contraction options are enabled (plan §4.8.6); the existing flags do not.

### 2.2 The `Float` type (plan §4.3, §4.6; D2, D9, D10, DQ-3, DQ-14)
- `Float` is a built-in immutable `ImmutableObject` class extending `Object`, with its own
  `ObjectType` tag (P1-T4).
- It stores one private `double`. The owning class's source carries the draft's
  `static_assert(std::numeric_limits<FloatValue>::is_iec559 && sizeof(FloatValue) == 8, ...)`
  with `using FloatValue = double;`. No other class depends on the storage type (`AGENTS.md` Data
  Type Blueprint). Other code reads the value only through the public
  `[[nodiscard]] value() const noexcept` accessor the developer chose (DR-2 (a), §8).
- **Invariants.** A `Float` never holds NaN, `+Infinity`, `-Infinity`, or negative zero.
  - Every producer checks its `double` result with `std::isfinite` before creating a `Float` and
    raises `NonFiniteResult` itself (§4.6).
  - The `Float` factory re-checks finiteness (defense in depth): a non-finite input is an
    `InternalError` (exit 70).
  - The factory is the single place where `-0.0` becomes `0.0`, by comparison
    (`value == 0.0`), never by arithmetic such as `value + 0.0`.
- **Declared types (CH1).** `Float` and `?Float` are declarable everywhere a type is.
  `Object`/`?Object` accept `Float`. No implicit conversion when checking a declared type.
- **Lifetime.** Each literal evaluation or computation creates a new `Float` object owned by
  `std::shared_ptr`, like `Integer`. No `Float` instance is process-global or `static`.
- **Equality (DQ-3).** Two `Float` values are equal if their `double` values compare equal
  under IEEE-754 `==`. Plan 0003 D11's runtime-class rule is unchanged (`1 == 1.0` is `false`).
- **`typeof`** returns `"Float"` (CH2).

### 2.3 Lexer (plan §4.4, §4.8.1, §4.8.2; DQ-2, DQ-4, DQ-5 d, DQ-21)
- `TokenKind::FloatLiteral` with a `double` payload on `Token` (P1-T1).
- Grammar `[ '-' ] wholeDigits '.' fractionDigits`, with the errors of plan §5.1. A digit run
  followed by `.` is a `Float` literal; otherwise the `Integer` rules apply unchanged.
- **Conversion.** `std::from_chars` with `std::chars_format::fixed` on the literal text
  (correctly rounded, linear in length). "Out of range" is decided from the converted value, not
  only from `std::errc::result_out_of_range`; a subnormal result is never out of range and must
  keep its correctly rounded value. Overflow and underflow of a literal with a non-zero digit are
  `float literal out of range`. `-0.0` is `negative zero literal` (DQ-2).
- **Reserved words (CH5).** 42 in total: `round`, `round_banker`, `round_float`,
  `round_float_banker` (P1-T1), `floor`, `ceil` (P3-T1), `intdiv` (P4-T1), each with its own
  token kind. `ciel` stays an identifier (DQ-6).
- **Operator tokens (CH10, P2-T1).** `Plus`, `Star`, `StarStar`, `Slash`, `Percent` (plus the
  existing `Minus`), maximal munch; `//` and `/*` are checked before `Slash`.
- **`MinusMinus` (DQ-21).** Two adjacent `-` are one reserved `MinusMinus` token, checked before
  the negative-literal rule, in every position. It is never part of any grammar rule; the parser
  always rejects it. Choosing a lexer token over a parser column check is recorded in plan §10.4
  as a design choice within DQ-21.
- **Negative-literal positions (CH12).** Plan 0003's `return`, `(`, `,`, `=`, `==`, `!=`, `!`,
  plus `+`, `-`, `*`, `/`, `%`, `**`, for both literal kinds. A `-` directly after a `-` is never
  a negative literal (it is `MinusMinus`). Negative literal tokens stay; unary minus does not
  replace them (plan §4.8.9).

### 2.4 AST (plan §4.8.1, §4.8.8, §4.8.9, §4.11)
- New node `FloatLiteral` and new `TypeName::Float` (P1-T2).
- **One node for all seven numeric pseudo-functions.** `NumericCall` carries
  `NumericFunction { Round, RoundBanker, RoundFloat, RoundFloatBanker, Floor, Ceil, IntDiv }`, a
  first argument, and an optional second argument (plan 0003 §4.12: enumerators, not one class
  per operation). P1-T2 adds the first four enumerators; P3-T1 adds `Floor` and `Ceil`; P4-T1
  adds `IntDiv`.
- `NumericCall` implements `detachChildren` and defines the worklist-running destructor, so
  destruction stays iterative (plan §6.1).
- **Operators are enumerators, not node classes.** `BinaryOperator` gains `Add`, `Subtract`,
  `Multiply`, `Divide`, `Remainder`, `Power`; `UnaryOperator` gains `Negate` (P2-T2). A
  `BinaryExpr` is located at its left operand and records its operator token's location; a
  `Negate` node is located at its `-`.
- **No `Group` node (DQ-15).** Grouping parentheses return the inner expression's node.
  Diagnostics about a grouped expression point at the inner expression.

### 2.5 Parser structure (plan §4.8.1, §4.8.2, §4.8.7–§4.8.9; D4, DQ-8, DQ-11, DQ-16, DQ-19 to DQ-22)
- Grammar exactly as plan §4.8.1: `equality → additive → multiplicative → unary` with `!` and
  unary `-` at level 5, `power` right-associative (D4), and `primary` including `FLOAT` and
  `group`.
- **Iterative parsing.** Each left-associative level reads its chain with a loop. `**` collects
  its chain with a loop and builds the right-nested tree from the right end. A run of prefix
  operators (`!` and unary `-`) is read with one loop and built inside-out. Never one C++ frame
  per operator.
- **Nesting (plan 0001 D7, limit 256).** Each operator, each unary minus, each argument list
  (including numeric pseudo-calls), and each group's `(` enters one parser nesting level, and the
  level is released on every path, including errors.
- **Tree-height rule (plan §4.8.7).** Block level (function body 1, module initializer 0) plus
  expression height may not exceed 256. Height is computed bottom-up as nodes are built; a group
  carries its height without a node. A violation is `nesting exceeds parser limit` at the node's
  token (operator, `!`, unary `-`, call or pseudo-call `(`, or group `(`). This bounds every
  recursive AST walk by 256 plus a constant.
- **Call vs. group.** A `(` directly after an identifier in operand or statement-start position,
  or after a pseudo-function keyword, opens an argument list; any other operand-position `(`
  opens a group. Call syntax and messages are unchanged.
- **Token-based rules.** A negative literal token directly followed by `**` is a syntax error at
  its `-` (DQ-11, DQ-18). A unary minus whose `primary` operand is directly followed by `**` is a
  syntax error at the last unary `-` (DQ-19, DQ-22). A `MinusMinus` token anywhere is a syntax
  error at it (DQ-21, DQ-22). Spaced or commented literal operands are unary minus (DQ-20).
- The `echo` literal rule extends to `Float` literals (DQ-5 c) and sees through groups (DQ-16).
- No unary plus; no arithmetic expression statements; a statement still can't start with `-` or
  a grouping `(`.

### 2.6 Numeric cores (plan §4.7.3, §4.7.4, §4.8.4, §4.8.5, §4.8.9, §4.9, §4.10, §4.11)
- The numeric work is done by pure, `noexcept` functions with **no AST or object-model
  dependency**, in `src/runtime/numeric/`. They return a value or an error code. The evaluator
  turns an error code into the runtime error at the right location.
- **Rounding core** (`rounding.{hpp,cpp}`, P1-T5, P3-T1), interfaces named by the plan:
  - `roundHalfAwayFromZero` and `roundHalfToEven`: `double` → `std::optional<std::int64_t>`
    (empty when out of range).
  - `roundToPrecision(double value, std::int64_t precision, TieRule)` → `std::optional<double>`
    (empty when not finite), using the shortest decimal form (DQ-1) on bounded digit buffers,
    with `precision` clamped (never negated) before use.
  - `floorToInteger` and `ceilToInteger` (P3-T1).
- **Arithmetic core** (`arithmetic.{hpp,cpp}`, P2-T4, P4-T1): wrapping `Integer` `+`, `-`, `*`,
  negation (`0 - v` on `std::uint64_t`), `Integer` `%` (sign of dividend; divisor -1 gives 0
  without evaluating C++ `%`), `Integer` `**` (square-and-multiply on `std::uint64_t`, at most 64
  iterations; negative exponent → `double` reciprocal with clamping), `double` `+`, `-`, `*`,
  `/`, `**` with the zero-divisor and finiteness checks, `double` negation, and `floorDivide`
  (P4-T1). Error codes: `DivisionByZero`, `NonFiniteResult` (and the `IntegerRange` result for
  `floorDivide(INT64_MIN, -1)`, DQ-13).
- **Forbidden in the cores:** `<cfenv>`; `std::lround`, `std::llround`, `std::rint`,
  `std::nearbyint`, `std::lrint`; reading `errno` or floating-point flags after `std::pow`;
  `double` → `std::int64_t` conversion before an exact range check (CERT FLP34); signed overflow
  (CERT INT32); evaluating `INT64_MIN / -1` or `INT64_MIN % -1` in C++ (CERT INT33); C++ unary
  `-` on `std::int64_t`; naive `value * 10^p` scaling for `round_float`.
- **Integer range check** (plan §4.7.3): the rounded `double` `r` is valid iff
  `-9223372036854775808.0 <= r && r < 9223372036854775808.0`.

### 2.7 Validator rules (plan §4.7.1, §4.8.3, §4.8.6, §4.8.9, §4.9, §4.10; DQ-5, DQ-9, DQ-12)
- Static types: `Float` literal → `Float`; `round`, `round_banker`, `floor`, `ceil`, `intdiv` →
  `Integer`; `round_float`, `round_float_banker` → `Float`; `/` → `Float`; `%` → `Integer`;
  `+`, `-`, `*` → `Integer`/`Float`/*Integer or Float* per plan §4.8.3; `**` → `Float` or
  *Integer or Float*; unary minus → operand's numeric type or *Integer or Float*.
- ***Integer or Float*** is a new **internal, non-declarable** static type with
  `V` = {`Integer`, `Float`}, non-nullable. Valid against `Object`/`?Object`; runtime-checked
  against `Integer`, `?Integer`, `Float`, `?Float`; `type mismatch` otherwise.
- Operand checks follow plan 0003 §4.10 with `E` = {`Integer`, `Float`} (`{Integer}` for `%`):
  dynamic → runtime; subset → valid; disjoint, bare symbol, or wider-and-nullable → declaration
  error at the operand's first byte with the plan §5.3 message; wider-and-non-nullable → runtime.
- Numeric pseudo-call arguments are checked at runtime (DQ-5 b, DQ-12); the validator still
  resolves names in them.
- Module-level initializers: arithmetic operators, unary minus, and groups are allowed (DQ-9);
  every numeric pseudo-call is `not allowed in a module-level initializer` (DQ-5 a, DQ-12).

### 2.8 Errors (plan §5)
- Diagnostic format and exit statuses unchanged (lexical/syntax/declaration 65, runtime 70).
- `RuntimeErrorKind` gains `IntegerRange` and `NonFiniteResult` (P1-T8) and `DivisionByZero`
  (P2-T6). Messages: `result out of Integer range`, `result is not a finite number`,
  `division by zero`. `OperandType` now also covers arithmetic and unary-minus operands with its
  existing message.
- New syntax and declaration messages are exactly those in plan §5.1–§5.3 (DQ-18, DQ-22).
- Computation errors are located at the pseudo-function keyword or the operator token; operand
  and argument type errors at the operand's or argument's first byte.

### 2.9 Evaluation order (plan 0003 D5; plan §4.7.1, §4.8.3, §4.8.6, §4.8.9, §4.10)
- Strictly left to right. Each operand or argument is evaluated completely into an owning local
  and checked before the next is evaluated; if one fails, the rest are not evaluated. Then the
  computation runs.
- Each node takes the evaluation-depth guard. Numeric pseudo-calls count toward the evaluation
  depth limit, not the call depth limit.
- Grouping changes the tree, not the order of operand evaluation.

## 3. Ownership and lifetime model (plan §6.3; `AGENTS.md` Core Architectural Constraints 1, 3)
- `Float` objects are immutable values owned by `std::shared_ptr`, like `Integer`.
- Rounding, `floor`, `ceil`, `intdiv`, and every arithmetic operator read their evaluated
  operands through owning copies and create a new result object. They hold no reference into an
  environment or the AST across evaluation.
- Numeric pseudo-functions and operators run no script code themselves; their operands may.
- The numeric cores are pure functions. No new process-global or `static` mutable state. The
  floating-point environment (process-global) is never read or changed.
- New AST nodes own their children by `std::unique_ptr` and take part in the iterative
  destruction protocol (`detachChildren`); groups add no node, so no extra destruction depth.

## 4. Trade-offs the plan records
| Trade-off | Plan choice | Source |
|---|---|---|
| `Integer` overflow vs. promotion | `Integer` `+`, `-`, `*`, `**`, and unary minus wrap modulo 2^64 (Java-like), unlike PHP/Python/JavaScript; `-INT64_MIN` is `INT64_MIN` | `AGENTS.md` "Integer overflow wraps"; plan §10.4 |
| Pseudo-function range vs. wrapping | `round`, `round_banker`, `floor`, `ceil`, `intdiv` raise `IntegerRange` instead of wrapping | DQ-5 e, DQ-12, DQ-13 |
| Precision rounding source digits | Shortest decimal form (PHP behavior), not the exact binary value | DQ-1 |
| Mixed arithmetic precision | `Integer` converted to the nearest `double` (ties to even); precision loss above 2^53 | plan §4.8.3 (draft A.4) |
| `**` accuracy | `Float` `**` uses `std::pow`, not required to be correctly rounded; tests use exact cases only | plan §4.8.5 |
| `intdiv` vs. `floor(a / b)` | `intdiv` is exact floor division; `floor(a / b)` may differ above 2^53 | plan §4.10 |
| `/` with zero | Every zero divisor is an error, including `Float` (`1.0 / 0.0`) | D3 |
| `-2 ** 2` and `-x ** 2` | Syntax errors with remedy messages rather than a silent reading | DQ-11, DQ-19 |
| `--` | Reserved token, always an error, kept for a future decrement operator | DQ-21 |
| Groups | No AST node; height carried by the parser | DQ-15, plan §4.8.7 |
| Literal range detection | Decided from the converted value, not only from `from_chars` error codes, because libraries differ | plan §4.4 |

## 5. Earlier decisions replaced or extended by plan 0004 (D1)
- Plan 0003 DA7's deferral of grouping parentheses is overridden (DQ-8). Plan 0003 is not edited.
- Plan 0003 DA1 b (module-level initializer contents) is extended to arithmetic and unary minus
  (DQ-9, CH13).
- Plan 0003 §6.1 nesting is extended by the tree-height rule (CH14); limit values are unchanged.
- Plan 0002's "a `-` that is not a negative literal is a syntax error" is replaced by binary
  subtraction and unary minus (CH11, CH16).
- Draft A.1's listing of `- 4.0` as illegal is replaced by DQ-20.
- `AGENTS.md` entries are revised by TF1 exactly as listed in plan §7.

## 6. Details left to later stages (not architecture decisions)
These are not specified by the plan. The stub creator may choose them only within the plan's
constraints; none may change behavior:
1. The function names and signatures in `src/frontend/lexer/float_literal.{hpp,cpp}` (plan:
   "conversion and range check, mirroring `integer_literal.*`").
2. The `Float` factory's name and signature (plan: rejects non-finite values with
   `InternalError`, stores `0.0` for `-0.0`). How code outside the class reads the stored value
   is **not** a detail; the developer decided it (DR-2 (a), §8).
3. The `TieRule` enumerator names and the exact error-code type returned by the arithmetic core
   (plan: "a value or an error code (`DivisionByZero`, `NonFiniteResult`)").
4. The names of the arithmetic-core functions other than `floorDivide`, and the names of the new
   token kinds other than those the plan names (`FloatLiteral`, `Plus`, `Star`, `StarStar`,
   `Slash`, `Percent`, `MinusMinus`).
5. How the parser carries height for groups (plan: carried, not stored) and the parse-function
   names other than the grammar rule names in plan §4.8.1.
6. The representation of the internal *Integer or Float* static type inside the validator.

## 7. Items for the developer
These are recorded in full, with options, in `plans/0004-implementation-tasks.md` under
"Developer decisions required". This stage does not choose among them. **All three were resolved
by the developer on 2026-12-03; see §8.** The task numbers below refer to revision 1 of the task
breakdown.
- **DR-1 (blocking for tasks 2, 4, and 11) — Resolved (§8):** the plan's per-task gate ("keeps the build
  warning-free and the whole suite passing") conflicts with the task file lists. Adding
  `TypeName::Float`, the `NodeKind`s for `FloatLiteral`/`NumericCall`, `ObjectType::Float`, and
  the new `BinaryOperator`/`UnaryOperator` enumerators breaks exhaustive `default`-free switches
  (`-Wswitch`, clang-tidy warnings-as-errors) and leaves new nodes' `evaluate` overrides undefined
  (link error) in files owned by later tasks. Same class of issue as plan 0003 DR-1; that
  resolution was recorded for plan 0003 only and is not carried over without the developer.
- **DR-2 (blocking for tasks 4, 6, 8, 15, 17, and 18) — Resolved (§8):** the plan does not specify how the
  evaluator, `valuesEqual`, and unit tests read an `Integer`'s `std::int64_t` or a `Float`'s
  `double`, which the numeric cores take as inputs and the bit-exact unit tests compare.
  `Integer` exposes no value today (plan 0003 added only `Integer::equals`), `AGENTS.md` keeps the
  storage private to the owning class, and `src/runtime/object_model/integer.{hpp,cpp}` is in no
  plan 0004 task's file list.
- **DR-3 (blocking for task 12 and, transitively, 14–16) — Resolved (§8):** AC-2 assigns the CLI expectation
  updates for `t2_lex_3_*` and `t3_lex_5_assign_minus_space_1` to P2-T7, but the behavior they
  pin changes in P2-T3, P2-T5, and P2-T6, so those tasks cannot keep "the whole suite passing".
- PF-1 and PF-2 (§9) are resolved by plan revision 6. No item in this section blocks any task.

## 8. Developer decisions recorded on 2026-12-03 (DR-1, DR-2, DR-3)
The developer answered DR-1 to DR-3 through a structured form. The answers are quoted verbatim
as relayed. This section records them and states only the consequences that follow directly
from them; it adds no other decision.

### 8.1 DR-1: per-task build gate vs. task file lists
- **Chosen option (verbatim):** "(b) Move pieces between tasks or merge tasks"
- **Does it also apply to tasks 17 and 18 (verbatim):** "Builds must remain warning free and pass
  clang-tidy. If clang-tidy is barking, it probably means that AI chose a sloppy implementation
  route, which is unacceptable."
- **Consequences recorded:**
  - Every task, on its own and in dependency order, keeps the build warning-free under
    `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`, `clang-tidy` (`cert-*`, `bugprone-*`,
    warnings as errors) clean, and the whole suite passing in the Debug and ASan/UBSan builds.
    This applies to tasks 17 and 18 as well.
  - Option (a) was not chosen. No task adds a temporary `case` label that throws
    `InternalError`, a `default:` label, or an `evaluate` definition that throws, only to keep
    the build green until a later task replaces it. A new enumerator or node kind is added in
    the same task that gives every exhaustive `switch` on it its final handling.
  - Not a placeholder: adding a new node kind to an existing group of `case` labels for kinds
    that can never reach that `switch` (for example the module-item and statement switches in
    `validator.cpp`, which already list every expression kind and raise `InternalError`). That
    is the final code for that `switch`, matching the existing pattern; no later task changes
    it.
  - Option (c) was not chosen: no task relaxes the gate.
  - The task breakdown was revised to vertical slices (revision 2 of
    `plans/0004-implementation-tasks.md`).

### 8.2 DR-2: reading `Integer` and `Float` values
- **Chosen option (verbatim):** "(a) Public [[nodiscard]] value() const noexcept accessors on
  Integer and Float"
- **Which task adds the `Integer` change (verbatim):** "Defining tasks is a task for the
  implementation architect. If the plan cannot be decomposed into tasks, it needs to return to
  the planning loop with feedback from the implementation architect."
- **Consequences recorded:**
  - `Float` gets a public `[[nodiscard]] value() const noexcept` returning its stored `double`;
    `Integer` gets a public `[[nodiscard]] value() const noexcept` returning its stored
    `std::int64_t`. The evaluator, `valuesEqual`, and unit tests read values through them.
  - The storage member stays private. `Integer::equals` and `Integer::exitStatus` are unchanged.
    This supersedes, for plan 0004, the plan 0003 choice of "no value accessor".
  - Task assignment (architect): the `Float` accessor is part of task 4 (the `Float` class);
    the `Integer` accessor is task 7, with `src/runtime/object_model/integer.{hpp,cpp}` and
    `tests/unit/runtime/object_model/integer_test.cpp`.
  - Plan §7 lists no `AGENTS.md` change for this, so TF1 (task 19) makes none.

### 8.3 DR-3: AC-2 CLI expectations vs. the per-task gate
- **Chosen option (verbatim):** "(b) Move each expected-result update into the task where it
  first holds (adds tests/cli/cli_cases.cmake to those tasks)"
- **Consequences recorded:** each AC-2 CLI registration update is made by the task in which the
  new result first holds (tasks 12 and 15 of revision 2), and `tests/cli/cli_cases.cmake` is
  added to those tasks' files for those registrations only. Fixtures are kept.

### 8.4 Additional developer note (verbatim)
"If the plan is non-actionable, do not execute the plan."

## 9. Planning-loop feedback (found on 2026-12-03; resolved by plan revision 6)
The second architect run found two existing tests affected by the plan that AC-2 does not list.
AC-2 requires every other existing test to pass unchanged and says "If an implementation finds
another affected test, it reports it rather than changing the test's intent". Plan §8 requires
each task to keep the whole suite passing. So the tasks that implement CH1 and CH16 cannot meet
the plan's own acceptance criteria. This stage does not choose a resolution. Full text, with
evidence and the questions for the plan, is in `plans/0004-implementation-tasks.md` under
"Planning-loop feedback".
- **PF-1 (resolved by plan revision 6, AC-2; formerly blocked task 2 and, through it, every later task):** three existing tests pin `Float`
  as a non-declarable type word (CH1 changes that): the `parser_test.cpp` T3-PARSE-6 row
  `let x: Float = 1` and the CLI cases `t2_type_4_parameter_float` and
  `t3_parse_6_float_type`.
- **PF-2 (resolved by plan revision 6, §4.8.9, §5.2, AC-2; formerly blocked task 15):** the plan does not say where a unary minus with no operand
  (`return -` at the end of a line) is reported. The rule for operators with a missing operand
  and the `!` precedent put it at the newline (2:13). That breaks the existing CLI case
  `t2_lex_3_minus_end_of_line`, which is registered at the `-` (2:12) and is not in AC-2.

Per the developer's note (§8.4), no task starts until the planning loop resolves PF-1 and
PF-2.

**Resolution (plan revision 6).** Both items are resolved, so no task is blocked:
- PF-1: AC-2 now lists the three tests with their new expected results (the T3-PARSE-6 row
  parses as a `Float` `LetDecl`; `t2_type_4_parameter_float` exits 0; `t3_parse_6_float_type`
  is `type mismatch` at 2:20, exit 65). They are updated in task 2.
- PF-2: §4.8.9 "Missing operand" and §5.2 report a unary minus with no operand where the
  operand is expected (for `return -` at the end of a line, the newline, 2:13); AC-2 lists
  `t2_lex_3_minus_end_of_line` with that result, and T4-NEG-11 tests it. It is updated in
  task 15.
