# Plan 0005 — Implementation Notes

## Task 1 — Lexer: reserved words `then`, `while`, and `bound` (2026-12-25)
- **Earlier-run artifacts found and reused.**
  - Workspace already contained Task 1 stub/test edits in:
    `src/frontend/lexer/token.hpp`, `tests/unit/frontend/lexer/lexer_test.cpp`,
    `tests/cli/cli_cases.cmake`, and new CLI fixtures `tests/cli/cases/t5_lex_1_*.phil`.
  - `plans/0005-implementation_notes.md` did not exist before this run.
- **Non-obvious implementation details and constraints.**
  - Implemented Task 1 by wiring the new stubbed token kinds into lexer keyword recognition only:
    `keywordKind` now includes `then`, `while`, and `bound`, and its keyword array size is updated
    from 42 to 45.
  - Restored the pre-existing TokenKind enum brief comment count in `token.hpp` to the exact
    original text with `39` (the stub-creator had changed it to `45` outside Task 1 scope).
  - Verified with `git diff` that no other existing comment line was altered by this correction.
- **Verification results.**
  - Iteration run: `.github/scripts/philios-build-all -R 'T5-LEX-1|t5_lex_1|T-LEX-10'`
    - Final targeted summary: `ok: true` for debug/release/asan.
    - Each variant: `configure=pass`, `build=pass`, `tests=pass`, `failed_tests=[]`,
      `not_run_tests=[]`, `warning_count=0`, `sanitizer_count=0`.
  - Final full run: `.github/scripts/philios-build-all`
    - Overall summary: `"ok": true`.
    - Debug: 1147/1147 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.
    - Release: 1147/1147 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.
    - ASan: 1147/1147 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.

## Task 2 — Errors: `RuntimeErrorKind::ConditionType` (2026-12-25)
- **Earlier-run artifacts found and reused.**
  - Workspace already contained Task 2 stub/test edits in `src/common/errors.hpp` and
    `tests/unit/common/errors_test.cpp`.
- **Non-obvious implementation details and constraints.**
  - `RuntimeErrorKind::ConditionType` integrates with existing runtime diagnostics through the
    existing `RuntimeError`/`formatDiagnostic` path; no `errors.cpp` behavior change was required
    for Task 2 because formatting is generic over error class, location, and message.
  - Targeted verification must match CTest test names, not doctest case names, so
    `-R '^philios_tests$'` was used for Task 2 iteration.
- **Verification results.**
  - Iteration run: `.github/scripts/philios-build-all -R '^philios_tests$'`
    - Summary: `ok: true` for debug/release/asan.
    - Debug: `configure=pass`, `build=pass`, `tests=pass`, `failed_tests=[]`, `not_run_tests=[]`,
      `warning_count=0`, `sanitizer_count=0`.
    - Release: `configure=pass`, `build=pass`, `tests=pass`, `failed_tests=[]`,
      `not_run_tests=[]`, `warning_count=0`, `sanitizer_count=0`.
    - ASan: `configure=pass`, `build=pass`, `tests=pass`, `failed_tests=[]`, `not_run_tests=[]`,
      `warning_count=0`, `sanitizer_count=0`.
  - Final full run: `.github/scripts/philios-build-all`
    - Overall summary: `"ok": true`.
    - Debug: 1147/1147 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.
    - Release: 1147/1147 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.
    - ASan: 1147/1147 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.

## Task 3 — `bound` statements and block scopes: stubs and tests
- **Earlier-run artifacts.** None found. `KeywordBound` was referenced only by the Task 1 lexer
  code.
- **Stub naming decisions.**
  - AST: `NodeKind::BoundStmt` (appended after `NumericCall`). `class BoundStmt final`
    (declared in `ast.hpp` after `AssignStmt`), with the constructor
    `BoundStmt(SourceLocation, std::unique_ptr<Block>)` (`InternalError` on a null block), an
    explicit destructor, deleted copy and move operations, and the accessor
    `const Block& block() const noexcept`. No definitions were added to `ast.cpp` or
    `evaluate.cpp`.
  - Parser: private `ParserImpl` members `parseSuite()` (returns `std::unique_ptr<Block>`;
    `NEWLINE` then `parseBlock`) and `parseBoundStatement()` (returns
    `std::unique_ptr<ASTNode>`), declared without bodies after `parseBlock` in `parser.cpp`.
    `parseSuite` is meant for reuse by the `if`, `elseif`, `else`, and `while` suites.
    `parser.hpp` is unchanged.
  - Validator: no stub. The block-scope machinery is an internal detail of `validator.cpp`, left
    to the implementation stage.
  - Adding `NodeKind::BoundStmt` makes the exhaustive `NodeKind` switches (validator, evaluator,
    and any others) incomplete until the implementation stage handles the new enumerator.
- **CLI test infrastructure.** T5-NEST-1 (`bound` part) needs a 255- and 256-level program of
  about 133 KB, which follows the existing pattern of generated inputs. `tests/cli/run_case.cmake`
  gained `MODE bound_nesting` (documented in its header, added to the 90-second generated-mode
  timeout list, and removed after the run like the other generated inputs). The 256-level case
  fails at the `Indent` of the innermost line (line 258, column 1029).
- **Inferred test expectations to confirm during implementation.**
  - A use of a suite name before its declaration in the same suite is `used before declaration`,
    as in a function body (each suite is checked like a function body, OQ-18).
  - A statement after a `bound` suite whose block returns is accepted (no static return-path
    analysis, plan §4.12).

## Task 3 — `bound` statements and block scopes: implementation (2026-12-25)
- **Earlier-run artifacts found and reused.**
  - Reused the Task 3 stubs/tests already present in `ast.hpp`, `parser.cpp`, Task 3 unit tests,
    and Task 3 CLI fixtures/registrations.
- **Non-obvious implementation details and constraints.**
  - Implemented `BoundStmt` end-to-end in one slice: AST definitions (`ast.cpp` constructor,
    iterative destructor, `detachChildren`, accessor), parser `parseSuite()`/`parseBoundStatement()`
    plus `KeywordBound` statement dispatch, validator handling, and evaluator execution.
  - Validator block-scope handling is now per active block: declarations in each block are
    pre-checked before statement validation (OQ-18), declarations become visible only after their
    statement is validated, and scope exit removes only names declared in that block. This enforces
    `used before declaration`, duplicate checks, enclosing-name no-shadowing, and sibling
    re-declaration after scope end.
  - Added explicit `NodeKind::BoundStmt` handling to every relevant `NodeKind` switch in
    `validator.cpp` so no exhaustive switch was left incomplete by the new enum value.
  - `BoundStmt::evaluate` creates a fresh `Environment` enclosing the current one, evaluates the
    suite once, and propagates `Normal`/`Return` completions unchanged.
  - Kept `tests/cli/run_case.cmake` mode `bound_nesting`: it is required by Task 3 acceptance
    (`t5_nest_1_bound_255`/`t5_nest_1_bound_256` CLI cases).
  - Corrected one Task 3 validator test line to stay consistent with existing symbol rules
    (`let o: Symbol = s` instead of `let o: Object = s`), because the plan does not relax bare
    symbol use for `Object`.
- **Verification results.**
  - Iteration run 1: `.github/scripts/philios-build-all -R 'philios_tests|t5_bound_1|t5_scope_1|t5_scope_4|t5_scope_5|t5_scope_6|t5_parse_3_bound|t5_nest_1_bound'`
    - Failed build in all variants on a clang-tidy finding:
      `bugprone-easily-swappable-parameters` in `tests/unit/runtime/evaluator/evaluate_test.cpp`.
  - Iteration run 2 (after fix): same command
    - `ok: true` for debug/release/asan.
    - Each variant: `configure=pass`, `build=pass`, `tests=pass`, `failed_tests=[]`,
      `not_run_tests=[]`, `warning_count=0`, `sanitizer_count=0`.
  - Final full run: `.github/scripts/philios-build-all`
    - Overall summary: `"ok": true`.
    - Debug: 1161/1161 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.
    - Release: 1161/1161 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.
    - ASan: 1161/1161 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.

## Task 3 — `bound` statements and block scopes: revision 1 (2026-12-25)
- **Earlier-run artifacts.** No earlier revision run was found (the `Revision` field was
  `Not required`, and no revision entry or round 2 existed). The round 1 implementation was
  kept and revised in place.
- **Findings addressed (code review Task 3, round 1).**
  - High, `validator.cpp` `validateStatements`: removed the `try`/`catch (...)` wrapper and the
    `leaveScope` lambda. The pre-existing statement loop and `switch` are back at their original
    indentation and wrapping (including the original `AssignStmt` call layout). The only
    changes from `HEAD` in the function are the Task 3 additions: pushing the block's
    `BlockScope` before the loop, recording each `let`, `const`, and `symbol` name in the
    innermost scope, the `BoundStmt` case, and releasing and popping the scope on normal exit.
    Cleanup on the exception path is not needed: the validator has no `catch`, so the first
    error ends validation and the `FunctionContext` (a local of `validateFunction`) is
    discarded. Verified with read-only `git diff`.
  - Medium, `parser_test.cpp` `nestedBoundSuites`: the loop condition is now
    `level != count + 1` (same iterations as `level <= count`).
  - Low, `evaluate.cpp` `BoundStmt::evaluate`: the ownership comment cites §6.4.
  - Low, `parser.cpp`: the `parseBoundStatement()` documentation now sits directly above
    `parseBoundStatement()`, separate from the `parseSuite()` documentation.
- **Observations (not changed; outside the round 1 findings).**
  - Other `// Owning copy (§6.3)` comments in `evaluate.cpp` (near lines 802, 864, 899, and
    959) predate this task and cite §6.3; in plan 0005, §6.4 is the lifetime and reentrancy
    section. They were left unchanged because they cite earlier plans' numbering.
  - The Task 3 validator change also replaces `checkFunctionScopeName`,
    `collectFunctionScopeNames`, and `FunctionContext::allScopeNames` with
    `checkNameAgainstModuleAndMain`, `isDeclaredInActiveScopes`, `collectBlockScopeNames`, and
    inline parameter checks in `validateFunction`. Round 1 did not raise a finding on it, so it
    was left as is; the reviewer may confirm that the plan's §4.4 and §4.16 validator scope
    authorizes it.
- **Verification.** `.github/scripts/philios-build-all` (full run, no `-R`): `"ok": true`.
  Debug, Release, and ASan: each 1161/1161 passed; `failed_tests=[]`; `not_run_tests=[]`;
  no errors, warnings, or sanitizer reports; no clang-tidy findings. `git diff --check`: passed.

## Task 4 — `if`/`elseif`/`else` and conditions: stubs and tests (2026-12-25)

- **Stubs (declarations only, no definitions).**
  - `ast.hpp`: `NodeKind::IfStmt`; `struct IfClause` (`condition`, `block`); `class IfStmt`
    (constructor taking the location, the clauses, and an optional `else` block; `kind`,
    `evaluate`, `detachChildren`, `clauses()`, `elseBlock()`). `ast.cpp` and `evaluate.cpp`
    have no definitions yet, and the `NodeKind` switches in the parser, validator, and
    evaluator do not handle `IfStmt` yet; both belong to the implementation stage.
  - `parser.cpp`: `parseIfStatement()` is declared with its contract; `parseStatement` does not
    dispatch to it yet.
  - The validator has no new stub: the condition check and the suite scopes go into the
    existing statement and expression walks during implementation.
- **CLI.** Fixtures and registrations for T5-PARSE-3 (`if` rows), T5-SCOPE-2, T5-SCOPE-10,
  T5-COND-1 to T5-COND-3, T5-IF-1 to T5-IF-4, and T5-CONST-1 (`if` parts). Following the Task 3
  `bound_nesting` precedent, `run_case.cmake` gains two generated modes, `if_nesting`
  (T5-NEST-1 `if` part) and `elseif_chain` (T5-NEST-5, the largest chain that fits in 2 MiB),
  although the Task 4 file list does not name `run_case.cmake`.
- **Expectations inferred from the plan (the reviewer may confirm).**
  - A condition's location is its first byte, so a unary or binary condition is located at its
    first operand or operator, not at the operator token.
  - `else` or `elseif` at the start of a statement inside a suite (no open `if`) is M6 or M5.
  - A second `else` after an `else` suite is M6 (`else without if`).
  - An `if` whose every branch returns, followed by another statement, is valid (only a
    statement directly after `return` in the same block is `statement after return`).
  - Writes to the same constant in sibling `if` and `elseif` suites are valid at validation.
  - CLI `t5_if_4_path_returns` exits 3 (`f(0) + f(1)` = 1 + 2).

## Task 4 — `if`/`elseif`/`else` and conditions: implementation (2026-12-25)
- **Earlier-run artifacts found and reused.**
  - Reused Task 4 stubs/tests already present in `ast.hpp`, `parser.cpp`, Task 4 unit tests, and
    Task 4 CLI fixtures/registrations.
- **Non-obvious implementation details and constraints.**
  - Implemented `IfStmt` end to end in one task slice:
    - `ast.cpp`: constructor validation, iterative destructor, `detachChildren`, accessors, and
      `NodeKind::IfStmt`.
    - `parser.cpp`: `parseIfStatement()` in an iterative `elseif` loop, statement dispatch for
      `if`, and M5/M6 handling for stray `elseif`/`else`.
    - `validator.cpp`: `IfStmt` handling in statement walks, condition static check
      (`condition must be Boolean` at the condition's first byte), and nullable-constant
      three-state tracking through `if` branch merge.
    - `evaluate.cpp`: `IfStmt::evaluate` with iterative clause walk, runtime `ConditionType`
      defense-in-depth check, per-suite environment scopes, and completion propagation.
  - `parseIfStatement()` restores the statement's original `blockLevel_` before each clause
    condition parse so `elseif` conditions keep the same nesting accounting as the `if` condition
    (T5-NEST-4).
  - The Task 4 inferred expectations in this notes file were checked against `plans/0005.md`; no
    contradiction was found.
  - Corrected one Task 4 parser test assertion line for `T5-NEST-5` else-suite block location to
    match `Block` location semantics already used by the other Task 4 parser tests.
- **Verification results.**
  - Iteration run: `.github/scripts/philios-build-all -R 'T5-PARSE-1|t5_parse_3_if|t5_parse_3_else|t5_parse_3_elseif|t5_nest_1_if|T5-NEST-4|T5-NEST-5|T5-NEST-8|T5-NEST-9|T5-SCOPE-2|t5_scope_10|T5-COND-1|t5_cond_2_|t5_cond_3_|T5-COND-4|t5_if_|t5_const_1_if|philios_tests'`
    - Summary: `ok: true` for debug/release/asan.
    - Each variant: `configure=pass`, `build=pass`, `tests=pass`, `failed_tests=[]`,
      `not_run_tests=[]`, `warning_count=0`, `sanitizer_count=0`.
  - Final full run: `.github/scripts/philios-build-all`
    - Overall summary: `"ok": true`.
    - Debug: 1197/1197 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.
    - Release: 1197/1197 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.
    - ASan: 1197/1197 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.

## Task 4 — revision for code review round 1 (2026-12-25)
- **Finding (Medium):** `mergeIfStateForConstant` counted a suite as able to assign a nullable
  constant only when the suite left it `DefinitelyAssigned`.
- **Change:** `src/analysis/semantic_analyzer/validator.cpp`: the any-suite test now uses "not
  `Unassigned`" (`anySuiteCanAssign`), and the every-suite test still uses
  `DefinitelyAssigned` (plan §4.11).
- **Tests:** two new sections in the `T5-CONST-1 if parts` test case of `validator_test.cpp`
  cover a suite left `PossiblyAssigned` by a nested `if` without `else`.
- **Observation:** under Task 4, `Unassigned` and `PossiblyAssigned` lead to the same validation
  result for every write, and the state is internal to `validator.cpp`. The new tests exercise
  the corrected path but can't tell the two states apart. No test-only API was added, because
  the plan does not name one.
- **Verification:** full `.github/scripts/philios-build-all` passed (Debug, Release, ASan each
  1197/1197; no warnings, errors, or sanitizer reports); no new clang-tidy findings;
  `git diff --check` passed.

## Task 5 — `while` loop: stubs and tests (2026-12-25)

- **Stubs (declarations only, no definitions).**
  - `ast.hpp`: `NodeKind::WhileStmt` (after `IfStmt`); `class WhileStmt` (constructor taking
    the location of `while`, the condition, and the block, with `InternalError` on null;
    explicit destructor; deleted copy and move; `kind`, `evaluate`, `detachChildren`,
    `condition()`, `block()`). `ast.cpp` and `evaluate.cpp` have no definitions yet, and the
    `NodeKind` switches in the parser, validator, and evaluator do not handle `WhileStmt` yet.
  - `parser.cpp`: `parseWhileStatement()` is declared with its contract after
    `parseIfStatement()`; `parseStatement` does not dispatch `KeywordWhile` to it yet.
  - The validator has no new stub, as in Task 4: the condition check, the suite scope, and the
    section 4.11 loop rule go into the existing walks during implementation.
  - `tests/unit/cli/interrupt_test.cpp`: T5-WHILE-3. The helpers (`Descriptor`,
    `TemporaryProject`, `runChild`, `readUntil`, `readToEnd`, `waitForChild`) are declared
    without bodies, following `terminal_device_test.cpp`. The child runs the interpreter
    in-process through `runTopLevel` and `runCli(1)`, as `terminal_device_test.cpp` does, after
    setting `SIGINT` to `SIG_DFL` and unblocking it.
- **Registration of T5-WHILE-3.** The 10-second `TIMEOUT` needs its own CTest entry, so
  `CMakeLists.txt` gains `PHILIOS_TWHILE3_TEST_CASE` and the entry `t5_while_3_interrupt`. The
  existing `philios_tests` line is unchanged: the `TEST_CASE` carries the hidden tag `[.]`, so
  Catch2 does not run it under the exclusion-only filter of that entry and runs it only when
  selected by name. The implementer should confirm this with the Catch2 3.16.1 filter rules.
- **Live `Environment` counting (architecture decisions §9).** No counter in `src/`. The
  evaluator tests use test-only probe nodes: `EnvironmentChainProbe` takes a `weak_ptr` to the
  environment it runs in and to every enclosing one; `RollingEnvironmentProbe` checks that the
  previous iteration's environment has expired before observing the current one. T5-NEST-11
  uses hand-built trees of 255 cycling suites (counts) and source text (results and locations).
- **CLI.** Fixtures and registrations for the T5-PARSE-3 `while` rows, T5-SCOPE-2 `while`,
  T5-SCOPE-8, T5-COND-1 (`while b != false:`), T5-COND-2 (`while 1:`), T5-COND-3
  (`while check():`), T5-COND-5, T5-WHILE-1, and T5-CONST-1 (`while` part). `run_case.cmake`
  gains the generated modes `while_nesting` and `mixed_nesting` (T5-NEST-1) and
  `deep_unwind_return` and `deep_unwind_error` (T5-NEST-11), with their documentation, the
  90-second timeout, and the cleanup of the generated input.
- **Expectations inferred from the plan (the reviewer may confirm).**
  - The mix cycles `if`, `while`, and `bound` from the outermost suite inward (suite k:
    k % 3 = 1 `if`, 2 `while`, 0 `bound`), and the 256-suite case fails at 258:1029 as in
    Tasks 3 and 4.
  - T5-NEST-11 places the innermost lines at lines 257 and 258, column 1025; the
    `AssignmentType` error is at the `o` (258:1042) with the existing message
    `assignment value type does not match target type`.
  - T5-NEST-9 Part A: the M1 error is at Newline occurrence 257 (one for the header, 255 for the
    suite headers, one for the `if c` line).
  - T5-SCOPE-8 stores each iteration's symbol through `let current: Symbol = s` and
    `previous = current`, because a bare symbol may be assigned only to a `Symbol` target. The
    first comparison is with the `String` `"none"`, so every iteration writes `sn`.
  - T5-COND-5 uses `next(i: Integer): Boolean`, which writes `c` and returns `i != 3`. That
    gives `cbcbcbc` (four evaluations for three iterations).
  - T5-CONST-1 `while` part: two writes in one loop body are not tested, because section 4.11
    does not say whether the first write makes the second one definite within the body.
  - Extra cases beyond the minimum: `while:` (`invalid expression` at the `:`), the bare-symbol
    and every T5-COND-2 operand kind for `while`, a statement after `return` in a `while` suite,
    and a `ConditionType` on a later condition check.
- **Build.** Not run at this stage: stubs have no bodies by design, so the build fails until
  the implementation adds the definitions and the `NodeKind` switch cases.

## Task 12 — Casts, end to end: implementation (2026-12-26)

- **Earlier-run artifacts found and reused.**
  - Reused the Task 12 stubs/tests already present in `ast.hpp`, `parser.cpp`,
    `tests/unit/frontend/ast/ast_test.cpp`, `tests/unit/frontend/parser/parser_test.cpp`,
    `tests/unit/analysis/semantic_analyzer/validator_test.cpp`,
    `tests/unit/runtime/evaluator/evaluate_test.cpp`, the Task 12 CLI fixtures, and
    `tests/cli/run_case.cmake` mode `cast_nesting`.
- **Implemented logic.**
  - `src/frontend/ast/ast.cpp`: implemented `CastExpr` constructor checks (non-null operand and
    allowed cast targets only), iterative destructor, `detachChildren`, `kind`, and accessors.
  - `src/frontend/parser/parser.cpp`: implemented cast parsing in the iterative prefix loop with
    `!` and unary `-`, including one nesting level per cast at `(`, M9 (`invalid cast type`) for
    `?` and `Object` (and currently also for `UnsignedInteger`, `ImmutableObject`, and
    `NullObject`), M10 (`expected ) after cast type`), and cast node construction with height
    checks. Added exponent-position rejection so `2 ** (Float) x` reports `invalid expression` at
    the `(`, while `2 ** ((Float) x)` remains valid.
  - `src/analysis/semantic_analyzer/validator.cpp`: added `NodeKind::CastExpr` to all production
    `NodeKind` switches; cast expressions now validate their operand normally (bare symbol remains
    `symbol not allowed here`) and return static type `T` in both function bodies and module-level
    initializers, with no static rejection by cast pair.
  - `src/runtime/evaluator/evaluate.cpp`: implemented `CastExpr::evaluate` with evaluation-depth
    guard, single operand evaluation into an owning local, same-type identity return, and the
    three conversions via task 10 helpers:
    `integerToDecimalText`, `floatToDecimalText`, `integerToNearestDouble`. Every other pair
    raises `RuntimeErrorKind::CastType` at the operand location with
    `value cannot be cast to <T>`.
- **Constraints observed.**
  - No new global or `static` mutable state.
  - Cast destruction and evaluation are iterative/bounded as required by plan §4.16 and §6.1.
  - The Task 12 stub note about `INT64_MIN` source spelling remains respected by tests that cast a
    variable instead of writing `(String) -9223372036854775808` directly.
- **Open question carried forward.**
  - The plan text is ambiguous about `(UnsignedInteger)`, `(ImmutableObject)`, and
    `(NullObject)`. Current parser behavior treats them as cast starts and reports
    `invalid cast type`. No Task 12 test asserts this; developer confirmation is still required.
- **Verification.**
  - Iteration run 1 (expected pre-definition failure to confirm scope):
    `.github/scripts/philios-build-all -R 'T5-PARSE-6|T5-PARSE-7|T5-CAST-6|T5-CAST-7|T5-CAST-1|T5-CAST-2|T5-CAST-3|T5-CAST-4|T5-CAST-5|T5-CAST-8|T5-MOD-1|T5-NEST-3|T5-NEST-10|T5-NEST-6|T5-NEST-8|philios_tests' debug`
    failed with missing `CastExpr` definitions and `NodeKind::CastExpr` switch warnings.
  - Iteration run 2: same command after implementation; `ok: true` with Debug 1/1 passed,
    `failed_tests=[]`, `not_run_tests=[]`, `warning_count=0`, `sanitizer_count=0`.
  - Iteration run 3: `.github/scripts/philios-build-all -R 't5_cast_|t5_parse_7|t5_nest_3_cast|t5_nest_10_mixed_eval|t5_mod_1|philios_tests' debug`
    `ok: true` with Debug 31/31 passed, `failed_tests=[]`, `not_run_tests=[]`,
    `warning_count=0`, `sanitizer_count=0`.
  - Final full run: `.github/scripts/philios-build-all`
    - Debug: 1275/1275 passed; `failed_tests=[]`; `not_run_tests=[]`; errors/warnings/sanitizers: none.
    - Release: 1275/1275 passed; `failed_tests=[]`; `not_run_tests=[]`; errors/warnings/sanitizers: none.
    - ASan: 1275/1275 passed; `failed_tests=[]`; `not_run_tests=[]`; errors/warnings/sanitizers: none.
  - Clang-tidy check: `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`
    reported `new_findings=0`.

## Task 7 — ternary expression: implementation (2026-12-25)

- **Implemented logic.**
  - Added full `ConditionalExpr` AST definitions in `ast.cpp`: constructor null checks, explicit
    iterative destructor, `detachChildren`, `kind`, and branch accessors.
  - Implemented parser ternaries end-to-end:
    - `parseExpression()` now dispatches `KeywordIf` to `parseConditional()`.
    - `parseConditional()` now enforces M7/M8, right-associative nesting, one nesting level per
      ternary at `if`, release on all paths, and tree-height checks at `if`.
    - Call arguments, pseudo-call arguments, numeric pseudo-call arguments, and groups now route
      through the ternary-aware path (the `parseEquality()` direct calls now dispatch to ternary
      parsing when the next token is `if`).
  - Implemented validator support for `ConditionalExpr`:
    - condition must be static `Boolean` (including grouped-ternary transparency cases),
    - branch validation rejects bare symbol branches at the symbol token,
    - static type merge follows plan §4.9/OQ-8: `dynamic`, shared same-base nullable type,
      `null`, `Object`/`?Object`, and `IntegerOrFloat` propagation where both branches are
      numeric-only.
    - module-level initializer ternaries use the same condition/type rules and still reject calls.
  - Implemented evaluator `ConditionalExpr::evaluate()` with evaluation-depth guard, condition
    runtime `ConditionType` check, strict short-circuiting (evaluate exactly one branch), and
    branch value identity preservation.
  - Added all `NodeKind::ConditionalExpr` cases needed by validator `switch`es to keep
    `-Wswitch` clean.
- **Plan expectation checks from the handoff.**
  - Confirmed and implemented the parser routing note: expression positions that previously called
    `parseEquality()` directly now accept ternaries (`call`, `echo`/`typeof`, numeric pseudo-calls,
    and groups).
  - Kept `tests/cli/run_case.cmake` unchanged in implementation; the stub creator’s
    `ternary_nesting` mode additions remain new-line-only and consistent with prior generated
    modes.
  - Verified location behavior from the plan/tests set: grouped ternary conditions report at the
    inner `if`; `if n then 1 else 2` condition errors report at `n`; `ReturnType` remains at
    `return`; argument/operand mismatches are at the ternary `if`; dynamic-branch runtime failure
    remains `AssignmentType` at the ternary `if`.
- **Test-adjustment note.**
  - Updated one validator unit expectation in T5-MOD-1 from column 32 to 33 for
    `const N: Integer = if FLAG then one() else 2`; byte counting puts `one` at column 33.
- **Build and test results.**
  - Iteration run 1:
    - `.github/scripts/philios-build-all -R 'T5-PARSE-4|T5-PARSE-5|T5-NEST-2|T5-NEST-8|T5-NEST-9|T5-TERN-[1-7]|T5-COND-[1-4]|T5-MOD-1|ConditionalExpr|ternary'`
    - Failed as expected before implementation completion (missing `ConditionalExpr` definitions,
      missing validator `NodeKind::ConditionalExpr` switch handling).
  - Iteration run 2 (after implementation):
    - Same `-R` command.
    - Debug/Release/ASan all pass; 7/7 tests passed in each build; no warnings, errors, or
      sanitizer reports.
  - Final required full run:
    - `.github/scripts/philios-build-all`
    - Summary `"ok": true`.
    - Debug: configure/build/tests pass; 1246/1246 passed; `failed_tests=[]`;
      `not_run_tests=[]`; `error_count=0`; `warning_count=0`; `sanitizer_count=0`.
    - Release: configure/build/tests pass; 1246/1246 passed; `failed_tests=[]`;
      `not_run_tests=[]`; `error_count=0`; `warning_count=0`; `sanitizer_count=0`.
    - ASan: configure/build/tests pass; 1246/1246 passed; `failed_tests=[]`;
      `not_run_tests=[]`; `error_count=0`; `warning_count=0`; `sanitizer_count=0`.

## Task 5 — `while` loop: implementation (2026-12-25)

- **AST/parser/evaluator wiring.**
  - `src/frontend/ast/ast.cpp`: implemented `WhileStmt` constructor, iterative destructor,
    `kind()`, `detachChildren`, and accessors.
  - `src/frontend/parser/parser.cpp`: implemented `parseWhileStatement()` and the
    `KeywordWhile` statement dispatch route.
  - `src/runtime/evaluator/evaluate.cpp`: implemented `WhileStmt::evaluate` as one C++ loop:
    condition checked before each iteration and once more when it fails; each iteration runs the
    suite in a fresh `Environment`; `return` exits the loop unchanged.
- **Validator loop rule (§4.11).**
  - `src/analysis/semantic_analyzer/validator.cpp`: added `WhileStmt` handling to every
    `NodeKind` switch and implemented `validateWhileStatement`.
  - `validateWhileStatement` uses a body scan helper (`blockContainsWriteToConstant`) to apply the
    exact loop rule per nullable constant: if the body contains a write to that constant anywhere,
    the constant is treated as *possibly assigned* at the loop-body entry and after the loop; a
    constant that is already *definitely assigned* before the loop stays definite (so writes still
    fail statically).
- **Interrupt unit test implementation.**
  - `tests/unit/cli/interrupt_test.cpp`: implemented the stubbed helpers (`Descriptor`,
    `TemporaryProject`, `runChild`, `readUntil`, `readToEnd`, `waitForChild`) to match §9.5:
    child resets `SIGINT` to `SIG_DFL`, unblocks `SIGINT`, runs the interpreter through
    `runTopLevel/runCli(1)`, and parent verifies `WIFSIGNALED`/`SIGINT`.
- **Task-scoped test correction.**
  - `tests/unit/runtime/evaluator/evaluate_test.cpp` (`T5-WHILE-2` source-text section): renamed
    loop-local `let t` to `let value` because §4.4/OQ-6 forbids a block-scope declaration that
    matches a visible module-level declaration (`function t`).
- **Stub-creator expectation checks against plan §9.**
  - Confirmed by tests and plan text: the Part A mixed nesting cycle order is outermost-inward
    `if`, `while`, `bound`; T5-NEST-11 runtime-error location/message is 258:1042 at `o` with
    `assignment value type does not match target type`; T5-SCOPE-8 uses a `Symbol` temporary; and
    T5-COND-5 emits `cbcbcbc`.
  - Confirmed by full run behavior: `[.]` keeps T5-WHILE-3 out of the `philios_tests` aggregate;
    it runs through its dedicated `t5_while_3_interrupt` CTest entry with TIMEOUT 10.
- **Verification results.**
  - Iteration run:
    `.github/scripts/philios-build-all -R 'T5-PARSE-2|T5-PARSE-3|T5-NEST-1|T5-NEST-4|T5-NEST-8|T5-NEST-9|T5-NEST-11|T5-SCOPE-2|T5-SCOPE-8|T5-COND-1|T5-COND-2|T5-COND-3|T5-COND-4|T5-COND-5|T5-WHILE-1|T5-WHILE-2|T5-WHILE-3|T5-CONST-1|t5_parse_3_while|t5_scope_2_while|t5_scope_8_|t5_cond_5|t5_while_1|t5_const_1_while|t5_nest_11|t5_nest_1_mixed|t5_while_3_interrupt'`
    - Summary: `ok: true` for debug/release/asan.
    - Each variant: `configure=pass`, `build=pass`, `tests=pass`, `failed_tests=[]`,
      `not_run_tests=[]`, `warning_count=0`, `sanitizer_count=0`.
  - Final full run: `.github/scripts/philios-build-all`
    - Overall summary: `"ok": true`.
    - Debug: 1218/1218 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.
    - Release: 1218/1218 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.
    - ASan: 1218/1218 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/sanitizers: none.

## Task 5 — revision for code review round 1 (2026-12-25)

- **Medium finding (Part A loop counter): fixed.**
  - `tests/unit/cli/interrupt_test.cpp:161` (`TemporaryProject` constructor): changed
    `while (written < source.size())` to `while (written != source.size())` (plan §9.0: loop
    counters in Part A tests use `!=`, not `<`). Nothing else changed. `::write` never returns
    more than the requested count, so the counter stops exactly at `source.size()`.
  - The other loops in the file (`readUntil`, `readToEnd`, and the `waitpid` EINTR retry in
    `waitForChild`) are not counter loops, so they are unchanged.
- **Verification.**
  - Full run: `.github/scripts/philios-build-all` gave `ok: true`. Debug, Release, and ASan each
    passed 1218/1218, with `failed_tests=[]`, `not_run_tests=[]`, and no errors, warnings, or
    sanitizer reports.
  - `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.

## Task 6 — Checkpoint A: stubs and tests (2026-12-25)

- **Nothing to stub.** Task 6 (CP-A) is a checkpoint. Its "Stub and unit-test work" is "none",
  and its scope allows no source or test change. Following the task record's "Checkpoint and
  non-code tasks" rule, `Stub and tests` is set to `Done` and no stub, docblock, or test was
  created.
- **Preflight.** `.github/scripts/philios-extract-verdicts 0005` reports that tasks 1–5 each have
  `Stub and tests` = `Done`, `Implementation` = `Done`, and `Review` = `GO`, with no open
  findings. All dependencies are complete. No earlier Task 6 entry or CP-A record existed.
- **Not built.** This stage creates no code, so it ran no build. The implementation stage runs
  the checkpoint builds (`debug` and `asan`, full suite) and writes the "CP-A" record.

## CP-A (2026-12-25)

- **Commands run (full suite, no `-R`).**
  - `.github/scripts/philios-build-all debug asan`
  - `.github/scripts/philios-build-all`
- **Checkpoint build result (`debug` + `asan`).**
  - Overall summary: `"ok": true`.
  - Debug: configure/build/tests `pass`; test counts 1218/1218 passed; `failed_tests=[]`;
    `not_run_tests=[]`; `error_count=0`; `warning_count=0`; `sanitizer_count=0`.
  - ASan: configure/build/tests `pass`; test counts 1218/1218 passed; `failed_tests=[]`;
    `not_run_tests=[]`; `error_count=0`; `warning_count=0`; `sanitizer_count=0`.
- **Required full verification run (`debug` + `release` + `asan`).**
  - Overall summary: `"ok": true`.
  - Debug: 1218/1218 passed; `failed_tests=[]`; `not_run_tests=[]`; no errors, warnings, or
    sanitizer reports.
  - Release: 1218/1218 passed; `failed_tests=[]`; `not_run_tests=[]`; no errors, warnings, or
    sanitizer reports.
  - ASan: 1218/1218 passed; `failed_tests=[]`; `not_run_tests=[]`; no errors, warnings, or
    sanitizer reports.
- **Part A coverage confirmation.**
  - Confirmed the CP-A Part A test inventory in `plans/0005.md` (§9.0 row `A (CP-A)`) and the
    Task 6 requirement to confirm Part A coverage.
  - Confirmed `plans/0005-implementation-tasks.md` records that every Part A test of §9.0 is
    assigned to tasks 1, 3, 4, or 5, and that every Part A row of §5 has a test; tasks 1–5 are
    marked `Implementation: Done`.
- **Checkpoint decision.** CP-A passes. Task 6 `Implementation` is set to `Done`.

## Task 7 — ternary expression: stubs and tests (2026-12-25)

- **Stubs (declarations only, no definitions).**
  - `ast.hpp`: `NodeKind::ConditionalExpr` (after `WhileStmt`, with its doc comment on its own
    line so the existing trailing comments keep their alignment); `class ConditionalExpr`
    (constructor taking the location of `if`, the condition, the `then` branch, and the `else`
    branch, with `InternalError` on null; explicit destructor; deleted copy and move; `kind`,
    `evaluate`, `detachChildren`, `condition()`, `thenBranch()`, `elseBranch()`). `ast.cpp` and
    `evaluate.cpp` have no definitions yet, and the `NodeKind` switches in the parser,
    validator, and evaluator do not handle `ConditionalExpr` yet.
  - `parser.cpp`: `parseConditional()` is declared with its contract after `parseExpression()`;
    `parseExpression` does not dispatch `KeywordIf` to it yet.
  - The validator has no new stub, as in Tasks 4 and 5: the ternary condition, the static type
    of section 4.9, and the bare-symbol branch check go into the existing expression walk.
- **Note for the implementer.** The call-argument, group, and `echo`/`typeof` argument sites
  currently call `parseEquality()` directly. T5-PARSE-4 and T5-TERN-7 expect a ternary in
  those positions, so they must go through the ternary-aware expression entry point.
- **CLI.** Fixtures and registrations for T5-PARSE-5 (representative cases), T5-NEST-2,
  T5-TERN-1 to T5-TERN-7, the ternary parts of T5-COND-1, -2, and -3, and T5-MOD-1 (`N`).
  Following the Task 3, 4, and 5 precedent, `run_case.cmake` gains the generated mode
  `ternary_nesting` (T5-NEST-2: `return` followed by NESTING `if false then 0 else ` prefixes
  and EXIT_VALUE on line 2), with its documentation, its entry in the generated-mode list, and
  the cleanup of the generated input, although the Task 7 file list does not name
  `run_case.cmake`.
- **Expectations inferred from the plan (the reviewer may confirm).**
  - Groups are transparent (plan 0004 DQ-15), so `if (if b then true else 1):` is located at the
    inner `if`, and a grouped ternary operand's `OperandType` is located at its `if`.
  - "A ternary condition `if n then 1 else 2`" (T5-COND-2) means the ternary's own condition
    `n` is the error, at `n`.
  - T5-TERN-4 `ReturnType` is located at the `return` ("as today"); `ArgumentType` and
    `OperandType` are at the ternary's `if`, the first byte of the argument or operand.
  - T5-TERN-5 dynamic case: `g()` returns a `String`, so the declaration passes validation and
    is `AssignmentType` at the `if` at runtime.
  - Messages for a stray `then`: `invalid statement` at a statement start, `invalid expression`
    after `return`, `expected newline after return`, `expected newline after expression
    statement`, and `invalid module item`.
  - `return if then 1 else 2` is `invalid expression` at `then`, and `return if` is
    `invalid expression` at the newline.
  - The 256-ternary CLI case fails at line 2, column 12 + 255 × 21 = 5367; the parser unit case
    (`if c then 1 else `, 17 bytes) places the innermost value of 255 ternaries at 2:4347.
  - T5-NEST-8 Part B: the `IfStmt` whose condition is the deepest tree is tested for all three
    nesting positions.
- **Build.** Not run at this stage: stubs have no bodies by design, so the build fails until
  the implementation adds the definitions and the `NodeKind` switch cases.

## Task 7 — revision for code review round 1 (2026-12-25)

- **Finding (Medium, `validator.cpp` `mergeTernaryBranchTypes`): Fixed.** The merge now follows
  plan §4.9 (D6) and OQ-8 in the exact order: (i) a *dynamic* branch gives *dynamic*; (ii) two
  identical nullable types `?T` give `?T`; (iii) differing types where either branch is `null`
  or nullable give `?Object`; (iv) two identical remaining types give that type (including
  `null`/`null` → `null` and *Integer or Float*/*Integer or Float* → *Integer or Float*);
  (v) otherwise `Object`. A small helper `isSameStaticType` compares kind and, for declared
  types, base and nullability. The now-unused helper `isNumericDeclared`, which existed only for
  the removed *Integer or Float* widening, was deleted with it.
- **Correction of the Task 7 implementation entry.** The earlier entry's claim that the merge
  gives "`IntegerOrFloat` propagation where both branches are numeric-only" and a "shared
  same-base nullable type" is superseded: *Integer or Float* results only when both branches are
  *Integer or Float* (an *Integer or Float* branch and an `Integer` or `Float` branch give
  `Object`), and `?T` results only when both branches are `?T` (`T` and `?T` give `?Object`).
  The earlier entry is left unchanged as history.
- **Regressions added (`validator_test.cpp`).** T5-TERN-3: `let x: String = if c then 2 ** 3
  else 1` passes validation (the ternary is `Object`). T5-TERN-5: `let x: Integer = if c then s
  else "a"` with `s: ?String` is `nullable value for non-nullable target` at 2:22 (the ternary is
  `?Object`). The review text quotes the message as "… non-nullable type"; the test uses the
  existing `kNullableForNonNullable` constant, whose exact text is
  "nullable value for non-nullable target".
- **Build and test results.** `.github/scripts/philios-build-all` (full run, no `-R`):
  `ok: true`. Debug, Release, and ASan each passed 1246/1246 tests, with no failed or not-run
  tests, no errors, no warnings, and no sanitizer reports.
  `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.

## Task 8 — Checkpoint B: stubs and tests (2026-12-25)

- **Nothing to stub.** Task 8 (CP-B) is a checkpoint. Its "Stub and unit-test work" is "none",
  and its scope allows no source or test change. Following the task record's "Checkpoint and
  non-code tasks" rule, `Stub and tests` is set to `Done` and no stub, docblock, or test was
  created.
- **Preflight.** `.github/scripts/philios-extract-verdicts 0005` reports that Task 7 has
  `Stub and tests` = `Done`, `Implementation` = `Done`, and `Review` = `GO`, with no open
  findings. The dependency is complete. No earlier Task 8 entry or CP-B record existed.
- **Not built.** This stage creates no code, so it ran no build. The implementation stage runs
  the checkpoint builds (`debug` and `asan`, full suite) and writes the "CP-B" record.

## CP-B — Checkpoint B (2026-12-25)

- **Commands run.** `.github/scripts/philios-build-all debug asan` (full suites, no `-R`).
- **Build and test results.** Summary `ok: true`.
  - `debug`: configure pass, build pass, tests pass; 1246/1246 passed, 0 failed, 0 not run, 0
    errors, 0 warnings, 0 sanitizer reports.
  - `asan`: configure pass, build pass, tests pass; 1246/1246 passed, 0 failed, 0 not run, 0
    errors, 0 warnings, 0 sanitizer reports.
- **Part B checkpoint checks.**
  - Confirmed the CP-B test inventory in `plans/0005.md` (§9.0 row `B (CP-B)`).
  - Confirmed Part B test IDs are present in the test suite (`parser_test.cpp`, `ast_test.cpp`,
    `validator_test.cpp`, `evaluate_test.cpp`, and CLI registrations in
    `tests/cli/cli_cases.cmake`).
  - Confirmed Task 7 (the Part B implementation task) records coverage for the Part B rows of
    §5 and is complete (`Stub and tests: Done`, `Implementation: Done`, `Review: GO`) in
    `plans/0005-implementation-tasks.md`.
- **Checkpoint decision.** CP-B passes. Task 8 `Implementation` is set to `Done`.

## Task 9 — Errors: `RuntimeErrorKind::CastType`: stubs and tests (2026-12-25)

- **Preflight.** `.github/scripts/philios-extract-verdicts 0005` reports that Task 8 has
  `Stub and tests` = `Done`, `Implementation` = `Done`, and `Review` = `GO`. The dependency is
  complete.
- **Earlier-run artifacts.** None found. `CastType` appeared nowhere in `src/` or `tests/`, and
  no earlier Task 9 entry existed in this record.
- **Stub.** `RuntimeErrorKind::CastType` is appended after `ConditionType` in
  `src/common/errors.hpp`, with a doc comment in the style of the `ConditionType` comment: the
  condition (a cast that is neither same-type nor a supported conversion), the location (the
  cast operand's first byte), and the message `value cannot be cast to <T>` with `<T>` the cast
  type's spelling. Appending keeps every existing enumerator value unchanged.
- **No `errors.cpp` change.** As for Task 2, `RuntimeError` and `formatDiagnostic` are generic
  over kind, location, and message, so the enumerator needs no new definition. No exhaustive
  `switch` on `RuntimeErrorKind` exists in `src/` or `tests/` (grep on 2026-12-25), so no other
  file needs a case label.
- **Tests** (`tests/unit/common/errors_test.cpp`, following the Task 2 `ConditionType` tests).
  - "Plan 0005 CastType is a runtime error kind distinct from every other kind": compares
    against all 17 earlier kinds, including `ConditionType`.
  - "Plan 0005 CastType is a located runtime diagnostic that keeps its message": kind, class
    `Runtime`, location, `what()` == `value cannot be cast to Integer`, the full formatted
    diagnostic, and a copy keeping kind, location, and message.
  - The location `2:22` is illustrative only. It is the operand's first byte in a line such as
    `    return (Integer) 1.5`; the task fixes no location for this unit test.
  - A header comment line was added to the file's existing per-task list.
- **Not built.** Following the stub-creator rules, this stage ran no build. The implementation
  stage runs the gates.

## Task 9 — Errors: `RuntimeErrorKind::CastType`: implementation (2026-12-25)

- **Scope check.** Task 9 required only the runtime error kind wiring in `src/common/errors.*`
  and its unit coverage in `tests/unit/common/errors_test.cpp`. The existing stub and tests
  already matched plan §5.4 / M13, so no additional C++ source edit was required.
- **Task constraints confirmed.**
  - The `2:22` test location is reasonable and not a plan-mandated literal; it matches the cast
    operand byte in `    return (Integer) 1.5`.
  - Exhaustive `switch` handling check: no `switch` over `RuntimeErrorKind` exists in `src/` or
    `tests/`, so there was no missing `CastType` branch to add.
- **Build/test verification.**
  - Iteration probe: `.github/scripts/philios-build-all -R errors` and
    `.github/scripts/philios-build-all -R common_errors` returned zero selected tests (tests
    reported fail with total 0), so full-suite verification was used for acceptance.
  - Final gate: `.github/scripts/philios-build-all` summary `ok: true`.
    - `debug`: pass; tests 1246/1246 passed, 0 failed, 0 not run; 0 warnings, 0 errors, 0
      sanitizer reports.
    - `release`: pass; tests 1246/1246 passed, 0 failed, 0 not run; 0 warnings, 0 errors, 0
      sanitizer reports.
    - `asan`: pass; tests 1246/1246 passed, 0 failed, 0 not run; 0 warnings, 0 errors, 0
      sanitizer reports.

## Task 10 — Numeric conversions: stubs and tests (2026-12-25)

- **Preflight.** Task 8 has `Stub and tests` = `Done`, `Implementation` = `Done`, and
  `Review` = `GO`, so the dependency is complete.
- **Earlier-run artifacts.** None found. `src/runtime/numeric/conversion.*` and
  `tests/unit/runtime/numeric/conversion_test.cpp` did not exist, and this record had no earlier
  Task 10 entry.
- **Stub naming decisions** (`src/runtime/numeric/conversion.hpp`, namespace `philios`):
  - `std::string integerToDecimalText(std::int64_t)`: `[[nodiscard]]`, may throw only
    `std::bad_alloc`.
  - `std::string floatToDecimalText(double)`: `[[nodiscard]]`, `@pre` finite and not `-0.0`,
    throws `InternalError` if `std::to_chars` fails (never a truncated string) and
    `std::bad_alloc`. The behavior when the precondition is violated is not specified by the plan
    and is not tested.
  - `double integerToNearestDouble(std::int64_t) noexcept`: `[[nodiscard]]`.
  - The text functions return an owning `std::string` so the caller (task 12) can hand it to the
    existing `String` factory.
- **Reuse decision: `Integer` → `double`.** `integerToFloat(std::int64_t) noexcept` already exists
  in `src/runtime/numeric/arithmetic.hpp`. The evaluator uses it for mixed operands, and plan
  §4.10 item 4 says that the cast uses that same conversion. The task, plan §4.16, and
  architecture decisions §5.6 all require an `Integer` → `double` declaration in
  `conversion.hpp`, so `integerToNearestDouble` is declared there. The implementation stage
  should define it by delegating to `integerToFloat`, not by repeating the conversion, so the cast
  and mixed arithmetic share one conversion path. Flagged for review as a thin wrapper.
- **Not reused: the `to_chars` call in `rounding.cpp`.** `roundToPrecision` formats a `double`
  with `std::to_chars(..., std::chars_format::fixed)` into a 1024-byte buffer
  (`kSourceBufferSize`). Both live in the anonymous namespace or inside a function of
  `rounding.cpp`, and are not a public helper. Sharing them would restructure `rounding.cpp`,
  which is outside this task, so `floatToDecimalText` gets its own buffer.
- **`conversion.cpp`.** Created with only its header include and an empty `philios` namespace. No
  definitions (stub stage). `CMakeLists.txt` is unchanged because `src/*.cpp` and
  `tests/unit/*.cpp` are globbed.
- **Tests** (`tests/unit/runtime/numeric/conversion_test.cpp`):
  - `static_assert`s for the three return types and for `noexcept` on `integerToNearestDouble`.
  - "T5-CAST-1 an Integer converts to base-10 decimal text": `0`, `1`, `-1`, `42`, `INT64_MAX`,
    `INT64_MIN`.
  - "T5-CAST-2 a Float converts to the shortest round-trip positional text": `0.0`, `1.0`,
    `-1.5`, `0.1`, `0.1 + 0.2`, `1.0 / 3.0`, 2^53, and 1e21 with the exact texts of plan §9.7.
    Each text also goes through `checkFloatText`.
  - "T5-CAST-2 extreme Floats convert to positional text with no exponent": `DBL_MAX`,
    `-DBL_MAX`, and the smallest subnormal, checked by property only, because the plan gives no
    exact text for them.
  - "T5-CAST-2 (Float) (2 ** 53) as text is 9007199254740992.0": the two conversions composed.
  - "T5-CAST-3 an Integer converts to the nearest double, ties to even": `0`, `-3`, 2^53 + 1,
    `INT64_MAX`, and `INT64_MIN`, compared bit-exactly. A separate case checks that `0` gives
    `+0.0` with the sign bit clear.
  - `checkFloatText` checks the shape of a `Float` literal (optional `-`, whole digits with no
    leading zero unless the whole part is `0`, one `.`, at least one fraction digit, no `e` or
    `E`), a `-` exactly when the value is negative, and a bit-exact read-back through
    `parseDecimalFloat` (`requireValue` unwraps it).
- **Inferred test expectations to confirm during implementation.**
  - The literal-shape check is stricter than "a `.` with a digit on each side and no `e`". It
    follows from plan §4.10 ("always a valid Philios `Float` literal") and from the
    `parseDecimalFloat` precondition, which the read-back needs.
  - The composed 2^53 case and the separate `+0.0` sign-bit case restate plan §9.7 values at the
    unit level. They add no new expectation.
- **Not built.** Following the stub-creator rules, this stage ran no build. The test file does
  not link until the implementation stage defines the three functions.

## Task 10 — Numeric conversions: implementation (2026-12-25)

- **Earlier-run artifacts found and reused.**
  - Reused Task 10 stubs/tests already present in `src/runtime/numeric/conversion.{hpp,cpp}` and
    `tests/unit/runtime/numeric/conversion_test.cpp`.
- **Non-obvious implementation details and constraints.**
  - Implemented `integerToDecimalText` with `std::to_chars` into a fixed local
    `std::array<char, 20>` (enough for `-9223372036854775808`) and returned the exact produced
    range as an owning `std::string`.
  - Implemented `floatToDecimalText` with `std::to_chars(..., std::chars_format::fixed)` into a
    fixed local `std::array<char, 384>`, checked `std::to_chars` for failure, and threw
    `InternalError` if formatting fails; when no `.` is present, `.0` is appended.
  - Implemented `integerToNearestDouble` as a thin wrapper that delegates to
    `integerToFloat(std::int64_t)` from `src/runtime/numeric/arithmetic.hpp`, per plan §4.10
    ("same conversion as mixed numeric operations") and the Task 10 stub note.
  - Confirmed the stricter literal-shape checks in `conversion_test.cpp` follow plan §4.10's
    requirement that `Float`-to-`String` text is always a valid Philios `Float` literal that
    reads back to the same value.
  - Kept `floatToDecimalText` preconditions (`finite`, not `-0.0`) as documented preconditions;
    no extra behavior for violated preconditions was added.
  - `CMakeLists.txt` was unchanged (globbed source/test collection already picked up the new
    files), and both new files were compiled and linked in the successful build/test runs.
- **Verification results.**
  - Iteration run: `.github/scripts/philios-build-all -R '^philios_tests$'`
    - Overall summary: `"ok": true`.
    - Debug: 1/1 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/errors/sanitizers: none.
    - Release: 1/1 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/errors/sanitizers: none.
    - ASan: 1/1 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/errors/sanitizers: none.
  - Final full run: `.github/scripts/philios-build-all`
    - Overall summary: `"ok": true`.
    - Debug: 1246/1246 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/errors/sanitizers: none.
    - Release: 1246/1246 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/errors/sanitizers: none.
    - ASan: 1246/1246 passed; `failed_tests=[]`; `not_run_tests=[]`; warnings/errors/sanitizers: none.

## Task 11 — Exact mixed comparison and concatenation length check: stubs and tests (2026-12-25)

- **Preflight.** Task 8 has `Stub and tests` = `Done`, `Implementation` = `Done`, and
  `Review` = `GO`, so the dependency is complete. No earlier Task 11 artifacts or notes existed.
- **File placement (architecture decisions §9).** Both helpers live in a new sibling numeric file,
  `src/runtime/numeric/comparison.{hpp,cpp}`, with the test
  `tests/unit/runtime/numeric/comparison_test.cpp`. `conversion.hpp` documents itself as the cast
  conversions, so it is left unchanged.
- **Three-way result type.** The standard `std::strong_ordering` (`<compare>`, C++20) is the
  three-way result type, rather than a new enum. It reuses the standard library, gives exactly
  less, equal, and greater, and derives every operator and both operand orders from one result
  (`std::is_lt`, `std::is_lteq`, `std::is_gt`, `std::is_gteq`; the swapped order is
  `0 <=> result`). Task 13 should derive the evaluator's `<`, `<=`, `>`, `>=` the same way.
- **Stub naming decisions** (namespace `philios`):
  - `std::strong_ordering compareIntegerToFloat(std::int64_t integer, double value)`:
    `[[nodiscard]]`, not `noexcept`; throws `InternalError` for a non-finite `value` (plan §6.3
    step 1).
  - `std::size_t concatenatedLength(std::size_t leftLength, std::size_t rightLength)`:
    `[[nodiscard]]`; returns the sum, throws `std::bad_alloc` if it exceeds
    `std::string{}.max_size()`. `@pre`: each length is at most `max_size()`. It takes lengths
    rather than strings so that T5-CAT-4 can test it without allocating (a `std::string_view`
    with a fake huge size would be undefined behavior). Task 14 passes `left.size()` and
    `right.size()` and reserves the returned length.
- **`comparison.cpp`.** Each stub throws `InternalError("<name>: not implemented")`, so the
  project builds and the new tests fail clearly until implementation.
- **Tests** (`comparison_test.cpp`):
  - A check that the literal neighbours `9223372036854774784.0` and `9223372036854777856.0` (and
    their negations) equal the `std::nextafter` values that the plan names.
  - T5-CMP-6, one test case per group of plan §9.7A: upper bound (3 floats × 5 integers), lower
    bound (3 × 5), fractions (6 floats × integers -3 to 3), smallest subnormal and its negation
    (× -1, 0, 1), and `±DBL_MAX` (× `INT64_MIN`, 0, `INT64_MAX`). Every expected result is a
    literal `kLess`, `kEqual`, or `kGreater`. `checkMixedCase` checks the three-way result and
    all four operators in both operand orders.
  - "The exact mixed comparison rejects a non-finite Float with InternalError" (`±infinity`,
    NaN): plan §6.3 step 1. **This test currently passes against the stub by coincidence**,
    because the stub also throws `InternalError`. The implementation must keep it passing for the
    right reason.
  - T5-CAT-4: lengths above `max_size()` (`(max, 1)`, `(1, max)`, `(max, max)`, two halves + 1)
    throw `std::bad_alloc` (`CHECK_THROWS_AS` fails for `std::length_error`); lengths up to
    `max_size()` give the exact sum.
- **Open for the implementation stage: float-cast-overflow.** Not changed in the stub stage.
  `CMakeLists.txt` still has `-fsanitize=address,undefined` only. GCC 13.3's `undefined` does not
  include `float-cast-overflow`, so the implementation stage must add
  `-fsanitize=float-cast-overflow` to the `PHILIOS_SANITIZE` compile and link options (task scope
  and acceptance criteria).
- **Compile check.** `.github/scripts/philios-build-all --no-tests debug`: `ok: true`, 0 warnings,
  0 errors (clang-tidy on). Running only the new cases in `build/philios_tests`: 9 test cases,
  2 passed (the `nextafter` check and the non-finite check), 7 failed on the not-implemented
  stubs, as expected.

## Task 11 — Exact mixed comparison and concatenation length check: implementation (2026-12-25)

- **Earlier-run artifacts found and reused.**
  - Reused Task 11 stubs/tests already present in `src/runtime/numeric/comparison.{hpp,cpp}` and
    `tests/unit/runtime/numeric/comparison_test.cpp`.
  - Continued from the stub-stage note that the non-finite test was passing by coincidence due to
    the placeholder throw; replaced the stub throw with the plan §6.3 logic so the test now passes
    for the required `std::isfinite` check.
- **Implemented logic (`src/runtime/numeric/comparison.cpp`).**
  - `compareIntegerToFloat(std::int64_t, double)` now follows the §6.3 five-step contract:
    `std::isfinite` guard (`InternalError` on failure), `t = std::trunc(value)`, literal bounds
    `t >= 9223372036854775808.0` and `t < -9223372036854775808.0`, float-to-integer conversion
    only inside that half-open range, then integer comparison or the sign of `value - t`.
  - `concatenatedLength(std::size_t, std::size_t)` now checks
    `leftLength > max_size() - rightLength` before addition and throws `std::bad_alloc` on
    overflow; otherwise it returns the exact sum.
  - Kept the stub API order and added a local `NOLINTNEXTLINE` for
    `bugprone-easily-swappable-parameters` on the definition because the task's public interface
    fixes the parameter order.
- **Sanitizer option update (`CMakeLists.txt`).**
  - In the `if(PHILIOS_SANITIZE)` block, updated both lines to include float-cast-overflow:
    - `add_compile_options(-fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all -fno-omit-frame-pointer)`
    - `add_link_options(-fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all -fno-omit-frame-pointer)`
- **Verification results.**
  - Iteration run: `.github/scripts/philios-build-all -R '^philios_tests$'`
    - Overall summary: `"ok": true`.
    - Debug: 1/1 passed; `failed_tests=[]`; `not_run_tests=[]`; `error_count=0`;
      `warning_count=0`; `sanitizer_count=0`.
    - Release: 1/1 passed; `failed_tests=[]`; `not_run_tests=[]`; `error_count=0`;
      `warning_count=0`; `sanitizer_count=0`.
    - ASan: 1/1 passed; `failed_tests=[]`; `not_run_tests=[]`; `error_count=0`;
      `warning_count=0`; `sanitizer_count=0`.
  - Final full run: `.github/scripts/philios-build-all`
    - Overall summary: `"ok": true`.
    - Debug: 1246/1246 passed; `failed_tests=[]`; `not_run_tests=[]`; `error_count=0`;
      `warning_count=0`; `sanitizer_count=0`.
    - Release: 1246/1246 passed; `failed_tests=[]`; `not_run_tests=[]`; `error_count=0`;
      `warning_count=0`; `sanitizer_count=0`.
    - ASan: 1246/1246 passed; `failed_tests=[]`; `not_run_tests=[]`; `error_count=0`;
      `warning_count=0`; `sanitizer_count=0`.
  - `clang-tidy`: `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only` after
    the final run reported `new_findings=0`.

## Task 12 — Casts, end to end: stubs and tests (2026-12-26)

- **Stubs (declarations only, no definitions).**
  - `ast.hpp`: `NodeKind::CastExpr` (after `ConditionalExpr`, with its doc comment on its own
    line); `class CastExpr` (constructor taking the location of `(`, the target `TypeName`, and
    the operand, with `InternalError` on a null operand or a type other than the six cast
    types; explicit destructor; deleted copy and move; `kind`, `evaluate`, `detachChildren`,
    `targetType()`, `operand()`). `ast.cpp` and `evaluate.cpp` have no definitions yet, and the
    `NodeKind` switches in the parser, validator, and evaluator do not handle `CastExpr` yet.
  - `parser.cpp`: the `ParserImpl` cast-start predicate `isCastStart()` is declared with its
    contract before the `parseUnary` docblock: true when the current token is `(` and the next
    is a type word or `?`. The prefix loop does not call it yet.
  - The validator has no new stub, as in Tasks 4, 5, and 7: the cast's static type, the
    bare-symbol operand check, and module-level casts go into the existing expression walk.
- **Notes for the implementer.**
  - `2 ** (Float) x` must be `invalid expression` at the `(` (section 5.2). The current
    exponent path parses a group there, so it would report at `Float`; the exponent position
    must check for a cast start first.
  - Every production `switch` over `NodeKind` needs a `CastExpr` case.
- **Tests.** `ast_test.cpp` (T5-NEST-8 Part C, T5-NEST-6), `parser_test.cpp` (T5-PARSE-6,
  T5-PARSE-7, T5-NEST-3 with 100,000 casts, T5-NEST-10 in a function body, in a module-level
  initializer, and with 100,000 tokens), `validator_test.cpp` (T5-CAST-6, T5-CAST-7,
  module-level casts), and `evaluate_test.cpp` (CastExpr on hand-built trees, T5-CAST-1 to
  T5-CAST-5, T5-CAST-7, T5-CAST-8, the `LABEL` constant of T5-MOD-1, and the evaluated deepest
  runs of T5-NEST-3 and T5-NEST-10).
- **CLI.** Fixtures and registrations for T5-CAST-1, -2, -4, -5 (every invalid example of
  section 4.10 and a module-level initializer), -6, -7, and -9, T5-PARSE-7 (representative
  cases), T5-NEST-3, T5-NEST-10 (`t5_nest_10_mixed_eval` writes `-1`), and T5-MOD-1
  (`LABEL`). Following the Task 7 precedent, `run_case.cmake` gains the generated mode
  `cast_nesting` (T5-NEST-3: `return` followed by NESTING `(Integer) ` prefixes and EXIT_VALUE
  on line 2), with its documentation, its entry in the generated-mode list, and the cleanup of
  the generated input, although the Task 12 file list does not name `run_case.cmake`.
- **Expectations inferred from the plan (the reviewer may confirm).**
  - Section 4.10 gives `(String) -9223372036854775808` as an example, but a cast's `)` is not a
    negative-literal position (section 4.2), so that text is `-` applied to the out-of-range
    literal `9223372036854775808`, which is the lexical error `integer literal out of range`
    (plan 0004 DQ-23). The `INT64_MIN` cases of T5-CAST-1 and T5-CAST-3 therefore cast a
    variable that holds `-9223372036854775808`.
  - Validator locations: an operand error (undefined name, `main`, a bare symbol) is at the
    operand's name; `type mismatch` for a cast is at its `(`.
  - The 256-cast CLI case fails at line 2, column 12 + 255 × 10 = 2562; the 100,000-cast line
    fails at the same column.
  - The T5-CAST-5 CLI cases cast in `let o: Object = (T) operand`, so the operand's column is
    21 plus the length of `(T) `. A symbol is cast through a `Symbol` variable, because a bare
    symbol operand is a declaration error.
  - The `.` and `<` `BinaryExpr` links of the T5-NEST-8 Part C mixed chain need the operators
    of Tasks 13 and 14; the Task 12 chain cycles `CastExpr`, `!`, unary `-`, and
    `ConditionalExpr`.
- **Open question.** Section 4.3 says a cast starts at `(` followed by a type word, but M9 lists
  only `?` and `Object`. Do `(UnsignedInteger)`, `(ImmutableObject)`, and `(NullObject)` start a
  cast (and so give `invalid cast type`), or do they stay groups? No test asserts either answer.
- **Build.** Not run at this stage: stubs have no bodies by design, so the build fails until
  the implementation adds the definitions and the `NodeKind` switch cases.

## Task 12 — Casts, end to end: revision 1 (2026-12-26)

- **Fixed.** Code review round 1 (Medium): the test helper `expressionHeight` in
  `tests/unit/analysis/semantic_analyzer/validator_test.cpp` now has a `NodeKind::CastExpr` case
  that visits the cast's operand, like `UnaryExpr`. The new test case “Plan 0005 each cast
  contributes one expression-height level” asserts the heights of mixed cast/unary/group chains
  and of 255 casts in a function body.
- **Deferred: needs developer decision.** Code review round 1 (Medium),
  `src/frontend/parser/parser.cpp`: whether `(UnsignedInteger)`, `(ImmutableObject)`, and
  `(NullObject)` start a cast (and give `invalid cast type`) or stay groups. The reviewer
  states that the approved requirements and tests must be updated first. The parser is
  unchanged.
- **Observation (not changed).** The same `expressionHeight` helper also has no
  `NodeKind::ConditionalExpr` case, so it treats a ternary as a leaf. No reviewed finding names
  it and the existing tests that call the helper do not contain ternaries, so it is left as is.
- **Verification.** `.github/scripts/philios-build-all` (full run): Debug, Release, and ASan
  each passed 1275/1275 tests with no warnings, errors, or sanitizer reports;
  `.github/scripts/philios-sort-clang-tidy-output --base HEAD` reported 0 findings.

## Task 12 developer decisions (2026-12-26)

- **Decision 1: `(ImmutableObject)`.** `Object` and `ImmutableObject` are abstract classes, so
  no value can have those types. `(ImmutableObject)` is treated like `(Object)`: a cast start
  that fails with `invalid cast type` at the type word (plan §4.3, §5.2 M9).
- **Decision 2: `(NullObject)`: not decided (open gap).** Plan §4.10 defines six cast types and
  says `null` is not a cast type; it gives no operand or result rule for a `NullObject` cast. No
  `NullObject` cast behavior is implemented or invented. The current behavior is left unchanged:
  the parser treats `(NullObject)` as a cast start and reports `invalid cast type` at
  `NullObject`. No test asserts this behavior. Plan §4.10 records “NullObject: not defined; open
  decision.”
- **Decision 3: `(UnsignedInteger)`.** Planned but undefined (bit width open). No conversion is
  implemented. `(UnsignedInteger)` is `invalid cast type` at the type word, like
  `(ImmutableObject)`. The existing syntax error for `UnsignedInteger` as a declared type (plan
  0004 D2) is unchanged.
- **Plan text updated (developer-directed).** §4.3 (cast-start rule), §4.10 (cast-type rule,
  plus the `NullObject` open-decision note), and the §5.2 row that gives M9 now list
  `ImmutableObject` and `UnsignedInteger` with `?` and `Object`.
- **Code.** `src/frontend/parser/parser.cpp` already reported `invalid cast type` at the type
  word for `ImmutableObject` and `UnsignedInteger` (`parseCastType`), so it is unchanged.
- **Tests added.** Two T5-PARSE-7 sections in `tests/unit/frontend/parser/parser_test.cpp`
  (`return (ImmutableObject) x` and `return (UnsignedInteger) x` fail at line 2, column 13), and
  the CLI fixtures `t5_cast_9_immutable_object.phil` and `t5_cast_9_unsigned_integer.phil`
  registered in `tests/cli/cli_cases.cmake` (exit 65 at line 3, column 22). No test assumes
  `NullObject` behavior.
- **Observations (not changed; outside the developer-directed lines).**
  - The §5.0 M9 row (“the `?` or the `Object`”, examples `(?Integer) x`, `(Object) x`) and the
    T5-CAST-9 test description in §8 still name only `?` and `Object`.
  - The §4.10 reason clause (“because every value is already an `Object` and a cast converts to
    exactly one type”) explains `?T` and `Object`; it does not state the reasons for
    `ImmutableObject` (abstract) or `UnsignedInteger` (undefined), which are recorded here.
  - The `isCastStart` doc comment in `parser.cpp` gives only `?` and `Object` as examples of a
    rejected cast type; the `parseCastType` doc comment already covers “any unsupported type
    word”.
- **Verification.** `.github/scripts/philios-build-all` (full run): Debug, Release, and ASan
  each passed 1277/1277 tests with no warnings, errors, not-run tests, or sanitizer reports;
  `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only` reported 0 findings.

## Task 12 — Casts, end to end: revision 3 (plan consistency, 2026-12-26)
- **Scope.** The two Medium findings of code review Task 12 Round 3 about `plans/0005.md`. Plan
  text only; no C++ code or test changed. `NullObject` is not decided here.
- **§4.10 and §10 (open decision).** §4.10 keeps “NullObject: not defined; open decision.” §10
  now opens with “One open decision: the `(NullObject)` cast is not defined (§4.10; developer
  decision, 2026-12-26).” and says “No other item in this plan is open, proposed, or deferred.”
- **`ImmutableObject` and `UnsignedInteger` (developer decisions 1 and 3).** The §4.10 sentence
  for `(?T) x` and `(Object) x` is back to its exact original text, and a new sentence gives the
  recorded reasons for `(ImmutableObject) x` and `(UnsignedInteger) x` (abstract classes;
  planned but undefined type with no conversion) and the location (the type word). The §5.0 M9
  row and T5-CAST-9 (§9.7) now name all four rejected forms and their locations.
- **Observations (not changed; outside the lines named by the handoff).**
  - The header's status history still says that the plan is approved at revision 7, and its
    revision 5 history line says that no item is open, proposed, or deferred (§10). That line
    describes revision 5 and is historical, but the header does not mention the open
    `NullObject` decision. Changing the plan status or adding a revision entry is a planning
    workflow decision.
  - §4.3 (cast-start rule) and the §5.2 M9 row still attribute the `ImmutableObject` and
    `UnsignedInteger` rule to “OQ-4”, alongside `?` and `Object`.
  - The `isCastStart` doc comment in `parser.cpp` still gives only `?` and `Object` as
    examples of a rejected cast type (recorded earlier; unchanged).

## Task 13 — Comparison operators, end to end: stubs and tests (2026-12-26)

- **Stubs (declarations only, no definitions).**
  - `token.hpp`: `TokenKind::Less`, `LessEqual`, `Greater`, and `GreaterEqual`, after
    `BangEqual` in the punctuation group (no code depends on the order of `TokenKind`).
  - `ast.hpp`: `BinaryOperator::Less`, `LessEqual`, `Greater`, and `GreaterEqual`, after
    `Power`. The `BinaryExpr` class brief, the `operatorLocation` parameter, and the `evaluate`
    contract (left operand checked before the right, exact mixed comparison, `Boolean` result,
    `OperandType` at the operand) now cover the comparison operators. `ast.cpp` needs no change.
  - `lexer.hpp`: the `tokenize()` contract now states the four tokens (longest first, one byte
    of lookahead, `<` or `>` as the last byte, `< =` as two tokens) and the new
    expression-start positions after `<`, `<=`, `>`, `>=`, `if`, `elseif`, `while`, `then`, and
    `else`.
  - `parser.cpp`: `ParsedExpression parseComparison()` is declared with its contract between
    `parseEquality` and `parseAdditive`. `parseEquality` still calls `parseAdditive`.
  - As in Tasks 4, 5, 7, and 12, the validator and the evaluator have no new stub; the existing
    walks get the new cases. The existing helper `compareIntegerToFloat`
    (`src/runtime/numeric/comparison.hpp`) is reused unchanged.
- **Notes for the implementer.**
  - Exhaustive switches that need the new enumerators: the `TokenKind` switch in
    `parseCastType` (`parser.cpp`), and the `BinaryOperator` switches in `validator.cpp`
    (`checkArithmeticOperand` and the three operator dispatches) and `evaluate.cpp` (five
    switches). The lexer's `negativeLiteralContext` needs the nine new previous-token kinds, and
    the `unexpected character` path must no longer take `<` or `>`.
  - For `f op i`, the order is the reverse of `compareIntegerToFloat(i, f)` (`f < i` is
    `std::is_gt(compareIntegerToFloat(i, f))`).
- **Tests.**
  - `lexer_test.cpp`: T5-LEX-2 (comparison part) and T5-LEX-3 (the nine new negative-literal
    positions with `INT64_MIN` and `-1.5`, the four no-space forms, and `<`, `>`, `<=`, `>=` at
    the end of exact-size storage with and without a final newline).
  - `parser_test.cpp`: T5-PARSE-8 and T5-PARSE-9 (comparison parts, including all 16 operator
    pairs for M14).
  - `validator_test.cpp`: T5-CMP-3 declaration cases, `Object` and dynamic operands, T5-CMP-5,
    and module-level comparisons.
  - `evaluate_test.cpp`: comparisons on hand-built trees (order, `OperandType`, `Boolean`
    result, null environment, depth guard), T5-CMP-1, T5-CMP-2 (each case also swapped and
    mirrored), the T5-CMP-3 runtime case, T5-CMP-4, `while n < 5:`, and module-level
    comparisons.
- **CLI.** Fixtures and registrations: `t5_parse_9_chained_less`, `t5_parse_9_chained_mixed`,
  `t5_cmp_1_values`, `t5_cmp_2_exact`, `t5_cmp_3_string_operand`,
  `t5_cmp_3_nullable_operand`, `t5_cmp_3_object_runtime`, `t5_cmp_5_type_mismatch`, and
  `t5_cond_1_while_less`.
- **Expectations inferred from the plan (the reviewer may confirm).**
  - A bare symbol comparison operand is M15 (`operand of <op> must be Integer or Float`) at the
    symbol, following §4.17 (“As for arithmetic”), the §5.3 row, and the arithmetic precedent
    (`1 + s` is `operand of + must be Integer or Float`). The task scope and T5-CMP-3 also
    mention `symbol not allowed here` for a bare symbol; the tests use M15.
  - `type mismatch` for a comparison is at the expression's first byte, the left operand's
    first byte (§5.3).
  - `(1 < 2) < 3` and `1 < (2 > "a")` report at the inner node's first byte, like the
    arithmetic precedent `("a") * 2`.
  - The T5-MOD-2 comparison case (`const BIG: Boolean = LIMIT > 100`) and the existing
    module-level rule inside a comparison (`round(1.5) > 1`) are tested here; the `.` parts of
    T5-MOD-2 belong to Task 14.
- **Not covered here.** The `.` parts of T5-LEX-2, T5-LEX-3, T5-PARSE-8, and T5-PARSE-9 (Task
  14). No test assumes `NullObject` behavior.
- **Build:** not run (stubs have no definitions).

## Task 13 — Comparison operators, end to end: implementation (2026-12-26)

- **Reused prior artifacts.** Implemented on top of the Task 13 stubs/tests already present in
  the workspace and this notes file.
- **Non-obvious implementation details and constraints.**
  - Implemented lexer support for `<`, `<=`, `>`, and `>=` (maximal munch, one-byte lookahead),
    and extended `negativeLiteralContext` with `<`, `<=`, `>`, `>=`, `if`, `elseif`, `while`,
    `then`, and `else`.
  - Implemented parser `parseComparison()` as level 8, non-associative, with M14
    (`comparison operators cannot be chained`) at the second comparison operator. `parseEquality`
    now consumes `comparison` operands, and the `parseCastType` exhaustive `TokenKind` switch was
    extended for the new comparison token kinds.
  - Extended validator handling with explicit comparison operand checks for M15
    (`operand of <op> must be Integer or Float`), including bare symbols as M15 (per §4.17/§5),
    static result type `Boolean`, runtime-checked `Object`/dynamic operands, and module-level
    comparison validation paths.
  - Extended evaluator handling to: (1) check left operand class before evaluating the right;
    (2) check right operand class at the right operand location; (3) evaluate `<`, `<=`, `>`,
    `>=` across `Integer`/`Integer`, `Float`/`Float`, and mixed operands using the existing
    `compareIntegerToFloat` helper in `src/runtime/numeric/comparison.hpp` (no duplicated mixed
    comparison logic).
  - Kept `NullObject` behavior unchanged, and did not implement any `.` concatenation behavior
    (Task 14 scope).
- **Test adjustment during implementation.**
  - Updated one Task 13 evaluator test case location in `evaluate_test.cpp`
    (`"1.5 >= o"` expected column from 18 to 19) to match the offending operand's first byte.
- **Verification results.**
  - Iteration run:
    `.github/scripts/philios-build-all -R "(lexer_test|parser_test|validator_test|evaluate_test|t5_parse_9|t5_cmp_|t5_cond_1_while_less)"`
    passed in Debug/Release/ASan (9/9 tests each, no warnings/errors/sanitizer reports).
  - Full runs by variant:
    - `.github/scripts/philios-build-all debug`: 1286/1286 passed, no not-run tests, warnings,
      errors, or sanitizer reports.
    - `.github/scripts/philios-build-all release`: 1286/1286 passed, no not-run tests, warnings,
      errors, or sanitizer reports.
    - `.github/scripts/philios-build-all asan`: 1286/1286 passed, no not-run tests, warnings,
      errors, or sanitizer reports.
  - Final full run:
    `.github/scripts/philios-build-all` passed for Debug/Release/ASan with 1286/1286 tests in
    each variant, `"ok": true`, and empty `not_run_tests` for each variant.
  - Clang-tidy check:
    `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only` reported
    `unique_findings: 0`.

## Developer rulings 2026-12-26

Plan-text-only step. No C++ code or test changed, and no build was run.

- **Ruling 1 (Task 13).** A bare symbol operand of `<`, `<=`, `>`, or `>=` is M15,
  `operand of <op> must be Integer or Float`.
  - Changed: §9.7A T5-CMP-3, “… at the offending operand (or `symbol not allowed here`). An”
    now reads “… at the offending operand. An”.
  - Checked and unchanged, because each already agrees: OQ-14 in the §4.1 decision table (bare
    symbol is M15), §4.17 **Static checks**, the M15 row of §5.0, the §5.3 comparison row, and
    the §5.3 bare-symbol row (conditions, ternary branches, and cast operands only; it does not
    list comparison operands). T5-CAST-6 (near the old line 1200) concerns a cast operand, not a
    comparison, and is unchanged.
  - Not changed in this step: the Task 13 scope line in `plans/0005-implementation-tasks.md`
    (“with `symbol not allowed here` for a bare symbol”) still offers the old alternative.
- **Ruling 2 (Task 12).** `(NullObject) x` is a cast that accepts any operand. Its result is
  `null`.
  - Changed: §4.3 grammar, `castType` adds `| 'NullObject'` with the comment
    `// OQ-4; NullObject: §4.10`.
  - Changed: §4.10 **Syntax**, “… and `Function` (OQ-4). `(?T) x` …” now reads “… and
    `Function` (OQ-4), plus `NullObject`, which has its own rule below. `(?T) x` …” (one line
    split in two; the following lines are unchanged).
  - Changed: §4.10, the line “NullObject: not defined; open decision.” is replaced by a new
    bullet, **`NullObject` cast (developer decision, 2026-12-26)**, with *Syntax*, *Operand*,
    *Static type*, and *Runtime* sub-items. Interpretation recorded there: “any operand” means
    any expression of any static type; the existing cast-operand checks still apply, and a bare
    symbol operand is still `symbol not allowed here`. The static type is `null`, and the target
    checks are the existing `null` rules only (plan 0003 §4.3 acceptance; plan 0003 §4.10 rules
    3 and 4; `type mismatch` in an initializer or assignment, §5.3). At runtime the operand is
    evaluated once and the result is the context's single `null` (plan 0001 D18); `CastType` is
    never raised.
  - Changed: §9.0 (Tests by Part), the Part C row, “T5-CAST-1 to T5-CAST-9” now reads
    “T5-CAST-1 to T5-CAST-11”.
  - Added tests: T5-CAST-10 (accepted operand: `(NullObject) 1` and `(NullObject) "a"` give
    `null`; the operand is evaluated once; a bare symbol operand is `symbol not allowed here`) and
    T5-CAST-11 (`null` result: `let n: ?Integer = (NullObject) 1` passes validation;
    `let i: Integer = (NullObject) 1` is `type mismatch` at the `(`).
  - Checked and unchanged: the §4.3 cast-start rule (a `(` followed by a type-word token starts
    a cast, which covers `NullObject`), the M9 row and the §5.2 M9 row (they list `?`, `Object`,
    `ImmutableObject`, and `UnsignedInteger` only), and T5-CAST-9. `(ImmutableObject)` and
    `(UnsignedInteger)` stay `invalid cast type`.
- **§10.** “One open decision: the `(NullObject)` cast is not defined (§4.10; developer
  decision, 2026-12-26).” is replaced by two lines, “Decision (developer, 2026-12-26): the
  `(NullObject)` cast accepts any operand, and its result is `null` (§4.10; T5-CAST-10,
  T5-CAST-11).” and “Decision (developer, 2026-12-26): a bare symbol operand of `<`, `<=`, `>`,
  or `>=` is M15, `operand of <op> must be Integer or Float` (OQ-14, §4.17, §5; T5-CMP-3).”
  “No other item in” now reads “No item in” again, because no open decision remains.
- **Follow-up work (not done here).** The parser currently reports `invalid cast type` at
  `NullObject`; Task 12's code and tests must implement T5-CAST-10 and T5-CAST-11. The plan
  header's status and status-history lines were not updated for these rulings, and the §4.10
  **Static type** bullet (“A cast's static type is `T`”) is left as written; the `NullObject`
  rule states its own static type, `null`.
- **Observation (out of scope, unchanged).** T5-CAT-2 (§9.7A) still says “the declaration
  error of M16 (or `symbol not allowed here`)” for a bare symbol `.` operand. This is the same
  kind of alternative that ruling 1 removed for comparisons, but ruling 1 covers only `<`, `<=`,
  `>`, and `>=`, so T5-CAT-2 is left for Task 14 or a developer ruling.

## Task 12 — Revision: `(NullObject)` cast (developer ruling 2, 2026-12-26)

Implements §4.3 `castType` (`'NullObject'`), the §4.10 **`NullObject` cast** bullet, T5-CAST-10,
and T5-CAST-11. No other behavior changed.

- **Representation (implementation decision).** A `(NullObject)` cast is a `CastExpr` whose
  target is `TypeName::Null`. No new `TypeName` enumerator or node kind was added. This gives the
  result the static type `null` through the existing validator code
  (`staticTypeFromDeclared(DeclaredType{cast.targetType(), false})`), which is the same static
  type that the `null` literal has, so every target check uses the existing `null` rules only.
- **Parser (`src/frontend/parser/parser.cpp`, `parseCastType`).** `TokenKind::TypeNullObject`
  now returns `TypeName::Null` instead of `invalid cast type`. `TypeImmutableObject`,
  `TypeUnsignedInteger`, `TypeObject`, and `?` still give `invalid cast type` at that token. The
  cast-start predicate, the iterative prefix loop, the one-level-per-cast nesting rule, and the
  height rule are unchanged, and they apply to `(NullObject)` as to every cast. The declared-type
  rule (`isNonDeclarableTypeWord`, which still includes `NullObject` and `UnsignedInteger`) is
  unchanged.
- **AST (`src/frontend/ast/ast.{hpp,cpp}`).** The `CastExpr` constructor now accepts
  `TypeName::Null`; `TypeName::Object` is still an `InternalError`. The `@pre` and `evaluate`
  documentation name the `NullObject` cast.
- **Validator.** No code change. The operand is still checked by the existing `CastExpr` cases
  (in a function and in a module-level initializer), so undefined names, `main`, and a bare
  symbol operand (`symbol not allowed here`) are reported as before.
- **Evaluator (`src/runtime/evaluator/evaluate.cpp`, `CastExpr::evaluate`).** The
  `TypeName::Null` case returns `context.nullObject()`. The existing code before the `switch`
  still takes the evaluation-depth guard at the `(` and evaluates the operand exactly once, so
  the operand's own errors propagate. `CastType` is never raised for this target.
  `castTypeName` still treats `TypeName::Null` as an internal error, which is unreachable
  because `throwCastTypeError` is never called for this target. No recursion was added.
- **Tests.**
  - `ast_test.cpp`: the section “Object and Null are not cast types and are an internal error”
    now checks `Object` only; a new section checks that `TypeName::Null` is accepted and kept.
    This was the only existing test that expected `NullObject`-cast rejection (as the AST
    precondition). No existing parser test or CLI fixture asserted `invalid cast type` for
    `NullObject`, so no other expectation changed.
  - `parser_test.cpp`: new `T5-CAST-10 parse` test case (spacing and comments, operand shapes,
    precedence with `+`, the existing M10, missing-operand, exponent, and statement errors,
    `ImmutableObject` and `UnsignedInteger` still M9, and 255 nested `(NullObject)` casts accepted
    while 256 fail at the nesting limit).
  - `validator_test.cpp`: new `T5-CAST-10 validate` (operands of every static type, the
    operand checks, a bare symbol operand) and `T5-CAST-11 validate` (`?Integer` and `?Object`
    targets valid; `Integer` and `Object` targets are `type mismatch` at the `(`; `+` operand
    and `if` condition give the same diagnostic as the `null` literal).
  - `evaluate_test.cpp`: new `T5-CAST-10 evaluate` (`== null` results, the identity of the
    context's `null`, a side-effecting operand evaluated once, an operand error propagated, and
    the depth guard at the `(`) and `T5-CAST-11 evaluate` (`n` holds the context's `null`).
  - CLI (`tests/cli/cli_cases.cmake`, registered after the T5-CAST-9 entries, following the
    `t5_cast_*` naming of §9.7): `t5_cast_10_null_result` (writes `TTgT`),
    `t5_cast_10_bare_symbol` (line 3, column 36), `t5_cast_11_nullable` (`typeof(n)` writes
    `null`), and `t5_cast_11_type_mismatch` (line 2, column 22).
  - The four CLI fixture files were written with `printf` in Bash; the AGENTS guidance prefers
    the built-in create tool for this.
- **Verification.** `.github/scripts/philios-build-all` (full run, no `-R`): Debug, Release,
  and ASan each 1290/1290 passed, no `not_run_tests`, 0 warnings, 0 errors, 0 sanitizer
  reports. `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`:
  `unique_findings: 0`. `git diff --check`: passed.
- **Observation (unchanged).** The §4.10 **Static type** bullet still says “A cast's static
  type is `T`”; the `NullObject` bullet states its own static type, `null`, and the
  implementation follows the `NullObject` bullet.

## Task 12 — Revision: code review round 5 (2026-12-26)

- **`CastExpr` overview comment (`src/frontend/ast/ast.hpp`).** The class overview now lists
  `NullObject` as a cast type and states the §4.10 `NullObject` rule: any checked operand,
  static type `null`, result the context's single `null`, and never `CastType`. Only the
  overview comment changed; the constructor and `evaluate` documentation already matched.
- **Line reflow.** `src/runtime/evaluator/evaluate.cpp` (the `Integer` to `Float` cast return),
  `tests/unit/frontend/parser/parser_test.cpp` (the `(NullObject) -x` check), and
  `tests/unit/analysis/semantic_analyzer/validator_test.cpp` (the `if (NullObject) b:` check)
  were reflowed to at most 100 columns. Line breaks only; no tokens changed.
- **Observation (unchanged).** Other lines over 100 columns exist in files that this task
  touches but were not named by the round 5 finding, so they were left as they are:
  `evaluate.cpp` lines 84, 540, 887, 907, and 920; `parser_test.cpp` lines 5301 and 5865;
  `validator_test.cpp` lines 147 and 3426 (line numbers before this revision).

## Task 12 — Revision: code review round 7 (2026-12-26)

- **Line reflow.** `tests/unit/runtime/evaluator/evaluate_test.cpp:6341` (the
  `environment->define("i", ...)` call in the same-type `CastExpr` identity test) is split after
  `BindingKind::Variable,`. Line breaks only; no tokens changed.
- **Audit of Task-12-added lines.** A read-only `git diff -U0` of every file in Task 12's scope
  listed each added line over 100 columns. Line 6341 was the only Task 12 C++ line. The other
  added C++ lines over 100 columns belong to other tasks' tests or code and were left unchanged:
  `evaluate.cpp` 887, 907, 920 (`if`/`while` evaluation); `ast_test.cpp` 1567 (T5-NEST-8
  Part A); `parser_test.cpp` 5301 (T5-PARSE-2); `validator_test.cpp` 3426 (T5-COND-2);
  `evaluate_test.cpp` 5756 (T5-IF-4), 6037 (T5-NEST-11), and 6173 (T5-COND-4).
- **Observation (unchanged, not C++).** Two Task 12 non-C++ lines exceed 100 columns and were
  left unchanged, because reflowing them would change the test data: `tests/cli/cli_cases.cmake`
  line 3302 (the single `STDOUT_HEX` argument of `t5_cast_2_float_text`) and
  `tests/cli/cases/t5_nest_10_mixed_eval.phil` line 3 (the long mixed prefix run that T5-NEST-10
  requires on one line). The 100-column limit is in the C++ style guide.

## Task 14 — Concatenation `.`, end to end: stubs and tests (2026-12-26)

- **Stubs (declarations and contracts only, no definitions).**
  - `token.hpp`: `TokenKind::Dot`, after `GreaterEqual`. The name is an implementation detail
    (§4.16 leaves it open).
  - `ast.hpp`: `BinaryOperator::Concatenate`, after `GreaterEqual`. The `BinaryExpr` class
    brief, the `operatorLocation` parameter, and the `evaluate` contract now cover `.`: the left
    operand is evaluated and checked before the right, both must be `String`, `OperandType` is
    at the operand, the combined length is checked before allocation (an oversize result is
    `std::bad_alloc`), and the result is a new `String`. `ast.cpp` needs no change.
  - `lexer.hpp`: the `tokenize()` contract now states the Dot rule (the Float rules are checked
    first, so `1.5.2` is Float, Dot, Integer and `1.-2` is the fraction-digit error; every
    other `.` is Dot, also as the last byte). It adds `.` to the expression-start positions and
    replaces the old "`.` outside a Float literal is `unexpected character`" sentence.
  - `parser.cpp`: the `parseAdditive` contract comment now has `'.'` → `Concatenate` at the
    level of `+` and `-`. The body is unchanged.
  - As in Tasks 12 and 13, the validator and the evaluator have no new stub; the existing walks
    get the new case. Task 11's `concatenatedLength` (`src/runtime/numeric/comparison.hpp`) is
    the length check to reuse, unchanged.
- **Notes for the implementer.**
  - These exhaustive switches need the new enumerators: the `TokenKind` switch in
    `parseCastType` (`parser.cpp`), and the `BinaryOperator` switches in `validator.cpp` and
    `evaluate.cpp`.
  - `negativeLiteralContext` needs `TokenKind::Dot`.
  - The lexer's `unexpected character` path must no longer take `.`.
  - Call `concatenatedLength(left.size(), right.size())` before reserving or allocating the
    result.
  - `parseAdditive` must accept `TokenKind::Dot` alongside `Plus` and `Minus`, with the same
    nesting and height checks.
- **Tests.**
  - `lexer_test.cpp`:
    - T5-LEX-2 `.` part: `"a" . "b"`, `x.y`, `x . 1`, `1.5`, `1.5.2`, and the `1.x`, `1."a"`,
      and `1. 5` errors.
    - T5-LEX-3 `.` part: `INT64_MIN` and `-1.5` after `.`; `"a".-1`, `x.-1.5`, `1 . -2`, `.5`,
      and `1 .5`; `1.-2` gives the same error at the same location as `1.x`; `.` as the last
      byte on exact-size storage, with and without a final newline.
    - AC-2: T4-FLT-LEX-6 now checks the token streams `.`, `5`; `1`, `.`, `5`; and `1.5`, `.`,
      `2`. Its old `kUnexpectedCharacter` constant had no other use, so it was removed.
  - `ast_test.cpp`:
    - A `Concatenate` `BinaryExpr` keeps its operator, operator location, and operands.
    - T5-NEST-8 Part C: a 200,000-node chain cycling `CastExpr`, `Negate`, `ConditionalExpr`,
      `Not`, `Concatenate` (left), and `Less` (left). It is destroyed as a root, through a
      parent, and as a `WhileStmt` condition. Task 12's `makeMixedPrefixChain` is unchanged.
  - `parser_test.cpp`:
    - T5-PARSE-8 `.` part: `"a" . "b" . "c"`, `(String) (i + 1) . "\n"`, `"a" . "b" + 1`,
      `a - b . c`, `s . t < u`, and `a . -1`.
    - T5-PARSE-9 `.` part: `return . "a"`, `return .5`, `return "a" .`, `("a" .)`,
      `"a" . . "b"`, and an ungrouped ternary after `.` (the grouped one parses).
    - T5-NEST-7 parse: 255 `.` operators parse; 256 and 100,000 fail at the 256th `.`.
    - T5-NEST-9 Part C: 255 cycling suites. Each condition for header level k has `256 - k`
      operators: right-nested ternaries, then `s < s . `, then `(String)` casts. With the
      innermost line `pass` the program parses; with `bound: pass` it reports M4 at the `pass`.
  - `validator_test.cpp`:
    - T5-CAT-2: M16 at disjoint and nullable operands (`Integer`, `Float`, `null`, `Boolean`,
      `Function`, `?String`, `?Integer`, `?Object`, and a grouped comparison; a grouped `.` left
      operand is accepted and the error is at the `Integer` on the right), with the left operand
      checked first.
    - The bare-symbol test (see below).
    - `Object`, dynamic, and `String` operands are valid.
    - T5-CAT-3, including `"a" . "b" + 1` as the `+` operand error.
    - T5-MOD-2 declaration cases (GREETING with BIG, constants as operands, `1 . "a"` at the
      `1`, `type mismatch`, `round(1.5) > 1`, a call operand, and used before declaration).
  - `evaluate_test.cpp`:
    - T5-CAT-1 values.
    - The T5-CAT-2 runtime case: an `Object` holding `1`, `1.5`, or `true` gives `OperandType`
      at the operand.
    - The evaluation order through calls.
    - Hand-built `Concatenate` nodes: order, `OperandType`, the new `String` result, the null
      environment, and the depth guard.
    - T5-NEST-7: 255 `.` operators give 256 `a`s.
    - T5-MOD-2: GREETING through `echo`, constants as operands, and an `Object` constant holding
      an `Integer` stopping the load.
- **CLI.**
  - New fixtures and registrations: `t5_cat_1_echo`, `t5_cat_2_integer_operand`,
    `t5_cat_2_nullable_operand`, `t5_cat_2_object_runtime`, `t5_cat_3_type_mismatch`,
    `t5_cat_5_one_mebibyte` (1 MiB by doubling and by appending a 1 KiB chunk 1024 times,
    compared with `==`), `t5_mod_2_greeting` (writes `Hello, world!`; the `!` checks `BIG`),
    `t5_mod_2_round`, `t5_mod_2_integer_operand`, `t5_func_1`, and `t5_func_2`.
  - New generated MODE `concat_chain` in `run_case.cmake`, with the 90-second limit and the
    cleanup. It is registered as `t5_nest_7_concat_255` (exit 0), `t5_nest_7_concat_256`, and
    `t5_nest_7_concat_100000` (syntax error at 2:1555).
  - AC-2: the three `t4_flt_lex_6_*` registrations now expect:
    - `leading_dot`: syntax error, 2:12, `invalid expression`.
    - `space_before_dot` and `second_dot`: declaration error, 2:12,
      `operand of . must be String`.
    The fixtures are unchanged.
- **Developer decision needed: T5-CAT-2, a bare symbol `.` operand.** Is the error M16 `operand
  of . must be String` or `symbol not allowed here`?
  - For M16: §4.18, the §5.0 M16 row, and the §5.3 `.` row ("A `.` operand that can never be a
    `String`, is nullable, or is a bare symbol") all give M16. The §5.3 `symbol not allowed
    here` row lists only conditions, ternary branches, and cast operands.
  - For the alternative: T5-CAT-2 (§9.7A) says "the declaration error of M16 (or `symbol not
    allowed here`)", and the Task 14 scope says "with `symbol not allowed here` for a bare
    symbol".
  - Developer ruling 1 settled the same question for comparisons only (M15). It does not cover
    `.`.
  - Not decided here. The validator test pins the declaration class and location (5:21 and
    5:27) and accepts either message. There is no bare-symbol CLI case. When the developer
    rules, tighten the unit test to one message and add a CLI case.
- **Build:** not run (stubs have no definitions; the exhaustive switches will not compile until
  implementation).

## Developer rulings 2026-12-26 (cont.)

- **Ruling (Task 14).** A bare symbol operand of `.` fails only with M16,
  `operand of . must be String`, at the operand's first byte.
  - Recorded in plan text already (`plans/0005.md`): §4.18, the M16 row of §5.0, the `.` row of
    §5.3, T5-CAT-2 in §9.7A, and §10.
  - Task 14 follow-up from the earlier "decision needed" note is now complete:
    `validator_test.cpp` now requires only M16 for the bare-symbol T5-CAT-2 unit test, and CLI
    now includes `t5_cat_2_bare_symbol`.
- **Check of earlier 2026-12-26 rulings requested in handoff.**
  - Comparison bare symbol (`<`, `<=`, `>`, `>=`): already recorded under
    **Developer rulings 2026-12-26**, Ruling 1 (M15 only).
  - `(NullObject)` cast: already recorded under **Developer rulings 2026-12-26**, Ruling 2.
  - `(ImmutableObject)` and `(UnsignedInteger)` rejection (`invalid cast type`): already recorded
    in the same section as unchanged behavior under Ruling 2 ("stay `invalid cast type`).

## Task 14 — Concatenation `.`, end to end: implementation (2026-12-26)

- **Scope implemented.**
  - Lexer: `.` now tokenizes as `TokenKind::Dot` when not part of a `Float` literal, and `.` is
    now a negative-literal context.
  - Parser: `parseAdditive` now accepts `.` with `+`/`-` at the same precedence and builds
    `BinaryOperator::Concatenate`, left-associative; `parseCastType`'s exhaustive `TokenKind`
    switch now includes `Dot`.
  - Validator: `BinaryOperator::Concatenate` now validates both operands with M16
    (`operand of . must be String`) at the offending operand, including bare symbols (M16 only),
    and reports static type `String`; module-level initializer validation has the same `.` rules.
  - Evaluator: `BinaryExpr::evaluate` now handles `Concatenate` end to end: left operand checked
    before right, runtime class check is `String` on each side (`OperandType` on mismatch), and
    string allocation uses `concatenatedLength(left.size(), right.size())` before reserve/append.
- **Task-14 test updates from the developer ruling.**
  - `tests/unit/analysis/semantic_analyzer/validator_test.cpp`: T5-CAT-2 bare-symbol case is now
    M16-only (removed the `symbol not allowed here` alternative).
  - `tests/cli/cases/t5_cat_2_bare_symbol.phil`: added.
  - `tests/cli/cli_cases.cmake`: added `t5_cat_2_bare_symbol` expecting declaration error M16 at
    line 3, column 10; updated nearby Task 14 comment accordingly.
- **Verification results.**
  - Iteration run:
    `.github/scripts/philios-build-all -R "t5_cat|t5_mod_2|t5_func_1|t5_func_2|t5_nest_7|validator"`
    passed in Debug/Release/ASan, each with `"ok": true`, zero warnings, zero sanitizer reports,
    and empty `not_run_tests`.
  - Final full run:
    `.github/scripts/philios-build-all` passed in Debug/Release/ASan with 1305/1305 tests per
    variant, `"ok": true`, zero warnings, zero sanitizer reports, and empty `not_run_tests`.
  - Clang-tidy findings:
    `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only` reported
    `unique_findings: 0`.
  - Diff hygiene:
    `git --no-pager diff --check` reported no issues.

## Task 15 — Checkpoint C: stubs and tests (2026-12-26)

- **No stubs or preliminary tests.** The task record lists the stub and unit-test work as "none"
  and the scope as "No source or test change". No source or test file was created or edited.
- **Preflight.** Dependencies 9, 10, 11, 12, 13, and 14 have Stub and tests `Done`, Implementation
  `Done`, and Review `GO` with no open finding.
- **Left for the implementation step.** Run `.github/scripts/philios-build-all` without `-R` for
  the Debug and ASan/UBSan builds with the full suite. Confirm the Part C tests of §9.0 and the
  §5 Part C row coverage, and confirm that the AC-2 updates appear only in tasks 1 and 14. Record
  the result under a "CP-C" heading in this file. This step did not run a build.

## CP-C (Task 15 — Checkpoint C) (2026-12-26)

- **Full checkpoint build run.**
  - Command: `.github/scripts/philios-build-all` (no `-R`).
  - Result: `"ok": true` (exit 0).
  - Debug: configure/build/tests `pass`; 1305/1305 passed; `failed_tests=[]`; `not_run_tests=[]`;
    `warning_count=0`; `sanitizer_count=0`.
  - Release: configure/build/tests `pass`; 1305/1305 passed; `failed_tests=[]`;
    `not_run_tests=[]`; `warning_count=0`; `sanitizer_count=0`.
  - ASan/UBSan: configure/build/tests `pass`; 1305/1305 passed; `failed_tests=[]`;
    `not_run_tests=[]`; `warning_count=0`; `sanitizer_count=0`.
- **§9.0 Part C test existence check (tests sources / CLI registrations).**
  - `rg`/`bash` checks found every listed Part C ID in `tests/`: `T5-LEX-2`, `T5-LEX-3`,
    `T5-PARSE-6..9`, `T5-NEST-3`, `T5-NEST-6`, `T5-NEST-7`, `T5-NEST-8`, `T5-NEST-9`,
    `T5-NEST-10`, `T5-CAST-1..11`, `T5-CMP-1..6`, `T5-CAT-1..5`, `T5-MOD-1`, `T5-MOD-2`,
    `T5-FUNC-1`, `T5-FUNC-2`, `T5-COND-1`, and `T4-FLT-LEX-6`.
  - Part-specific checks also found `T5-NEST-8 Part C`, `T5-NEST-9 Part C`, the `while n < 5`
    `T5-COND-1` case, and the `LABEL` constant of `T5-MOD-1`.
- **§5 Part C row coverage check.**
  - Part C message rows are covered by tests in `tests/` and `tests/cli/cli_cases.cmake`:
    `M9`, `M10` (cast syntax), `M13` (cast runtime), `M14` (comparison chaining), `M15`
    (comparison operand type), and `M16` (concatenation operand type), plus runtime
    `OperandType` checks for dynamic/object comparison and concatenation operands.
- **AC-2 task-allocation check.**
  - `plans/0005-implementation-tasks.md` `AC-2 update allocation` and traceability row confirm
    AC-2 updates are allocated only to Task 1 (reserved-word table) and Task 14
    (`.5`, `1 .5`, `1.5.2` updates).
- **Gaps/blockers found:** None.

## Task 16 — Documentation: stubs and tests (2026-12-27)

- **No stubs or preliminary tests.** The task record lists the stub and unit-test work as "none".
  It is a documentation-only task (plan §8 TF1). No source, test, or doc file was created or
  edited in this step.
- **Preflight.** Task 15 (the only dependency) has Stub and tests `Done`, Implementation `Done`,
  and Review `GO` with no open finding. No earlier Task 16 work exists: `git status` shows no
  change under `docs/`.
- **Doc change inventory for the implementation step** (from plan §4, §5, §8 TF1, §9.10, AC-5,
  AC-6; checked against the current pages and code):
  - New page `docs/language-users/reference/control-flow.md` (file name chosen here; the plan
    fixes only "a new control-flow reference page"): `if`/`elseif`/`else` (§4.6), `while`
    (§4.7, including no iteration limit and Ctrl-C), `bound` (§4.8), suites and block scopes
    (§4.4, including OQ-6 and the OQ-18 check order), conditions (§4.5), nullable constants
    under branches and loops (§4.11).
  - `docs/language-users/index.md`: add one link to the new page in the "Language Reference"
    list. Proposed placement: a new last item after `Operators`, the way earlier pages were
    added. No placeholder entry is moved or removed.
  - `operators.md`: the opening list of operators; new sections for the ternary (with the D5
    note verbatim, "Branching ternaries are strongly discouraged!!!!!!"), casts, comparison
    operators (exact mixed comparison; `1 <= 1.0` vs `1 == 1.0`), and `.`; the precedence table
    (add the cast to level 5, `.` to level 7, new rows 8 and 12); the grouping section (a `(`
    followed by a type word or `?` starts a cast); short-circuit note for the ternary in the
    evaluation-order section; casts in the `**` exponent position.
  - `functions.md`: rows for `if`, `while`, and `bound` in the statements table; return rules in
    suites (§4.12); `echo((String) n)` as the way to print a number, and the `echo` literal rule
    for ternaries and casts (§4.9, §4.10).
  - `types.md`: casts and conversions (D11, D12, OQ-3, the `(NullObject)` cast and the
    `invalid cast type` words per the 2026-12-26 rulings, `CastType`); the sentence
    "Philios does not convert values." is now incomplete and needs the cast exception; the
    `NullObject` paragraph gains its cast-type use.
  - `source-files.md`: reserved words 42 → 45 (`then`, `while`, `bound` fill the last table row
    exactly) and the "have language meaning" list; the new tokens `<`, `<=`, `>`, `>=`, `.` and
    maximal munch for `<=`/`>=`; the `.` rule (the line "any other `.` is a lexical error" is now
    false and is replaced); the negative-literal positions (matches `negativeLiteralContext` in
    `src/frontend/lexer/lexer.cpp`).
  - `errors-and-limits.md`: a new "Plan 0005 conditions by class" section with §5.1–§5.4
    (M1–M16, the M15 and M16 bare-symbol rulings); the nesting row of the Limits table.
- **Unchanged by plan:** `docs/index.md` (it links only to `language-users/index.md`, not to
  individual pages); `AGENTS.md`; `docs/language_rules.md`; getting-started pages (no
  statement in them is made false by this plan).
- **Developer decisions needed (not done here):**
  1. `docs/sitemap.xml` lists every reference page, but AC-6 does not allow it to change, so the
     new page will be missing from the sitemap.
  2. `variables-and-constants.md` is not named by the plan, but its "Scope and name resolution"
     section says "Philios has module scope and function scope.", which block scopes make
     incomplete, and its `const` rules do not describe *possibly assigned* constants in loops.
  3. The plan 0004 lexical row in `errors-and-limits.md` ("`.` not inside a `Float` literal …
     `unexpected character`") is now false. Following the plan 0004 precedent ("as before plan
     0004"), the proposed handling keeps the row and states the new behavior in the Plan 0005
     section. Editing or removing the old row is a cleanup the plan does not name.
- **Build:** not run (no code change).

## Task 16 — Documentation: implementation (2026-12-27)

- **Scope applied.** Updated only Task 16 documentation files and Task 16 records:
  - Added `docs/language-users/reference/control-flow.md`.
  - Updated `docs/language-users/index.md`.
  - Updated `docs/language-users/reference/operators.md`, `functions.md`, `types.md`,
    `source-files.md`, `errors-and-limits.md`, and `variables-and-constants.md`.
  - Added the new reference page to `docs/sitemap.xml` per the 2026-12-27 developer decision
    that amends the allowlist for this task only.
- **Non-obvious content choices and constraints.**
  - Kept the D5 note text exact in `operators.md`:
    `Branching ternaries are strongly discouraged!!!!!!`.
  - Documented cast behavior to match implemented behavior and the 2026-12-26 rulings:
    `(NullObject)` accepts any operand and yields `null`; `(ImmutableObject)` and
    `(UnsignedInteger)` are `invalid cast type`; runtime cast failures use
    `value cannot be cast to <T>`.
  - Updated `variables-and-constants.md` to reflect suite/block scoping and loop/branch
    constant-write behavior, as authorized by the 2026-12-27 developer decision.
  - Replaced the stale `.` lexical row in `errors-and-limits.md` with current behavior (the
    tokenization now treats `.` outside `Float` literals as concatenation), per the
    2026-12-27 developer decision.
  - Removed `0004`/`0005` references from the edited language-user docs to satisfy the task
    constraint that docs not cite those plan numbers.
- **Verification and checks.**
  - `.github/scripts/philios-doc` executed successfully (existing script is present and empty;
    no additional docs check target is defined in `CMakeLists.txt`).
  - Iteration run: `.github/scripts/philios-build-all -R t_parse_5_long_line` passed in all
    variants (`debug`, `release`, `asan`), with no failures, no skipped tests, no warnings, and
    no sanitizer reports.
  - Final full run: `.github/scripts/philios-build-all` passed in all variants with full `ctest`
    runs and no skipped tests:
    - `debug`: `1305/1305`, `not_run_tests` empty, warnings/errors/sanitizers: none.
    - `release`: `1305/1305`, `not_run_tests` empty, warnings/errors/sanitizers: none.
    - `asan`: `1305/1305`, `not_run_tests` empty, warnings/errors/sanitizers: none.
  - `t_parse_5_long_line` did not time out.

## Task 16 — Revision (round 1 findings) (2026-12-27)

- Applied all three round 1 findings to the documentation. The change list is in
  `plans/0005-code_review.md`, under "Task 16 — Revision (round 1 findings)". No finding
  conflicted with the plan, and no finding was deferred.
- **Decision.** In `types.md`, the "no implicit conversion" statement names the existing
  mixed `Integer`/`Float` arithmetic rule as its one exception, because `operators.md` already
  documents that conversion. Saying there are no implicit conversions at all would be false.
- **Observation only (not changed).** In `errors-and-limits.md`, the earlier sections are
  still titled "Plan 0002 conditions by class" and "Plan 0003 conditions by class", and the
  plan 0003 lexical row cites "plan 0002 lexical message". Task 16 didn't add these, and no
  finding names them.

## Task 17 — Final verification: stubs and tests (2026-12-27)

- Task 17 (TF2) is a commands-only verification task. Its scope names no source or test
  file, and its "Stub and unit-test work" field is "none". Under the task record's
  "Checkpoint and non-code tasks" rule, `Stub and tests` is set to `Done` with nothing to stub.
  No source, test, or documentation file was created or changed.
- The dependency (Task 16) is complete, and its review verdict is GO.
- **Work for the implementation step:**
  - Run `.github/scripts/philios-build-all --clean` for `debug`, `release`, and `asan` with
    the full suite. Each variant must report no failed or `not_run_tests`, no warnings, no
    errors, and no `sanitizer_reports`.
  - If the build reports any `clang-tidy` finding, run
    `.github/scripts/philios-sort-clang-tidy-output`. Report each failure with the number of the
    task that owns it.
  - Use read-only `git status` and `git diff` to confirm that the changed files are within
    AC-6 and that `AGENTS.md` and `docs/language_rules.md` are unchanged. Confirm that AC-1
    to AC-7 hold.
  - Record the result in this file.
- **Observation for the implementation step (not acted on).** `git status` currently shows
  that `.github/agents/implementation-loop.agent.md` and `plans/0006.md` are modified. Both are
  outside the plan 0005 file scope. The AC-6 check should confirm whether these files came from
  a developer edit or from plan 0005 work.

## Task 17 — Final verification: implementation (2026-12-27)

- Ran `.github/scripts/philios-build-all --clean` (full suite in `debug`, `release`, `asan`).
- JSON summary:
  - `debug`: `ok: true`; tests passed `1305/1305`; `failed_tests: []`; `not_run_tests: []`;
    `warning_count: 0`; `sanitizer_count: 0`.
  - `release`: `ok: false`; tests passed `1305/1305`; `failed_tests: []`; `not_run_tests: []`;
    `warning_count: 1`; `sanitizer_count: 0`.
  - `asan`: `ok: true`; tests passed `1305/1305`; `failed_tests: []`; `not_run_tests: []`;
    `warning_count: 0`; `sanitizer_count: 0`.
- Release warning (`build-scratch/philios-build-all/release-build.log`) is:
  - `/usr/include/c++/13/bits/stl_construct.h:119:7: warning: ... [-Wstringop-overflow=]`
  - Inlined call chain points to
    `tests/unit/runtime/numeric/rounding_test.cpp:320` in `allPrecisionCases()`.
- Task ownership of this warning:
  - `rounding_test.cpp` was introduced by plan 0004 (task record entry for rounding core), so
    the warning belongs to plan 0004 task scope, not plan 0005 task scope.
- `clang-tidy`:
  - No `clang-tidy` findings were reported by this run, so
    `.github/scripts/philios-sort-clang-tidy-output` was not run.
- AC checks from this run:
  - AC-4 fails because `release` has a compiler warning (non-zero `warning_count`).
  - AC-6 fails in the current workspace state because read-only `git status` shows modified
    files outside the AC-6 allowlist, including `.github/agents/implementation-loop.agent.md`
    and `plans/0006.md` (pre-existing, out-of-scope), and also `plans/0005.md`.
  - `git diff --name-only -- AGENTS.md docs/language_rules.md` is empty, so those two files are
    unchanged.
  - AC-1, AC-2, AC-3, AC-5, and AC-7 are not re-proven complete while AC-4/AC-6 fail.
- Task 17 status after this run: `Implementation` remains **In progress** pending resolution of
  the out-of-scope release warning and AC-6 out-of-scope workspace edits.

## Task 17 — Release warning diagnosis follow-up (2026-12-27)

- Re-ran the failing variant directly:
  - `.github/scripts/philios-build-all --clean release`
  - Result: build/tests complete, but `release` reports one compiler warning:
    `-Wstringop-overflow` from `/usr/include/c++/13/bits/stl_construct.h:119:7`.
- Full inlined chain in `build-scratch/philios-build-all/release-build.log` shows the warning is
  emitted through `std::vector::insert` and points to:
  - `tests/unit/runtime/numeric/rounding_test.cpp:320` inside
    `allPrecisionCases()::<lambda(const auto&)>`, where `cases.insert(...)` appends fixed case
    tables.
- Plan-0005 ownership check:
  - The warning site is in `tests/unit/runtime/numeric/rounding_test.cpp`, introduced in plan
    0004 task 5 ("Rounding core"), not in plan 0005 task scope.
  - It is not in plan 0005 changed runtime files (`src/runtime/numeric/conversion.cpp`,
    `src/runtime/numeric/comparison.cpp`, `src/runtime/evaluator/evaluate.cpp`) and not in a
    plan 0005-added test file.
- Diagnosis result: **pre-existing warning outside plan 0005 scope** (plan 0004 numeric test
  code path). No fix made in this task.

## Task 17 — Release warning exception fix and re-verification (2026-12-27)

- Per developer decision (2026-12-27), applied a minimal exception fix in plan 0004 test code to
  clear the Release `-Wstringop-overflow` warning reported during TF2:
  - File: `tests/unit/runtime/numeric/rounding_test.cpp`
  - Exact warning site changed: line 320 (`cases.insert(cases.end(), table.begin(), table.end())`)
    in `allPrecisionCases()` lambda, replaced with an equivalent element-wise `push_back` loop.
  - Reason: GCC 13 Release warned through the inlined `std::vector::insert` path; the loop keeps
    identical elements in identical order without changing test meaning or expected values.
- Re-ran full clean verification:
  - Command: `.github/scripts/philios-build-all --clean`
  - `debug`: `ok: true`; `1305/1305` passed; `warning_count: 0`; `failed_tests: []`;
    `not_run_tests: []`; `sanitizer_count: 0`.
  - `release`: `ok: true`; `1305/1305` passed; `warning_count: 0`; `failed_tests: []`;
    `not_run_tests: []`; `sanitizer_count: 0`.
  - `asan`: `ok: true`; `1305/1305` passed; `warning_count: 0`; `failed_tests: []`;
    `not_run_tests: []`; `sanitizer_count: 0`.
- `t_parse_5_long_line` did not time out in this run.

## Final review revision — 100-column findings F-1 to F-7 (2026-12-27)

- Source: `plans/0005-final-code-review.md`, findings F-1 to F-7. Only line breaks changed. No
  token, identifier, test name, or behavior changed.
- Applied fixes (each over-limit line is now two lines of at most 100 columns):
  - F-1, Task 4: `src/runtime/evaluator/evaluate.cpp:906-907` (`IfStmt::evaluate` condition
    evaluation, broken after `=`), `:927-928` and `:941-942` (completion-kind checks, broken
    after `&&`, matching the existing wrapped `&&` conditions in the file).
  - F-2, Task 10: `src/runtime/numeric/conversion.cpp:33-34` (`std::to_chars` arguments broken
    after `buffer.size(),` and aligned with the open parenthesis).
  - F-3, Task 5: `tests/unit/cli/interrupt_test.cpp:162-163` (`::write` call moved to a
    continuation line after `=`).
  - F-4, Task 7: `tests/unit/analysis/semantic_analyzer/validator_test.cpp:3431-3432`
    (`TEST_CASE(` break; the name is unchanged).
  - F-5, Task 4: `tests/unit/runtime/evaluator/evaluate_test.cpp:6179-6180` (`TEST_CASE(` break;
    the name is unchanged).
  - F-6, Task 4: `tests/unit/frontend/ast/ast_test.cpp:1572-1573` (`TEST_CASE(` break; the name
    is unchanged). Task 4 owns this test (the `IfStmt` part of T5-NEST-8 Part A in the Task 4
    record).
- F-7, not changed: read-only `git blame` shows that every listed line is committed content that
  predates plan 0005: `src/frontend/lexer/lexer.cpp:539` and `:544`,
  `tests/unit/analysis/semantic_analyzer/validator_test.cpp:152`,
  `tests/unit/frontend/ast/ast_test.cpp:340`,
  `tests/unit/runtime/evaluator/evaluate_test.cpp:247-249` and `:255-257`, and
  `src/frontend/ast/ast.cpp:76` and `:102`. No plan 0005 task owns them, and the plan does not
  authorize changing lines that no plan 0005 task changed (plan §8 file lists; reviser rule
  to change only the lines a plan task or a valid finding requires). They are out of scope.
- Observation, not changed: a scan of the lines that plan 0005 added found other over-limit
  lines that the final review did not list: `tests/unit/frontend/parser/parser_test.cpp:5309`
  (101), `tests/unit/runtime/evaluator/evaluate_test.cpp:5762` (102) and `:6043` (101), and
  `tests/cli/cli_cases.cmake:3305` (122, a CMake file). The handoff directed that no other line
  change, so these are left for a developer decision.
- Verification:
  - `.github/scripts/philios-build-all`: `ok: true`. `debug`, `release`, and `asan` each passed
    1305/1305, with no failed or not-run tests, no errors, no warnings, and no sanitizer reports.
  - `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.
  - `git diff --check` on the changed tracked files: passed. The changed untracked files
    (`conversion.cpp`, `interrupt_test.cpp`) have no trailing whitespace.

## Task 5 — Revision of round 4 100-column findings (2026-12-27)

- Plan ID `0005`, plan path `plans/0005.md`. Source: Task 5 Round 4 in
  `plans/0005-code_review.md`.
- Only line breaks changed. No token, name, test ID, or behavior changed:
  - `tests/unit/frontend/parser/parser_test.cpp:5309-5310`: the `bare` initialization is broken
    after `=`, matching the adjacent `grouped` initialization.
  - `tests/unit/runtime/evaluator/evaluate_test.cpp:5762-5763`: the `IfClause` initializer is
    broken after its first member, and `std::move(block)});` is aligned with that member.
  - `tests/unit/runtime/evaluator/evaluate_test.cpp:6043-6044`: the `LetDecl` arguments are
    broken after `DeclaredType{TypeName::Integer, false},`.
- Implementation decision: each break touches only the over-limit line, so no adjacent line
  changed. The project has no `.clang-format` file, so each break follows the nearest
  existing pattern in the same file.
- Still open, not changed: `tests/cli/cli_cases.cmake:3305` (122 columns, a CMake file) from the
  earlier observation. No Task 5 finding names it, and the handoff limits this revision to the
  three listed lines.
- Verification:
  - `.github/scripts/philios-build-all`: `ok: true`. `debug`, `release`, and `asan` each passed
    1305/1305, with no failed or not-run tests, no errors, no warnings, and no sanitizer reports.
  - `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.
  - `git diff --check` on the two changed test files: passed. Every touched line is within 100
    columns (longest: 84).

## Task 12 — Revision of the final review 100-column finding (2026-12-27)

- Plan ID `0005`, plan path `plans/0005.md`. Source: the finding at
  `tests/cli/cli_cases.cmake:3305` in `plans/0005-final-code-review.md`. This resolves the open
  item that the two previous entries list as "still open".
- Change: `tests/cli/cli_cases.cmake:3305-3306`, the `STDOUT_HEX` argument of
  `t5_cast_2_float_text` (T5-CAST-2). It is now a quoted argument split by a CMake line
  continuation (`\` at the end of the line):
  `STDOUT_HEX "302e30202d312e3520302e333030303030303030303030303030303420\` followed by
  `313030303030303030303030303030303030303030302e30")`.
- Implementation decision: the recommended fix, moving the hex string to its own line, still
  leaves the line over 100 columns, because the string alone is 107 characters. CMake has no
  other way to split one argument value across lines without changing it. Splitting the value
  into two arguments would make a list. The continuation line starts in column 1, because any
  indentation inside the quotes would become part of the value. The break is after the space
  byte `20`, so each line holds whole bytes.
- Value check: the generated `CTestTestfile.cmake` in all three build directories registers
  the original 107-character `EXPECT_STDOUT_HEX` string. The test passes in every variant.
- Verification:
  - `.github/scripts/philios-build-all`: `ok: true`. `debug`, `release`, and `asan` each passed
    1305/1305, with no failed or not-run tests, no errors, no warnings, and no sanitizer reports.
  - Touched lines: 75 and 50 columns. `git diff --check tests/cli/cli_cases.cmake`: passed.

## Task 17 - Developer ruling repair of -Wstringop-overflow (2026-12-27)

- Plan ID `0005`, plan path `plans/0005.md`. Source: the developer ruling of 2026-12-27 and
  final review finding F-9 (Medium) in `plans/0005-final-code-review.md`. The ruling says that
  plan 0005 must repair the Release `-Wstringop-overflow` warning at
  `tests/unit/runtime/numeric/rounding_test.cpp:320`. The repair must not suppress the warning.
  The investigation had to find the cause.
- **Reproduction.** I restored the HEAD line
  `cases.insert(cases.end(), table.begin(), table.end());` in the working tree, which made the
  file byte-identical to HEAD. Then I ran `.github/scripts/philios-build-all --clean release`.
  The result was `ok: false`, 1305/1305 tests passed, and `warning_count: 1`:
  `stl_construct.h:119:7: ... '__builtin_memcpy' writing 680 bytes into a region of size 600
  overflows the destination [-Wstringop-overflow=]`. The inlined chain runs through
  `std::vector::insert` -> `_M_range_insert` at `rounding_test.cpp:320`, for the 17-element
  table (`kPrecisionF4Cases`, 680 bytes) after the 15-element table (`kPrecisionF3Cases`,
  600 bytes). The note reports "offset [600, 1200] into destination object of size 1200". The
  vector grows its capacity before each range insert, so no write can overflow. The warning is
  a false positive that GCC derives from the inlined reallocation branch.
- **Cause investigation. No plan 0005 change is the cause:**
  - The translation unit's inputs are byte-identical to HEAD. `git diff --quiet HEAD --
    tests/unit/runtime/numeric/rounding_test.cpp src/runtime/numeric/rounding.hpp` succeeded
    with the line restored. `rounding.hpp` has no project include other than itself. The rest
    of the TU is the C++ standard library and Catch2. Both files last changed in commit
    `37d1e46` (2026-12-09, "Completed plan 0004").
  - The compile flags are the same as at HEAD. The Release command in
    `build-release/compile_commands.json` is
    `c++ -I src -I tests/unit -O3 -DNDEBUG -std=c++20 -Wall -Wextra -Wpedantic -Wconversion
    -Wshadow`. The only plan 0005 `CMakeLists.txt` flag change adds `float-cast-overflow`
    inside `if(PHILIOS_SANITIZE)`. That option is OFF for `release`, and the compile command has
    no sanitizer flag. The other `CMakeLists.txt` change adds a CTest entry, not a flag.
  - Each TU compiles separately (no LTO, no unity build). No other plan 0005 source or header
    change can affect the code that GCC generates for this TU. Bisecting the plan 0005 changed
    files was therefore not needed.
  - The toolchain changed. `/var/log/dpkg.log` shows that `g++-13`, `gcc-13`, `cpp-13`, and
    `libstdc++-13-dev` were upgraded on 2026-12-13, from `13.3.0-6ubuntu2~24.04.1` to
    `13.3.0-6ubuntu2~24.04.2`. That date is after the last change to this file (2026-12-09)
    and before plan 0005 was approved (2026-12-23).
  - Why the earlier plan 0005 Release runs showed no warning: every Release run recorded for
    Tasks 1 to 16 used `philios-build-all` without `--clean`, so it was an incremental build.
    An incremental build doesn't recompile an unchanged file, so it doesn't repeat that file's
    warnings (`AGENTS.md`, "Building and Testing Philios"). `rounding_test.cpp` didn't change,
    so it wasn't recompiled, and its warning didn't appear. The Task 17 run was the first
    plan 0005 `--clean` Release run, so it was the first to compile this TU with the current
    compiler.
  - Conclusion: no plan 0005 source, header, or build-flag change made GCC emit the warning.
    The warning appeared when the plan 0005 final verification first recompiled this file. The
    most likely trigger is the 2026-12-13 GCC 13 package upgrade, but I did not test the old
    compiler package. The ruling says what to do when there is no plan 0005 cause: make the
    smallest code-level fix that removes the warning without suppression.
- **Fix chosen (and the workaround that it replaces).** I compiled the single TU with the exact
  Release command into a scratch object under `build-scratch/` to compare candidates.
  - HEAD `insert` line alone: 1 warning, which matches the full build.
  - HEAD `insert` line plus `cases.reserve(<total>)` before the appends: 0 warnings.
  - I chose the `reserve` fix over the element-wise `push_back` loop. It keeps the committed
    HEAD `insert` line unchanged, and the diff only adds lines. It also states the real
    invariant: the list has a known total size, so no append reallocates. The `push_back`
    loop changed committed plan 0004 code only to avoid the warning, so I removed it, and the
    `insert` line is restored exactly.
- **Changes** (`tests/unit/runtime/numeric/rounding_test.cpp`, additions only):
  - Lines 316-321: added `kPrecisionCaseCount`, the sum of the seven precision table sizes
    (84).
  - Lines 325-328: added a comment that cites plan 0005 Task 17 and F-9, plus
    `cases.reserve(kPrecisionCaseCount);`. Line 330 is the HEAD `insert` line, unchanged.
  - Lines 540-582: added the regression test "allPrecisionCases lists every precision table
    case once, in table order" (`[rounding]`). It checks that the count is 84 and that
    `cases.size()` equals that count. It compares every element against its source table in
    table order, with bit-exact values. It also pins the first case (`{3.6, 0, kAway, 4.0}`)
    and the last case (`{kSmallestSubnormal, 322, kAway, 0.0}`).
  - No pragma, `-Wno-` flag, `NOLINT`, or warning-filter change was used. No other line
    changed.
- **Verification:**
  - `.github/scripts/philios-build-all --clean`: `ok: true`. `debug`, `release`, and `asan`
    each passed 1305/1305, with `failed_tests: []`, `not_run_tests: []`, `error_count: 0`,
    `warning_count: 0`, and `sanitizer_count: 0`. The new Catch2 test case runs inside the
    `philios_tests` CTest entry, so the CTest count didn't change.
    `philios_tests --list-tests "allPrecisionCases*"` lists it.
  - `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.
  - `git diff --check HEAD -- tests/unit/runtime/numeric/rounding_test.cpp`: passed. Every
    added line is within 100 columns.
  - The scratch probe directory `build-scratch/t17-probe/` was deleted.
- **Observation, not changed.** The plan 0005 Release runs for Tasks 1 to 16 were incremental,
  so they didn't prove that unchanged files compiled warning-free. Only a `--clean` run
  proves that.

## Task 17 - Review round 2 revision (2026-12-27)

- Plan ID `0005`, plan path `plans/0005.md`. Source: the Task 17 round 2 finding (Medium) in
  `plans/0005-code_review.md`. The endpoint checks in the test "allPrecisionCases lists every
  precision table case once, in table order" used hard-coded values instead of values from the
  precision tables.
- **Changes** (`tests/unit/runtime/numeric/rounding_test.cpp`, this test case only):
  - Removed `REQUIRE(kPrecisionCaseCount == 84);`. The literal was not independent of the
    tables. `kPrecisionCaseCount` is the sum of the seven table sizes, and the table walk with
    `CHECK(index == cases.size())` already proves that the list holds every table case once.
    `REQUIRE(cases.size() == kPrecisionCaseCount);` is kept.
  - Replaced the eight hard-coded endpoint checks (lines 573-580 before this revision) with
    checks against `kPrecisionF1Cases.front()` and `kPrecisionBoundaryCases.back()` (now lines
    572-584). The checks use the same comparisons as the table walk: `bitsOf` on `value`,
    `precision`, `tieRule`, `expected.has_value()`, and `bitsOf` on
    `expected.value_or(0.0)`.
  - `allPrecisionCases()`, the `reserve` call, the restored `insert` line, and every other
    test are unchanged. The diff against HEAD for this file still only adds lines (55 added,
    0 removed). Every added line is within 100 columns.
- **Verification:**
  - `.github/scripts/philios-build-all --clean`: `ok: true`. `debug`, `release`, and `asan`
    each passed 1305/1305, with `failed_tests: []`, `not_run_tests: []`, `error_count: 0`,
    `warning_count: 0`, and `sanitizer_count: 0`.
  - `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.
  - `git diff --check HEAD -- tests/unit/runtime/numeric/rounding_test.cpp`: passed.

## Task 11 - Revision reconciliation for final review CMake finding (2026-12-27)

- Plan ID `0005`, plan path `plans/0005.md`. Source: `plans/0005-final-code-review.md`,
  Round 3, the two Low findings at `CMakeLists.txt:16` (121 columns, `add_compile_options`)
  and `CMakeLists.txt:17` (118 columns, `add_link_options`). Both lines were the T11A
  `float-cast-overflow` sanitizer change.
- **State found before this reconciliation.** The working tree already had the fix. Lines
  16-19 and 20-23 of `CMakeLists.txt` wrap the `add_compile_options` and `add_link_options`
  argument lists inside the `if(PHILIOS_SANITIZE)` block one flag per line, with the closing
  parenthesis on the last flag line. That is the wrapping that the final review recommended.
  No earlier notes entry or review entry recorded who made this wrap. The file's modification
  time (2026-12-27 13:39:59) is 35 seconds after the final review file's modification time.
  This reconciliation did not make the wrap. It records the wrap as the fix for the final
  review Round 3 findings.
- **Verification (read-only commands only):**
  - `git diff HEAD -- CMakeLists.txt`: the first hunk replaces the two HEAD lines
    `add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all
    -fno-omit-frame-pointer)` and the matching `add_link_options(...)` with the wrapped calls.
    Each call lists exactly `-fsanitize=address,undefined,float-cast-overflow`,
    `-fno-sanitize-recover=all`, and `-fno-omit-frame-pointer`, in that order. So
    `float-cast-overflow` is in both the compile and the link lists (T11A), and the other two
    flags are unchanged from HEAD. The second hunk (lines 76-82) is the reviewed Task 6
    T5-WHILE-3 interrupt-test entry, and it was not touched.
  - `awk` over the added (`+`) lines of `git diff HEAD -U0 -- CMakeLists.txt`: the longest added
    line is 97 columns. No added line is over 100 columns.
  - `awk 'length($0)>100'` over the working tree: lines 71, 99, 144, 184, and 187 are over 100
    columns. The same check over `git show HEAD:CMakeLists.txt` lists HEAD lines 65, 86, 131,
    171, and 174 with the same lengths (103, 115, 108, 102, 103). These map to the working-tree
    lines after the +6-line and +7-line hunks. None of them is a plan 0005 added line, so they
    were not changed.
  - `git diff --check HEAD -- CMakeLists.txt`: passed.
  - `build-asan/compile_commands.json` (regenerated 2026-12-27 17:13, after the wrap): all 58
    compile commands carry `-fsanitize=address,undefined,float-cast-overflow`, so the wrapped
    call configures with the same flags.
- **Changes in this reconciliation:** none to source, test, or build files. Only the Task 11
  `Revision` field (`Pending` to `Done`), this notes section, and the reconciliation entry at
  the end of `plans/0005-code_review.md` were changed.
- **Build:** not run. `CMakeLists.txt` was not changed in this reconciliation.

## Task 16 - Final review revision (2026-12-27)

- **Source:** `plans/0005-final-code-review.md`, Round 4, the two Task 16 findings
  (`errors-and-limits.md:136` and `variables-and-constants.md:30` and `:61`).
- **`errors-and-limits.md:136` heading: restored.** HEAD
  (`git show HEAD:docs/language-users/reference/errors-and-limits.md`) has
  `## Plan 0004 conditions by class`. The working tree had renamed it to
  `## Arithmetic and numeric conditions by class`. Plan §8 TF1 limits this file to "the §5
  conditions and the nesting row", and §5 names no heading change. No recorded developer
  decision in `plans/0005.md` or the task record authorizes the rename. The heading text is
  restored exactly. No other line of this file was changed in this revision. The reworded rows
  (`:147`, `:160`, `:168`) stay, as the Round 4 finding states.
- **`variables-and-constants.md:30` and `:61`: plan-authorized, kept.** Line 61 ("Philios has
  module scope, function scope, and suite block scope.") and the scope rules after it follow
  plan §4.4 (D9: "Every suite creates a new block scope"; visibility; OQ-6 enclosing names; the
  OQ-18 check order). Line 30 follows plan §4.11 (OQ-7: a write when the constant is *possibly
  assigned* passes validation, and the runtime check raises `ConstantReassignment`) and §5.4.
  The file was added to the Task 16 file list in `plans/0005-implementation-tasks.md` with that
  reason. The doc file itself was not changed.
- **Round 4 prose.** In the Round 4 summary sentence in `plans/0005-final-code-review.md`, the
  wrapped line "Critical or High." was reworded to "No / finding in this round is Critical or
  High." so that no line starts with a severity word. The handoff placed this sentence in the
  "Correctness and Logic" paragraph, but that paragraph has no such line. The only line in
  Round 4 that starts with a severity word was the summary line after the findings list, and
  only that sentence was changed.
- **Not touched (developer-owned):** `docs/sitemap.xml`, `.github/**`, `plans/0006.md`,
  `AGENTS.md`, `docs/language_rules.md`.
- **Verification:** `git diff --check` on the two doc files passed. `.github/scripts/philios-doc`
  is not named by the plan as the documentation check, so it was not run.
  `.github/scripts/philios-build-all` passed in `debug`, `release`, and `asan`: 1305 of 1305
  tests each, with no failed or not-run tests, warnings, errors, or sanitizer reports.
- **Observation only (not changed).** The heading is the only plan number left in the edited
  sections of `errors-and-limits.md`. The earlier "Plan 0002" and "Plan 0003" headings are
  unchanged, as the round 1 revision recorded.
- **Observation, not changed.** At HEAD, the original `add_compile_options` line was already
  101 columns before T11A lengthened it. The other five pre-existing lines over 100 columns
  are outside plan 0005 scope.

## Developer decisions - 2026-12-27 (final gate)

The developer confirmed these three decisions. This record makes no source change.

1. **`stringop_fix=accept`.** The `-Wstringop-overflow` warning at
   `tests/unit/runtime/numeric/rounding_test.cpp:320` is repaired by the
   `cases.reserve(kPrecisionCaseCount)` change in `allPrecisionCases()` and by its regression
   test "allPrecisionCases lists every precision table case once, in table order". The
   root-cause evidence, an external GCC 13 point-release change, is unconfirmed and is recorded
   as unconfirmed.
2. **`sitemap=keep`.** The `docs/sitemap.xml` entry for
   `https://philios.org/language-users/reference/control-flow.html` (lines 95-99) stays in the
   plan 0005 change set as a developer decision. It is an exception to AC-6 for Task 16 only.
   This decision supersedes the earlier note at about line 1860 (in "Task 16 - Final review
   revision (2026-12-27)") that said `docs/sitemap.xml` was not touched.
3. **`out_of_scope=confirm`.** These files stay outside the plan 0005 change set. They are not
   reverted and not committed: `.github/agents/AGENTS.md`,
   `.github/agents/implementation-loop.agent.md`, `.github/scripts/philios-doc`,
   `.github/scripts/lib/philios-doc.awk`, `.github/scripts/lib/philios-doc-format.awk`,
   `.github/scripts/lib/require-gawk.sh`, `.github/scripts/tests/test-philios-doc`,
   `plans/0006.md`, and the untracked `.github/scripts/philios-run-python`.

Final review Round 4 items about these decisions are resolved by this record.
