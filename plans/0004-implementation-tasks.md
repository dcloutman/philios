# Plan 0004 — Implementation Tasks

- **Plan ID:** `0004`
- **Plan:** `plans/0004.md` (revision 6; §10 has no open question). The developer explicitly
  approved revision 6 for implementation. Revision 6 received a Go from the plan-reviewer. The
  developer waived the secondary (architecture and security) reviews of revision 6, which were
  not recorded because of a host tool problem.
- **Review:** `plans/0004_review.md` (overall verdict Go; the latest recorded round is round 3,
  on revision 5)
- **Grill record:** `plans/0004_grill.md` (D1–D10)
- **Developer answers:** DQ-1 to DQ-23 (plan §4.2.1); DR-1 to DR-3 (plan §4.2.2)
- **Architecture decisions:** `plans/0004-architecture_decisions.md`
- **Shared implementation notes:** `plans/0004-implementation_notes.md` (created by later stages)
- **Created:** 2026-12-03 by the implementation-architect stage
- **Revised:** 2026-12-03, revision 2, by the implementation-architect stage. It applies the
  developer's answers to DR-1, DR-2, and DR-3 and records planning-loop feedback PF-1 and PF-2.
- **Revised:** 2026-12-03, revision 3, by the implementation-architect stage. It reconciles this
  breakdown with plan revision 6, which resolves PF-1 and PF-2 and restates plan §8.
- **Status:** **Ready for implementation.** No task is blocked. DR-1 to DR-3, PF-1, and PF-2
  are resolved (see "Resolved items").

This file is the handoff contract between the stub creator, implementation generator, reviewer,
and reviser. Revision 1 had one task per plan task ID, in plan §8 order. Revision 2 applies the
developer's answers to DR-1 (b), DR-2 (a), and DR-3 (b). Tasks 2, 3, 4, 6, 7, 8, 11, 12, 14,
15, and 16 were re-scoped. Pieces of several plan task IDs were moved between them so that each
task, on its own, builds warning-free, passes `clang-tidy`, and keeps the whole suite passing
(see "Plan task coverage" and "Change log"). Tasks 1, 5, 9, 10, 13, 17, 18, 19, and 20 keep
their plan task. Revision 3 applies plan revision 6: each new unit or CLI test case is written
in the task that completes the last behavior it depends on, so the Part 1 and Part 2 CLI cases
move into the vertical-slice tasks, and tasks 9 and 16 become part-completion checks. The PF-1
and PF-2 test updates are assigned to tasks 2 and 15. Every task traces to plan sections and §9
test IDs. Nothing here adds behavior or scope beyond the plan.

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
  every task listed in its `Dependencies` field is complete.
- **Who updates what.** Each agent updates only its own progress field for the selected task:
  - the stub creator updates `Stub and tests`;
  - the generator updates `Implementation`;
  - the reviewer updates `Review`;
  - the reviser updates `Revision`.

  No agent changes a task's scope or acceptance criteria during implementation. File lists are
  guidance, not limits (plan §8): a task also edits any other file that its enumerators, node
  classes, or behavior require, such as an exhaustive `switch` the scope did not name.
  - Agents decide every C++ implementation detail (`AGENTS.md` Decision Ownership), including
    switch structure, `clang-tidy` fixes, and the test-expectation updates the plan implies.
  - Escalate to the developer only a question about Philios language behavior that the plan and
    the current code leave undefined.
- **No blocked tasks.** DR-1 to DR-3, PF-1, and PF-2 are resolved (see "Resolved items"). No task
  carries a blocked marker.
- **Task numbers.** Task numbers are stable. On a re-run, preserve the recorded progress. Change a
  task only if the approved plan changes or a developer decision is recorded, and record the
  change in "Change log".
- **Order.** In revision 2, numeric order is no longer a dependency order, because task numbers
  were kept stable while the scopes moved. The `Dependencies` field is the contract. One valid
  order is:
  1, 4, 5, 7, 2, 3, 6, 8, 9, 10, 11, 13, 12, 14, 15, 16, 17, 18, 19, 20.
  Plan §2.3 and §8 still hold: all of Part 1 (tasks 1–9), then Part 2 (10–16), Part 3 (17),
  Part 4 (18), TF1 (19), and TF2 (20).
- **Gates for every task (plan §8, `AGENTS.md` Verification, developer answers to DR-1 and
  DR-3).** Every task must meet them on its own, in dependency order, including tasks 17 and 18:
  - The build is warning-free under `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`.
  - `clang-tidy` (`cert-*`, `bugprone-*`, warnings as errors) reports no diagnostics. Any
    suppression needs a comment that cites the rule and the reason (`AGENTS.md`).
  - The full suite passes in the Debug and ASan/UBSan (`build-asan/`) builds, including the
    task's tests and the `clang-tidy` build tests.
  - **No placeholder routes (DR-1 (b)).** A task that adds an enumerator (`TokenKind`,
    `TypeName`, `ObjectType`, `NodeKind`, `NumericFunction`, `BinaryOperator`, `UnaryOperator`,
    `RuntimeErrorKind`) or a node class also gives every exhaustive `switch` on it, every
    `evaluate` override, and every visitor it breaks their final handling in the same task (see
    "Switch inventory"). Do not add `default:` labels, `case` labels that throw
    `InternalError` until a later task replaces them, or `evaluate` definitions that throw,
    just to keep the build green.
    - Allowed (final code, not a placeholder): adding a new kind to an existing group of `case`
      labels for kinds that can never reach that `switch`, as `validator.cpp` already does for
      every expression kind in its module-item and statement switches.
    - Existing `default:` labels (for example the parser's `TokenKind` switches) stay as they are.
  - Every existing unit and CLI test passes unchanged (AC-2), except the tests AC-2 lists. Each of
    those is updated only by the task this breakdown assigns it to: the task in which its new
    result first holds (DR-3 (b); plan §8 "Updates to existing tests"). The fixture is kept. See
    "AC-2 update allocation". If an implementation finds another affected existing test, it
    reports it rather than changing the test's intent (AC-2).
  - **Test allocation (plan §8 "Test placement").** Each new test case, unit or CLI, is written
    in the task that completes the last behavior the case depends on. A §9 test ID whose cases
    use constructs from several tasks is split across those tasks. For example, `round(7 / 2)`
    goes to task 12 and `intdiv(7, 2)` in T4-GRP-6 goes to task 18. Each task's "Stub and
    unit-test work" lists the unit and CLI cases allocated to it. Tasks 9 and 16 add no tests.
  - Unit tests use Catch2 and mirror `src/` under `tests/unit/`. CLI cases use
    `tests/cli/cases/` fixtures registered in `tests/cli/cli_cases.cmake`. New CLI fixtures are
    named `t4_flt_*`, `t4_rnd_*`, `t4_op_*`, `t4_grp_*`, `t4_neg_*`, `t4_fc_*`, or `t4_idiv_*`
    after their §9 section. A CLI case checks class, line, column, exit status, and stdout as
    plan §5 and §9 give them, and message text only where §5 gives it in `code`.
  - `Float` values and Boolean results are checked by unit tests that run a source program
    through `tests/unit/support/source_pipeline.*` and compare the returned `double`
    bit-exactly (every zero is `0.0`, never `-0.0`); CLI cases observe `Float` behavior only
    through `typeof`, errors, and exit status (plan §9 "Observability note"). In tests,
    `INT64_MIN`, `INT64_MAX`, and `DBL_MAX` mean the literals defined in that note.
- **Preservation.** Change only the lines a task requires. Never delete, reorder, rename,
  regroup, re-indent, or reformat existing content (code, docs, TOCs, placeholders) unless the
  plan names that exact change. If such a change seems necessary, stop and ask the developer.
- **Boundaries.**
  - Do not edit `docs/language_rules.md` or any earlier plan. Only task 19 (TF1) edits
    `AGENTS.md` and `docs/end-users/src/**`.
  - Do not edit any plan file other than this breakdown and the notes file.
  - Do not add dependencies. Do not enable `-ffast-math` or `-ffp-contract=fast`.
  - Do not implement anything the plan leaves open: `UnsignedInteger` arithmetic or bit width,
    shifts, conversions the plan does not define, unary plus, a decrement operator, other
    operators, `Float` printing or text conversion, exponent-notation literals.
  - Use only a direct Bash tool inside the Linux environment. Never use `wsl.exe`, PowerShell,
    `cmd.exe`, Cygwin, or Git for Windows Bash.
  - Do not access the network or run mutating `git` commands.

## Summary
Revision 3. "Plan tasks" lists every plan §8 task ID whose pieces the task carries (see "Plan
task coverage"). No task is blocked. "Tests covered" includes the CLI cases each task adds.

| Task | Plan tasks | Title | Dependencies | Tests covered (§9) |
|---|---|---|---|---|
| 1 | P1-T1; P1-T9 (part) | Lexer: `Float` literals and rounding reserved words | None | T4-FLT-LEX-1, -3 to -11 (lexer parts); T4-FLT-LEX-U-12; T4-RND-A-4 (lexer part); T4-NEG-7 (`-0.0` part); CLI: lexical-error cases of T4-FLT-LEX-2 (`1,000.0`), -3 to -9; T4-FLT-LEX-10 (`pass -1.5`) |
| 2 | P1-T2, P1-T3, P1-T6, P1-T7 (parts); P1-T9 (part); AC-2 (PF-1) | `Float` as a declared type | 4 | T4-FLT-TYPE-1, -2 (parts without a `Float` value), T4-FLT-TYPE-3; T4-FLT-LEX-2 (`let a: Float = 1`); their CLI cases; AC-2 updates of the T3-PARSE-6 `Float` row, `t2_type_4_parameter_float`, `t3_parse_6_float_type` |
| 3 | P1-T2, P1-T3, P1-T7, P1-T8 (parts); P1-T9 (part) | `Float` literals from AST through evaluation | 1, 2, 4 | T4-FLT-LEX-1, -7, -8, -10, -11 (accepted programs; `!-1.5`); T4-FLT-TYPE-1, -2 (literal parts), T4-FLT-TYPE-4; T4-FLT-EQ-U-1 (all but the `round_float` case); their CLI cases |
| 4 | P1-T4, P1-T6 (part); DR-2 | Object model: `Float` class, `value()`, type checks of `Float` values | None | T4-FLT-INV-U-1; T4-FLT-INV-U-2 (`Float::value()` part); T4-FLT-EQ-U-1 (`valuesEqual` part); `scriptTypeName` |
| 5 | P1-T5 | Rounding core | None | T4-RND-I-1 to -3, T4-RND-F-1 to -4, -6, -9 (core values); T4-RND-U-3 |
| 6 | P1-T2, P1-T3, P1-T7, P1-T8 (parts); P1-T9 (part) | `round()` and `round_banker()` from AST through evaluation | 3, 5 | T4-RND-I-1 to -4; T4-RND-A-1, -3, -4 (`round`, `round_banker` parts); T4-RND-A-5, -6; T4-RND-N-1; their CLI cases |
| 7 | P1-T4 (part); DR-2 | Object model: `Integer::value()` | None | T4-FLT-INV-U-2 (`Integer::value()` part) |
| 8 | P1-T2, P1-T3, P1-T7, P1-T8 (parts); P1-T9 (part) | `round_float()` and `round_float_banker()` from AST through evaluation | 6, 7 | T4-RND-F-1 to -6, -9; T4-RND-A-1, -3, -4 (`round_float`, `round_float_banker` parts); T4-RND-A-2; T4-FLT-EQ-U-1 (`round_float` case); their CLI cases |
| 9 | P1-T9 (check) | Part 1 completion check | 1, 2, 3, 4, 5, 6, 7, 8 | None added; confirms §9.1–§9.5 coverage and AC-1 for the Part 1 rows of §5 |
| 10 | P2-T1; P2-T7 (part); AC-2 (lexer) | Lexer: operator tokens, `MinusMinus`, new negative-literal positions | 1, 9 | T4-OP-LEX-1 to -3 (lexer parts; CLI for -3); T4-GRP-2 (lexing and lexical errors); T4-NEG-7, T4-NEG-10 (lexer parts); T4-OP-PARSE-2 and T4-FLT-LEX-2 (`+` cases); AC-2 `lexer_test.cpp` updates |
| 11 | P2-T3 (part); P2-T7 (part) | Grouping parentheses and the expression tree-height rule | 10 | T4-GRP-1, -3, -4, -5, -6, T4-GRP-N-1, -2 (parts without arithmetic); T4-OP-N-5; their CLI cases |
| 12 | P2-T2, P2-T3, P2-T5, P2-T6 (parts); P2-T7 (part); AC-2 (subtraction) | `+`, `-`, `*`, `/`, `%` from AST through evaluation | 7, 11, 13 | §9.6–§9.8, §9.10, §9.14 parts using these operators, and their CLI cases; AC-2 CLI updates for the four subtraction cases |
| 13 | P2-T4 | Arithmetic core | 5, 9 | T4-OP-INT-1, T4-OP-FLT-1, -2, T4-OP-DIV-1, -2, T4-OP-MOD-1, -2, T4-OP-POW-1 to -5 (core values); T4-NEG-2, T4-NEG-3 (negation core) |
| 14 | P2-T2, P2-T3, P2-T5, P2-T6 (parts); P2-T7 (part) | `**` from AST through evaluation | 12 | §9.9; §9.6, §9.7, §9.10, §9.14 parts using `**`; their CLI cases |
| 15 | P2-T2, P2-T3, P2-T5, P2-T6 (parts); P2-T7 (part); AC-2 (unary minus, PF-2) | Unary minus from AST through evaluation | 14 | §9.15 (non-lexer parts, including T4-NEG-11); unary-minus parts of §9.6, §9.14; T4-FLT-LEX-2 (`- 4.0`); their CLI cases; AC-2 `parser_test.cpp` update and five CLI updates |
| 16 | P2-T7 (check) | Part 2 completion check | 10, 11, 12, 13, 14, 15 | None added; confirms §9.1 (Part 2 cases), §9.6–§9.10, §9.14, §9.15 coverage, AC-1 for the Part 2 rows of §5, and every AC-2 update |
| 17 | P3-T1 | `floor()` and `ceil()` | 16 | T4-FC-1 to -3 |
| 18 | P4-T1 | `intdiv()` | 17 | T4-IDIV-1 to -4 (including the `intdiv(7, 2)` case moved from T4-GRP-6) |
| 19 | TF1 | Documentation and `AGENTS.md` | 1–18 | §9.13; AC-4 |
| 20 | TF2 | Verification | 1–19 | AC-3; sanitizer runs named in §9 |

AC-1 (every §5 condition has a test with the listed class, location, and exit status) is met
collectively by tasks 1–18; task 20 confirms it.

## Plan task coverage
Every piece of every plan §8 task is assigned to exactly one task below (DR-1 (b), DR-3 (b)).

| Plan task | Piece | Task |
|---|---|---|
| P1-T1 | Everything | 1 |
| P1-T2 | `TypeName::Float` | 2 |
| P1-T2 | `FloatLiteral` node and `NodeKind` | 3 |
| P1-T2 | `NumericCall` node, `NodeKind`, `detachChildren`, destructor; `NumericFunction` `Round`, `RoundBanker` | 6 |
| P1-T2 | `NumericFunction` `RoundFloat`, `RoundFloatBanker` | 8 |
| P1-T3 | `Float`/`?Float` type names; `UnsignedInteger` stays an error; AC-2 (PF-1) update of the `parser_test.cpp` T3-PARSE-6 `Float` row | 2 |
| P1-T3 | `FloatLiteral` as a `primary`; `echo` literal rule for `Float` literals | 3 |
| P1-T3 | `round`, `round_banker` pseudo-calls (arity, nesting, reserved-word errors) | 6 |
| P1-T3 | `round_float`, `round_float_banker` pseudo-calls | 8 |
| P1-T4 | Everything except `Integer::value()`; the `Float::value()` accessor (DR-2) | 4 |
| P1-T5 | Everything | 5 |
| P1-T6 | `scriptTypeName`, `valuesEqual` | 4 |
| P1-T6 | `matchesDeclaredType` | 2 |
| P1-T7 | `Float`/`?Float` in the `V(T)` sets; AC-2 (PF-1) updates of `t2_type_4_parameter_float` and `t3_parse_6_float_type` (with the comment above the T3-PARSE-6 registrations) | 2 |
| P1-T7 | Static type of a `Float` literal | 3 |
| P1-T7 | `round`/`round_banker` static type, argument names, module-level rule | 6 |
| P1-T7 | `round_float`/`round_float_banker` static type, argument names, module-level rule | 8 |
| P1-T8 | `FloatLiteral::evaluate` | 3 |
| P1-T8 | `RuntimeErrorKind::IntegerRange`; `round`/`round_banker` evaluation | 6 |
| P1-T8 | `RuntimeErrorKind::NonFiniteResult`; `round_float`/`round_float_banker` evaluation | 8 |
| P1-T9 | CLI cases of §9.1–§9.5, each in the task that completes the last behavior it depends on | 1, 2, 3, 6, 8 (listed in each task) |
| P1-T9 | Part 1 completion check (no new tests) | 9 |
| P1-T4 | `Integer::value()` accessor (DR-2) | 7 |
| P2-T1 | Everything, including the AC-2 `lexer_test.cpp` updates | 10 |
| P2-T2 | `Add`, `Subtract`, `Multiply`, `Divide`, `Remainder` | 12 |
| P2-T2 | `Power` | 14 |
| P2-T2 | `Negate` | 15 |
| P2-T3 | Grouping parentheses; tree-height rule for existing nodes and groups | 11 |
| P2-T3 | `additive` and `multiplicative` levels; statement rules; height for their nodes | 12 |
| P2-T3 | No unary plus: a `Plus` in operand position fails at the `+` through the existing `invalid expression` route, which first holds once `+` is a token | 10 |
| P2-T3 | `power`/`exponent` levels; the DQ-11 negative-literal-base rule; height for `**` | 14 |
| P2-T3 | `negation`, `negOperand`, `exponent`'s `'-' expOperand`, `expOperand`; DQ-19, DQ-20, DQ-21; missing operand of unary minus (PF-2); height for `Negate`; AC-2 `parser_test.cpp` update | 15 |
| P2-T4 | Everything | 13 |
| P2-T5 | Checks for `+`, `-`, `*`, `/`, `%`; the internal *Integer or Float* static type; module-level arithmetic | 12 |
| P2-T5 | Checks for `**` | 14 |
| P2-T5 | Checks for unary minus; `!-x` | 15 |
| P2-T6 | `RuntimeErrorKind::DivisionByZero`; evaluation of `+`, `-`, `*`, `/`, `%` | 12 |
| P2-T6 | Evaluation of `**` | 14 |
| P2-T6 | Evaluation of `Negate` | 15 |
| P2-T7 | New `t4_op_*`, `t4_grp_*`, `t4_neg_*` cases and the `+1.1` and `- 4.0` cases of T4-FLT-LEX-2, each in the task that completes the last behavior it depends on (`+1.1` first holds in task 10, `- 4.0` in task 15) | 10, 11, 12, 14, 15 (listed in each task) |
| P2-T7 | Part 2 completion check (no new tests) | 16 |
| P2-T7 | AC-2 CLI updates `t2_lex_3_identifier_minus_1`, `t2_lex_3_identifier_space_minus_1`, `t2_lex_3_call_minus_1`, `t2_lex_3_call_minus_0` | 12 |
| P2-T7 | AC-2 CLI updates `t2_lex_3_minus_abc`, `t2_lex_3_minus_space_1`, `t2_lex_3_minus_comment_1`, `t3_lex_5_assign_minus_space_1`, `t2_lex_3_minus_end_of_line` (PF-2); check that `t2_lex_3_minus_minus_1` still passes | 15 |
| P3-T1 | Everything | 17 |
| P4-T1 | Everything | 18 |
| TF1 | Everything | 19 |
| TF2 | Everything | 20 |

## Resolved items
Revision 3 removes the blocking sections "Developer decisions required" and "Planning-loop
feedback" of revision 2. Their questions are answered in plan revision 6. The developer's
verbatim answers stay in "Change log" (revision 2 entry) and in
`plans/0004-architecture_decisions.md` §8.
- **DR-1 to DR-3 (answered; plan §4.2.2).**
  - DR-1 (b): tasks are vertical slices.
  - DR-2 (a): `Integer` and `Float` get public `[[nodiscard]] value() const noexcept`
    accessors (tasks 7 and 4).
  - DR-3 (b): each existing CLI or unit test expectation is updated in the task where its new
    result first holds.
- **PF-1 (resolved by AC-2 in plan revision 6).** Three existing tests change their expected
  results. All three first hold in task 2:
  - the `let x: Float = 1` row of `tests/unit/frontend/parser/parser_test.cpp` (now parses);
  - `t2_type_4_parameter_float` (now valid, exit 0);
  - `t3_parse_6_float_type` (`type mismatch` at 2:20, exit 65).
- **PF-2 (resolved; plan §4.8.9, §5.2, AC-2, T4-NEG-11).** A unary minus with no operand is
  reported where the operand is expected: for `return -` at the end of a line, the newline (2:13).
  `t2_lex_3_minus_end_of_line` changes to match in task 15.

## Switch inventory
Checked with `grep` against `src/` and `tests/` on 2026-12-03 (revision 3). Line numbers shift as
tasks edit these files. Each task greps again for the switches on the enums it extends before it
finalizes its edits.

| Enum or class | Exhaustive `switch` with no `default:`, or other required handling | Task that adds the enumerator or class and updates them |
|---|---|---|
| `TypeName` | `matchesDeclaredType` (`src/runtime/evaluator/type_check.cpp:19`); `runtimeTypeMask` (`src/analysis/semantic_analyzer/validator.cpp:87`). The parser's `toTypeName` (`src/frontend/parser/parser.cpp:43`) has a `default:` but needs a `TokenKind::TypeFloat` case for `Float` to parse. | 2 |
| `ObjectType` | `scriptTypeName` (`type_check.cpp:50`); `valuesEqual` (`type_check.cpp:75`) | 4 |
| `NodeKind` and new node classes | `validator.cpp` switches at lines 139, 169, 214, 286, 478, 615, 783, 879; each new class's `kind()`, `detachChildren`, and destructor (`src/frontend/ast/ast.cpp`); each new class's `evaluate` override (`src/runtime/evaluator/evaluate.cpp`). `Module::load` (`src/runtime/evaluator/module.cpp:36`, `:60`) has a `default:` and needs no change. | 3 (`FloatLiteral`), 6 (`NumericCall`) |
| `NumericFunction` (new) | Every switch on it, which task 6 writes (parser, validator, evaluator) | 6 (`Round`, `RoundBanker`), 8 (`RoundFloat`, `RoundFloatBanker`), 17 (`Floor`, `Ceil`), 18 (`IntDiv`) |
| `BinaryOperator` | `BinaryExpr::evaluate` (`evaluate.cpp:361`); `validator.cpp:515`, `:811` | 12 (`Add`, `Subtract`, `Multiply`, `Divide`, `Remainder`), 14 (`Power`) |
| `UnaryOperator` | `UnaryExpr::evaluate` (`evaluate.cpp:322`); `validator.cpp:503`, `:798` | 15 (`Negate`) |
| `TokenKind` | No exhaustive switch. The parser's switches (`parser.cpp:43`, `:607`) keep their existing `default:` labels. | 1, 10, 17, 18 |
| `RuntimeErrorKind` | No switch in `src/` or `tests/`; `errors_test.cpp` checks each new kind | 6 (`IntegerRange`), 8 (`NonFiniteResult`), 12 (`DivisionByZero`) |

No unit test switches on these enums (`type_check_test.cpp` switches on a column index).

## AC-2 update allocation
Each existing test whose result the plan changes is updated in the task in which its new result
first holds, and passes with its old expectation before that task (plan AC-2, §8). Fixtures are
kept.

| Existing test | New expected result | Task |
|---|---|---|
| `tests/unit/frontend/parser/parser_test.cpp`, "T3-PARSE-6 …", section "malformed let and const types", row `{"let x: Float = 1", TokenKind::TypeFloat, 1}` | The row leaves the malformed-type list; the test checks that `let x: Float = 1` parses as a `LetDecl` whose type is `Float`, not nullable | 2 |
| `tests/cli/cases/t2_type_4_parameter_float.phil` (`tests/cli/cli_cases.cmake`, registered at 1:15) | Valid: exit 0, empty stdout and stderr | 2 |
| `tests/cli/cases/t3_parse_6_float_type.phil` (registered at 2:12), and the comment above the T3-PARSE-6 registrations that says `Float` fails "at the word" | Declaration error `type mismatch` at 2:20, exit 65, empty stdout; the comment is updated to match | 2 |
| `tests/unit/frontend/lexer/lexer_test.cpp`, "T2-LEX-5 every other - is its own Minus token", section "return --1 is Minus, Minus, 1" | `KeywordReturn`, `MinusMinus` at 1:8, `IntegerLiteral(1)` at 1:10; the section title is updated to match | 10 |
| `lexer_test.cpp`, "T-LEX-12", section "a final / is an unexpected character" | A final `/` is a `Slash` token; still checks the exact-size end-of-input lookahead | 10 |
| `t2_lex_3_identifier_minus_1`, `t2_lex_3_identifier_space_minus_1` | Valid, exit 0 | 12 |
| `t2_lex_3_call_minus_1`; `t2_lex_3_call_minus_0` | Exit 0; exit 1 | 12 |
| `t2_lex_3_minus_abc` | Declaration error `undefined identifier` at 2:13, exit 65 | 15 |
| `t2_lex_3_minus_space_1`, `t2_lex_3_minus_comment_1`; `t3_lex_5_assign_minus_space_1` | Exit 255; exit 0 | 15 |
| `t2_lex_3_minus_end_of_line` (PF-2) | Syntax error `invalid expression` at 2:13, exit 65; only the column changes | 15 |
| `parser_test.cpp`, "T3-LEX-5 … x = - 1 fails at -", section "x = - 1" | Parses as an assignment of unary minus applied to `1`; the test case title is updated to match | 15 |
| `t2_lex_3_minus_minus_1` | Unchanged registration (syntax error at 2:12, exit 65); passes in every task. From task 15 its message is the DQ-21 text. | none |

## Task 1: Lexer: `Float` literals and rounding reserved words
- **Plan references:**
  - §8 P1-T1
  - §3 CH3, CH4, CH5 (Part 1 words)
  - §4.4; §4.7.1 (reserved words)
  - §5.1
  - §6.1 (linear lexing, bounds-checked `peek`)
  - Tests: T4-FLT-LEX-1, -3 to -11 (lexer parts), T4-FLT-LEX-U-12, T4-RND-A-4 (lexer part);
    CLI: the lexical-error cases of T4-FLT-LEX-2 (`1,000.0`), -3 to -9, and the `pass -1.5` case
    of T4-FLT-LEX-10 (plan §8 "Test placement": their results first hold here)
- **Dependencies:** None
- **Scope:**
  - **Files:** `src/frontend/lexer/token.hpp`, `src/frontend/lexer/lexer.{hpp,cpp}`, new
    `src/frontend/lexer/float_literal.{hpp,cpp}` (conversion and range check, mirroring
    `integer_literal.*`), `CMakeLists.txt` (only if needed; sources are globbed),
    `tests/unit/frontend/lexer/lexer_test.cpp`, new
    `tests/unit/frontend/lexer/float_literal_test.cpp`, new `tests/cli/cases/t4_flt_lex_*.phil`,
    `tests/cli/cli_cases.cmake` (new registrations only).
  - `TokenKind::FloatLiteral` with a `double` payload on `Token`.
  - `Float` literals and negative `Float` literals in the existing negative-literal positions
    (`return`, `(`, `,`, `=`, `==`, `!=`, `!`).
  - Reserved words `round`, `round_banker`, `round_float`, `round_float_banker`, each with its own
    token kind.
- **Implementation objective:**
  - A digit run followed by `.` is a `Float` literal; otherwise every `Integer` literal rule and
    message is unchanged.
  - Errors exactly as plan §5.1: `float literal requires a digit after the decimal point`,
    `float literal has a leading zero`, `digit sequence immediately followed by an identifier`,
    `float literal out of range` (overflow, and DQ-4 underflow), `negative zero literal` (DQ-2,
    at the `-`), and `unexpected character` for every other `.`.
  - Value: correctly rounded via `std::from_chars` with `std::chars_format::fixed`; range decided
    from the converted value; subnormals keep their correctly rounded value (plan §4.4 "Range
    check implementation").
  - Linear time, no recursion, never reads past the buffer.
- **Stub and unit-test work:**
  - Stubs: the new token kinds and the `double` payload in `token.hpp`; the conversion/range
    function(s) in `float_literal.hpp` (names are a later-stage detail, architecture §6 item 1).
  - `lexer_test.cpp`: T4-FLT-LEX-1 (kinds, values, byte columns, including `-4.0` and `-0.5`);
    T4-FLT-LEX-3, -4, -5, -6 (errors and locations); T4-FLT-LEX-9; T4-FLT-LEX-10 (negative
    `Float` literal tokens after `return`, `(`, `,`, `=`, `==`, `!=`, `!`; `pass -1.5` lexes `-`
    as `Minus`); T4-FLT-LEX-11 (1 MiB fraction in a 2 MiB source); `;` continuation before and
    after a `Float` literal; T4-RND-A-4 lexer part (each of the four words lexes as its own
    kind; `Round`, `rounding`, `round_` lex as identifiers); `1,000.0` fails at `000.0`.
  - `float_literal_test.cpp`: T4-FLT-LEX-7 (DBL_MAX boundary and the overflow midpoint);
    T4-FLT-LEX-8 (underflow bound 2^−1075, just above it, the smallest subnormal's shortest
    form, all-zero literals); T4-FLT-LEX-U-12 (bit-exact correct rounding).
  - CLI (whole-file lexing stops before parsing, so these hold without parser support):
    - T4-FLT-LEX-2: `let c: Float = 1,000.0` is `float literal has a leading zero` at `000.0`.
    - T4-FLT-LEX-3 to -6 and -9: each error case, at its plan location.
    - T4-FLT-LEX-7 and -8: the out-of-range cases (the accepted programs are task 3's).
    - T4-FLT-LEX-10: `pass -1.5` is a syntax error at the `-` (the `-` lexes as `Minus` after
      `pass`, and the existing `pass` rule rejects it).
- **Acceptance criteria:**
  - All listed tests pass; every existing lexer and `integer_literal` test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 2: `Float` as a declared type
- **Plan references:**
  - §8 P1-T2 (`TypeName::Float` only), P1-T3 (`Float` and `?Float` type names; `UnsignedInteger`
    stays a syntax error), P1-T6 (`matchesDeclaredType`), P1-T7 (`Float` and `?Float` in the
    `V(T)` sets of plan 0003 §4.10)
  - §3 CH1
  - §4.3 (declared types, the declared-type table, `UnsignedInteger`; D2)
  - §5.2 (`UnsignedInteger` row), §5.3 (`type mismatch` row, `Integer` against `Float`)
  - Tests:
    - T4-FLT-TYPE-1: the parts without a `Float` value (`let n: ?Float = null`; a declared
      `Float` parameter and `Float` return type)
    - T4-FLT-TYPE-2: `let f: Float = 1`; `g(x: Float)` called with `1`; a `: Float` function
      returning `1`; `let f: Float = o` with `o: Object` holding `1`
    - T4-FLT-TYPE-3
    - T4-FLT-LEX-2: `let a: Float = 1`
    - The CLI cases of the parts above
  - AC-2 (PF-1): the T3-PARSE-6 `Float` row of `parser_test.cpp`, `t2_type_4_parameter_float`,
    and `t3_parse_6_float_type`; their new results first hold in this task
  - DR-1 (b); DR-3 (b)
- **Dependencies:** 4
- **Scope:**
  - **Files:**
    - Source: `src/frontend/ast/ast.hpp`, `src/frontend/parser/parser.{hpp,cpp}`,
      `src/runtime/evaluator/type_check.{hpp,cpp}`,
      `src/analysis/semantic_analyzer/validator.{hpp,cpp}`
    - Tests: `tests/unit/frontend/parser/parser_test.cpp`,
      `tests/unit/runtime/evaluator/type_check_test.cpp`,
      `tests/unit/analysis/semantic_analyzer/validator_test.cpp`,
      `tests/unit/runtime/evaluator/evaluate_test.cpp`
    - CLI: new `tests/cli/cases/t4_flt_*.phil`; `tests/cli/cli_cases.cmake` (new registrations,
      and the AC-2 updates below).
  - AC-2 updates (PF-1); fixtures are kept:
    - `parser_test.cpp`, "T3-PARSE-6 Boolean and Symbol types parse; malformed type annotations
      fail", section "malformed let and const types": the row
      `{"let x: Float = 1", TokenKind::TypeFloat, 1}` leaves the malformed-type list. The test
      checks instead that `let x: Float = 1` parses as a `LetDecl` whose type is `Float`, not
      nullable.
    - `t2_type_4_parameter_float`: now valid, exit 0, empty stdout and stderr.
    - `t3_parse_6_float_type`: now the declaration error `type mismatch` at 2:20, exit 65, empty
      stdout. The comment above the T3-PARSE-6 registrations, which says `Float` fails "at the
      word", is updated to match.
  - `TypeName::Float`.
  - Parser:
    - `Float` and `?Float` are accepted wherever a type is (`let`, `const`, parameter, return).
    - `UnsignedInteger`, `?UnsignedInteger`, `ImmutableObject`, and `NullObject` stay
      non-declarable.
    - `? Float` is a syntax error, as for other nullable types.
  - `matchesDeclaredType`: `Float` accepts `Float`; `?Float` accepts `Float` and `null`;
    `Object`/`?Object` accept `Float`.
  - Validator: `Float` gets its own runtime-type bit in `runtimeTypeMask` and is included in
    `Object`'s mask, so `Float` and `?Float` take part in the plan 0003 §4.10 checks.
- **Implementation objective:**
  - Every exhaustive `switch` on `TypeName` gets its final `Float` case in this task:
    `matchesDeclaredType`, `runtimeTypeMask`, and the parser's type-name mapping.
  - No implicit conversion when checking a declared type.
- **Stub and unit-test work:**
  - Stubs: the documented `TypeName::Float` enumerator. The plan names no new functions.
  - `parser_test.cpp`:
    - `Float` and `?Float` as `let`, `const`, parameter, and return types build
      `DeclaredType{TypeName::Float, …}`.
    - T4-FLT-TYPE-3: `UnsignedInteger` and `?UnsignedInteger` as `let` and parameter types fail
      at the word; `? Float` fails as other nullable types do.
  - `type_check_test.cpp` (new test cases; existing tables stay unchanged):
    - The `Float` and `?Float` rows of the plan §4.3 table, checked against an `Integer`,
      `String`, `Function`, `null`, `Boolean`, `Symbol`, and `Float` value.
    - `Object` and `?Object` accept a `Float` value.
  - `validator_test.cpp`:
    - `let a: Float = 1` gives `type mismatch` at `1`.
    - These validate: `let n: ?Float = null`, a `Float` parameter, a `Float` return type, and
      `let f: Float = o` with `o: Object` (checked at runtime).
  - `evaluate_test.cpp`, with each error at its plan location:
    - `g(x: Float)` called with `1` gives `ArgumentType`.
    - A `: Float` function returning `1` gives `ReturnType`.
    - `let f: Float = o` with `o: Object` holding `1` gives `AssignmentType`.
  - CLI: T4-FLT-LEX-2 (`let a: Float = 1`); T4-FLT-TYPE-1 (`let n: ?Float = null`, and a
    function with a `Float` parameter and a `Float` return type that is never called, each
    exit 0); T4-FLT-TYPE-2 (`let f: Float = 1`; `g(x: Float)` called with `1`; a `: Float`
    function returning `1`; `let f: Float = o` with `o` holding `1`); T4-FLT-TYPE-3.
  - The three AC-2 updates above.
- **Acceptance criteria:**
  - All listed tests pass, including the three AC-2 updates.
  - Every other existing test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 3: `Float` literals from AST through evaluation
- **Plan references:**
  - §8 P1-T2 (the `FloatLiteral` node), P1-T3 (`FLOAT` as a `primary`; the `echo` literal rule,
    DQ-5 c), P1-T7 (static type of a `Float` literal), P1-T8 (`FloatLiteral::evaluate`)
  - §3 CH2, CH7
  - §4.3 (runtime representation, lifetime), §4.5, §4.6
  - §5.2 (`echo` row), §5.3 (`type mismatch`, `Float` against `Integer`)
  - §6.1 (iterative destruction), §6.3
  - Tests:
    - T4-FLT-TYPE-1: literal parts (`let a: Float = 1.0`, `let o: Object = 1.5`,
      `echo(typeof(1.5))`, `echo(typeof(o))`)
    - T4-FLT-TYPE-2: `let i: Integer = 1.0`
    - T4-FLT-TYPE-4
    - T4-FLT-LEX-10: the accepted positions and `!-1.5` (`pass -1.5` is task 1's)
    - T4-FLT-LEX-1, -7, -8, -11: the accepted programs, including the draft's legal declarations
    - T4-FLT-EQ-U-1: every case except `round_float(-0.4) == 0.0` (task 8)
    - The CLI cases of the parts above
  - DR-1 (b)
- **Dependencies:** 1, 2, 4
- **Scope:**
  - **Files:**
    - Source: `src/frontend/ast/ast.{hpp,cpp}`, `src/frontend/parser/parser.{hpp,cpp}`,
      `src/analysis/semantic_analyzer/validator.{hpp,cpp}`, `src/runtime/evaluator/evaluate.cpp`
    - Tests: `tests/unit/frontend/ast/ast_test.cpp`,
      `tests/unit/frontend/parser/parser_test.cpp`,
      `tests/unit/analysis/semantic_analyzer/validator_test.cpp`,
      `tests/unit/runtime/evaluator/evaluate_test.cpp`
    - CLI: new `tests/cli/cases/t4_flt_*.phil`; `tests/cli/cli_cases.cmake` (new registrations
      only).
  - AST: `NodeKind::FloatLiteral` and a `FloatLiteral` node that holds its `double`.
  - Parser:
    - A `FloatLiteral` token is a `primary`.
    - `echo(1.5)` and `echo(-1.5)` are syntax errors at the argument's first byte (CH7).
  - Validator:
    - A `Float` literal has static type `Float`, in function bodies and in module-level
      initializers.
    - `NodeKind::FloatLiteral` is handled in every exhaustive `NodeKind` switch.
  - Evaluator: `FloatLiteral::evaluate` creates a new `Float` through the task 4 factory on each
    evaluation.
- **Implementation objective:**
  - In the validator's expression switches, `FloatLiteral` gets its real handling.
  - In the module-item and statement switches, where an expression kind can never appear,
    `FloatLiteral` joins the existing group of such kinds. That is final code, not a
    placeholder (gates).
  - No `static` `Float` instance.
- **Stub and unit-test work:**
  - Stubs: the `FloatLiteral` declaration in `ast.hpp`; the constructor, accessor, `kind()`,
    and `detachChildren` in `ast.cpp`; `FloatLiteral::evaluate` in `evaluate.cpp`.
  - `ast_test.cpp`: construction, value, location, and `kind()`.
  - `parser_test.cpp`:
    - `1.5`, and `-0.5` after `=`, build `FloatLiteral` nodes with the right value and location.
    - `echo(1.5)` and `echo(-1.5)` fail at the argument; `typeof(1.5)` parses.
  - `validator_test.cpp`:
    - `let i: Integer = 1.0` gives `type mismatch` at `1.0`.
    - `let a: Float = 1.0` and `let o: Object = 1.5` validate.
    - `!-1.5` gives `operand of ! must be Boolean` at `-1.5`.
    - `const PI: Float = 3.14159` validates at module level.
  - `evaluate_test.cpp` (source programs; bit-exact `double` comparison):
    - Literal values.
    - `typeof(1.5)` and `typeof(o)` give `"Float"`.
    - `echo(f)` with `f: Float` is the runtime argument-type error.
    - The T4-FLT-EQ-U-1 cases allocated to this task.
  - CLI:
    - T4-FLT-LEX-1: the draft's legal declarations, including `const PI: Float = 3.14159` at
      module level, exit 0.
    - T4-FLT-LEX-7, -8, -11: programs holding the accepted boundary literals and the 1 MiB
      fraction run.
    - T4-FLT-LEX-10: negative `Float` literals after `return`, `(`, `,`, `=`, `==`, and `!=` are
      accepted; after `!` they are `operand of ! must be Boolean`.
    - T4-FLT-TYPE-1: the literal parts (exit 0; `echo(typeof(1.5))` and `echo(typeof(o))` write
      `Float`).
    - T4-FLT-TYPE-2: `let i: Integer = 1.0` is `type mismatch`.
    - T4-FLT-TYPE-4.
- **Acceptance criteria:**
  - All listed tests pass; every existing test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 4: Object model: `Float` class, `value()`, and type checks of `Float` values
- **Plan references:**
  - §8 P1-T4 (except `Integer::value()`, task 7); P1-T6 (`scriptTypeName`, `valuesEqual`)
  - §3 CH2
  - §4.3 (storage, `static_assert`, runtime representation, reading the value), §4.5 (equality,
    DQ-3), §4.6
  - §5.4 (`InternalError` note), §6.2 (no negative zero), §6.3
  - Tests: T4-FLT-INV-U-1; T4-FLT-INV-U-2 (`Float::value()` part); T4-FLT-EQ-U-1
    (`valuesEqual` part)
  - DR-1 (b); DR-2 (a)
- **Dependencies:** None
- **Scope:**
  - **Files:**
    - Source: new `src/runtime/object_model/float_object.{hpp,cpp}`,
      `src/runtime/object_model/object.hpp`, `src/runtime/evaluator/type_check.{hpp,cpp}`,
      `CMakeLists.txt` (only if needed)
    - Tests: `tests/unit/runtime/object_model/object_test.cpp`,
      `tests/unit/runtime/evaluator/type_check_test.cpp`
  - The `Float` class (`ImmutableObject`), with:
    - a new `ObjectType` tag;
    - the private `double`;
    - the `static_assert` with `using FloatValue = double;`;
    - a factory;
    - the public `[[nodiscard]] value() const noexcept` accessor, which returns the stored
      `double` (DR-2 (a)).
  - `scriptTypeName` returns `"Float"`.
  - `valuesEqual`: two `Float` values are equal under IEEE-754 `==` of their `value()`.
    Different runtime classes are never equal.
- **Implementation objective:**
  - The factory raises `InternalError` for NaN, `+Infinity`, and `-Infinity`. It stores `0.0`
    for `-0.0`, by comparison (`value == 0.0`), not by arithmetic.
  - `objectType()` returns the new tag. No `static` or process-global `Float` instance.
  - Every exhaustive `switch` on `ObjectType` (`scriptTypeName`, `valuesEqual`) gets its final
    `Float` case in this task.
- **Stub and unit-test work:**
  - Stubs:
    - `float_object.hpp`: the class declaration, factory, and `value()`.
    - `float_object.cpp`: the definitions.
    - `object.hpp`: the `ObjectType` enumerator.
  - `object_test.cpp`:
    - T4-FLT-INV-U-1:
      - NaN, `+Infinity`, and `-Infinity` raise `InternalError`.
      - `DBL_MAX` and the smallest subnormal are stored unchanged.
      - `-0.0` is stored as `0.0`: bit-exact, with `std::signbit` false.
      - The `static_assert` compiles.
    - T4-FLT-INV-U-2 (`Float` part): `value()` returns the stored `double` bit-exactly for
      `1.5`, `DBL_MAX`, the smallest subnormal, and `0.0` created from `-0.0` (sign bit clear),
      and is `noexcept`.
    - `objectType()` is the new tag, distinct from every existing tag.
  - `type_check_test.cpp` (new test cases):
    - `scriptTypeName` of a `Float`.
    - `valuesEqual`:
      - `1.5` and `1.5` are equal; `1.5` and `2.5` are not.
      - `Integer 1` and `Float 1.0` are not equal; `Float 1.0` and `String "1.0"` are not
        equal.
      - A `Float` made from `-0.0` equals `0.0`.
- **Acceptance criteria:**
  - All listed tests pass; every existing object-model and type-check test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 5: Rounding core
- **Plan references:**
  - §8 P1-T5
  - §4.6 (no `<cfenv>`), §4.7.2, §4.7.3, §4.7.4 (DQ-1), §4.11
  - §6.2
  - Tests: T4-RND-I-1, -2, -3, T4-RND-F-1, -2, -3, -4, -6, -9 (values), T4-RND-U-3
- **Dependencies:** None
- **Scope:**
  - **Files:** new `src/runtime/numeric/rounding.{hpp,cpp}`, `CMakeLists.txt` (only if needed),
    new `tests/unit/runtime/numeric/rounding_test.cpp`.
  - Pure, `noexcept` functions with no AST or object-model dependency:
    `roundHalfAwayFromZero` and `roundHalfToEven` → `std::optional<std::int64_t>` (empty when out
    of range); `roundToPrecision(double value, std::int64_t precision, TieRule)` →
    `std::optional<double>` (empty when not finite).
- **Implementation objective:**
  - Tie rules of §4.7.2; exact `Integer` range check of §4.7.3; conversion to `std::int64_t`
    only after the check.
  - `roundToPrecision` works on the shortest fixed decimal form from `std::to_chars` in a bounded
    buffer, rounds digits, and converts back with `std::from_chars`; clamps `precision` (never
    negates it); zero results may be either sign (the `Float` factory normalizes), but unit tests
    of T4-RND-F-3/-6 check the final `Float` in task 8.
  - No `<cfenv>`, no `std::lround`/`llround`/`rint`/`nearbyint`/`lrint`, no recursion.
- **Stub and unit-test work:**
  - Stubs: declarations in `rounding.hpp` (including the `TieRule` enumeration; enumerator names
    are a later-stage detail); `noexcept` definitions in `rounding.cpp`.
  - `rounding_test.cpp`: every value of T4-RND-I-1, -2, -3 (including `INT64_MIN`, 2^63, the
    doubles next to ±2^63, `1e300`-scale input → empty); T4-RND-F-1, -2, -3 (precision 400,
    `INT64_MAX`, -400, `INT64_MIN`), -4 (`DBL_MAX` at -308 → empty; at 0 → `DBL_MAX`; at -309 →
    zero), -9 (shortest decimal form cases); T4-RND-U-3 (results identical under `FE_UPWARD` and
    `FE_DOWNWARD`; the test restores the mode). Run under UBSan with no report.
- **Acceptance criteria:**
  - All listed tests pass.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 6: `round()` and `round_banker()` from AST through evaluation
- **Plan references:**
  - §8 P1-T2:
    - the `NumericCall` node of §4.11 with `detachChildren` and the worklist-running destructor;
    - `NumericFunction` `Round` and `RoundBanker`.
  - §8 P1-T3: the `round` and `round_banker` pseudo-calls.
  - §8 P1-T7: their static type, name resolution in their arguments, and the module-level rule.
  - §8 P1-T8: `RuntimeErrorKind::IntegerRange`, and the evaluation of these two functions.
  - §3 CH5, CH6, CH8 (`IntegerRange`)
  - §4.7.1, §4.7.2, §4.7.3, §4.11
  - §5.2 (pseudo-call rows, for these two words), §5.3 (`type mismatch`; module-level row),
    §5.4 (`ArgumentType`, `IntegerRange`)
  - §6.1, §6.3
  - Tests:
    - T4-RND-I-1, -2, -3 (evaluator values and `IntegerRange`); T4-RND-I-4
    - T4-RND-A-1: `round(1)`, `round(null)`, `round("a")`, `round_banker(true)`
    - T4-RND-A-3: `round()`, `round(1.5, 2)`, `round_banker()`, `round_banker(1.5, 0)`
    - T4-RND-A-4: the `round` and `round_banker` parts, including `return round` and
      `typeof(round_banker)`
    - T4-RND-A-5, T4-RND-A-6, T4-RND-N-1
    - The CLI cases of the parts above
  - DR-1 (b)
- **Dependencies:** 3, 5
- **Scope:**
  - **Files:**
    - Source: `src/frontend/ast/ast.{hpp,cpp}`, `src/frontend/parser/parser.{hpp,cpp}`,
      `src/analysis/semantic_analyzer/validator.{hpp,cpp}`, `src/common/errors.{hpp,cpp}`,
      `src/runtime/evaluator/evaluate.cpp`
    - Tests: `tests/unit/frontend/ast/ast_test.cpp`,
      `tests/unit/frontend/parser/parser_test.cpp`,
      `tests/unit/analysis/semantic_analyzer/validator_test.cpp`,
      `tests/unit/common/errors_test.cpp`, `tests/unit/runtime/evaluator/evaluate_test.cpp`
    - CLI: new `tests/cli/cases/t4_rnd_*.phil`; `tests/cli/cli_cases.cmake` (new registrations
      only).
  - AST:
    - `NodeKind::NumericCall` and the `NumericCall` node: a `NumericFunction`, a first
      argument, and an optional second argument (§4.11).
    - After this task, `NumericFunction` has only `Round` and `RoundBanker`. Tasks 8, 17, and 18
      add the rest.
  - Parser:
    - `round` and `round_banker` take exactly one argument; each argument list is one parser
      nesting level.
    - Wrong arity is a syntax error at the keyword, with the existing message.
    - Any non-call use of either word is a syntax error at the word, with the existing message.
  - Validator:
    - Static type `Integer`.
    - Names inside the argument are resolved; the argument's type is left to runtime (DQ-5 b).
    - In a module-level initializer: `not allowed in a module-level initializer` at the
      keyword (DQ-5 a).
    - `NodeKind::NumericCall` is handled in every exhaustive `NodeKind` switch.
  - `RuntimeErrorKind::IntegerRange`, thrown with the message `result out of Integer range`.
  - Evaluator: `NumericCall::evaluate` for `Round` and `RoundBanker`.
- **Implementation objective:**
  - Evaluation order (plan 0003 D5):
    1. Take the depth guard.
    2. Evaluate `value` into an owning local.
    3. Check that it is a `Float`. Otherwise raise `ArgumentType` at its first byte; this
       includes `null` and `Integer`.
    4. Compute with the task 5 core. An empty result raises `IntegerRange` at the keyword.
  - Destruction stays iterative (`detachChildren`).
  - Every `switch` on `NumericFunction` is exhaustive, with no `default:`, and has a final case
    for each enumerator.
  - New `NodeKind` labels follow the gates' rule.
  - Until task 8, `round_float` and `round_float_banker` are reserved words with no grammar
    rule, so any use is a syntax error at the word. No test of this task pins that interim
    result.
- **Stub and unit-test work:**
  - Stubs:
    - `ast.hpp`: `NumericFunction`, the `NumericCall` declaration, and `NodeKind::NumericCall`.
    - `ast.cpp`: the constructor, accessors, `kind()`, `detachChildren`, and the destructor.
    - `errors.hpp`: the `IntegerRange` enumerator.
    - `evaluate.cpp`: `NumericCall::evaluate`.
  - `ast_test.cpp`:
    - Construction and accessors, with and without a second argument; `kind()`.
    - Destruction of a deep chain through `NumericCall` arguments without recursion, as the
      existing destruction tests do.
  - `parser_test.cpp`:
    - The node shape of `round(1.5)` and `round_banker(1.5)`.
    - The T4-RND-A-3 and T4-RND-A-4 cases allocated here.
    - T4-RND-N-1: argument lists nested so that the innermost `(` opens level 256 are accepted;
      one more fails at the `(` of level 257.
  - `validator_test.cpp`:
    - T4-RND-I-4: `let i: Integer = round(1.5)` validates; `let s: String = round(1.5)` and
      `let f: Float = round_banker(1.5)` give `type mismatch` at the keyword.
    - `round(1)` validates, because the argument is checked at runtime.
    - T4-RND-A-5; T4-RND-A-6.
  - `errors_test.cpp`: the new kind.
  - `evaluate_test.cpp` (source programs; bit-exact where a `double` is involved):
    - Every T4-RND-I-1, -2, and -3 value.
    - The location and message of `IntegerRange`.
    - The T4-RND-A-1 cases allocated here, located at the argument.
    - `echo(typeof(round(1.5)))` writes `Integer`.
    - Run under UBSan with no report.
  - CLI (`round` and `round_banker` only): T4-RND-I-1 to -4 (for example exit 3 for
    `round(2.5)` and 253 for `round(-2.5)`; `IntegerRange` exit 70); the T4-RND-A-1, -3, and -4
    cases allocated here; T4-RND-A-5, -6; T4-RND-N-1.
- **Acceptance criteria:**
  - All listed tests pass; every existing test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 7: Object model: `Integer::value()`
- **Plan references:**
  - §8 P1-T4 (the `Integer::value()` accessor); DR-2 (a). The developer left the task assignment
    to this stage, which assigned the accessor to this task.
  - §4.3 ("Reading the value"; storage stays private to the owning class)
  - Tests: T4-FLT-INV-U-2 (`Integer::value()` part)
  - Consumers:
    - §4.7.4 (`precision` is an `Integer`; task 8)
    - §4.8.3, §4.8.4, §4.8.5, §4.8.9 (`Integer` operands; tasks 12, 14, 15)
    - §4.10 (task 18)
- **Dependencies:** None
- **Scope:**
  - **Files:** `src/runtime/object_model/integer.{hpp,cpp}`,
    `tests/unit/runtime/object_model/integer_test.cpp`.
  - A public `[[nodiscard]] std::int64_t value() const noexcept` that returns the stored value.
- **Implementation objective:**
  - The storage member stays private.
  - `Integer::equals`, `Integer::exitStatus`, and the constructor are unchanged.
  - The documentation comment says the accessor exists because of DR-2 (a).
- **Stub and unit-test work:**
  - Stubs: the `value()` declaration and definition.
  - `integer_test.cpp`:
    - T4-FLT-INV-U-2 (`Integer` part): `value()` returns `0`, `-1`, `INT64_MIN`, and
      `INT64_MAX` unchanged (and `300`), and is `noexcept`.
    - Two `Integer`s whose `value()` results are equal also satisfy `equals`.
- **Acceptance criteria:**
  - All listed tests pass; every existing `Integer` test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 8: `round_float()` and `round_float_banker()` from AST through evaluation
- **Plan references:**
  - §8 P1-T2 (`NumericFunction` `RoundFloat`, `RoundFloatBanker`)
  - §8 P1-T3: the two pseudo-calls, with one or two arguments.
  - §8 P1-T7: their static type, name resolution in their arguments, and the module-level rule.
  - §8 P1-T8: `RuntimeErrorKind::NonFiniteResult`, and their evaluation with `precision`.
  - §3 CH5, CH6, CH8 (`NonFiniteResult`)
  - §4.6, §4.7.1, §4.7.2, §4.7.4 (DQ-1)
  - §5.2, §5.3, §5.4 (`ArgumentType` for `value` and `precision`; `NonFiniteResult`)
  - §6.2, §6.3
  - Tests:
    - T4-RND-F-1 to -6, -9: evaluator values; the `NonFiniteResult` location for T4-RND-F-4;
      the static parts of T4-RND-F-5
    - T4-RND-A-1: `round_float(1, 2)`, `round_float(1.5, 2.0)`, `round_float(1.5, null)`
    - T4-RND-A-2
    - T4-RND-A-3: `round_float()`, `round_float(1.5, 2, 3)`, `round_float_banker()`
    - T4-RND-A-4: the `round_float` and `round_float_banker` parts, including `f(round_float)`
    - T4-FLT-EQ-U-1: `round_float(-0.4) == 0.0`
    - The CLI cases of the parts above
  - DR-1 (b); DR-2 (a)
- **Dependencies:** 6, 7
- **Scope:**
  - **Files:**
    - Source: `src/frontend/ast/ast.{hpp,cpp}`, `src/frontend/parser/parser.{hpp,cpp}`,
      `src/analysis/semantic_analyzer/validator.{hpp,cpp}`, `src/common/errors.{hpp,cpp}`,
      `src/runtime/evaluator/evaluate.cpp`
    - Tests: `tests/unit/frontend/ast/ast_test.cpp`,
      `tests/unit/frontend/parser/parser_test.cpp`,
      `tests/unit/analysis/semantic_analyzer/validator_test.cpp`,
      `tests/unit/common/errors_test.cpp`, `tests/unit/runtime/evaluator/evaluate_test.cpp`
    - CLI: new `tests/cli/cases/t4_rnd_*.phil`; `tests/cli/cli_cases.cmake` (new registrations
      only).
  - `NumericFunction` `RoundFloat` and `RoundFloatBanker`.
  - Parser:
    - One or two arguments; each argument list is one nesting level.
    - Arity and non-call-use errors as in task 6.
  - Validator:
    - Static type `Float`.
    - Names inside the arguments are resolved; argument types are left to runtime.
    - The module-level rule, as in task 6.
  - `RuntimeErrorKind::NonFiniteResult`, thrown with the message `result is not a finite number`.
  - Evaluator: the two new `NumericCall` cases.
- **Implementation objective:**
  - Evaluation order (plan 0003 D5):
    1. Take the depth guard.
    2. Evaluate `value` into an owning local and check that it is a `Float` (`ArgumentType` at
       its first byte otherwise).
    3. If `precision` is present, evaluate it and check that it is an `Integer`, read through
       `Integer::value()` (task 7). If `value` failed, `precision` is not evaluated.
    4. Compute with `roundToPrecision`. An omitted `precision` is `0`.
  - An empty core result raises `NonFiniteResult` at the keyword.
  - The result goes through the `Float` factory, so it is never `-0.0`.
  - Every `NumericFunction` switch that task 6 wrote gets its final cases for the two new
    enumerators. No `default:`.
- **Stub and unit-test work:**
  - Stubs: the two enumerators; the `NonFiniteResult` enumerator.
  - `ast_test.cpp`: a `NumericCall` with each new enumerator, with and without a second
    argument.
  - `parser_test.cpp`:
    - The node shape of `round_float(1.5, 2)`: the enumerator and both arguments.
    - The T4-RND-A-3 and T4-RND-A-4 cases allocated here.
  - `validator_test.cpp`:
    - `let f: Float = round_float(1.5)` validates.
    - `let i: Integer = round_float(1.5)` gives `type mismatch` at the keyword.
    - The module-level rule for both words, as T4-RND-A-5 does for `round`.
  - `errors_test.cpp`: the new kind.
  - `evaluate_test.cpp` (source programs; bit-exact `double` comparison):
    - T4-RND-F-1, -2, -3, -4, -6, and -9 values.
    - The `NonFiniteResult` location.
    - The T4-RND-A-1 cases allocated here, located at the right argument.
    - T4-RND-A-2: order and stdout.
    - `echo(typeof(round_float(1.5, 1)))` writes `Float`.
    - `round_float(-0.4) == 0.0` is `true`.
    - Run under UBSan with no report.
  - CLI (`round_float` and `round_float_banker` only): T4-RND-F-4 (`NonFiniteResult` exit 70),
    T4-RND-F-5; the T4-RND-A-1, -3, and -4 cases allocated here; T4-RND-A-2.
- **Acceptance criteria:**
  - All listed tests pass; every existing test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 9: Part 1 completion check
- **Plan references:**
  - §8 P1-T9 and "Order of parts" (all of Part 1 before Part 2); §8 "Test placement"
  - §5 (Part 1 rows), §9.1–§9.5, AC-1
  - Revision 3 moved every P1-T9 CLI case into the task that completes the last behavior it
    depends on (tasks 1, 2, 3, 6, 8). This task keeps its number and becomes the Part 1 gate.
- **Dependencies:** 1, 2, 3, 4, 5, 6, 7, 8
- **Scope:**
  - **Files:** none (checks only). This task adds no test and changes no source.
  - Confirm that every §9.1–§9.5 case is present, in the task the "Traceability" table names,
    with the class, line, column, exit status, stdout, and (where §5 gives it in `code`) message
    the plan requires.
  - Confirm that every Part 1 row of §5 has at least one test (AC-1 for Part 1).
  - Confirm that the three PF-1 AC-2 updates were made in task 2 and that no other existing test
    was changed.
  - Run the every-task gates on the combined Part 1 state: warning-free Debug build,
    `clang-tidy`, and the full suite in Debug and `build-asan/`.
- **Implementation objective:** Part 2 starts from a complete, green Part 1. A missing or wrong
  case is reported with the owning task number, and the reviser fixes it in that task's scope.
- **Stub and unit-test work:** none.
- **Acceptance criteria:**
  - Every check above passes, or each gap is recorded with its owning task and then fixed.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 10: Lexer: operator tokens, `MinusMinus`, new negative-literal positions
- **Plan references:**
  - §8 P2-T1
  - §3 CH10, CH12
  - §4.8.1 (tokens, maximal munch, comments first), §4.8.2 (lexing `-`, `MinusMinus`, positions)
  - §5.1 (last row)
  - §6.1 (malformed operator sequences; 100,000 `-` in one linear pass)
  - AC-2 (`lexer_test.cpp` "T2-LEX-5" section `return --1`; "T-LEX-12" section "a final / is an
    unexpected character")
  - Tests: T4-OP-LEX-1, -2, -3; T4-GRP-2 (lexing and lexical errors); T4-NEG-7 and T4-NEG-10
    (lexer parts); the `+` cases of T4-OP-PARSE-2 and T4-FLT-LEX-2 (`let b: Float = +1.1`),
    whose result (syntax error at the `+`) first holds here (plan P1-T9, P2-T7)
- **Dependencies:** 1, 9
- **Scope:**
  - **Files:** `src/frontend/lexer/token.hpp`, `src/frontend/lexer/lexer.cpp`,
    `tests/unit/frontend/lexer/lexer_test.cpp`, `tests/unit/frontend/parser/parser_test.cpp`
    (the `+` cases only), new `tests/cli/cases/t4_op_*.phil`, `t4_grp_*.phil`, and
    `t4_flt_*.phil` for the cases below, `tests/cli/cli_cases.cmake` (new registrations only).
  - Tokens `Plus`, `Star`, `StarStar`, `Slash`, `Percent` with maximal munch; `//` and `/*` are
    checked before `Slash`.
  - Reserved `MinusMinus` for two adjacent `-`, checked before the negative-literal rule, in
    every position.
  - `+`, `-`, `*`, `/`, `%`, `**` added to the negative-literal positions for both literal kinds.
  - No parser change. A `Plus` where an operand is expected already reaches the parser's
    existing `invalid expression` error at the `+` (no unary plus, §4.8.2). A `MinusMinus`
    reaches the parser's existing errors at its first `-`; task 15 adds the DQ-21 message.
- **Implementation objective:**
  - Every existing negative-literal rule applies in the new positions (errors at the second `-`).
  - `)` is not a position; a `-` after an operand is `Minus`.
  - Strings and comments never produce `MinusMinus`.
- **Stub and unit-test work:**
  - Stubs: the new token kinds in `token.hpp`.
  - `lexer_test.cpp`: T4-OP-LEX-1, -2, -3; T4-GRP-2 lexing (`(-2)`, `( -2 )`, `(-0.5)`, `(a)-1`,
    `(a) -1`, `(1)-1`, `(-0)`, `(-007)`, `(-0.0)`); T4-NEG-7 lexer part
    (`(-9223372036854775808)` one literal; `- 9223372036854775808`,
    `-/*c*/9223372036854775808`, `-(9223372036854775808)` give `integer literal out of range` at
    the `9`); T4-NEG-10 lexer part (`--` one token at the first `-`; `---x` is `MinusMinus`,
    `Minus`, `x`; `"--"`, `// --`, `/* -- */` give no `MinusMinus`; 100,000 `-` in one pass).
  - AC-2 updates, keeping each fixture: "T2-LEX-5 …" section "return --1 is Minus, Minus, 1" now
    expects `KeywordReturn`, `MinusMinus` at 1:8, `IntegerLiteral(1)` at 1:10, with the section
    title updated to match; "T-LEX-12" section "a final / is an unexpected character" now
    expects a `Slash` token and keeps checking the exact-size end-of-input lookahead.
  - `parser_test.cpp`: `return +1`, `let b: Float = +1.1`, `return +x`, and `return +(1)` fail
    at the `+` with `invalid expression`.
  - CLI:
    - T4-OP-LEX-3: each lexical error at the second `-`.
    - T4-GRP-2: `(-0)` and `(-007)` give `integer literal has a leading zero` and `(-0.0)` gives
      `negative zero literal`, each at the `-`.
    - T4-OP-PARSE-2: `return +1`, `return +x`, and `return +(1)` are syntax errors at the `+`.
    - T4-FLT-LEX-2: `let b: Float = +1.1` is a syntax error at the `+`.
- **Acceptance criteria:**
  - All listed tests pass, including the two AC-2 lexer updates; every other existing test passes
    unchanged (`t2_lex_3_minus_minus_1` still fails at 2:12).
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 11: Grouping parentheses and the expression tree-height rule
- **Plan references:**
  - §8 P2-T3, these parts:
    - grouping parentheses as a `primary` with no AST node, distinct from call and pseudo-call
      argument lists;
    - one nesting level per group;
    - the malformed-group errors;
    - the tree-height rule of §4.8.7 for the existing expression nodes (`!`, `==`, `!=`, calls,
      pseudo-calls) and for groups.
  - §3 CH14, CH15
  - §4.5 and DQ-16 (the `echo` literal rule sees through groups); §4.8.7; §4.8.8 (DQ-8, DQ-15,
    DQ-16)
  - §5.2 (group rows; nesting and height rows)
  - §6.1
  - Tests (only the parts without arithmetic operators; the rest is in tasks 12, 14, 15, and
    18):
    - T4-GRP-1: `return (1)`, `return ((((1))))`, `!(1 == 2)`, `!(!true)`
    - T4-GRP-3: `echo(typeof((1.5)))`; `const P: Integer = (round(1.5))`
    - T4-GRP-4: `echo((1))`, `echo((null))`, `echo((true))`, `echo((-1.5))`, `echo((s))`
    - T4-GRP-5: `return ()`, `f(())`, `return ((1)`, `return (1, 2)`, `return 1)`,
      `return (1))`, `return (f)(1)`, `(f())` alone on a line, `return (+1)`, `return !!x`
    - T4-GRP-6: everything except `intdiv(7, 2)`
    - T4-GRP-N-1: pure groups, including around a negative literal
    - T4-GRP-N-2
    - T4-OP-N-5
    - The CLI cases of the parts above (plan §8 "Test placement")
  - DR-1 (b)
- **Dependencies:** 10
- **Scope:**
  - **Files:**
    - Source: `src/frontend/parser/parser.{hpp,cpp}`
    - Tests: `tests/unit/frontend/parser/parser_test.cpp`,
      `tests/unit/analysis/semantic_analyzer/validator_test.cpp`,
      `tests/unit/runtime/evaluator/evaluate_test.cpp`
    - CLI: new `tests/cli/cases/t4_grp_*.phil`; `tests/cli/cli_cases.cmake` (new registrations
      only); large inputs are generated at test time as the existing large-input cases are
      (`tests/cli/run_case.cmake`).
  - A `(` in operand position that does not directly follow an identifier or a
    pseudo-function keyword opens a group (`'(' expression ')'`) that returns the inner node.
  - Each group enters one parser nesting level at its `(` and releases it on every path.
  - Malformed groups (§4.8.8):
    - `()` is `invalid expression` at the `)`.
    - A missing `)` is `expected ) after expression` at the newline, end of file, or `,`.
    - An unmatched `)`, or a `(` after a complete operand, is a syntax error at that token.
    - A statement that starts with a grouping `(` is `invalid statement`.
  - The `echo` literal rule sees through groups (DQ-16).
  - Tree height (§4.8.7):
    - Each subexpression's height is computed bottom-up and carried with it; a group carries
      height without storing it in a node.
    - Block level plus height may not exceed 256. Otherwise the error is
      `nesting exceeds parser limit` at the node's `!`, operator, or call/pseudo-call `(`, or
      at the group's `(`.
- **Implementation objective:**
  - No new AST node and no new enumerator; the validator and evaluator need no change, because
    groups are transparent.
  - The existing top-down count is unchanged.
  - No C++ frame per group beyond the existing expression recursion bound.
  - Every existing nesting test passes unchanged (T4-OP-N-5).
- **Stub and unit-test work:**
  - Stubs: declarations for any new parse helpers. Names are a later-stage detail (architecture
    §6 item 5).
  - `parser_test.cpp`:
    - Groups return the inner node, with no extra node.
    - Every T4-GRP-5 and T4-GRP-6 case allocated here, with its location and message.
    - T4-GRP-N-1 pure-group limits (function body and module level, including around `-2`).
    - T4-GRP-N-2: 100,000 `(` with and without `)`, with no stack overflow.
    - Boundary tests of the §4.8.7 rule using the constructs available in this task (calls,
      `!`, `==`/`!=`, groups), mirroring T4-OP-N-3.
  - `validator_test.cpp`: `const P: Integer = (round(1.5))` gives
    `not allowed in a module-level initializer` at `round`.
  - `evaluate_test.cpp`:
    - `(1)`, `((((1))))`, `!(1 == 2)`, and `!(!true)` give their values.
    - `echo((s))` writes `s`'s value.
    - `echo(typeof((1.5)))` writes `Float`.
  - CLI (the parts allocated here; no arithmetic operators):
    - T4-GRP-1: `return (1)` and `return ((((1))))` exit 1.
    - T4-GRP-3: `echo(typeof((1.5)))` writes `Float`; `const P: Integer = (round(1.5))` at
      module level is `not allowed in a module-level initializer` at `round`.
    - T4-GRP-4: `echo((1))`, `echo((null))`, `echo((true))`, and `echo((-1.5))` are syntax
      errors at the literal's first byte; `echo((s))` writes `s`'s value.
    - T4-GRP-5: the cases allocated here, each at its plan location, exit 65, empty stdout.
    - T4-GRP-6: the CLI-observable cases allocated here (calls still parse as calls; `f(1,)`
      keeps its trailing-comma error).
    - T4-GRP-N-1: pure groups and groups around a negative literal, accepted (exit 1) and
      rejected at the plan's `(`, in a function body and at module level.
    - T4-GRP-N-2: the two 100,000-`(` lines.
- **Acceptance criteria:**
  - All listed tests pass; every existing test passes unchanged, including T3-NEST-* and earlier
    nesting tests.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 12: `+`, `-`, `*`, `/`, `%` from AST through evaluation
- **Plan references:**
  - §8 P2-T2: `Add`, `Subtract`, `Multiply`, `Divide`, `Remainder`
  - §8 P2-T3, these parts:
    - the `additive` and `multiplicative` levels, each with one iterative loop;
    - nesting and tree height for their nodes;
    - no unary plus;
    - the statement rules;
    - missing-operand errors.
  - §8 P2-T5, these parts:
    - operand checks and messages for `+`, `-`, `*`, `/`, `%`;
    - the internal *Integer or Float* static type and its `V` set;
    - result static types;
    - arithmetic in module-level initializers (DQ-9).
  - §8 P2-T6, these parts:
    - `RuntimeErrorKind::DivisionByZero`;
    - evaluation of these operators.
  - §8 P2-T7 / AC-2: the four subtraction CLI updates (DR-3 (b))
  - §3 CH8, CH11, CH13, CH14
  - §4.8.1, §4.8.2 (binary subtraction, no unary plus, statements), §4.8.3, §4.8.4, §4.8.6,
    §4.8.7, §4.8.8
  - §5.2, §5.3, §5.4 (rows for these operators)
  - §6.1, §6.2, §6.3
  - Tests (the parts that use only these operators, together with Part 1 constructs and groups):
    - Parsing:
      - T4-OP-PARSE-1: the values and tree shapes without `**`, including `!a * b`
      - T4-OP-PARSE-2: `pass -1` and a line `-x` alone (the `+` cases are task 10's;
        `return - +1` is task 15's)
      - T4-OP-PARSE-4: `return 1 +`, `return 1 + * 2`, `f(1 +)`
      - T4-OP-PARSE-5
    - Types:
      - T4-OP-TYPE-1; T4-OP-TYPE-2
      - T4-OP-TYPE-3: the parts without `**`
      - T4-OP-TYPE-4: `typeof(1 + 1)`, `typeof(1 + 1.0)`, `typeof(1 / 1)`, `typeof(7 % 2)`
      - T4-OP-TYPE-5
    - Values: T4-OP-INT-1, T4-OP-FLT-1, -2, T4-OP-DIV-1, -2, T4-OP-MOD-1, -2, T4-OP-EQ-1
    - Contexts and nesting:
      - T4-OP-CTX-1; T4-OP-CTX-2 (`f() - g() - h()`); T4-OP-CTX-3
      - T4-OP-N-1 (`+`, `*`, `-` chains); T4-OP-N-2 (100,000 `+`); T4-OP-N-3; T4-OP-N-4
    - Groups:
      - T4-GRP-1: the parts without `**` or unary minus
      - T4-GRP-2: evaluation of `(a)-1`, `(a) -1`, `(1)-1`
      - T4-GRP-3: the arithmetic parts
      - T4-GRP-4: `(1 + 2)` parts and the `(1 + 2) * 3` tree shape
      - T4-GRP-5: `return 1 + ()`, `return (1 + 2` (at the end of a line and at the end of the
        file), `(a + b) * c`
      - T4-GRP-N-1: alternating `(1 + ` levels
      - T4-GRP-N-3
    - The CLI cases of the parts above (plan §8 "Test placement")
  - DR-1 (b); DR-2 (a); DR-3 (b)
- **Dependencies:** 7, 11, 13
- **Scope:**
  - **Files:**
    - Source: `src/frontend/ast/ast.{hpp,cpp}`, `src/frontend/parser/parser.{hpp,cpp}`,
      `src/analysis/semantic_analyzer/validator.{hpp,cpp}`, `src/common/errors.{hpp,cpp}`,
      `src/runtime/evaluator/evaluate.cpp`
    - Tests: `tests/unit/frontend/ast/ast_test.cpp`,
      `tests/unit/frontend/parser/parser_test.cpp`,
      `tests/unit/analysis/semantic_analyzer/validator_test.cpp`,
      `tests/unit/common/errors_test.cpp`, `tests/unit/runtime/evaluator/evaluate_test.cpp`
    - CLI: new `tests/cli/cases/t4_op_*.phil` and `t4_grp_*.phil` for the cases below;
      `tests/cli/cli_cases.cmake` (new registrations, and the registrations of the four AC-2
      cases below); large inputs are generated at test time as the existing large-input cases
      are (`tests/cli/run_case.cmake`).
  - AST: `BinaryOperator` `Add`, `Subtract`, `Multiply`, `Divide`, `Remainder`.
  - Parser:
    - `equality := additive { … }`, `additive := multiplicative { ('+' | '-') multiplicative }`,
      and `multiplicative := unary { ('*' | '/' | '%') unary }`. Here `unary` is the plan 0003
      form; tasks 14 and 15 extend it.
    - Each operator enters one nesting level; height applies to each node.
    - A `Plus` in operand position is `invalid expression` at the `+`.
    - Statements are unchanged (§4.8.1).
  - Validator:
    - Operand checks, with `E` as plan §4.8.3: `operand of <op> must be Integer or Float`, and
      `operand of % must be Integer`.
    - The internal *Integer or Float* static type. Its representation is a later-stage detail
      (architecture §6 item 6).
    - Result static types.
    - These operators are allowed in module-level initializers; numeric pseudo-calls are still
      rejected there.
  - `RuntimeErrorKind::DivisionByZero`, thrown with the message `division by zero`.
  - Evaluator: arithmetic `BinaryExpr` evaluation.
  - AC-2 CLI updates (DR-3 (b)); fixtures are kept:
    - `t2_lex_3_identifier_minus_1` and `t2_lex_3_identifier_space_minus_1`: exit 0.
    - `t2_lex_3_call_minus_1`: exit 0.
    - `t2_lex_3_call_minus_0`: exit 1.
- **Implementation objective:**
  - Binary evaluation:
    1. Take the depth guard.
    2. Evaluate the left operand into an owning local and check it (`OperandType` at its first
       byte).
    3. Then do the same for the right operand.
    4. Convert mixed operands (`Integer` to the nearest `double`).
    5. Compute with the task 13 core. Computation errors (`DivisionByZero`, `NonFiniteResult`)
       are raised at the operator token.
  - `==` and `!=` keep their behavior and order.
  - `Integer` values are read through `Integer::value()` and `Float` values through
    `Float::value()`. `Float` results go through the factory.
  - Errors in a module-level initializer (for example `const X: Integer = 1 % 0`) stop the
    program before `main`.
  - Every `switch` on `BinaryOperator` (in the validator and evaluator) gets its final cases for
    the five enumerators. No `default:`.
  - The validator and evaluator recurse at most 256 levels plus a constant.
- **Stub and unit-test work:**
  - Stubs:
    - the five enumerators;
    - the `DivisionByZero` enumerator;
    - declarations for new parse functions (named after the §4.8.1 rules where practical).
  - `ast_test.cpp`:
    - A `BinaryExpr` with each new enumerator keeps its operator, operator location, and
      operands.
    - Iterative destruction of a deep chain.
  - `parser_test.cpp`:
    - The tree shapes and syntax errors allocated here, with locations.
    - T4-OP-N-1 to -4 limits and locations.
    - A 100,000-operator line with no stack overflow.
  - `validator_test.cpp`:
    - Every declaration error and static outcome allocated here.
    - T4-OP-CTX-1 module-level cases.
    - The recursion-depth bound for the deepest accepted inputs of T4-OP-N-4 and T4-GRP-N-3.
  - `errors_test.cpp`: the new kind.
  - `evaluate_test.cpp` (source programs; bit-exact `double` comparison):
    - Every value, Boolean, and runtime error allocated here, with its location.
    - T4-OP-TYPE-2 order and stdout.
    - T4-OP-CTX-2 order for `-`.
    - The recursion-depth bound.
    - Run under UBSan with no report.
  - CLI (the parts allocated here; values that are `Float` or Boolean stay in unit tests):
    - T4-OP-PARSE-1 exit statuses without `**`; T4-OP-PARSE-2 (`pass -1`, `-x` alone);
      T4-OP-PARSE-4 and T4-OP-PARSE-5 cases allocated here.
    - T4-OP-TYPE-1 declaration errors; T4-OP-TYPE-2 errors and stdout; T4-OP-TYPE-3 and -4
      parts without `**`; T4-OP-TYPE-5.
    - The exit-status and runtime-error cases of T4-OP-INT-1, T4-OP-FLT-2, T4-OP-DIV-2,
      T4-OP-MOD-1, T4-OP-MOD-2.
    - T4-OP-CTX-1, T4-OP-CTX-2 (`f() - g() - h()`), T4-OP-CTX-3.
    - T4-OP-N-1 (`+`, `*`, `-`), T4-OP-N-2 (100,000 `+`), T4-OP-N-3, T4-OP-N-4.
    - T4-GRP-1, -3, -4, -5 parts allocated here (for example `return (1 + 2) * 3` exits 9);
      T4-GRP-N-1 alternating levels; T4-GRP-N-3.
  - `cli_cases.cmake`: the four AC-2 registration updates.
- **Acceptance criteria:**
  - All listed tests pass, including the four updated AC-2 cases.
  - Every other existing test passes unchanged. The other AC-2 cases still pass with their
    current registrations, because a `Minus` in operand position is still a syntax error at the
    `-` until task 15.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 13: Arithmetic core
- **Plan references:**
  - §8 P2-T4
  - §4.6, §4.8.3 (mixed conversion), §4.8.4, §4.8.5, §4.8.9 (`Integer` and `Float` negation),
    §4.11
  - §6.2
  - Tests: T4-OP-INT-1, T4-OP-FLT-1, -2, T4-OP-DIV-1, -2, T4-OP-MOD-1, -2, T4-OP-POW-1 to -5
    (core values); T4-NEG-2, T4-NEG-3 (negation core)
- **Dependencies:** 5, 9
- **Scope:**
  - **Files:** new `src/runtime/numeric/arithmetic.{hpp,cpp}`, `CMakeLists.txt` (only if
    needed), new `tests/unit/runtime/numeric/arithmetic_test.cpp`.
  - Pure, `noexcept` functions with no AST or object-model dependency, returning a value or an
    error code (`DivisionByZero`, `NonFiniteResult`): wrapping `Integer` `+`, `-`, `*`, and
    negation (`0 - v` on `std::uint64_t`); `Integer` `%`; `Integer` `**` for both exponent signs;
    `double` `+`, `-`, `*`, `/`, `**` with the zero-divisor and finiteness checks; `double`
    negation.
- **Implementation objective:**
  - No signed overflow; `INT64_MIN % -1` and `INT64_MIN / -1` never evaluated in C++; `Integer`
    `**` at most 64 iterations; negative `Integer` exponent per §4.8.5 (base 0 error, base ±1 by
    parity, otherwise `std::pow` with the exponent clamped to at least -1,100); `Float` `**` zero
    base with negative exponent → `DivisionByZero`; non-finite → `NonFiniteResult`.
  - No `<cfenv>`; never read `errno` or floating-point flags.
- **Stub and unit-test work:**
  - Stubs: declarations in `arithmetic.hpp` (names other than those the plan gives are a
    later-stage detail), `noexcept` definitions in `arithmetic.cpp`.
  - `arithmetic_test.cpp`: every value and error of T4-OP-INT-1, T4-OP-FLT-1 (core part), -2,
    T4-OP-DIV-1, -2, T4-OP-MOD-1, -2, T4-OP-POW-1 (including `2 ** INT64_MAX` in at most 64
    iterations), -2, -3, -4 (`2 ** 0.5` within one ulp), -5; negation of `INT64_MIN`, `INT64_MAX`,
    `DBL_MAX`, and the smallest subnormal (T4-NEG-2); negation of `0.0` returns a zero (the
    `Float` factory normalizes; T4-NEG-3 is checked end to end in task 15). Run under UBSan with
    no report.
- **Acceptance criteria:**
  - All listed tests pass.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 14: `**` from AST through evaluation
- **Plan references:**
  - §8 P2-T2: `Power`
  - §8 P2-T3, these parts:
    - `unary := '!' notOperand | power`, `notOperand := power`,
      `power := primary [ '**' exponent ]`, and `exponent := power` (task 15 adds the
      `'-' expOperand` alternative);
    - a right-building `**` loop;
    - nesting and tree height for `**` nodes;
    - the token-based negative-literal-base rule with its message (DQ-11, DQ-18).
  - §8 P2-T5: the `**` operand checks and result static types (`Float`, or *Integer or Float*).
  - §8 P2-T6: `**` evaluation.
  - §3 CH8; §4.8.1 (D4, `!a ** b`), §4.8.2 (negative literal as the base of `**`), §4.8.3,
    §4.8.5, §4.8.6, §4.8.7, §4.8.8
  - §5.2 (DQ-11 row; missing-operand rows for `**`), §5.3, §5.4 (`**` rows)
  - §6.1, §6.2, §6.3
  - Tests (the parts that use `**` but not unary minus):
    - Parsing:
      - T4-OP-PARSE-1: `2 * 3 ** 2`, `2 ** 3 ** 2`, and the `!a ** b` tree shape
      - T4-OP-PARSE-3
      - T4-OP-PARSE-4: `return 1 ** ** 2`, `return 2 ** !b`
    - Types:
      - T4-OP-TYPE-3: the `**` parts
      - T4-OP-TYPE-4: `typeof(2 ** 2)`, `typeof(2 ** -1)`
    - Values: T4-OP-POW-1 to -5
    - Contexts and nesting:
      - T4-OP-CTX-2: `f() ** g() ** h()`
      - T4-OP-N-1: `**` chain; T4-OP-N-2: 100,000 `**`
    - Groups:
      - T4-GRP-1: `(-2) ** 2`, `(2 ** 3) ** 2`, `0 - (2 ** 2)`, `(-2) ** 3`, `(-2.0) ** 2`,
        `(b) ** 0.5`, `(-8.0) ** 0.5`
      - T4-GRP-4: `2 ** (!b)`
    - The CLI cases of the parts above (plan §8 "Test placement")
  - DR-1 (b); DR-2 (a)
- **Dependencies:** 12
- **Scope:**
  - **Files:**
    - Source: `src/frontend/ast/ast.{hpp,cpp}`, `src/frontend/parser/parser.{hpp,cpp}`,
      `src/analysis/semantic_analyzer/validator.{hpp,cpp}`, `src/runtime/evaluator/evaluate.cpp`
    - Tests: `tests/unit/frontend/ast/ast_test.cpp`,
      `tests/unit/frontend/parser/parser_test.cpp`,
      `tests/unit/analysis/semantic_analyzer/validator_test.cpp`,
      `tests/unit/runtime/evaluator/evaluate_test.cpp`
    - CLI: new `tests/cli/cases/t4_op_*.phil` and `t4_grp_*.phil` for the cases below;
      `tests/cli/cli_cases.cmake` (new registrations only); large inputs are generated at test
      time as the existing large-input cases are (`tests/cli/run_case.cmake`).
  - `BinaryOperator::Power`.
  - Parser:
    - The `power` level reads its chain with a loop and builds the right-nested tree from the
      right end.
    - A negative literal token directly followed by `**` is a syntax error at its `-`, with the
      message `negative literal cannot be the base of **; use parentheses, as in (-2) ** 2`.
  - Validator: the `**` operand checks and result static types (§4.8.3).
  - Evaluator: `**` evaluation through the task 13 core:
    - left operand before right;
    - `DivisionByZero` and `NonFiniteResult` at the `**`.
- **Implementation objective:**
  - No C++ frame per `**`.
  - Every `switch` on `BinaryOperator` gets its final `Power` case. No `default:`.
  - The validator and evaluator recurse at most 256 levels plus a constant.
- **Stub and unit-test work:**
  - Stubs: the `Power` enumerator; declarations for new parse functions.
  - `ast_test.cpp`: a `BinaryExpr` with `Power`; iterative destruction of a deep `**` chain.
  - `parser_test.cpp`:
    - Right-nested shapes; `!a ** b` is `!(a ** b)`.
    - The T4-OP-PARSE-3 and T4-OP-PARSE-4 cases allocated here, with their locations and
      messages.
    - T4-OP-N-1 and T4-OP-N-2 for `**`.
  - `validator_test.cpp`: the `**` static outcomes allocated here; `2 ** (!b)` gives
    `operand of ** must be Integer or Float` at `!`.
  - `evaluate_test.cpp` (source programs; bit-exact `double` comparison):
    - Every T4-OP-POW value and error, with its location.
    - The `typeof` results.
    - T4-OP-CTX-2 order for `**`.
    - The T4-GRP-1 `**` values.
    - Run under UBSan with no report.
  - CLI (the parts allocated here; `Float` and Boolean values stay in unit tests):
    - T4-OP-PARSE-1 `**` exit statuses; T4-OP-PARSE-3 (syntax errors with their message, and
      the exit statuses); the T4-OP-PARSE-4 `**` cases.
    - The `**` parts of T4-OP-TYPE-3 (including the runtime `AssignmentType`).
    - The exit-status and runtime-error cases of T4-OP-POW-1, -3, -5.
    - T4-OP-CTX-2 (`f() ** g() ** h()` writes `fgh`).
    - T4-OP-N-1 (`**` chain), T4-OP-N-2 (100,000 `**`).
    - T4-GRP-1 `**` parts (for example `return (-2) ** 2` exits 4, `return (2 ** 3) ** 2` exits
      64, the `NonFiniteResult` cases); T4-GRP-4 `2 ** (!b)`.
- **Acceptance criteria:**
  - All listed tests pass; every existing test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 15: Unary minus from AST through evaluation
- **Plan references:**
  - §8 P2-T2: `UnaryOperator::Negate`
  - §8 P2-T3, these parts:
    - `negation`, `negOperand`, the `'-' expOperand` alternative of `exponent`, and
      `expOperand`, read with the same prefix-operator loop as `!`;
    - DQ-19 (unary minus before a `**` base, with its message);
    - DQ-20 (spaced and commented literal operands);
    - DQ-21 (a `MinusMinus` token is always an error, with its message);
    - nesting and height for `Negate`;
    - a unary minus with no operand, reported where the operand is expected (§4.8.9 "Missing
      operand"; PF-2);
    - AC-2: the `parser_test.cpp` update.
  - §8 P2-T5: the unary-minus operand check, its result static type, `!-x`, and module-level use.
  - §8 P2-T6: `Negate` evaluation.
  - §8 P2-T7 / AC-2: the five unary-minus CLI updates, including `t2_lex_3_minus_end_of_line`
    (DR-3 (b); PF-2)
  - §3 CH16; §4.8.2 (adjacent `--`, statements), §4.8.9 (DQ-10, DQ-19 to DQ-23)
  - §5.2 (DQ-19, DQ-21, missing-operand, and statement rows), §5.3 (unary-minus and `!` rows),
    §5.4 (`OperandType`)
  - §6.1, §6.2, §6.3
  - Tests:
    - T4-NEG-1 to -6, -8, -9 (the non-CLI parts)
    - T4-NEG-7: the `-(9223372036854775808)` and `return -9223372036854775808` parts
    - T4-NEG-10: the syntax parts, and the 100,000-`-` line
    - T4-NEG-11
    - T4-NEG-N-1 to -3
    - T4-OP-PARSE-2: `return - +1`
    - T4-FLT-LEX-2: `let d: Float = - 4.0`
    - T4-GRP-1 and T4-GRP-3: any parts with unary minus
    - The CLI cases of the parts above (plan §8 "Test placement")
  - DR-1 (b); DR-2 (a); DR-3 (b)
- **Dependencies:** 14
- **Scope:**
  - **Files:**
    - Source: `src/frontend/ast/ast.{hpp,cpp}`, `src/frontend/parser/parser.{hpp,cpp}`,
      `src/analysis/semantic_analyzer/validator.{hpp,cpp}`, `src/runtime/evaluator/evaluate.cpp`
    - Tests: `tests/unit/frontend/ast/ast_test.cpp`,
      `tests/unit/frontend/parser/parser_test.cpp`,
      `tests/unit/analysis/semantic_analyzer/validator_test.cpp`,
      `tests/unit/runtime/evaluator/evaluate_test.cpp`
    - CLI: new `tests/cli/cases/t4_neg_*.phil`, `t4_op_*.phil`, and `t4_flt_*.phil` for the
      cases below; `tests/cli/cli_cases.cmake` (new registrations, and the registrations of the
      five AC-2 cases below); large inputs are generated at test time as the existing
      large-input cases are (`tests/cli/run_case.cmake`).
  - `UnaryOperator::Negate`.
  - Parser:
    - A `Minus` in operand position is unary minus, at level 5 with `!`. Prefix runs are read
      with one loop that enters one nesting level per operator and builds from the inside out.
    - The DQ-19 error is reported at the last unary `-` before a `primary` that is directly
      followed by `**`.
    - A `MinusMinus` token anywhere is
      `-- is not an operator; put a space between the two - signs` at it.
    - A statement that starts with `-` is still a syntax error.
    - A unary minus with no following operand is `invalid expression` at the token where the
      operand is expected (the newline for `return -` at the end of a line or file, `x = -`,
      and `return 2 ** -`; the `)` for `f(-)`), as for `!`.
  - Validator:
    - Operand check: `operand of unary - must be Integer or Float` (DQ-22).
    - Result static type.
    - `!-x` gives `operand of ! must be Boolean` at the `-`.
    - Allowed in module-level initializers.
  - Evaluator:
    1. Take the depth guard.
    2. Evaluate the operand into an owning local.
    3. Check its class (`OperandType`).
    4. Negate with the task 13 core. The result has the operand's class; a `Float` result goes
       through the factory, so it is never `-0.0`.
  - AC-2 updates; fixtures are kept:
    - `parser_test.cpp`, "T3-LEX-5 … x = - 1 fails at -", section "x = - 1": now checks that
      it parses as an assignment of unary minus applied to `1`. The test case title is updated
      to match.
    - `t2_lex_3_minus_abc`: declaration error `undefined identifier` at 2:13, exit 65.
    - `t2_lex_3_minus_space_1` and `t2_lex_3_minus_comment_1`: exit 255.
    - `t3_lex_5_assign_minus_space_1`: exit 0.
    - `t2_lex_3_minus_end_of_line` (PF-2): the syntax error `invalid expression` at 2:13, exit
      65; only the registered column changes.
    - `t2_lex_3_minus_minus_1`: the registration is unchanged and still passes.
- **Implementation objective:**
  - No C++ frame per prefix operator.
  - Every `switch` on `UnaryOperator` gets its final `Negate` case. No `default:`.
  - The validator and evaluator recurse at most 256 levels plus a constant.
  - No C++ unary `-` on `std::int64_t`.
- **Stub and unit-test work:**
  - Stubs: the `Negate` enumerator; declarations for new parse functions.
  - `ast_test.cpp`: a `UnaryExpr` with `Negate`; iterative destruction of a deep `Negate` chain.
  - `parser_test.cpp`:
    - Precedence shapes: `-a * b`, `-a + b`, `a - -b`, `-a == b`, `2 ** -x`, and `-!x ** 2` as
      `-(!(x ** 2))`.
    - Every syntax error of T4-NEG-4 (`-!!b`), T4-NEG-8, and T4-NEG-10, and `return - +1`.
    - T4-NEG-11: each missing-operand location, checked by token.
    - T4-NEG-9 parses.
    - T4-NEG-N-1 to -3 limits and locations; the 100,000-`-` lines without stack overflow.
    - The AC-2 update.
  - `validator_test.cpp`:
    - Every declaration error of T4-NEG-4, with message and location.
    - The T4-NEG-5 static outcomes.
    - T4-NEG-6 module-level cases.
    - The recursion-depth bound for T4-NEG-N-3.
  - `evaluate_test.cpp` (source programs; bit-exact `double` comparison):
    - Every value, Boolean, and runtime error of T4-NEG-1, -2, -3, -5, -6, -9.
    - The `-g()` order and stdout.
    - The recursion-depth bound.
    - Run under UBSan with no report.
  - CLI (the parts allocated here; `Float` and Boolean values stay in unit tests):
    - T4-NEG-1 exit statuses; T4-NEG-4 declaration errors; T4-NEG-5 runtime errors and
      `typeof` output; T4-NEG-6; T4-NEG-7 (`return -9223372036854775808` exits 0); T4-NEG-8;
      T4-NEG-9 exit statuses (including `let d: Float = - 4.0`, the T4-FLT-LEX-2 case);
      T4-NEG-10 (including the 100,000-`-` line); T4-NEG-11.
    - T4-NEG-N-1, T4-NEG-N-2 (100,000 `-`), T4-NEG-N-3.
    - T4-OP-PARSE-2: `return - +1` is a syntax error at the `+`.
  - `cli_cases.cmake`: the five AC-2 registration updates.
- **Acceptance criteria:**
  - All listed tests pass, including the AC-2 updates.
  - Every other existing test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 16: Part 2 completion check
- **Plan references:**
  - §8 P2-T7 and "Order of parts" (all of Part 2 before Part 3); §8 "Test placement"
  - §5 (Part 2 rows), §9.1 (T4-FLT-LEX-2 `+1.1` and `- 4.0`), §9.6–§9.10, §9.14, §9.15
  - AC-1, AC-2
  - Revision 3 moved every P2-T7 CLI case into the task that completes the last behavior it
    depends on (tasks 10, 11, 12, 14, 15), and DR-3 (b) moved the AC-2 CLI updates to tasks 12
    and 15. This task keeps its number and becomes the Part 2 gate.
- **Dependencies:** 10, 11, 12, 13, 14, 15
- **Scope:**
  - **Files:** none (checks only). This task adds no test and changes no source.
  - Confirm that every §9.6–§9.10, §9.14, and §9.15 case, and the `+1.1` and `- 4.0` cases of
    T4-FLT-LEX-2, are present, in the task the "Traceability" table names, with the class,
    line, column, exit status, stdout, and (where §5 gives it in `code`) message the plan
    requires.
  - Confirm that every Part 2 row of §5 has at least one test (AC-1 for Part 2).
  - Confirm that every AC-2 update was made in the task "AC-2 update allocation" names, and that
    no other existing test was changed.
  - Run the every-task gates on the combined Part 2 state: warning-free Debug build,
    `clang-tidy`, and the full suite in Debug and `build-asan/`.
- **Implementation objective:** Part 3 starts from a complete, green Part 2. A missing or wrong
  case is reported with the owning task number, and the reviser fixes it in that task's scope.
- **Stub and unit-test work:** none.
- **Acceptance criteria:**
  - Every check above passes, or each gap is recorded with its owning task and then fixed.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 17: `floor()` and `ceil()`
- **Plan references:**
  - §8 P3-T1
  - §3 CH5, CH6 (Part 3)
  - §4.9; §4.7.1 rules (by reference); §4.7.3 range check
  - §5.2, §5.3, §5.4 (`floor`/`ceil` rows)
  - Tests: T4-FC-1, T4-FC-2, T4-FC-3
  - DR-1 answers: the gates apply to this task as to every other task.
- **Dependencies:** 16
- **Scope:**
  - **Files:** `src/frontend/lexer/*`, `src/frontend/ast/ast.{hpp,cpp}`,
    `src/frontend/parser/parser.cpp`, `src/analysis/semantic_analyzer/validator.cpp`,
    `src/runtime/numeric/rounding.{hpp,cpp}`, `src/runtime/evaluator/evaluate.cpp`, the matching
    unit tests (`tests/unit/frontend/lexer/lexer_test.cpp`,
    `tests/unit/frontend/ast/ast_test.cpp`, `tests/unit/frontend/parser/parser_test.cpp`,
    `tests/unit/analysis/semantic_analyzer/validator_test.cpp`,
    `tests/unit/runtime/numeric/rounding_test.cpp`,
    `tests/unit/runtime/evaluator/evaluate_test.cpp`), new `tests/cli/cases/t4_fc_*.phil`,
    `tests/cli/cli_cases.cmake`.
  - Reserved words `floor` and `ceil` with their own token kinds (`ciel` stays an identifier);
    `NumericFunction::Floor` and `Ceil`; parser arity exactly one; validator static type
    `Integer` and the module-level rule; `floorToInteger` / `ceilToInteger` in the rounding core;
    evaluation with `ArgumentType` and `IntegerRange`.
- **Implementation objective:**
  - `std::floor`/`std::ceil`, then the exact range check of §4.7.3, then the conversion. Every
    §4.7.1 rule applies.
  - `Floor` and `Ceil` get their final case in every `NumericFunction` switch that tasks 6 and 8
    wrote (parser, validator, evaluator). The new token kinds need no placeholder. No `default:`
    or throwing `case` labels are added (gates).
- **Stub and unit-test work:**
  - Stubs: token kinds, enumerators, `floorToInteger`/`ceilToInteger` declarations.
  - Unit tests: lexer (both words reserved; `ciel` an identifier), parser (arity, reserved-word
    use), validator (static type, module level, `type mismatch` for `let f: Float = floor(1.5)`),
    rounding core (T4-FC-1 and T4-FC-2 values, under UBSan), evaluator (values, `ArgumentType`,
    `IntegerRange` at the keyword).
  - CLI: T4-FC-1 to -3 cases.
- **Acceptance criteria:**
  - All listed tests pass; every existing test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Task 18: `intdiv()`
- **Plan references:**
  - §8 P4-T1
  - §3 CH5, CH6 (Part 4), CH8 (`DivisionByZero` for `intdiv`)
  - §4.10 (DQ-13); §4.7.1 rules (by reference)
  - §5.2, §5.3, §5.4 (`intdiv` rows)
  - Tests: T4-IDIV-1, T4-IDIV-2, T4-IDIV-3, T4-IDIV-4; T4-GRP-6 (the `intdiv(7, 2)` part, which
    the test-allocation rule places here)
  - DR-1 answers: the gates apply to this task as to every other task. DR-2 (a): `intdiv`
    reads its `Integer` arguments through `Integer::value()`.
- **Dependencies:** 17
- **Scope:**
  - **Files:** `src/frontend/lexer/*`, `src/frontend/ast/ast.{hpp,cpp}`,
    `src/frontend/parser/parser.cpp`, `src/analysis/semantic_analyzer/validator.cpp`,
    `src/runtime/numeric/arithmetic.{hpp,cpp}`, `src/runtime/evaluator/evaluate.cpp`, the
    matching unit tests (`tests/unit/frontend/lexer/lexer_test.cpp`,
    `tests/unit/frontend/ast/ast_test.cpp`, `tests/unit/frontend/parser/parser_test.cpp`,
    `tests/unit/analysis/semantic_analyzer/validator_test.cpp`,
    `tests/unit/runtime/numeric/arithmetic_test.cpp`,
    `tests/unit/runtime/evaluator/evaluate_test.cpp`), new `tests/cli/cases/t4_idiv_*.phil`,
    `tests/cli/cli_cases.cmake`.
  - Reserved word `intdiv` with its own token kind; `NumericFunction::IntDiv` with exactly two
    arguments; validator static type `Integer` and the module-level rule; `floorDivide` in the
    arithmetic core; evaluation with `ArgumentType`, `DivisionByZero`, and `IntegerRange` (at the
    keyword).
- **Implementation objective:**
  - Exact `std::int64_t` floor division with no floating point.
  - A zero divisor and (`INT64_MIN`, -1) are excluded before `/` and `%` are evaluated.
  - The dividend is evaluated and checked before the divisor.
  - `IntDiv` gets its final case in every `NumericFunction` switch. No `default:` or throwing
    `case` labels are added (gates).
- **Stub and unit-test work:**
  - Stubs: token kind, enumerator, `floorDivide` declaration.
  - Unit tests:
    - lexer;
    - parser: arity, the reserved word, and that `intdiv(7, 2)` parses as a call (T4-GRP-6);
    - validator: static type, module level, and `type mismatch` for
      `let f: Float = intdiv(1, 2)`;
    - arithmetic core: T4-IDIV-1 values and T4-IDIV-3 error codes, under UBSan;
    - evaluator: values, T4-IDIV-2, errors and locations, and T4-IDIV-4 order.
  - CLI: T4-IDIV-1 to -4 cases.
- **Acceptance criteria:**
  - All listed tests pass; every existing test passes unchanged.
  - Every-task gates pass.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 19: Documentation and `AGENTS.md`
- **Plan references:**
  - §8 TF1
  - §3 CH9; §7 (every row with "TF1"); §9.13; AC-4
- **Dependencies:** 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18
- **Scope:**
  - **Files:** `docs/end-users/src/reference/types.md`, `source-files.md`, `functions.md`,
    `operators.md`, `errors-and-limits.md` (all under `docs/end-users/src/**`), and `AGENTS.md`.
  - Content exactly as plan §8 TF1 lists for each file, and the `AGENTS.md` items of plan §7
    (Open Decisions "Remaining numeric semantics"; Data Type Blueprint "Other numeric
    semantics", built-in immutable types, "Integer overflow wraps"; Recursion depth limits row
    note with the exact replacement text given in §7).
  - Remove from `errors-and-limits.md` only what TF1 names (`a-1`, `f(1)-1`, `-x`, `-abc`, and
    similar from the plan 0002 syntax list; any statement that grouping parentheses or unary
    minus are unsupported).
- **Implementation objective:** documentation matches the implemented behavior and plan §9.13.
  Do not edit `docs/language_rules.md` or earlier plans. "Document Precedence" and Core
  Architectural Constraint 1 stay unchanged (§7).
- **Stub and unit-test work:** none (documentation only). Review uses the §9.13 checklist.
- **Acceptance criteria:**
  - §9.13 checklist satisfied; AC-4.
  - Existing content preserved except the changes TF1 and §7 name.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Done

## Task 20: Verification
- **Plan references:**
  - §8 TF2; AC-1, AC-3; §6.1, §6.2; `AGENTS.md` Verification
- **Dependencies:** 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19
- **Scope:**
  - **Files:** none (commands only).
  - Warning-free build with the `AGENTS.md` flags; the full suite under ASan and UBSan (existing
    `build-asan/`); `clang-tidy` with `cert-*` and `bugprone-*`.
- **Implementation objective:** UBSan reports no signed-integer-overflow, float-cast-overflow,
  or division-by-zero; ASan reports no stack overflow or leak for T4-OP-N-2, T4-GRP-N-2,
  T4-NEG-N-2, and T4-NEG-10's 100,000-`-` line; AC-1 confirmed (every §5 row has a test).
- **Stub and unit-test work:** none.
- **Acceptance criteria:** AC-3 passes; any failure is reported with the failing command and
  output, and routed to the task that owns the code.
- **Stub and tests:** Done
- **Implementation:** Done
- **Review:** GO
- **Revision:** Not required

## Traceability: plan §9 test IDs to tasks
Revision 3. Where a test ID spans several tasks, each task's "Plan references" and "Stub and
unit-test work" list the cases allocated to it (test-allocation rule in "Gates"). Tasks 9 and
16 appear only as part-completion checks; they add no test.

| Test IDs | Tasks |
|---|---|
| T4-FLT-LEX-1, -3 to -11 | 1 (lexer; lexical-error CLI cases; T4-FLT-LEX-10 `pass -1.5`), 3 (accepted programs; T4-FLT-LEX-10 accepted positions and `!-1.5`), 9 (check) |
| T4-FLT-LEX-2 | 2 (`let a: Float = 1`), 1 (`1,000.0`), 10 (`+1.1` parser unit and CLI), 15 (`- 4.0` unit and CLI), 9 and 16 (check) |
| T4-FLT-LEX-U-12 | 1 |
| T4-FLT-TYPE-1, -2 | 2 (parts without a `Float` value), 3 (literal parts), 9 |
| T4-FLT-TYPE-3 | 2, 9 |
| T4-FLT-TYPE-4 | 3, 9 |
| T4-FLT-EQ-U-1 | 4 (`valuesEqual`), 3, 8 (`round_float(-0.4) == 0.0`) |
| T4-FLT-INV-U-1 | 4 |
| T4-RND-I-1 to -3 | 5 (core), 6, 9 |
| T4-RND-I-4 | 6, 9 |
| T4-RND-F-1 to -4, -6, -9 | 5 (core), 8 (T4-RND-F-4 also 9) |
| T4-RND-F-5 | 8, 9 |
| T4-RND-A-1, -3 | 6 (`round`, `round_banker`), 8 (`round_float`, `round_float_banker`), 9 |
| T4-RND-A-2 | 8, 9 |
| T4-RND-A-4 | 1 (lexer), 6 and 8 (per word), 9 |
| T4-RND-A-5, -6 | 6, 9 |
| T4-RND-N-1 | 6, 9 |
| T4-RND-U-3 | 5 |
| T4-OP-LEX-1 to -3 | 10, 16 |
| T4-OP-PARSE-1 | 12, 14 (`**` shapes and values), 16 |
| T4-OP-PARSE-2 | 10 (`+` cases), 12, 15 (`return - +1`), 16 |
| T4-OP-PARSE-3 | 14, 16 |
| T4-OP-PARSE-4 | 12, 14 (`**` cases), 16 |
| T4-OP-PARSE-5 | 12, 16 |
| T4-OP-TYPE-1, -2, -5 | 12, 16 |
| T4-OP-TYPE-3, -4 | 12, 14 (`**` parts), 16 |
| T4-OP-INT-1, T4-OP-FLT-1, -2, T4-OP-DIV-1, -2, T4-OP-MOD-1, -2 | 13 (core), 12, 16 |
| T4-OP-EQ-1 | 12, 16 |
| T4-OP-POW-1 to -5 | 13 (core), 14, 16 |
| T4-OP-CTX-1, -3 | 12, 16 |
| T4-OP-CTX-2 | 12 (`-` chain), 14 (`**` chain), 16 |
| T4-OP-N-1, -2 | 12, 14 (`**`), 16, 20 |
| T4-OP-N-3, -4 | 12, 16, 20 |
| T4-OP-N-5 | 11 (and the full suite of every later task) |
| T4-FC-1 to -3 | 17 |
| T4-IDIV-1 to -4 | 18 |
| §9.13 | 19 |
| T4-GRP-1 | 11 (no operators), 12, 14 (`**` parts), 15 (unary-minus parts, if any), 16 |
| T4-GRP-2 | 10 (lexing), 12 (evaluation of `(a)-1`), 16 |
| T4-GRP-3 | 11 (`echo(typeof((1.5)))`, `(round(1.5))`), 12, 16 |
| T4-GRP-4 | 11 (`echo` parts), 12 (`(1 + 2)` parts, tree shape), 14 (`2 ** (!b)`), 16 |
| T4-GRP-5 | 11, 12 (`1 + ()`, `(1 + 2`, `(a + b) * c`), 16 |
| T4-GRP-6 | 11, 18 (`intdiv(7, 2)`), 16 |
| T4-GRP-N-1 | 11 (pure groups), 12 (`(1 + ` levels), 16, 20 |
| T4-GRP-N-2 | 11, 16, 20 |
| T4-GRP-N-3 | 12, 16 |
| T4-NEG-1, -4, -5, -6, -8, -9 | 15, 16 |
| T4-NEG-2, -3 | 13 (core), 15, 16 |
| T4-NEG-7 | 1 (`-0.0`), 10, 15, 16 |
| T4-NEG-10 | 10 (lexer), 15, 16, 20 |
| T4-NEG-11 | 15, 16 |
| T4-NEG-N-1 to -3 | 15, 16, 20 |
| AC-1 | 1–18; confirmed by 20 |
| AC-2 | 2 (PF-1: the `parser_test.cpp` T3-PARSE-6 `Float` row, `t2_type_4_parameter_float`, `t3_parse_6_float_type`); 10 (`lexer_test.cpp`); 12 (four subtraction CLI registrations); 15 (`parser_test.cpp` "x = - 1"; five unary-minus CLI registrations, including `t2_lex_3_minus_end_of_line` for PF-2); 16 (check) |
| AC-3 | 20 |
| AC-4 | 19 |

## Change log
- **2026-12-03 (implementation-architect):** Created. Tasks 1–20 map 1:1 to plan §8 P1-T1 to
  P1-T9 (tasks 1–9), P2-T1 to P2-T7 (tasks 10–16), P3-T1 (task 17), P4-T1 (task 18), TF1 (task
  19), and TF2 (task 20). Recorded DR-1 (blocking for tasks 2, 4, 11, and the applicability to
  17, 18), DR-2 (blocking for tasks 4, 6, 8, 15, 17, 18), and DR-3 (blocking for task 12 and,
  through it, 14 and 15). All progress fields initialized.
- **2026-12-03 (implementation-architect, second run; revision 2):**
  - **Workspace check:** no task had started. `git status` showed only this file and
    `plans/0004-architecture_decisions.md` as untracked; `src/` and `tests/` were unchanged;
    `plans/0004-implementation_notes.md` did not exist. Every progress field was `Pending` /
    `Not required` and stays so.
  - **Developer answers recorded (verbatim, as relayed from the structured form):**
    - DR-1: "(b) Move pieces between tasks or merge tasks"
    - DR-1, whether it also applies to tasks 17 and 18: "Builds must remain warning free and
      pass clang-tidy. If clang-tidy is barking, it probably means that AI chose a sloppy
      implementation route, which is unacceptable."
    - DR-2: "(a) Public [[nodiscard]] value() const noexcept accessors on Integer and Float"
    - DR-2, which task adds the `Integer` change: "Defining tasks is a task for the
      implementation architect. If the plan cannot be decomposed into tasks, it needs to return
      to the planning loop with feedback from the implementation architect."
    - DR-3: "(b) Move each expected-result update into the task where it first holds (adds
      tests/cli/cli_cases.cmake to those tasks)"
    - Additional note: "If the plan is non-actionable, do not execute the plan."
  - DR-1, DR-2, and DR-3 are marked resolved.
  - **Tasks re-scoped (DR-1 (b)).** Task numbers are kept; no task was retired or renumbered.
    The tasks became vertical slices, each adding an enumerator or node class together with
    every `switch` and `evaluate` override that must handle it:
    - Task 2: was "AST" (P1-T2). Now "`Float` as a declared type": `TypeName::Float` from P1-T2,
      type names from P1-T3, `matchesDeclaredType` from P1-T6, `V(T)` from P1-T7. Dependencies
      changed from None to 4.
    - Task 3: was "Parser" (P1-T3). Now "`Float` literals": the `FloatLiteral` pieces of P1-T2,
      P1-T3, P1-T7, and P1-T8. Dependencies changed from 1, 2 to 1, 2, 4.
    - Task 4: was P1-T4 only. Now also `scriptTypeName` and `valuesEqual` from P1-T6, and
      `Float::value()` (DR-2). Files added: `type_check.{hpp,cpp}` and `type_check_test.cpp`.
    - Task 6: was "Type checks and equality" (P1-T6). Now "`round()`/`round_banker()`": the
      `NumericCall` node and these two functions' pieces of P1-T2, P1-T3, P1-T7, and P1-T8,
      including `IntegerRange`. Dependencies changed from 2, 4 to 3, 5.
    - Task 7: was "Validator" (P1-T7). Now "`Integer::value()`" (DR-2; architect's
      assignment). Files: `integer.{hpp,cpp}`, `integer_test.cpp`. Dependencies changed from
      2, 3 to None.
    - Task 8: was "Errors and evaluator" (P1-T8). Now "`round_float()`/`round_float_banker()`":
      these two functions' pieces of P1-T2, P1-T3, P1-T7, and P1-T8, including
      `NonFiniteResult`. Dependencies changed from 2–7 to 6, 7.
    - Task 11: was "AST: arithmetic and `Negate` enumerators" (P2-T2). Now "Grouping
      parentheses and the tree-height rule" (P2-T3 part). Dependencies changed from 2, 9 to 10.
    - Task 12: was "Parser" (P2-T3). Now "`+ - * / %`": these operators' pieces of P2-T2,
      P2-T3, P2-T5, and P2-T6, including `DivisionByZero`, plus four AC-2 CLI updates.
      Dependencies changed from 3, 10, 11 to 7, 11, 13.
    - Task 14: was "Validator" (P2-T5). Now "`**`": its pieces of P2-T2, P2-T3 (including the
      DQ-11 rule), P2-T5, and P2-T6. Dependencies changed from 7, 11, 12 to 12.
    - Task 15: was "Errors and evaluator" (P2-T6). Now "Unary minus": its pieces of P2-T2,
      P2-T3 (DQ-19, DQ-20, DQ-21; AC-2 `parser_test.cpp` update), P2-T5, and P2-T6, plus four
      AC-2 CLI updates. Dependencies changed from 8, 11–14 to 14.
    - Task 16: the AC-2 CLI updates moved to tasks 12 and 15 (DR-3 (b)). The task now adds only
      new cases; its file list no longer includes existing fixtures.
    - Tasks 17 and 18: the DR-1/DR-2 block was removed. Each now explicitly gives every
      `NumericFunction` switch final cases, with no placeholder. Task 18 also takes the
      `intdiv(7, 2)` part of T4-GRP-6.
    - Unchanged: tasks 1, 5, 9 (one clarifying bullet added), 10, 13, 19, 20.
  - **Rules added or changed:**
    - "Order" now gives an explicit valid order instead of numeric order.
    - "Gates" gains "No placeholder routes" and "Test allocation", and the AC-2 bullet now
      follows DR-3 (b). "Subject to DR-1 and DR-3" was removed.
    - New sections: "Plan task coverage" and "Planning-loop feedback". Rewritten: the summary
      table and the traceability table.
  - **Planning-loop feedback recorded (blocking):**
    - PF-1: three existing tests pin `Float` as non-declarable, contradicting CH1, and AC-2
      does not list them. Blocks task 2.
    - PF-2: the plan does not give the location of a unary minus with no operand;
      `t2_lex_3_minus_end_of_line` is affected and not in AC-2. Blocks task 15.
    - Per the developer's note, no task starts until both are resolved in the plan and this
      breakdown is reconciled.
- **2026-12-03 (implementation-architect, revision 3; reconciliation with plan revision 6):**
  - **Workspace check:** every progress field is still `Pending` / `Not required`; no progress
    was reset. Task numbers, titles of tasks 1–15 and 17–20, and dependencies are unchanged.
  - Plan revision 6 resolves PF-1 (AC-2 lists the three `Float` tests) and PF-2 (§4.8.9
    "Missing operand", §5.2, AC-2, T4-NEG-11), and restates plan §8 ("Test placement",
    "Updates to existing tests"). Header, "Progress values and rules", "Summary", "Plan task
    coverage", "Resolved items", "Switch inventory", "AC-2 update allocation", and tasks 1–10
    were reconciled with it; the blocking sections of revision 2 were replaced by "Resolved
    items".
  - A follow-up consistency check (same day) found tasks 11–16, the traceability table, and
    this log not yet reconciled, contradicting the summary and plan §8. Fixed without changing
    scope or progress:
    - Tasks 11, 12, 14: added the CLI cases of their allocated parts (plan §8 "Test
      placement") to "Plan references", "Files", and "Stub and unit-test work".
    - Task 15: removed the "Blocked by PF-2" marker and the "as PF-2's resolution decides"
      wording; added the missing-operand rule, T4-NEG-11, T4-FLT-LEX-2 (`- 4.0`), its CLI
      cases, and the fifth AC-2 CLI update (`t2_lex_3_minus_end_of_line`, 2:13).
    - Task 16: body rewritten as the Part 2 completion check (no new tests), matching the
      summary, "Plan task coverage", and task 9. Heading changed from "CLI cases: `t4_op_*`,
      `t4_grp_*`, `t4_neg_*`" to "Part 2 completion check"; number and dependencies unchanged.
    - Traceability: marked revision 3; tasks 9 and 16 are checks only; corrected the
      T4-FLT-LEX-1/-3 to -11, T4-FLT-LEX-2, T4-OP-PARSE-2, and AC-2 rows; added T4-NEG-11.
  - No task is blocked.
