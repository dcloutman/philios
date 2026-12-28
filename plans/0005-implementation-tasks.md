# Plan 0005 — Implementation Tasks

- **Plan ID:** `0005`
- **Plan:** `plans/0005.md` (revision 7, Status: Approved, 2026-12-23; §10 has no open question)
- **Review:** `plans/0005_review.md` (overall verdict Go). The plan gate
  (`.github/scripts/philios-extract-verdicts --gate plan 0005`) passed on 2026-12-25.
- **Grill record:** `plans/0005_grill.md` (D1–D12)
- **Developer answers:** OQ-1 to OQ-21 (plan §4.1)
- **Architecture decisions:** `plans/0005-architecture_decisions.md`
- **Shared implementation notes:** `plans/0005-implementation_notes.md` (created by later stages;
  holds the CP-A, CP-B, and CP-C records, plan §8)
- **Created:** 2026-12-25 by the implementation-architect stage (first run; no earlier record
  existed)
- **Status:** **Ready for implementation.** No task is blocked.

This file is the handoff contract between the stub creator, the implementation generator, the
reviewer, and the reviser. It turns the plan §8 tasks (T1–T12C, CP-A to CP-C, TF1, TF2) into
17 implementation tasks. Because a new node class or enumerator must get its final handling in
every exhaustive `switch` and `evaluate` override in the same task (plan §8 "Green at every
step"), each new construct is one vertical slice from the lexer and AST through the parser,
validator, and evaluator, as plan §8 permits. No task crosses a part boundary. Every task traces
to plan sections and §9 test IDs. Nothing here adds behavior or scope beyond the plan.

## Progress values and rules
- **Field values.**

  | Field | Allowed values | Initial value |
  |---|---|---|
  | `Stub and tests` | `Pending`, `In progress`, `Done` | `Pending` |
  | `Implementation` | `Pending`, `In progress`, `Done` | `Pending` |
  | `Review` | `Pending`, `In progress`, `GO`, `NO-GO` | `Pending` |
  | `Revision` | `Not required`, `Pending`, `Done` | `Not required` |
- **Completed dependency.** A dependency is complete only when its `Stub and tests` and
  `Implementation` fields are `Done` and its `Review` field is `GO`. Do not start a task until
  every task in its `Dependencies` field is complete.
- **Who updates what.** This record is the handoff contract. Each agent updates only its own
  progress field for the selected task:
  - the stub creator updates `Stub and tests`;
  - the generator updates `Implementation`;
  - the reviewer updates `Review`;
  - the reviser updates `Revision`.

  No agent changes a task's scope, requirements, or acceptance criteria during implementation.
  - File lists are guidance, not limits (plan §8). A task also edits any other file that its
    enumerators, node classes, or behavior require, such as an exhaustive `switch` that the scope
    does not name.
  - Agents decide every C++ implementation detail (`AGENTS.md` Decision Ownership), including
    names, switch structure, `clang-tidy` fixes, and the test-expectation updates that the plan
    implies. Record each decision in `plans/0005-implementation_notes.md`.
  - Escalate to the developer only a question about Philios language behavior that the plan and
    the current code leave undefined.
- **Checkpoint and non-code tasks.** Tasks 6, 8, 15, 16, and 17 add no source code. For them,
  `Stub and tests` is set to `Done` when the task has nothing to stub, and `Implementation` is
  set to `Done` when the checks or edits are complete.
- **Task numbers.** Task numbers are stable. On a re-run, preserve the recorded progress. Change a
  task only if the approved plan changes or a developer decision is recorded, and record the
  change in "Change log".
- **Order.** Numeric order is a valid dependency order. The `Dependencies` field is the contract.
  Part A is tasks 1–6, Part B is tasks 7–8, Part C is tasks 9–15, and the final tasks are 16
  (TF1) and 17 (TF2). No Part B task starts before task 6 (CP-A) passes, and no Part C task
  starts before task 8 (CP-B) passes (OQ-21).
- **Gates for every task (plan §8, AC-4, `AGENTS.md` Verification).** Every task must meet them on
  its own, in dependency order:
  - The build is warning-free under `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`.
  - `clang-tidy` (`cert-*`, `bugprone-*`, warnings as errors) reports no finding. Any suppression
    needs a comment that cites the rule and the reason.
  - The full suite passes in the Debug (`build/`) and ASan/UBSan (`build-asan/`) builds. Use
    `.github/scripts/philios-build-all` and read its JSON summary.
  - **No placeholder routes.** A task that adds an enumerator (`TokenKind`, `NodeKind`,
    `BinaryOperator`, `RuntimeErrorKind`) or a node class also gives every exhaustive `switch`
    on it, every `evaluate` override, and every visitor it breaks their final handling in the
    same task (see "Switch inventory"). Do not add `default:` labels, `case` labels that throw
    `InternalError` until a later task replaces them, or `evaluate` definitions that throw.
    - Allowed (final code, not a placeholder): adding a new kind to an existing group of `case`
      labels for kinds that can never reach that `switch`, as `validator.cpp` already does.
    - Existing `default:` labels stay as they are.
  - Every existing unit and CLI test passes unchanged (AC-2), except the tests listed in "AC-2
    update allocation". Each of those is updated only by the task named there. If a task finds
    another affected existing test, it reports it in the implementation notes and in its review
    rather than changing the test's intent.
  - **Test placement (plan §8, §9.0).** Each new test case, unit or CLI, is written in the task
    that completes the last behavior the case depends on. A §9 test ID whose cases need several
    tasks is split across them. Each task's "Stub and unit-test work" lists its cases. Part A
    loop counters use `!=`, not `<` (plan §9.0).
  - Unit tests use Catch2 and mirror `src/` under `tests/unit/`. CLI cases use
    `tests/cli/cases/t5_*.phil` fixtures registered in `tests/cli/cli_cases.cmake`. A CLI case
    checks class, line, column, exit status, and stdout, and the message text where plan §5 gives
    it.
- **Preservation.** Change only the lines a task requires. Don't delete, reorder, rename,
  regroup, re-indent, or reformat existing content unless the plan names that exact change.
- **Boundaries (AC-6).**
  - Only `src/`, `tests/`, `CMakeLists.txt`, `docs/language-users/**` (and `docs/index.md` if a
    page is added), and the pipeline records `plans/0005-<record>.md` may change.
  - Don't edit `AGENTS.md`, `docs/language_rules.md`, `plans/0005.md`, `plans/0005_grill.md`,
    `plans/0005_review.md`, or any earlier plan or its records (OQ-10, OQ-20).
  - Don't add dependencies. Don't add a signal handler, an interrupt flag, a loop or run-time
    limit, or any global or `static` mutable state.
  - Don't implement anything the plan excludes (§2.2): `break`, `continue`, `for`, `&&`, `||`,
    truthiness, `String` ordering, implicit number-to-`String` conversion, other casts.
  - Use only a direct Bash tool inside the Linux environment. Never use `wsl.exe`, PowerShell,
    `cmd.exe`, Cygwin, or Git for Windows Bash. Don't access the network or run mutating `git`
    commands.

## Summary

| Task | Part | Plan tasks | Title | Dependencies |
|---|---|---|---|---|
| 1 | A | T1 | Lexer: reserved words `then`, `while`, and `bound` | None |
| 2 | A | T8A | Errors: `RuntimeErrorKind::ConditionType` | None |
| 3 | A | T2, T3, T6, T9, T12A (parts) | `bound` statements and block scopes, end to end | 1 |
| 4 | A | T2, T3, T6, T9, T12A (parts) | `if`/`elseif`/`else` and conditions, end to end | 2, 3 |
| 5 | A | T2, T3, T6, T9, T12A (parts) | The `while` loop, end to end, with the Part A cross-statement and interrupt tests | 4 |
| 6 | A | CP-A | Checkpoint A | 1, 2, 3, 4, 5 |
| 7 | B | T2B, T4, T7B, T10, T12B | The ternary expression, end to end | 6 |
| 8 | B | CP-B | Checkpoint B | 7 |
| 9 | C | T8C | Errors: `RuntimeErrorKind::CastType` | 8 |
| 10 | C | T11 (part) | Numeric conversions | 8 |
| 11 | C | T11A (part) | Exact mixed comparison and concatenation length check | 8 |
| 12 | C | T2C, T5, T7C, T11, T12C (parts) | Casts, end to end | 9, 10 |
| 13 | C | T5A, T7C, T11A, T12C (parts) | Comparison operators, end to end | 11, 12 |
| 14 | C | T5A, T7C, T11A, T12C (parts) | Concatenation `.`, end to end, with the functional test | 11, 12, 13 |
| 15 | C | CP-C | Checkpoint C | 9, 10, 11, 12, 13, 14 |
| 16 | Final | TF1 | Documentation | 15 |
| 17 | Final | TF2 | Final verification | 16 |

AC-1 (every §5 condition has a test with the listed class, location, and exit status) is met
collectively by tasks 1–14. Tasks 6, 8, and 15 confirm it for their part, and task 17 confirms
it for the whole plan.

## Plan task coverage
Every piece of every plan §8 task is assigned to exactly one task.

| Plan task | Piece | Task |
|---|---|---|
| T1 | Everything (reserved words, token kinds, reserved-word tests) | 1 |
| T2 | `BoundStmt` | 3 |
| T2 | `IfStmt` | 4 |
| T2 | `WhileStmt` | 5 |
| T3 | `suite`, `boundStmt`, M3, M4, module-level `bound`; nesting through `parseBlock` | 3 |
| T3 | `ifStmt`, `elseif`/`else` recognition after `Dedent`, M1, M2, M5, M6, module-level `if`/`elseif`/`else` | 4 |
| T3 | `whileStmt`, its M1 and module-level rows | 5 |
| T6 | Per-block scope stack, visibility, duplicates, DA3 and OQ-6 rules, OQ-18 check order, return-after-return in every block, straight-line constant tracking in `bound` | 3 |
| T6 | Condition rule (§4.5, OQ-5) for `if`/`elseif`; three-state nullable-constant tracking and the `if` rule (§4.11) | 4 |
| T6 | Condition rule for `while`; the loop rule of §4.11 | 5 |
| T8A | Everything | 2 |
| T9 | `BoundStmt` evaluation, new `Environment` per suite, completion propagation | 3 |
| T9 | `IfStmt` evaluation with the runtime condition check | 4 |
| T9 | `WhileStmt` evaluation | 5 |
| T12A | Part A CLI cases, each in the task that completes its last behavior; T5-NEST-11; T5-WHILE-3 (`tests/unit/cli/interrupt_test.cpp`) | 3, 4, 5 (listed in each task) |
| CP-A | Everything | 6 |
| T2B, T4, T7B, T10, T12B | Everything | 7 |
| CP-B | Everything | 8 |
| T2C | Everything | 12 |
| T5 | Everything, including T5-NEST-10 | 12 |
| T5A | `<`, `<=`, `>`, `>=` tokens; negative-literal positions after them and after `if`, `elseif`, `while`, `then`, `else`; comparison `BinaryOperator` enumerators; `comparison` level; chaining error (M14); comparison rows of §5.2; the comparison and keyword parts of T5-LEX-2 and T5-LEX-3 | 13 |
| T5A | `.` token and its `Float` literal rule; negative-literal position after `.`; the `.` enumerator; `.` at level 7; `.` rows of §5.2; the `.` parts of T5-LEX-2 and T5-LEX-3 | 14 |
| T7C | Cast static type, operand checks, casts in module-level initializers | 12 |
| T7C | Comparison operand checks (M15), static type, comparisons in module-level initializers | 13 |
| T7C | `.` operand checks (M16), static type, `.` in module-level initializers | 14 |
| T8C | Everything | 9 |
| T11 | Pure conversion functions, new `conversion.{hpp,cpp}`, `conversion_test.cpp` | 10 |
| T11 | `CastExpr` evaluation | 12 |
| T11A | Pure exact mixed-comparison helper (T5-CMP-6); pure concatenation length check (T5-CAT-4); `-fsanitize=float-cast-overflow` if needed | 11 |
| T11A | Comparison evaluation | 13 |
| T11A | Concatenation evaluation with the length check | 14 |
| T12C | Part C CLI cases, each in the task that completes its last behavior; T5-FUNC-1, T5-FUNC-2 | 12, 13, 14 (listed in each task) |
| CP-C | Everything | 15 |
| TF1 | Everything | 16 |
| TF2 | Everything | 17 |

## Switch inventory
Checked with `grep` against `src/` and `tests/` on 2026-12-25. Line numbers shift as tasks edit
these files. Each task greps again for the switches on the enums it extends before it finalizes
its edits.

| Enum or class | Exhaustive `switch` with no `default:`, or other required handling | Task that extends it |
|---|---|---|
| `NodeKind` and new node classes | `validator.cpp`: `moduleItemNameLocation`, `moduleItemName`, the module-item and statement switches, `validateExpressionInFunction`, `validateModuleInitializerExpression`, and the module-level item switch; each new class's `kind()`, destructor, and `detachChildren` (`ast.cpp`); each new class's `evaluate` override (`evaluate.cpp`). `module.cpp` `Module::load` has `default:` labels and needs a change only if its behavior requires one. | 3 (`BoundStmt`), 4 (`IfStmt`), 5 (`WhileStmt`), 7 (`ConditionalExpr`), 12 (`CastExpr`) |
| `BinaryOperator` | `validator.cpp` switches on `binary.op()` (function bodies and module initializers) and the arithmetic helpers that switch on the operator; `BinaryExpr::evaluate` and the operator helpers in `evaluate.cpp` | 13 (`<`, `<=`, `>`, `>=`), 14 (`.`) |
| `TokenKind` | No exhaustive switch. The parser's switches keep their existing `default:` labels. The lexer's negative-literal position predicate (`lexer.cpp`) lists the positions explicitly. | 1, 13, 14 |
| `RuntimeErrorKind` | No exhaustive switch in `src/` or `tests/`. `errors_test.cpp` checks each new kind. | 2 (`ConditionType`), 9 (`CastType`) |
| `TypeName` | Not extended. Casts reuse the existing type words; `runtimeTypeMask` and `matchesDeclaredType` are unchanged unless a cast needs them. | none |

## AC-2 update allocation
Each existing test whose result the plan changes is updated in the task in which its new result
first holds, and passes with its old expectation before that task. Fixtures are kept.

| Existing test | New expected result | Task |
|---|---|---|
| `tests/unit/frontend/lexer/lexer_test.cpp`, the reserved-word table(s) (for example "T-LEX-10 every reserved word lexes as its keyword", whose `static_assert` pins the table size) | `then`, `while`, and `bound` are added with their token kinds; the reserved-word count rises from 42 to 45 (CH2) | 1 |
| `lexer_test.cpp`, "T4-FLT-LEX-6 a . outside a Float literal is unexpected character at the ." | A lexer-only test of the token streams: `.5` is `.`, `5`; `1 .5` is `1`, `.`, `5`; `1.5.2` is `1.5`, `.`, `2` (AC-2); the test title is updated to match | 14 |
| `tests/cli/cases/t4_flt_lex_6_leading_dot.phil` (`tests/cli/cli_cases.cmake`) | `.5` as a return value in `main`: syntax error `invalid expression` at the `.` (exit 65) | 14 |
| `tests/cli/cases/t4_flt_lex_6_space_before_dot.phil` | `1 .5`: declaration error `operand of . must be String` at the `1` (exit 65) | 14 |
| `tests/cli/cases/t4_flt_lex_6_second_dot.phil` | `1.5.2`: declaration error `operand of . must be String` at the `1.5` (exit 65) | 14 |
| The `lex_10_if_*`, `lex_10_elseif_*`, and `lex_10_else_*` CLI cases (reserved words as a function or parameter name) | Unchanged: still the reserved-word syntax error at the word. They must pass in every task. | none |

Task 14 confirms the exact line and column of each `t4_flt_lex_6_*` fixture from its source text
before it updates the registration.

## Task 1: Lexer: reserved words `then`, `while`, and `bound`
- **Plan references:**
  - §8 T1; §3 CH2; §4.2 (new reserved words); §5.1; §5.2 (row 1)
  - Tests: T5-LEX-1; AC-2 (the reserved-word part)
- **Dependencies:** None
- **Scope:**
  - **Files:** `src/frontend/lexer/token.hpp`, `src/frontend/lexer/lexer.cpp`,
    `tests/unit/frontend/lexer/lexer_test.cpp`, new `tests/cli/cases/t5_lex_1_*.phil`,
    `tests/cli/cli_cases.cmake` (new registrations only).
  - Three new token kinds, one for each of `then`, `while`, and `bound`, added to the
    reserved-word table. `if`, `elseif`, and `else` keep their token kinds.
- **Implementation objective:**
  - `then`, `while`, and `bound` lex as their keywords. `thenx`, `whiles`, and `bounded` lex as
    identifiers.
  - In a name position (function, parameter, `let`, `const`, or `symbol` name), each is the
    existing reserved-word syntax error at the word, through the parser's existing handling of
    a non-`Identifier` token there.
  - No other lexer behavior changes.
- **Stub and unit-test work:**
  - Stubs: the three token kinds in `token.hpp` (names are a later-stage detail).
  - `lexer_test.cpp`: T5-LEX-1 lexer part (the three keywords and the three identifiers); the
    AC-2 update of the reserved-word table and its size.
  - CLI: T5-LEX-1 `let then: Integer = 1`, `function while(): Integer:`, and `symbol bound`,
    each a syntax error at the word with exit 65 and empty stdout.
- **Acceptance criteria:**
  - All listed tests pass. Every other existing lexer test and CLI case passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 2: Errors: `RuntimeErrorKind::ConditionType`
- **Plan references:**
  - §8 T8A; §3 CH5; §5.0 M12; §5.4 (row `ConditionType`)
- **Dependencies:** None
- **Scope:**
  - **Files:** `src/common/errors.{hpp,cpp}`, `tests/unit/common/errors_test.cpp`.
  - The new enumerator `RuntimeErrorKind::ConditionType`, documented with its message
    `condition must be Boolean`, following the existing enumerator comments.
- **Implementation objective:**
  - The kind exists and can be constructed and reported in the existing runtime diagnostic
    format. The evaluator raises it in tasks 4, 5, and 7.
- **Stub and unit-test work:**
  - Stubs: the enumerator.
  - `errors_test.cpp`: a `RuntimeError` with kind `ConditionType`, a location, and the message
    `condition must be Boolean` keeps its kind, location, and message and is reported in the
    existing runtime diagnostic format, following the existing tests for the plan 0004 kinds.
- **Acceptance criteria:**
  - The listed test passes. Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 3: `bound` statements and block scopes, end to end
- **Plan references:**
  - §8 T2, T3, T6, T9, T12A (the `bound` and block-scope pieces)
  - §3 CH3; §4.3 (`statement`, `boundStmt`, `suite`, `block`); §4.4 (all); §4.8; §4.11 (last
    bullet: `bound` writes count like straight-line code); §4.12; §4.14 (Blocks); §4.16 (AST,
    AST destruction, Validator, Evaluator); §5.2 (`bound` rows, M3, M4, `expected indented
    block`, `empty block`, module-level `bound`); §5.3 (scope rows); §6.1; §6.2; §6.4
  - Tests: T5-PARSE-2 (`bound:` part); T5-PARSE-3 (`bound` with no `:`, `bound: pass`, `bound:`
    with no indented block, module-level `bound`); T5-NEST-1 (`bound` part); T5-NEST-8 (Part A:
    `BoundStmt` nested through its block); T5-SCOPE-1, -3, -4, -5, -6, -7, -9 (with `bound`
    suites); T5-BOUND-1; T5-CONST-1 (`bound` part)
- **Dependencies:** 1
- **Scope:**
  - **Files:** `src/frontend/ast/ast.{hpp,cpp}`, `src/frontend/parser/parser.{hpp,cpp}`,
    `src/analysis/semantic_analyzer/validator.{hpp,cpp}`, `src/runtime/evaluator/evaluate.cpp`
    (and `src/runtime/evaluator/module.cpp` only if required), the matching unit tests
    `tests/unit/frontend/ast/ast_test.cpp`, `tests/unit/frontend/parser/parser_test.cpp`,
    `tests/unit/analysis/semantic_analyzer/validator_test.cpp`,
    `tests/unit/runtime/evaluator/evaluate_test.cpp`, new `tests/cli/cases/t5_*.phil`,
    `tests/cli/cli_cases.cmake` (new registrations only).
  - AST: `BoundStmt` (block; located at `bound`) with its `NodeKind`, accessors, explicit
    iterative destructor, and `detachChildren` (§4.16).
  - Parser: the `suite` rule (a `Newline` and a block through the existing `parseBlock`, one
    nesting level at its `Indent`) and `boundStmt`. M3 `expected : after bound` at the token
    after `bound`; M4 `expected newline after :` at the first token after the `:`; the existing
    `expected indented block`, `empty block`, and module-level messages.
  - Validator: the per-block scope stack and innermost-first resolution; per-suite check order
    (OQ-18); duplicates in a block; the DA3 rule in every block; the OQ-6 rule (no name visible
    from an enclosing block or the function scope, including a parameter); assignment to an
    enclosing `let` or parameter; return-after-return in every block (§4.12); nullable-constant
    writes in a `bound` suite tracked like straight-line code (§4.11).
  - Evaluator: `BoundStmt` runs its block once in a new `Environment` whose enclosing scope is
    the current environment, held by an owning local for the whole suite; plan 0001 D5
    completion propagation, so `return` leaves the suite and ends the function.
- **Implementation objective:**
  - `bound:` and its suite parse, validate, and run as §4.8 and §4.4 state. A name declared in
    the suite is not visible after it (`undefined identifier` at the use).
  - The block-scope machinery is general enough for the `if`, `elseif`, `else`, and `while`
    suites of tasks 4 and 5, which reuse it.
  - Destroying a `BoundStmt` directly as a root, through a parent's worklist, or as a partial
    tree after a syntax error uses bounded native stack.
- **Stub and unit-test work:**
  - Stubs: the `BoundStmt` class and `NodeKind` enumerator; the parser entry points for
    `boundStmt` and `suite`.
  - `ast_test.cpp`: T5-NEST-8 Part A, `BoundStmt` nested 200,000 deep through its block,
    destroyed by resetting the root's `std::unique_ptr` (ASan, no stack overflow).
  - `parser_test.cpp`: `bound:` produces a `BoundStmt` with its location (T5-PARSE-2 part); the
    `bound` rows of T5-PARSE-3; 255 nested `bound` suites parse and 256 fail with
    `nesting exceeds parser limit` at the suite that would open level 257 (T5-NEST-1 part).
  - `validator_test.cpp`: T5-SCOPE-3, -4, -5, -6 (parameter, function-scope `let`, enclosing
    block, sibling suites, re-declaration after an ended suite), and the OQ-18 check order on a
    `bound` suite; the `bound` part of T5-CONST-1 (written once in a `bound` suite and again
    after it is `cannot assign to constant`); a statement after `return` in a `bound` suite.
  - `evaluate_test.cpp`: T5-BOUND-1 (runs once, `return` inside it returns); T5-SCOPE-7
    (assigning an enclosing `let` and a parameter from nested suites); T5-SCOPE-9 (a value
    assigned to an enclosing variable stays alive after the scope is released, ASan clean).
  - CLI: T5-SCOPE-1 (the draft's `bound` example: `undefined identifier` at 7:10, exit 65, empty
    stdout); T5-BOUND-1; T5-SCOPE-4, -5, -6 representative cases with `bound`; T5-PARSE-3
    `bound` rows; T5-NEST-1 `bound` part.
- **Acceptance criteria:**
  - All listed tests pass. Every existing test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 4: `if`/`elseif`/`else` and conditions, end to end
- **Plan references:**
  - §8 T2, T3, T6, T9, T12A (the `if` and condition pieces)
  - §3 CH1 (statement part), CH6; §4.3 (`ifStmt`; `if` at the start of a statement; `elseif`
    and `else` recognition); §4.5; §4.6; §4.11; §4.12; §4.14 (Conditions, `elseif` chains);
    §4.16; §5.0 M1, M2, M4, M5, M6, M11, M12; §5.2 (`if`/`elseif`/`else` rows); §5.3
    (condition rows, constants); §5.4 (`ConditionType`, `ConstantReassignment`); §6.1
    (`elseif` chains)
  - Tests: T5-PARSE-1; T5-PARSE-3 (`if:`, `if c`, `if c: pass`, `if c:` with no indented block,
    `else:` with no `if`, `elseif c:` after an `else` suite, `else if c:`, module-level `if`,
    `elseif`, `else`); T5-NEST-1 (`if` part); T5-NEST-4 (`if` and `elseif` conditions);
    T5-NEST-5; T5-NEST-8 (Part A: the four `IfStmt` trees); T5-NEST-9 (Part A: the
    100,000-clause `elseif :` case); T5-SCOPE-2 (`if`, `elseif`, `else`); T5-SCOPE-10;
    T5-COND-1, -2, -3 (`if` and `elseif` cases without a ternary or `<`); T5-COND-4 (`IfStmt`);
    T5-IF-1 to T5-IF-4; T5-CONST-1 (`if` parts)
- **Dependencies:** 2, 3
- **Scope:**
  - **Files:** as task 3 (AST, parser, validator, evaluator, and their unit tests), new
    `tests/cli/cases/t5_*.phil`, `tests/cli/cli_cases.cmake` (new registrations only).
  - AST: `IfStmt` (an ordered, non-empty list of condition and block pairs and an optional
    `else` block; located at `if`) with its `NodeKind`, accessors, explicit iterative destructor,
    and `detachChildren` covering every pair and the `else` block (§4.16).
  - Parser: `ifStmt`; `elseif` and `else` read in a loop directly after the `Dedent` that closes
    an `if` or `elseif` suite at the same indentation; M1, M2 (including `else if c:` at the
    `if`), M5, M6, and the existing `invalid expression` for a missing condition.
  - Validator: the condition rule of §4.5 (D3, OQ-5), including `symbol not allowed here` for a
    bare symbol; the three-state nullable-constant tracking of §4.11 (OQ-7) and its `if` rule;
    each suite as a new block (task 3 machinery); the `elseif` chain walked in a loop.
  - Evaluator: conditions evaluated in order into an owning local and checked (`ConditionType`
    at the condition's first byte with `condition must be Boolean`); the first `true` suite runs
    in a new `Environment`; `else` runs otherwise; the chain is walked in a loop; completion
    propagation.
- **Implementation objective:**
  - `if`/`elseif`/`else` behave as §4.6. Conditions behave as §4.5.
  - A write to a *definitely assigned* nullable constant is `cannot assign to constant`; a write
    to a *possibly assigned* one passes validation and is checked by the existing runtime
    `ConstantReassignment`.
  - No C++ recursion per `elseif` clause in the parser, validator, evaluator, or destructor.
- **Stub and unit-test work:**
  - Stubs: the `IfStmt` class and `NodeKind` enumerator; the parser entry point for `ifStmt`.
  - `ast_test.cpp`: T5-NEST-8 Part A, `IfStmt` nested through the block of its first pair,
    through the block of its last pair, and through its `else` block, and one `IfStmt` with
    200,000 pairs and an `else` block.
  - `parser_test.cpp`: T5-PARSE-1; the listed T5-PARSE-3 rows; T5-NEST-1 (`if` part); T5-NEST-4
    (parse side); T5-NEST-5 (parse); T5-NEST-9 Part A (100,000 `elseif` clauses ending
    `elseif :` report `invalid expression` at the `:` with no stack overflow or leak).
  - `validator_test.cpp`: T5-COND-2 and T5-COND-3 `if`/`elseif` cases (`if n:`, `if q:`,
    `if o:`, `if null:`, `if "true":`, `if check():`, bare symbol); T5-SCOPE-2 (`if`, `elseif`,
    `else`); T5-SCOPE-10; T5-NEST-5 (validate); T5-CONST-1 `if` parts; T5-IF-3.
  - `evaluate_test.cpp`: T5-COND-4 (`IfStmt` on an unvalidated AST whose condition evaluates to
    an `Integer` raises `ConditionType`); T5-NEST-5 (evaluate; the last branch is selected);
    T5-IF-1, T5-IF-2, T5-IF-4.
  - CLI: T5-PARSE-3 `if` rows; T5-NEST-1 `if` part; T5-NEST-5 (the longest `elseif` list that
    fits in 2 MiB); T5-SCOPE-2 (`if`/`elseif`/`else`); T5-SCOPE-10 (`duplicate declaration` at
    5:13; with the second `let b` removed, `type mismatch` at line 3); T5-COND-1 (`if b:`,
    `if !b:`, `if n == 1:`, `if (n == 1):`); T5-COND-2 and T5-COND-3 `if` cases; T5-IF-1 to
    T5-IF-4; T5-CONST-1 `if` parts (`ConstantReassignment` only when both writes run; both `if`
    and `else` writes then another write is `cannot assign to constant`).
- **Acceptance criteria:**
  - All listed tests pass. Every existing test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 5: The `while` loop, end to end, with the Part A cross-statement and interrupt tests
- **Plan references:**
  - §8 T2, T3, T6, T9, T12A (the `while` pieces, the Part A cases that need all three
    statements, T5-NEST-11, and T5-WHILE-3)
  - §2.2 (no signal handling, no loop limit); §4.3 (`whileStmt`); §4.4 (fresh scope each
    iteration); §4.5; §4.7; §4.11 (the loop rule); §4.14 (Iteration); §4.16; §5.2 (`while`
    rows); §6.2 (iteration, interrupts, deep unwinding)
  - Tests: T5-PARSE-2 (`while c:` and `while (c):`); T5-PARSE-3 (`while` at end of line,
    module-level `while`); T5-NEST-1 (`while` part and the mix); T5-NEST-4 (`while`
    conditions); T5-NEST-8 (Part A: `WhileStmt` nested through its block; the chain that cycles
    `IfStmt`, `WhileStmt`, and `BoundStmt`); T5-NEST-9 (Part A: 255 nested suites cycling `if`,
    `while`, and `bound` with the innermost line `if c`); T5-NEST-11; T5-SCOPE-2 (`while`);
    T5-SCOPE-8; T5-COND-1 (`while b != false:`), T5-COND-2 (`while 1:`), T5-COND-3
    (`while check():`), T5-COND-4 (`WhileStmt`), T5-COND-5; T5-WHILE-1, T5-WHILE-2,
    T5-WHILE-3; T5-CONST-1 (`while` part)
- **Dependencies:** 4
- **Scope:**
  - **Files:** as task 3, plus new `tests/unit/cli/interrupt_test.cpp` registered like the other
    unit tests with a CTest `TIMEOUT` of 10 seconds (`CMakeLists.txt` only if registration or the
    timeout needs it), new `tests/cli/cases/t5_*.phil`, `tests/cli/cli_cases.cmake` (new
    registrations only).
  - AST: `WhileStmt` (condition and block; located at `while`) with its `NodeKind`, accessors,
    explicit iterative destructor, and `detachChildren` (§4.16).
  - Parser: `whileStmt`, with M1 and the existing `invalid expression` for a missing condition.
  - Validator: the condition rule for `while`; the §4.11 loop rule (a write in the body makes the
    constant *possibly assigned* at the start of the body and after the loop).
  - Evaluator: one C++ loop; the condition is evaluated into an owning local and checked before
    every iteration and once more when it fails; each iteration runs the body in a new
    `Environment` and releases it and its evaluation-depth steps before the next; `return` ends
    the loop and the function.
  - No signal handler, no interrupt flag, no change to the `SIGINT` disposition, and no
    iteration limit.
- **Implementation objective:**
  - `while` behaves as §4.7. Memory and evaluation depth do not grow with the iteration count.
  - A `return` or runtime error at the deepest accepted suite releases every block environment
    on the way out (§6.2 Deep unwinding).
  - A nonterminating loop ends by `SIGINT` with the default OS behavior.
- **Stub and unit-test work:**
  - Stubs: the `WhileStmt` class and `NodeKind` enumerator; the parser entry point for
    `whileStmt`; the test file `interrupt_test.cpp`.
  - `ast_test.cpp`: T5-NEST-8 Part A, `WhileStmt` nested through its block and the chain that
    cycles `IfStmt`, `WhileStmt`, and `BoundStmt` (200,000 deep).
  - `parser_test.cpp`: T5-PARSE-2 (`while c:` and `while (c):` give the same `WhileStmt` apart
    from locations); the `while` rows of T5-PARSE-3; T5-NEST-1 (`while` and the mix);
    T5-NEST-4 (`while`); T5-NEST-9 Part A (255 nested suites cycling `if`, `while`, and `bound`,
    innermost `if c`, report `expected : after condition` at the newline that ends that line).
  - `validator_test.cpp`: T5-COND-2 `while 1:`; T5-COND-3 `while check():`; T5-SCOPE-2
    (`while`); T5-CONST-1 `while` part (passes validation).
  - `evaluate_test.cpp`: T5-COND-4 (`WhileStmt` on an unvalidated AST); T5-WHILE-1; T5-WHILE-2
    (1,000,000 iterations, no growth in live environments); T5-NEST-11 (live `Environment`
    count before and after the return and the caught runtime error is equal, and the returned
    `String` is still alive and equal to `"deep"`).
  - `interrupt_test.cpp`: T5-WHILE-3 exactly as §9.5 states (fresh `mkdtemp` directory; the
    child sets `SIGINT` to `SIG_DFL` before running the interpreter; the parent reads `started`,
    sends `SIGINT`, closes its write ends, drains the pipe, waits, and requires `WIFSIGNALED`
    with `WTERMSIG == SIGINT`; single-threaded at `fork`, following
    `tests/unit/cli/terminal_device_test.cpp`).
  - CLI: T5-PARSE-3 `while` rows; T5-NEST-1 `while` part and the mix; T5-NEST-11 (return case
    writes `deep`, exit 0; runtime-error case is `AssignmentType` at the `o`, exit 70, empty
    stdout); T5-SCOPE-2 (`while`); T5-SCOPE-8; T5-COND-1 `while b != false:`; T5-COND-2
    `while 1:`; T5-COND-3 `while check():`; T5-COND-5; T5-WHILE-1; T5-CONST-1 `while` part
    (`ConstantReassignment` on the second iteration).
- **Acceptance criteria:**
  - All listed tests pass. Every existing test passes unchanged.
  - Every Part A test of §9.0 now exists in task 1, 3, 4, or 5.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 6: Checkpoint A
- **Plan references:**
  - §8 CP-A and "Checkpoints (OQ-21)"; §2.3; §9.0 (Part A row); AC-1 (Part A rows of §5); AC-2
    (reserved-word part); AC-7
- **Dependencies:** 1, 2, 3, 4, 5
- **Scope:**
  - **Files:** `plans/0005-implementation_notes.md` (record only; create it if it does not
    exist). No source or test change.
  - Run `.github/scripts/philios-build-all` for the Debug and ASan/UBSan builds (`debug` and
    `asan`) with the full suite (no `-R`).
  - Confirm that every Part A test of §9.0 exists in the task this record names, and that every
    Part A row of §5 has a test (AC-1 for Part A).
- **Implementation objective:** Part B starts from a complete, green Part A. A failure is fixed
  within Part A, in the owning task's scope, and the checkpoint is run again.
- **Stub and unit-test work:** none.
- **Acceptance criteria:**
  - Both builds are warning-free and every unit test and CLI case passes, with no failed, skipped,
    or disabled test (`failed_tests` and `not_run_tests` are empty).
  - The result (pass or fail, the builds and commands run, and the test counts) is recorded in
    `plans/0005-implementation_notes.md` under a "CP-A" heading.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 7: The ternary expression, end to end
- **Plan references:**
  - §8 T2B, T4, T7B, T10, T12B
  - §3 CH1 (ternary part); §4.3 (`expression`, `conditional`, an operand is not an
    `expression`); §4.5 (ternary condition); §4.9; §4.13 (ternaries, OQ-9); §4.14 (Ternary);
    §4.16; §5.0 M7, M8; §5.2 (ternary rows, nesting rows); §5.3 (ternary rows); §5.4 (D4 row,
    `EvaluationDepthExceeded`); §6.1; §6.4
  - Tests: T5-PARSE-4, T5-PARSE-5; T5-NEST-2; T5-NEST-8 (Part B); T5-NEST-9 (Part B); T5-TERN-1
    to T5-TERN-7; T5-COND-1 (`if (if b then true else false):`), T5-COND-2
    (`if (if b then true else 1):`, `if n then 1 else 2`), T5-COND-3 (the ternary condition),
    T5-COND-4 (`ConditionalExpr`); T5-MOD-1 (the `N` constant)
- **Dependencies:** 6
- **Scope:**
  - **Files:** `src/frontend/ast/ast.{hpp,cpp}`, `src/frontend/parser/parser.cpp`,
    `src/analysis/semantic_analyzer/validator.cpp`, `src/runtime/evaluator/evaluate.cpp`, the
    matching unit tests, new `tests/cli/cases/t5_*.phil`, `tests/cli/cli_cases.cmake` (new
    registrations only).
  - AST: `ConditionalExpr` (condition, `then` branch, `else` branch; located at `if`) with its
    `NodeKind`, accessors, explicit iterative destructor, and `detachChildren` (§4.16).
  - Parser: `expression := conditional | equality`; `if` where an expression is expected starts
    a ternary; one nesting level per ternary, entered at `if` and released on every path; the
    height rule; M7, M8; `invalid expression` at an ungrouped ternary used as an operand
    (`1 + if …`, `!if …`, `-if …`, `2 ** if …`) and for a missing part; a statement
    `if c then f() else g()` is M1 at `then`; a stray `then` gets the enclosing rule's existing
    message.
  - Validator: the ternary condition (§4.5); the static type of §4.9 (D6 and OQ-8, including
    `?Object`, a shared nullable type, `null`, and *dynamic*); `symbol not allowed here` for a
    bare symbol branch; ternaries in module-level initializers (§4.13).
  - Evaluator: the evaluation-depth guard; the condition evaluated into an owning local and
    checked (`ConditionType`); only the selected branch evaluated; its value is the same object.
- **Implementation objective:**
  - Ternaries behave as §4.9 and §4.13. The existing context checks catch a mismatched branch at
    runtime (D4). `echo(if c then 1 else 2)` is `ArgumentType`.
  - Deep or long ternary input fails at nesting level 257 without stack overflow, and partial
    trees are released without recursion.
- **Stub and unit-test work:**
  - Stubs: the `ConditionalExpr` class and `NodeKind` enumerator; the parser entry point for
    `conditional`.
  - `ast_test.cpp`: T5-NEST-8 Part B (`ConditionalExpr` nested through its condition, its `then`
    branch, and its `else` branch; an `IfStmt` whose condition is the deepest `ConditionalExpr`
    tree).
  - `parser_test.cpp`: T5-PARSE-4; T5-PARSE-5; T5-NEST-2 (parse side, including 100,000 nested
    ternaries on one line); T5-NEST-9 Part B.
  - `validator_test.cpp`: T5-TERN-3; T5-TERN-5; the ternary cases of T5-COND-2 and T5-COND-3;
    T5-NEST-2 (validate 255 nested ternaries); module-level ternaries (T5-MOD-1 `N`).
  - `evaluate_test.cpp`: T5-COND-4 (`ConditionalExpr` on an unvalidated AST); T5-TERN-2;
    T5-NEST-2 (evaluate 255 nested ternaries).
  - CLI: T5-PARSE-5 representative cases; T5-NEST-2; T5-TERN-1 to T5-TERN-7; the ternary cases
    of T5-COND-1, -2, and -3; T5-MOD-1 (`const FLAG: Boolean = true` and
    `const N: Integer = if FLAG then 1 else 2` holds `1`).
- **Acceptance criteria:**
  - All listed tests pass. Every existing test passes unchanged.
  - Every Part B test of §9.0 now exists.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 8: Checkpoint B
- **Plan references:**
  - §8 CP-B and "Checkpoints (OQ-21)"; §9.0 (Parts A and B); AC-1 (Part B rows of §5); AC-7
- **Dependencies:** 7
- **Scope:**
  - **Files:** `plans/0005-implementation_notes.md` (record only). No source or test change.
  - Run `.github/scripts/philios-build-all` for the Debug and ASan/UBSan builds with the full
    suite.
  - Confirm that every Part B test of §9.0 exists and that every Part B row of §5 has a test.
- **Implementation objective:** Part C starts from a complete, green Part B. A failure is fixed
  within Part B and the checkpoint is run again.
- **Stub and unit-test work:** none.
- **Acceptance criteria:**
  - Both builds are warning-free and every unit test and CLI case passes, with no failed, skipped,
    or disabled test.
  - The result is recorded in `plans/0005-implementation_notes.md` under a "CP-B" heading.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 9: Errors: `RuntimeErrorKind::CastType`
- **Plan references:**
  - §8 T8C; §3 CH5; §5.0 M13; §5.4 (row `CastType`)
- **Dependencies:** 8
- **Scope:**
  - **Files:** `src/common/errors.{hpp,cpp}`, `tests/unit/common/errors_test.cpp`.
  - The new enumerator `RuntimeErrorKind::CastType`, documented with its message
    `value cannot be cast to <T>`, where `<T>` is the cast type's spelling.
- **Implementation objective:** The kind exists and is reported in the existing runtime
  diagnostic format. Task 12 raises it.
- **Stub and unit-test work:**
  - Stubs: the enumerator.
  - `errors_test.cpp`: a `RuntimeError` with kind `CastType` and the message
    `value cannot be cast to Integer` keeps its kind, location, and message, following the
    existing tests for the plan 0004 kinds.
- **Acceptance criteria:**
  - The listed test passes. Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 10: Numeric conversions
- **Plan references:**
  - §8 T11 (the pure conversion functions); §4.10 (semantics 2, 3, 4); §4.16 (Conversions);
    §6.3 (`Integer` → `Float`, `Integer` → `String`, `Float` → `String`); OQ-3
  - Tests: T5-CAST-1, T5-CAST-2, T5-CAST-3 (conversion values, unit level)
- **Dependencies:** 8
- **Scope:**
  - **Files:** new `src/runtime/numeric/conversion.{hpp,cpp}`, new
    `tests/unit/runtime/numeric/conversion_test.cpp`, `CMakeLists.txt` (only if needed; sources
    are globbed).
  - Pure functions with no AST or object-model dependency: `Integer` (`std::int64_t`) to decimal
    text, `Float` (`double`) to text, and `Integer` to `double`.
- **Implementation objective:**
  - `Integer` → text: `std::to_chars` into a buffer large enough for `INT64_MIN`; base 10, `-`
    for negative values only, no leading zeros, no separators; no negation of `INT64_MIN`.
  - `Float` → text: `std::to_chars` with `std::chars_format::fixed` and no precision argument
    (shortest round-trip, no exponent); `.0` appended when the result has no `.`; a fixed local
    buffer sized for every finite `double` (about 330 characters); a checked result, with a
    failure reported as `InternalError`, never a truncated string. The function requires a
    finite value that is not `-0.0`.
  - `Integer` → `double`: a plain conversion (round to nearest, ties to even). The caller builds
    the `Float` through the existing `Float` factory (task 12).
  - No `std::to_string`, streams, or locale. No global or `static` mutable state.
- **Stub and unit-test work:**
  - Stubs: the three function declarations in `conversion.hpp` (names are a later-stage
    detail).
  - `conversion_test.cpp`: T5-CAST-1 values (`0`, `1`, `-1`, `42`, `INT64_MAX`, `INT64_MIN`);
    T5-CAST-2 values (`0.0`, `1.0`, `-1.5`, `0.1`, `0.1 + 0.2`, `1.0 / 3.0`, 2^53, 1e21,
    `DBL_MAX`, `-DBL_MAX`, the smallest subnormal), each checked for a `.` with a digit on each
    side, no `e`, and read-back to the same `double` through the existing `Float` literal
    conversion (`src/frontend/lexer/float_literal.*`); T5-CAST-3 values (`0` gives `+0.0`, `-3`,
    2^53 + 1, `INT64_MAX` gives 2^63, `INT64_MIN` gives -2^63), compared bit-exactly.
- **Acceptance criteria:**
  - All listed tests pass. Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 11: Exact mixed comparison and concatenation length check
- **Plan references:**
  - §8 T11A (the pure helpers and the sanitizer option); §4.16 (Comparison and
    concatenation); §4.17 (Operands); §4.18 (Size); §6.2 (Concatenation length); §6.3 (Mixed
    comparison, the five-step contract); OQ-14
  - Tests: T5-CMP-6; T5-CAT-4
- **Dependencies:** 8
- **Scope:**
  - **Files:** `src/runtime/numeric/conversion.{hpp,cpp}` (or a sibling numeric file under
    `src/runtime/numeric/`, per plan T11A), the matching unit test under
    `tests/unit/runtime/numeric/`, `CMakeLists.txt` (only for `-fsanitize=float-cast-overflow`,
    if the configured compiler needs it).
  - A pure function that compares an `std::int64_t` and a finite `double` exactly and returns one
    three-way result (less, equal, greater) for the integer against the float.
  - A pure check of the combined length of two strings against `max_size()` that reports
    overflow as `std::bad_alloc` before any allocation.
  - The ASan/UBSan build (`PHILIOS_SANITIZE`) checks float-to-integer conversions. The configured
    compiler on 2026-12-25 is GCC 13.3, whose `-fsanitize=undefined` does not include
    `float-cast-overflow`, so this task adds `-fsanitize=float-cast-overflow` to the existing
    sanitizer compile and link options unless it finds the option already in effect.
- **Implementation objective:**
  - The comparison follows §6.3 steps 1–5 exactly: `std::isfinite` check (`InternalError` on
    failure); `t = std::trunc(f)`; `t >= 9223372036854775808.0` means every `Integer` is less;
    `t < -9223372036854775808.0` means every `Integer` is greater; `static_cast<std::int64_t>(t)`
    only inside the half-open guard; then the integer comparison, or the sign of `f - t`. No
    `static_cast<double>(INT64_MAX)` or `<= INT64_MAX` bound.
  - The length check uses `left.size() > max_size() - right.size()` and never throws
    `std::length_error` or wraps a length.
- **Stub and unit-test work:**
  - Stubs: the two helper declarations and the three-way result type (names are a later-stage
    detail).
  - Unit tests: T5-CMP-6 (every listed pair, the three-way result and all four operators in both
    operand orders, each expected result written as a literal, no UBSan report); T5-CAT-4 (the
    length check reports `std::bad_alloc`, not `std::length_error`, when the combined length
    would exceed `max_size()`, without allocating that much).
- **Acceptance criteria:**
  - All listed tests pass in Debug and in the ASan/UBSan build with float-cast-overflow checking
    in effect.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 12: Casts, end to end
- **Plan references:**
  - §8 T2C, T5, T7C (casts), T11 (`CastExpr` evaluation), T12C (cast cases)
  - §3 CH4, CH7; §4.3 (`unary`, `notOperand`, `negOperand`, `cast`, `castOperand`, `castType`;
    the `(` of a cast; prefix run; exponent position); §4.10; §4.13 (casts, OQ-9); §4.14 (Cast);
    §4.16; §5.0 M9, M10, M13; §5.2 (cast rows, nesting rows); §5.3 (cast rows); §5.4
    (`CastType`); §6.1 (mixed prefix runs); §6.3; §6.4
  - Tests: T5-PARSE-6, T5-PARSE-7; T5-NEST-3; T5-NEST-6; T5-NEST-8 (Part C: `CastExpr` nested
    through its operand); T5-NEST-10; T5-CAST-1 to T5-CAST-9 (evaluation and CLI parts);
    T5-MOD-1 (the `LABEL` constant)
- **Dependencies:** 9, 10
- **Scope:**
  - **Files:** `src/frontend/ast/ast.{hpp,cpp}`, `src/frontend/parser/parser.cpp`,
    `src/analysis/semantic_analyzer/validator.cpp`, `src/runtime/evaluator/evaluate.cpp`, the
    matching unit tests, new `tests/cli/cases/t5_*.phil`, `tests/cli/cli_cases.cmake` (new
    registrations only).
  - AST: `CastExpr` (the target `TypeName` and the operand; located at `(`) with its `NodeKind`,
    accessors, explicit iterative destructor, and `detachChildren` (§4.16).
  - Parser: cast-start detection in operand position (`(` followed by a type word, `?`, or
    `Object`); the cast in the existing iterative prefix loop with `!` and unary `-`; one
    nesting level per cast at its `(`; the height rule; M9 at the `?` or `Object`; M10; the
    existing `invalid expression` for a missing operand and for a cast in the `**` exponent;
    `invalid statement` for a statement that starts with a cast.
  - Validator: the cast's static type is `T`; the operand is checked like any expression; a bare
    symbol operand is `symbol not allowed here`; no rejection because of the type pair; casts in
    module-level initializers.
  - Evaluator: the evaluation-depth guard; the operand evaluated once into an owning local;
    same-type casts return the same object; `Integer` → `String`, `Float` → `String`, and
    `Integer` → `Float` through task 10's functions and the existing object factories; every
    other pair raises `CastType` at the operand's first byte with `value cannot be cast to <T>`.
- **Implementation objective:**
  - Casts parse, validate, and evaluate as §4.10. `echo((String) n)` prints a number (CH7).
  - Deep cast runs and mixed prefix runs fail at level 257 without stack overflow or leak.
- **Stub and unit-test work:**
  - Stubs: the `CastExpr` class and `NodeKind` enumerator; the parser's cast-start predicate.
  - `ast_test.cpp`: T5-NEST-8 Part C (`CastExpr` nested 200,000 deep through its operand);
    T5-NEST-6 (the deepest T5-NEST-1 program and a deeply nested `if` holding ternaries and
    casts, destroyed without recursion per node).
  - `parser_test.cpp`: T5-PARSE-6; T5-PARSE-7; T5-NEST-3 (including 100,000 casts on one line);
    T5-NEST-10 (function body and module-level initializer, and the 100,000-token line).
  - `validator_test.cpp`: T5-CAST-6; T5-CAST-7 (`(String) i + 1` is
    `operand of + must be Integer or Float` at the `(`); module-level casts.
  - `evaluate_test.cpp`: T5-CAST-3 bit-exact values through the pipeline; T5-CAST-4 identity
    (`(Function) f == f`, `(Symbol) t == t`); T5-CAST-5; T5-CAST-8.
  - CLI: T5-CAST-1 (`echo((String) 42)` writes `42`), T5-CAST-2, T5-CAST-4, T5-CAST-5 (each
    invalid example of §4.10 is `CastType` at the operand, exit 70), T5-CAST-6, T5-CAST-7,
    T5-CAST-9; T5-PARSE-7 representative cases; T5-NEST-3; T5-NEST-10 (the CLI case writes `-1`
    and exits 0); T5-MOD-1 (`const LABEL: String = (String) 42` holds `"42"`).
- **Acceptance criteria:**
  - All listed tests pass. Every existing test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done
## Task 13: Comparison operators, end to end
- **Plan references:**
  - §8 T5A (comparison part and the keyword negative-literal positions), T7C (comparisons),
    T11A (comparison evaluation), T12C (comparison cases)
  - §3 CH8, CH10 (comparisons); §4.2 (comparison tokens; negative-literal positions after `<`,
    `<=`, `>`, `>=`, `if`, `elseif`, `while`, `then`, `else`); §4.3 (`comparison`, `compOp`,
    precedence table); §4.5 (`while n < 5:`); §4.13 (comparisons, OQ-19); §4.17; §5.0 M14, M15;
    §5.1; §5.2 (comparison rows); §5.3 (comparison rows); §5.4 (`OperandType` row); §6.1 (lexer
    boundaries); §6.3 (mixed comparison)
  - Tests: T5-LEX-2 (comparison tokens, `< =`, and the negative literals after `then` and `<`);
    T5-LEX-3 (negative-literal positions after `<`, `<=`, `>`, `>=`, `if`, `elseif`, `while`,
    `then`, `else`, with and without a space for the punctuation tokens; `<` and `>` at the end
    of input, and `<=`/`>=` split by the end); T5-PARSE-8 (`i + 1 < n * 2`, `a < b == c`,
    `(a < b) < c`); T5-PARSE-9 (chaining, `return 1 <`, an ungrouped ternary after `<`);
    T5-CMP-1 to T5-CMP-5; T5-COND-1 (`while n < 5:`)
- **Dependencies:** 11, 12
- **Scope:**
  - **Files:** `src/frontend/lexer/token.hpp`, `src/frontend/lexer/lexer.cpp`,
    `src/frontend/ast/ast.{hpp,cpp}`, `src/frontend/parser/parser.cpp`,
    `src/analysis/semantic_analyzer/validator.cpp`, `src/runtime/evaluator/evaluate.cpp`, the
    matching unit tests, new `tests/cli/cases/t5_*.phil`, `tests/cli/cli_cases.cmake` (new
    registrations only).
  - Lexer: the `<`, `<=`, `>`, and `>=` tokens (longest first, one byte of lookahead through the
    existing bounds-checked accessor); the negative-literal position predicate extended with
    those four tokens and with `if`, `elseif`, `while`, `then`, and `else`.
  - AST: four new `BinaryOperator` enumerators (or the existing binary-operator representation).
  - Parser: the `comparison` level 8 between `additive` and `equality`, non-associative; M14 at
    the second comparison operator; the existing `invalid expression` for a missing operand and
    for an ungrouped ternary after `<`.
  - Validator: static type `Boolean`; M15 `operand of <op> must be Integer or Float` at an
    operand whose static type can never be accepted, is nullable, or is a bare symbol (M15 only
    for a bare symbol); `Object` and *dynamic* operands checked at
    runtime; comparisons in module-level initializers.
  - Evaluator: the evaluation-depth guard; left operand evaluated into an owning local and
    checked, then the right; `Integer`/`Integer` and `Float`/`Float` compared directly; mixed
    operands through task 11's helper in both orders; `OperandType` at the offending operand.
- **Implementation objective:**
  - Comparisons behave as §4.17. `while i < 5:` is a valid condition.
  - Every new negative-literal position lexes `-9223372036854775808` and `-1.5` as one token.
- **Stub and unit-test work:**
  - Stubs: the four token kinds and the four `BinaryOperator` enumerators.
  - `lexer_test.cpp`: the listed T5-LEX-2 and T5-LEX-3 cases, the end-of-input cases on
    exact-size storage under ASan (as plan 0001 T-LEX-12).
  - `parser_test.cpp`: the listed T5-PARSE-8 and T5-PARSE-9 cases.
  - `validator_test.cpp`: T5-CMP-3 declaration cases; T5-CMP-5 static types; module-level
    comparisons whose operands are module constants.
  - `evaluate_test.cpp`: T5-CMP-1 and T5-CMP-2 (`Boolean` results through
    `tests/unit/support/source_pipeline.*`); T5-CMP-3 runtime case (`Object` holding a
    `String` is `OperandType`); T5-CMP-4.
  - CLI: T5-PARSE-9 chaining (`a < b < c` and `a <= b > c` at the second operator); T5-CMP-1,
    T5-CMP-2, T5-CMP-3, T5-CMP-5 representative cases; T5-COND-1 `while n < 5:`.
- **Acceptance criteria:**
  - All listed tests pass. Every existing test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 14: Concatenation `.`, end to end, with the functional test
- **Plan references:**
  - §8 T5A (the `.` part), T7C (`.`), T11A (concatenation evaluation), T12C (the `.` cases and
    T5-FUNC-1, T5-FUNC-2)
  - §3 CH9, CH10 (`.`); §4.2 (concatenation token; negative-literal position after `.`); §4.3
    (`additive` with `.`); §4.13 (`.`, OQ-19); §4.14; §4.15; §4.18; §5.0 M16; §5.1; §5.2 (`.`
    rows); §5.3 (`.` row); §5.4 (`OperandType`, out of memory); §6.1 (lexer boundaries); §6.2
    (concatenation length)
  - Tests: T5-LEX-2 (`.` parts); T5-LEX-3 (`.` position, `.` next to numbers, `.` at the end of
    input); T5-PARSE-8 (`"a" . "b" . "c"`, `(String) (i + 1) . "\n"`, `"a" . "b" + 1`);
    T5-PARSE-9 (`return . "a"`, `return .5`, an ungrouped ternary after `.`); T5-NEST-7;
    T5-NEST-8 (Part C: the chain that cycles `CastExpr`, `UnaryExpr`, `ConditionalExpr`, and
    `BinaryExpr` with `.` and `<`, and a `WhileStmt` whose condition is that chain); T5-NEST-9
    (Part C); T5-CAT-1, T5-CAT-2, T5-CAT-3, T5-CAT-5; T5-MOD-2; T5-FUNC-1, T5-FUNC-2; AC-2 (the
    `.5`, `1 .5`, and `1.5.2` part)
- **Dependencies:** 11, 12, 13
- **Scope:**
  - **Files:** as task 13, plus the existing `tests/cli/cases/t4_flt_lex_6_*.phil` registrations
    in `tests/cli/cli_cases.cmake` (AC-2 updates only; fixtures kept).
  - Lexer: a `.` that does not directly follow a digit run is the concatenation token; the plan
    0004 `Float` literal rules are checked first and unchanged; the negative-literal position
    predicate extended with `.`.
  - AST: the `.` `BinaryOperator` enumerator.
  - Parser: `.` at level 7 with `+` and binary `-`, left-associative; the existing
    `invalid expression` for a missing operand and an ungrouped ternary after `.`.
  - Validator: static type `String`; M16 `operand of . must be String` at an operand whose static
    type can never be a `String`, is nullable, or is a bare symbol (M16 only for a bare symbol);
    `Object` and *dynamic* operands checked at runtime; `.` in module-level initializers.
  - Evaluator: the evaluation-depth guard; left then right operand evaluated into owning locals
    and checked; task 11's length check before allocation; a new `String` holding the bytes of
    the left operand followed by the right; `OperandType` at the offending operand.
- **Implementation objective:**
  - `.` behaves as §4.18 and §4.2. The functional test of §4.15 writes `1\n2\n3\n4\n5\n`.
  - The AC-2 tests take their new results.
- **Stub and unit-test work:**
  - Stubs: the `.` token kind and `BinaryOperator` enumerator.
  - `lexer_test.cpp`: the listed T5-LEX-2 and T5-LEX-3 cases (`1.-2` is
    `float literal requires a digit after the decimal point` at the same location as for `1.x`;
    end-of-input cases on exact-size storage under ASan); the AC-2 update of T4-FLT-LEX-6 to
    token streams.
  - `ast_test.cpp`: the T5-NEST-8 Part C mixed chain and the `WhileStmt` whose condition is that
    chain.
  - `parser_test.cpp`: the listed T5-PARSE-8 and T5-PARSE-9 cases; T5-NEST-7 (parse side,
    including the 100,000-long chain); T5-NEST-9 Part C (the deepest accepted mixed program
    whose innermost suite ends with `bound: pass` reports `expected newline after :` at that
    `pass`).
  - `validator_test.cpp`: T5-CAT-2 declaration cases; T5-CAT-3; T5-MOD-2 declaration cases.
  - `evaluate_test.cpp`: T5-CAT-1; T5-CAT-2 runtime case (`Object` holding an `Integer` is
    `OperandType`); T5-NEST-7 (evaluate the accepted chain).
  - CLI: T5-CAT-1 (`echo("a" . "\n")`), T5-CAT-2, T5-CAT-3, T5-CAT-5 (a loop that builds a 1 MiB
    `String`, ASan clean); T5-NEST-7; T5-MOD-2 (`echo(GREETING)` writes `Hello, world`;
    `const C: Boolean = round(1.5) > 1` is `not allowed in a module-level initializer` at
    `round`; `const D: String = 1 . "a"` is M16 at the `1`); T5-FUNC-1 (exactly
    `1\n2\n3\n4\n5\n`, empty stderr, exit 0); T5-FUNC-2 (`operand of + must be Integer or Float`
    at 5:14, exit 65, empty stdout); the three AC-2 updates of the `t4_flt_lex_6_*`
    registrations.
- **Acceptance criteria:**
  - All listed tests pass. Every existing test passes unchanged, except the AC-2 updates assigned
    to this task.
  - Every Part C test of §9.0 now exists in task 10, 11, 12, 13, or 14.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 15: Checkpoint C
- **Plan references:**
  - §8 CP-C and "Checkpoints (OQ-21)"; §9.0 (Parts A, B, and C); AC-1 (Part C rows of §5);
    AC-2 (the `.5`, `1 .5`, and `1.5.2` part); AC-3; AC-7
- **Dependencies:** 9, 10, 11, 12, 13, 14
- **Scope:**
  - **Files:** `plans/0005-implementation_notes.md` (record only). No source or test change.
  - Run `.github/scripts/philios-build-all` for the Debug and ASan/UBSan builds with the full
    suite.
  - Confirm that every Part C test of §9.0 exists and that every Part C row of §5 has a test, and
    that the AC-2 updates were made only in tasks 1 and 14.
- **Implementation objective:** TF1 and TF2 start from a complete, green Part C. A failure is
  fixed within Part C and the checkpoint is run again.
- **Stub and unit-test work:** none.
- **Acceptance criteria:**
  - Both builds are warning-free and every unit test and CLI case passes, with no failed, skipped,
    or disabled test.
  - The result is recorded in `plans/0005-implementation_notes.md` under a "CP-C" heading.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 16: Documentation
- **Plan references:**
  - §8 TF1; §9.10; AC-5; AC-6; §7 (no `AGENTS.md` edit, OQ-10, OQ-20)
- **Dependencies:** 15
- **Scope:**
  - **Files:** a new control-flow reference page under `docs/language-users/reference/`;
    `docs/language-users/reference/operators.md`, `functions.md`, `types.md`,
    `source-files.md`, and `errors-and-limits.md`; any `docs/language-users/**` index or
    navigation page that lists the reference pages; `docs/index.md` only if a page is added and
    it lists pages.
  - The control-flow page: `if`/`elseif`/`else`, `while`, `bound`, block scopes, and conditions.
  - `operators.md`: the ternary, casts, comparison operators, `.`, the precedence table, and the
    D5 note verbatim: "Branching ternaries are strongly discouraged!!!!!!".
  - `functions.md`: the statements table and return rules in suites.
  - `types.md`: casts and conversions.
  - `source-files.md`: the reserved words, the new operator tokens, the `.` and `Float` literal
    rules, and the negative-literal positions.
  - `errors-and-limits.md`: the §5 conditions and the nesting row.
  - `variables-and-constants.md` (added after final review Round 4): its scope and constant
    rules state the §4.4 block scopes (D9, OQ-6, OQ-18) and the §4.11 nullable-constant rule (OQ-7).
- **Implementation objective:** The documentation describes every construct in §4 and every
  condition in §5, as built. Follow `.github/instructions/english-language-style-guide.instructions.md`.
  Don't edit `AGENTS.md`, `docs/language_rules.md`, or any plan.
- **Stub and unit-test work:** none.
- **Acceptance criteria:**
  - §9.10 checklist holds, including AC-5 (the D5 note verbatim).
  - No file outside the scope above is changed (AC-6).
  - Every-task gates pass (the existing build tests still pass).
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 17: Final verification
- **Plan references:**
  - §8 TF2; AC-1 to AC-7; `AGENTS.md` C++ Code Verification
- **Dependencies:** 16
- **Scope:**
  - **Files:** none (commands only), apart from a verification record in
    `plans/0005-implementation_notes.md`.
  - Run `.github/scripts/philios-build-all --clean` for every variant (`debug`, `release`,
    `asan`) with the full suite, and `.github/scripts/philios-sort-clang-tidy-output` if any
    `clang-tidy` finding is reported.
  - Confirm with read-only `git status` and `git diff` that only the files AC-6 allows changed
    and that `AGENTS.md` and `docs/language_rules.md` are unchanged.
- **Implementation objective:** The whole plan is verified: warning-free builds with the
  `AGENTS.md` flags, the full suite under ASan and UBSan with no report, and `clang-tidy`
  (`cert-*`, `bugprone-*`) clean. A failure is reported with the owning task number and fixed in
  that task's scope.
- **Stub and unit-test work:** none.
- **Acceptance criteria:**
  - Every variant configures, builds without warnings, and passes every test with no failed or
    skipped test and no sanitizer report.
  - AC-1 to AC-7 hold.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Traceability: plan §9 test IDs to tasks

| Test ID | Task(s) |
|---|---|
| T5-LEX-1 | 1 |
| T5-LEX-2 | 13 (comparison, negative literals), 14 (`.`) |
| T5-LEX-3 | 13 (comparison and keyword positions, `<`/`>` end of input), 14 (`.` cases) |
| T5-PARSE-1 | 4 |
| T5-PARSE-2 | 3 (`bound`), 5 (`while`) |
| T5-PARSE-3 | 3 (`bound`), 4 (`if`/`elseif`/`else`), 5 (`while`) |
| T5-PARSE-4, T5-PARSE-5 | 7 |
| T5-PARSE-6, T5-PARSE-7 | 12 |
| T5-PARSE-8, T5-PARSE-9 | 13 (comparison), 14 (`.`) |
| T5-NEST-1 | 3 (`bound`), 4 (`if`), 5 (`while`, mix) |
| T5-NEST-2 | 7 |
| T5-NEST-3 | 12 |
| T5-NEST-4 | 4 (`if`), 5 (`while`) |
| T5-NEST-5 | 4 |
| T5-NEST-6 | 12 |
| T5-NEST-7 | 14 |
| T5-NEST-8 | 3, 4, 5 (Part A), 7 (Part B), 12 and 14 (Part C) |
| T5-NEST-9 | 4, 5 (Part A), 7 (Part B), 14 (Part C) |
| T5-NEST-10 | 12 |
| T5-NEST-11 | 5 |
| T5-SCOPE-1, -3, -4, -5, -6, -7, -9 | 3 |
| T5-SCOPE-2 | 4 (`if`/`elseif`/`else`), 5 (`while`) |
| T5-SCOPE-8 | 5 |
| T5-SCOPE-10 | 4 |
| T5-COND-1 | 4 (`if`), 5 (`while b != false`), 7 (ternary), 13 (`while n < 5`) |
| T5-COND-2, T5-COND-3 | 4 (`if`), 5 (`while`), 7 (ternary) |
| T5-COND-4 | 4 (`IfStmt`), 5 (`WhileStmt`), 7 (`ConditionalExpr`) |
| T5-COND-5 | 5 |
| T5-IF-1 to T5-IF-4 | 4 |
| T5-WHILE-1 to T5-WHILE-3 | 5 |
| T5-BOUND-1 | 3 |
| T5-TERN-1 to T5-TERN-7 | 7 |
| T5-CAST-1 to T5-CAST-3 | 10 (values), 12 (evaluation and CLI) |
| T5-CAST-4 to T5-CAST-9 | 12 |
| T5-CMP-1 to T5-CMP-5 | 13 |
| T5-CMP-6 | 11 |
| T5-CAT-1, -2, -3, -5 | 14 |
| T5-CAT-4 | 11 |
| T5-CONST-1 | 3 (`bound`), 4 (`if`), 5 (`while`) |
| T5-MOD-1 | 7 (`N`), 12 (`LABEL`) |
| T5-MOD-2 | 14 |
| T5-FUNC-1, T5-FUNC-2 | 14 |
| `ConditionType`, `CastType` error kinds | 2, 9 |
| AC-2 | 1 (reserved words), 14 (`.5`, `1 .5`, `1.5.2`) |
| §9.10 | 16 |
| AC-4, AC-6, AC-7 | 6, 8, 15 (checkpoints), 17 |

## Change log
- **2026-12-25, revision 1 (implementation-architect, first run).** Created from plan revision 7.
  17 tasks: Part A tasks 1–6, Part B tasks 7–8, Part C tasks 9–15, final tasks 16–17. Plan
  tasks T2, T3, T6, T9, and T12A are split into the three Part A vertical slices (tasks 3, 4,
  5); T2B, T4, T7B, T10, and T12B are merged into task 7; T2C, T5, T5A, T7C, T11, T11A, and T12C
  are regrouped into tasks 10–14. Each split follows plan §8 ("Green at every step", "Test
  placement"). No behavior or scope was added.
