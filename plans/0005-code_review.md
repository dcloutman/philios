# Code Review — Plan 0005

## Task 1 — Round 1 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 1, “Lexer: reserved words `then`, `while`, and `bound`”

### Findings

No Critical, High, Medium, or Low findings.

The implementation satisfies the Task 1 scope and acceptance criteria. The lexer recognizes
`then`, `while`, and `bound` as distinct keyword token kinds while preserving the existing token
kinds for `if`, `elseif`, and `else`; near words remain identifiers. Unit and CLI tests cover the
required keyword, near-word, and name-position cases.

Every changed line and new fixture was audited. The two changed existing counts are authorized:
the lexer keyword table rises from 42 to 45, and the reserved-word unit-test table rises from 23
to 26. No unauthorized deletion, movement, renaming, regrouping, re-indentation, reformatting,
API-contract violation, lifetime issue, const-correctness issue, or unrelated-task dependency was
found. The pre-existing enum brief comment remains unchanged and reads “39”.

### Verification

- `.github/scripts/philios-build-all --clean asan`: passed.
- JSON summary: ASan configured and built without errors or warnings; 1147/1147 tests passed,
  with no failed or not-run tests and no sanitizer reports.
- No clang-tidy findings were reported.
- `git diff --check`: passed.

### Verdict

**GO**

## Task 4 — Round 1 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 4, “`if`/`elseif`/`else` and conditions, end to end”

### Findings

- **Medium:** `src/analysis/semantic_analyzer/validator.cpp:917`:
  `mergeIfStateForConstant` treats a suite as capable of assignment only when its resulting
  state is `DefinitelyAssigned`. A suite whose resulting state is `PossiblyAssigned` can also
  assign the constant, such as a suite containing a nested `if` without an `else`. When that is
  the only assigning suite and the incoming state is `Unassigned`, the function incorrectly
  returns `Unassigned`, contrary to plan §4.11: “If any suite can assign it, it is at least
  possibly assigned.” Revise the merge to distinguish “not unassigned” from “definitely
  assigned”: use the former for the any-suite test and the latter for the every-suite test, and
  add regression coverage for a nested conditional that leaves a branch state
  `PossiblyAssigned`.

The remaining Task 4 implementation satisfies the declared scope. `IfStmt` destruction and
`detachChildren` move every clause condition and block and the optional `else` block onto an
iterative worklist, with no recursion per clause. The parser, validator, and evaluator walk
`elseif` clauses iteratively. The evaluator holds owning environment and condition-value locals
across reentrant evaluation, creates a fresh owned environment for the selected suite, and holds
no reference into a mutable runtime container across evaluation.

Every production exhaustive `NodeKind` switch has explicit `IfStmt` coverage where required.
The T5-NEST-5 parser expectation places the `else` block at the first statement in its suite
(`SourceLocation{2 * (kElseifCount + 2) + 1, 9}`), matching the existing `Block` location
contract and the plan rather than the `else` keyword. All changed files were audited with
read-only `git diff`. The deletions in validator scope tracking are the authorized Task 3
replacement already accepted in Task 3 Round 3; Task 4 adds only its authorized condition,
three-state, and `IfStmt` work. No unauthorized deletion, move, rename, regrouping,
re-indentation, reformatting, or restructuring of earlier-task code was found.

### Verification

- `.github/scripts/philios-build-all --clean asan`: passed.
- JSON summary: ASan configured and built without errors or warnings; 1197/1197 tests passed,
  with no failed or not-run tests and no sanitizer reports.
- No clang-tidy findings were reported.
- `git diff --check`: passed before the review-record update.

### Verdict

**NO-GO**

## Task 2 — Round 1 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 2, “Errors: `RuntimeErrorKind::ConditionType`”

### Findings

No Critical, High, Medium, or Low findings.

The implementation satisfies the Task 2 scope and acceptance criteria.
`RuntimeErrorKind::ConditionType` is distinct from every existing runtime-error kind, is
documented with the required `condition must be Boolean` message, and uses the existing
`RuntimeError` and diagnostic-formatting API without an unnecessary `errors.cpp` change. The
unit tests verify its kind, runtime class, location, message, formatted diagnostic, and
non-throwing copy behavior.

Every tracked changed line in the workspace was audited with read-only `git diff`. Task 2 only
adds authorized lines in `src/common/errors.hpp` and `tests/unit/common/errors_test.cpp`; it
does not delete, move, rename, regroup, re-indent, reformat, or modify any existing line. The
other workspace changes are the authorized Task 1 additions and count updates already reviewed
in Task 1 Round 1. No API-contract violation, RAII or lifetime issue, const-correctness issue,
guideline deviation, scope expansion, or dependency on incomplete unrelated work was found.

### Verification

- `.github/scripts/philios-build-all --clean asan`: passed.
- JSON summary: ASan configured and built without errors or warnings; 1147/1147 tests passed,
  with no failed or not-run tests and no sanitizer reports.
- No clang-tidy findings were reported.
- `git diff --check`: passed.

### Verdict

**GO**

## Task 3 — Round 1 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 3, “`bound` statements and block scopes, end to end”

### Findings

- **High:** `src/analysis/semantic_analyzer/validator.cpp:891`: the new `try` block re-indents
  the pre-existing body of `validateStatements`, although the plan does not authorize that
  re-indentation and validation stops by exception rather than continuing with the same
  `FunctionContext`. The original lines included:

  ```cpp
  for (const auto& statement : block.statements()) {
      if (!statement) {
          throw InternalError("Validator: null statement");
      }
  ```

  Restore the original indentation of the existing statement-validation code by removing the
  unnecessary `try`/`catch` wrapper (or otherwise add scope management without moving or
  re-indenting the existing lines), while retaining the Task 3 block-scope behavior and normal
  scope exit.

- **Medium:** `tests/unit/frontend/parser/parser_test.cpp:4707`: the new Part A test helper uses
  `level <= count`, contrary to the task record's explicit rule that Part A loop counters use
  `!=`, not `<`. Rewrite this loop with a `!=` termination condition.

- **Low:** `src/runtime/evaluator/evaluate.cpp:720`: the reentrancy ownership comment cites plan
  §6.3, which covers numeric edge cases; object lifetime and reentrancy are §6.4. Correct the
  citation to §6.4.

- **Low:** `src/frontend/parser/parser.cpp:261`: the documentation for
  `parseBoundStatement()` is concatenated into the `parseSuite()` documentation block, leaving
  the former without its own adjacent contract. Split the comments so each function has the
  documentation that describes it.

The substantive Task 3 implementation otherwise provides the required iterative `BoundStmt`
destructor and matching `detachChildren`, evaluator-owned environments across reentrant
evaluation, completion propagation, block-scope validation, and explicit handling in every
production exhaustive `NodeKind` switch. The required CLI `bound_nesting` generator mode is
present, registered for the 90-second timeout, used by both nesting-limit cases, and cleaned up.
All changed files and new fixtures were audited with read-only `git diff`; the remaining
workspace changes belong to the already reviewed Tasks 1 and 2.

### Verification

- `.github/scripts/philios-build-all --clean asan`: passed.
- JSON summary: ASan configured and built without errors or warnings; 1161/1161 tests passed,
  with no failed or not-run tests and no sanitizer reports.
- No clang-tidy findings were reported.
- `git diff --check`: passed before this review-record update.

### Verdict

**NO-GO**

## Task 3 — Round 2 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 3, “`bound` statements and block scopes, end to end”
- **Stage:** reviser triage of the round 1 findings. The reviewer records the round 2 verdict.

### Triage of round 1 findings

- **High (`validator.cpp` `validateStatements`): fixed.** Removed the `try`/`catch` wrapper
  and the `leaveScope` lambda. The pre-existing loop and `switch` lines match `HEAD` again
  (indentation and wrapping, including the `AssignStmt` call). The function diff against
  `HEAD` is additive only: the scope push before the loop, one scope-recording line in each
  of the `LetDecl`, `ConstDecl`, and `SymbolDecl` cases, the `BoundStmt` case, and the scope
  release on normal exit. The first validation error still ends validation (the validator has
  no `catch`), so exception-path cleanup is not needed.
- **Medium (`parser_test.cpp` `nestedBoundSuites`): fixed.** The loop uses
  `level != count + 1`.
- **Low (`evaluate.cpp` `BoundStmt::evaluate`): fixed.** The comment cites §6.4.
- **Low (`parser.cpp` `parseSuite` and `parseBoundStatement` documentation): fixed.** Each
  function has its own adjacent documentation block.

### Verification

- `.github/scripts/philios-build-all` (full run): passed. Debug, Release, and ASan each
  1161/1161 passed, with no failed or not-run tests, no errors or warnings, and no sanitizer
  reports. No clang-tidy findings were reported.
- `git diff --check`: passed.

## Task 3 — Round 3 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 3, “`bound` statements and block scopes, end to end”

### Findings

No Critical, High, Medium, or Low findings.

Every round 1 finding is resolved. In `validateStatements`, the pre-existing loop and switch
lines are restored to their original indentation and wrapping; the function's diff is additive
only. `nestedBoundSuites` uses `level != count + 1`. The evaluator ownership comment cites
§6.4. `parseSuite()` and `parseBoundStatement()` have separate adjacent documentation blocks.

The replacement of `collectFunctionScopeNames`, `checkFunctionScopeName`, and
`FunctionContext::allScopeNames` is authorized by plan §4.4, plan §4.16, architecture decision
§5.4, and the Task 3 validator scope. Those requirements explicitly replace flat
function-scope-only tracking with a stack of per-block name tables, while preserving the
function body's pre-check order and adding active-scope visibility, no-shadowing, scope exit,
and sibling re-declaration behavior. The replacement is necessary to implement those rules and
does not change unrelated language behavior.

All Task 3 changed lines and fixtures were re-audited with read-only `git diff`. The deletions
and regrouping in the validator helper implementation are required by the authorized per-block
scope-stack replacement; no unauthorized deletion, move, rename, regrouping, re-indentation, or
reformatting remains. No requirement gap, API-contract violation, RAII or lifetime issue,
const-correctness issue, guideline deviation, scope expansion, or dependency on incomplete
unrelated work was found.

### Verification

- Reused the revision's full `.github/scripts/philios-build-all` result: passed. Debug, Release,
  and ASan each passed 1161/1161 tests, with no failed or not-run tests, errors, warnings,
  sanitizer reports, or clang-tidy findings.
- `git diff --check`: passed during this review before the review-record update.

### Verdict

**GO**

## Task 4 — Round 2 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 4, “`if`/`elseif`/`else` and conditions, end to end”
- **Stage:** reviser triage of the round 1 finding. The reviewer records the round 2 verdict.

### Triage of round 1 findings

- **Medium (`validator.cpp` `mergeIfStateForConstant`): fixed.** The any-suite flag is now
  `anySuiteCanAssign`, set when a suite's resulting state is not `Unassigned` (so a suite left
  `PossiblyAssigned` by a nested `if` without `else` counts). The every-suite test still
  requires `DefinitelyAssigned`, and `hasElse` is still required for it. A comment cites plan
  §4.11. Only the lines of the Task 4 merge function changed.
- **Regression coverage:** `validator_test.cpp`, `TEST_CASE("T5-CONST-1 if parts ...")`, two new
  sections: the only assigning suite is possibly assigned by a nested `if` without `else` (with
  and without an outer `else: pass`, then a write after the `if` is valid and a second write is
  `cannot assign to constant` at 9:5); and every suite only possibly assigns it (a write after
  the `if` is valid).
- **Observation:** the `Unassigned` and `PossiblyAssigned` states produce the same validation
  outcome for every write under Task 4 (only `DefinitelyAssigned` rejects a write, and a write
  always moves the state to `DefinitelyAssigned`), and the state is internal to `validator.cpp`.
  The new sections therefore exercise the corrected path through the public validator but would
  also have passed before the fix. Exposing the merge for direct unit testing would add an API
  that the plan does not name, so it was not done.

### Verification

- `.github/scripts/philios-build-all` (full run): passed. Debug, Release, and ASan each
  1197/1197 passed, with no failed or not-run tests, no errors or warnings, and no sanitizer
  reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.

- `git diff --check`: passed.

### Reviewer findings

No Critical, High, Medium, or Low findings.

The round 1 finding is resolved. `mergeIfStateForConstant` now implements plan §4.11 by using
`assignmentState != Unassigned` for the any-suite-can-assign test while retaining
`assignmentState == DefinitelyAssigned`, an `else` suite, and every suite for the
definitely-assigned result. The new nested-`if` regression sections cover suites that end
`PossiblyAssigned`; no test-only API was introduced.

The whole Task 4 scope was re-reviewed for requirement gaps, API-contract violations, RAII and
lifetime issues, const-correctness, guideline deviations, scope expansion, and reliance on
incomplete unrelated tasks. Every changed Task 4 file and fixture was re-audited with read-only
`git diff`. The revision is confined to the nullable-constant merge logic and its requested
regression coverage. No unauthorized deletion, move, rename, regrouping, re-indentation,
reformatting, or unrelated change was found.

### Reviewer verification

- Fresh `.github/scripts/philios-build-all` full run: passed. Debug, Release, and ASan each
  passed 1197/1197 tests, with no failed or not-run tests, errors, warnings, or sanitizer
  reports.
- The build reported no clang-tidy findings.
- `git diff --check`: passed before this review-record update.

### Verdict

**GO**

## Task 5 — Round 1 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 5, “The `while` loop, end to end, with the Part A cross-statement and
  interrupt tests”

### Findings

- **Medium:** `tests/unit/cli/interrupt_test.cpp:161`: the new T5-WHILE-3 helper uses
  `while (written < source.size())`, contrary to the explicit plan §9.0 and task-record rule
  that Part A test loop counters use `!=`, not `<`. Revise this counter loop to terminate with
  `written != source.size()` while preserving its EINTR and write-error handling.

The remaining Task 5 implementation satisfies the declared scope and acceptance criteria.
`WhileStmt` has the required iterative destructor and matching `detachChildren`; parsing,
validation, and evaluation provide the required condition checks, loop constant-state rule,
fresh per-iteration environments, completion propagation, and bounded iteration depth. Every
production exhaustive `NodeKind` switch has the required handling.

The flagged test expectations were checked. The hidden `[.]` interrupt case is excluded from
the `philios_tests` aggregate and passes through its dedicated `t5_while_3_interrupt` entry with
`TIMEOUT 10`. T5-NEST-11 expects `AssignmentType` at 258:1042, the mixed nesting order is
outermost-inward `if`, `while`, `bound`, and T5-COND-5 expects `cbcbcbc`.

All Task 5 changed files and fixtures were audited with read-only `git diff` and direct reads of
untracked fixtures. The tracked deletions in `validator.cpp` belong to the authorized Task 3
scope-stack replacement accepted in Task 3 Round 3. No unauthorized Task 5 deletion, move,
rename, regrouping, re-indentation, or reformatting was found. No additional requirement gap,
API-contract violation, RAII or lifetime issue, const-correctness issue, guideline deviation,
scope expansion, or dependency on incomplete unrelated work was found.

### Verification

- `.github/scripts/philios-build-all --clean asan`: passed.
- JSON summary: ASan configured and built without errors or warnings; 1218/1218 tests passed,
  with no failed or not-run tests and no sanitizer reports.
- Focused checks through `.github/scripts/philios-build-all`: the Debug `philios_tests`
  aggregate passed, and the dedicated ASan `t5_while_3_interrupt` entry passed.
- No clang-tidy findings were reported.
- `git diff --check`: passed before the review-record update.

### Verdict

**NO-GO**

## Task 5 — Round 2 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 5, “The `while` loop, end to end, with the Part A cross-statement and
  interrupt tests”

### Triage of round 1 findings

- **Medium (`tests/unit/cli/interrupt_test.cpp:161`, `<` loop counter): Fixed.** The T5-WHILE-3
  write loop in `TemporaryProject` now ends with `while (written != source.size())`, as plan §9.0
  requires for Part A test loop counters. The EINTR retry and write-error handling are unchanged.
  `::write` never reports more bytes than requested, so `written` cannot pass `source.size()`.
  The other loops in the file are not counter loops: `readUntil` searches for text, `readToEnd`
  uses `for (;;)`, and `waitForChild` retries `waitpid` on EINTR with `waited < 0`. They are
  unchanged.

### Verification

- `.github/scripts/philios-build-all` (full run, no `-R`): `ok: true`.
- Debug, Release, and ASan each passed 1218/1218 tests, with no failed or not-run tests, no
  errors, no warnings, and no sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.

## Task 5 — Round 3 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 5, “The `while` loop, end to end, with the Part A cross-statement and
  interrupt tests”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The round 1 finding is resolved. In `tests/unit/cli/interrupt_test.cpp`,
`TemporaryProject` now uses `while (written != source.size())`; its EINTR retry and write-error
handling remain intact. The other loops in that file are not Part A counter loops.

The Task 5 scope was re-reviewed for requirement gaps, API-contract violations, RAII and lifetime
issues, const-correctness, guideline deviations, scope expansion, and reliance on incomplete
unrelated tasks. Task 5's changed files and new fixtures were re-audited with read-only
`git diff`; the tracked deletions remain the authorized Task 3 scope-stack replacement accepted
in Task 3 Round 3. No unauthorized Task 5 deletion, move, rename, regrouping, re-indentation, or
reformatting was found.

### Verification

- Fresh `.github/scripts/philios-build-all` full run: passed. Debug, Release, and ASan each
  passed 1218/1218 tests, with no failed or not-run tests, errors, warnings, or sanitizer
  reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.
- `git diff --check`: passed before this review-record update.

### Verdict

**GO**

## Task 6 — Round 1 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 6, “Checkpoint A”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The CP-A record satisfies the Task 6 scope and acceptance criteria. It records full-suite runs
without `-R` for Debug and ASan/UBSan, with 1218/1218 tests passed in each build,
`failed_tests=[]`, `not_run_tests=[]`, no errors, no warnings, and no sanitizer reports. The
additional recorded full Debug/Release/ASan run reports the same result for all three variants.

Part A coverage is complete. Every test identifier assigned to Part A by plan §9.0 exists in the
test suite, including the Part A cases of T5-NEST-8 and T5-NEST-9, and the reserved-word portion
of AC-2 is present. The Task 1–5 records assign all Part A tests and all applicable §5 error rows
to their owning tasks; each task is implemented and has a latest review verdict of GO with no
open finding.

Task 6 changes only its authorized checkpoint record in
`plans/0005-implementation_notes.md`; it makes no source or test change. The changed lines and
workspace were audited with read-only Git commands. No unauthorized deletion, move, rename,
regrouping, re-indentation, reformatting, requirement gap, API-contract violation, lifetime
issue, const-correctness issue, guideline deviation, scope expansion, or dependency on
incomplete unrelated work was found.

### Verification

- Recorded checkpoint run `.github/scripts/philios-build-all debug asan` (full suite, no `-R`):
  Debug and ASan each passed 1218/1218 tests, with no failed or not-run tests, errors, warnings,
  or sanitizer reports.
- Fresh `.github/scripts/philios-build-all --clean asan` (full suite, no `-R`): passed 1218/1218
  tests, with no failed or not-run tests, errors, warnings, or sanitizer reports.
- The build reported no clang-tidy findings.
- `git diff --check`: passed before the review-record update.

### Verdict

**GO**

## Task 7 — Round 1 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 7, “The ternary expression, end to end”

### Findings

- **Medium:** `src/analysis/semantic_analyzer/validator.cpp:733` and
  `src/analysis/semantic_analyzer/validator.cpp:743`: `mergeTernaryBranchTypes` merges more
  branch-type pairs than plan §4.9 permits. An *Integer or Float* branch and an `Integer` or
  `Float` branch are different static types and therefore must produce `Object`, not *Integer or
  Float*. Likewise, `T` and `?T` are different types with a nullable branch and therefore must
  produce `?Object`, not `?T`; only two identical `?T` branches produce `?T`. This also makes the
  Task 7 implementation-note claim that *Integer or Float* propagates whenever both branches are
  numeric-only inconsistent with the approved rule. Revise the merge in the exact OQ-8 order:
  dynamic first, identical nullable types second, differing types involving `null` or nullable
  third, identical remaining types fourth, and `Object` otherwise. Add regressions showing that
  `let x: String = if c then 2 ** 3 else 1` passes validation because the ternary is `Object`,
  and that `let x: Integer = if c then s else "a"` with `s: ?String` reports
  `nullable value for non-nullable type` because the ternary is `?Object`.

The remaining Task 7 implementation satisfies its declared scope. All required expression sites
route a leading `if` through ternary parsing: return values, initializers, assignment right-hand
sides, statement conditions, each ternary part, ordinary call arguments, `echo`/`typeof`
arguments, numeric pseudo-call arguments, and groups. Operator operands still route directly
through the operand grammar and reject an ungrouped ternary.

The T5-MOD-1 `one()` expectation at `SourceLocation{2, 33}` is correct. The 32 bytes before
`one` are `const N: Integer = if FLAG then `, so the first byte of `one` is byte-based column
33; plan §5 and §9 require the forbidden call to be reported at that first byte and do not
require column 32. The `ternary_nesting` additions in `run_case.cmake` are additive, follow the
existing generated-mode registration, timeout, and cleanup structure, and generate the plan's
line-2 right-nested form. The other inferred expectations recorded for Task 7—transparent-group
locations, ternary-condition locations, context error locations, stray-`then` messages, missing
part messages, nesting columns, and T5-NEST-8 positions—match the plan.

All Task 7 changed files, registrations, and fixtures were audited with read-only `git diff` and
direct reads. The tracked deletions elsewhere in the cumulative workspace belong to previously
reviewed tasks. Task 7's four parser replacements are required to route the named expression
sites; no unauthorized Task 7 deletion, move, rename, regrouping, re-indentation, or reformatting
was found. No additional API-contract, RAII, lifetime, const-correctness, guideline, scope, or
unrelated-task dependency finding was found.

### Verification

- `.github/scripts/philios-build-all --clean asan`: passed.
- JSON summary: ASan configured and built without errors or warnings; 1246/1246 tests passed,
  with no failed or not-run tests and no sanitizer reports.
- No clang-tidy findings were reported.
- `git diff --check`: passed before the review-record update.

### Verdict

**NO-GO**

## Task 7 — Round 2 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 7, “The ternary expression, end to end”

### Triage of round 1 findings

- **Medium (`src/analysis/semantic_analyzer/validator.cpp`, `mergeTernaryBranchTypes`): Fixed.**
  The merge now applies plan §4.9 (D6) and OQ-8 in the exact order: *dynamic* first; two
  identical nullable types `?T` give `?T`; differing types where either is `null` or nullable
  give `?Object`; two identical remaining types give that type; otherwise `Object`. The
  *Integer or Float*-with-`Integer`/`Float` widening and the `T`/`?T` → `?T` widening are
  removed, together with the helper `isNumericDeclared` that only they used. A new helper
  `isSameStaticType` (kind, plus base and nullability for declared types) decides "same static
  type". Regressions in `tests/unit/analysis/semantic_analyzer/validator_test.cpp`:
  `let x: String = if c then 2 ** 3 else 1` passes validation (T5-TERN-3), and
  `let x: Integer = if c then s else "a"` with `s: ?String` is the declaration error
  `nullable value for non-nullable target` at 2:22 (T5-TERN-5; the existing message constant's
  exact text ends in "target"). The Task 7 implementation-note claim is corrected by an appended
  revision entry in `plans/0005-implementation_notes.md`; the earlier entry is unchanged.

### Verification

- `.github/scripts/philios-build-all` (full run, no `-R`): `ok: true`.
- Debug, Release, and ASan each passed 1246/1246 tests, with no failed or not-run tests, no
  errors, no warnings, and no sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.
- `git diff --check` on the changed source and test files: passed.

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The round 1 Medium finding is resolved. `mergeTernaryBranchTypes` follows plan §4.9 and OQ-8
exactly. The T5-TERN-3 and T5-TERN-5 regression expectations are correct. Plan 0005 §5 reuses
the plan 0003 §5.3 diagnostic `nullable value for non-nullable target`; the implementation
constant and the test use that exact text, so the round 1 review's wording ending in “type” was
incorrect.

The Task 7 revision note was appended after the earlier implementation and stub/test entries. It
corrects the earlier merge claim explicitly and leaves those earlier entries unchanged.

All Task 7 changed files were audited with read-only `git diff`. The deletions in the cumulative
diff are the previously reviewed Task 3 scope refactor and the four Task 7 parser call-site
replacements required to accept ternaries in expression positions. The revision removes only the
obsolete widening logic and `isNumericDeclared`; it adds the required helper and regressions. No
unauthorized deletion, move, rename, regrouping, re-indentation, or reformatting is open. No API
contract, RAII, lifetime, const-correctness, guideline, scope, acceptance-criteria, or
unrelated-task dependency issue was found.

### Reviewer verification

- Fresh `.github/scripts/philios-build-all` full run: passed. Debug, Release, and ASan each
  passed 1246/1246 tests, with no failed or not-run tests, errors, warnings, or sanitizer
  reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.
- `git diff --check`: passed before this review-record update.

### Verdict

**GO**

## Task 8 — Round 1 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 8, “Checkpoint B”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The CP-B record satisfies Task 8 and plan §9.0 row B. It records full Debug and ASan/UBSan
suites run without `-R`: each configured and built successfully, all 1246/1246 tests passed,
`failed_tests` and `not_run_tests` were empty, and there were no errors, warnings, or sanitizer
reports. The Part B IDs and cases are present across the parser, AST, validator, evaluator, CLI
registrations, and CLI fixtures, including T5-PARSE-4/5, T5-NEST-2 and the Part B cases of
T5-NEST-8/9, T5-TERN-1 through T5-TERN-7, the required T5-COND-1 through T5-COND-4 ternary
cases, and the T5-MOD-1 `N` constant.

Task 8 changed only its required checkpoint record in
`plans/0005-implementation_notes.md`; no source or test change belongs to this task. The
checkpoint record adds no unauthorized deletion, move, rename, regrouping, re-indentation, or
reformatting.

### Verification

- Recorded CP-B run: `.github/scripts/philios-build-all debug asan` (full suites, no `-R`);
  Debug and ASan each passed 1246/1246 tests with no failed or not-run tests, errors, warnings,
  or sanitizer reports.
- Reviewer run: `.github/scripts/philios-build-all --clean asan`; the JSON summary reported
  `ok: true`, 1246/1246 tests passed, empty `failed_tests` and `not_run_tests`, and zero errors,
  warnings, and sanitizer reports.
- `git diff --check`: passed before the review-record update.

### Verdict

**GO**

## Task 9 — Round 1 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 9, “Errors: `RuntimeErrorKind::CastType`”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

`RuntimeErrorKind::CastType` is appended after `ConditionType`, so every earlier enumerator keeps
its value. Its documentation states the plan §5.4 condition, operand-first-byte location, and M13
message with the cast type's spelling. The unit tests distinguish it from all 17 earlier kinds and
verify that the existing runtime diagnostic path preserves its kind, runtime class, location,
message, formatted diagnostic, and copy behavior. No exhaustive `switch` on `RuntimeErrorKind`
exists in `src/` or `tests/`, so no `CastType` case is missing.

The Task 9 changes are additive and confined to its declared files. They contain no unauthorized
deletion, move, rename, regrouping, re-indentation, or reformatting.

### Verification

- Reviewer run: `.github/scripts/philios-build-all --clean asan`; the JSON summary reported
  `ok: true`, 1246/1246 tests passed, empty `failed_tests` and `not_run_tests`, and zero errors,
  warnings, and sanitizer reports.
- The build reported no clang-tidy findings.
- `git diff --check` passed for the task's files.

### Verdict

**GO**

## Task 10 — Round 1 (2026-12-25)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 10, “Numeric conversions”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The three pure helpers satisfy plan §4.10 semantics 2–4 and §9.7 T5-CAST-1 through
T5-CAST-3. Integer formatting handles the complete `std::int64_t` range without negating
`INT64_MIN`; Float formatting uses checked fixed-format `std::to_chars`, appends `.0` when
needed, and produces round-tripping positional text; Integer-to-Float delegates to the existing
shared conversion path. The tests cover every required value, Float-literal shape and bit-exact
read-back, extreme finite Floats, ties-to-even boundaries, and positive zero.

All Task 10 changed lines in `src/runtime/numeric/conversion.hpp`,
`src/runtime/numeric/conversion.cpp`, and
`tests/unit/runtime/numeric/conversion_test.cpp` were audited. They are additive and confined to
the declared scope; `CMakeLists.txt` required no Task 10 change because sources are globbed. No
unauthorized deletion, move, rename, regrouping, re-indentation, or reformatting is open. No API
contract, RAII, lifetime, const-correctness, guideline, acceptance-criteria, or unrelated-task
dependency issue was found.

### Verification

- Reviewer run: `.github/scripts/philios-build-all --clean asan`; the JSON summary reported
  `ok: true`, 1246/1246 tests passed, no failed or not-run tests, and zero errors, warnings,
  clang-tidy findings, or sanitizer reports.
- Plan gate and Task 8 dependency gate passed.
- `git diff --check` passed for the Task 10 files.

### Verdict

**GO**

## Task 11 — Round 1 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 11, “Exact mixed comparison and concatenation length check”

### Findings

- **Low:** `src/runtime/numeric/comparison.cpp:11`: the `NOLINTNEXTLINE(bugprone-easily-swappable-parameters)` suppression names the clang-tidy check but gives no adjacent reason, contrary to `AGENTS.md` C++ Code Verification, which requires every suppression comment to cite the specific rule and the reason. Add the reason to the source comment (for example, that the semantically distinct parameter order is fixed by the public helper API), while retaining the named check.

The comparison itself follows plan §6.3 steps 1–5. Its `std::isfinite` guard executes before `std::trunc` and the sole float-to-integer cast, so the non-finite test passes for the required reason rather than because of the former placeholder throw. The half-open bounds correctly handle 2^63 and -2^63; the fraction-sign path correctly handles positive and negative subnormals; and the early range results correctly handle `DBL_MAX` and `-DBL_MAX`. T5-CMP-6 supplies every plan §9.7A pair with literal three-way expectations and derives all four predicates in both operand orders.

The concatenation helper checks `leftLength > max_size() - rightLength` before addition and throws `std::bad_alloc`, satisfying plan §4.18, §6.2, and T5-CAT-4 under its documented existing-string-length precondition. `CMakeLists.txt:16-17` adds `float-cast-overflow` to both sanitizer option lists exactly as T11A requires, and the generated ASan compile commands confirm the option is active.

All Task 11 changed lines were audited. The two CMake sanitizer-line replacements are explicitly required, and the helper and test files are additive within declared scope. The other cumulative CMake addition belongs to previously reviewed Task 6. No unauthorized deletion, move, rename, regrouping, re-indentation, or reformatting is open. No API-contract, RAII, lifetime, const-correctness, acceptance-criteria, or unrelated-task dependency issue was found beyond the suppression-comment guideline deviation above.

### Verification

- Reviewer run: `.github/scripts/philios-build-all --clean asan`; ASan configured and built successfully, all 1246/1246 CTest tests passed, `failed_tests` and `not_run_tests` were empty, and there were zero errors, warnings, clang-tidy findings, or sanitizer reports.
- Targeted ASan runs: T5-CMP-6 passed 928 assertions in 6 test cases; the non-finite test passed 5 assertions; T5-CAT-4 passed 10 assertions in 2 test cases.
- The plan gate and Task 8 dependency gate passed.
- `git diff --check` passed for all Task 11 files.

### Verdict

**NO-GO**

## Task 11 — Round 2 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 11, “Exact mixed comparison and concatenation length check”

### Triage of round 1 findings

- **Low (`src/runtime/numeric/comparison.cpp:11`, suppression without a reason): Fixed.**
  A two-line reason comment now precedes the unchanged
  `// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)` line (now line 13). It states that
  the public helper API in `comparison.hpp` fixes the semantically distinct order (`Integer`,
  then `Float`) and that callers derive both operand orders from the one result, so the order
  cannot change. The named check is retained, and the layout matches the existing suppression
  in `src/runtime/evaluator/type_check.cpp` (reason line directly above `NOLINTNEXTLINE`). No
  other line changed.

### Verification

- `.github/scripts/philios-build-all` (full run, no `-R`): `ok: true`.
- Debug, Release, and ASan each passed 1246/1246 tests, with no failed or not-run tests, no
  errors, no warnings, and no sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD`: 0 findings (0 new).
- `git diff --check`-style whitespace check on `src/runtime/numeric/comparison.cpp`: passed.

## Task 11 — Round 3 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 11, “Exact mixed comparison and concatenation length check”

### Findings

No Critical, High, Medium, or Low findings.

The round 1 finding is resolved. The comment immediately above
`NOLINTNEXTLINE(bugprone-easily-swappable-parameters)` now both names the public API constraint
that fixes the semantically distinct `Integer`, then `Float` parameter order and explains that
callers derive both operand orders from the single result. The suppression therefore cites the
specific rule and gives the required reason.

The rest of Task 11 was re-reviewed against plan §4, §6.3, §9.7A, the task record, architecture
decisions, implementation notes, and project guidelines. The comparison helper follows all five
mixed-comparison steps, including the finite check, literal half-open bounds, the single guarded
float-to-integer conversion, and one three-way result. T5-CMP-6 covers every required boundary,
fractional, subnormal, and extreme pair with literal expectations and all four predicates in both
operand orders. The concatenation helper checks `leftLength > max_size() - rightLength` before
addition and reports excess length with `std::bad_alloc`; T5-CAT-4 covers both failure and exact
boundary cases. The sanitizer compile and link options include `float-cast-overflow`.

All Task 11 changed lines were re-audited with read-only `git diff`. The CMake sanitizer-option
replacements are explicitly required, and the helper and test files are additive within Task 11
scope. No unauthorized deletion, move, rename, regrouping, re-indentation, reformatting,
requirement gap, API-contract violation, RAII or lifetime issue, const-correctness issue,
guideline deviation, scope expansion, or reliance on incomplete unrelated work was found.

### Verification

- Fresh `.github/scripts/philios-build-all` full run: passed. Debug, Release, and ASan each
  passed 1246/1246 tests, with no failed or not-run tests, errors, warnings, sanitizer reports,
  or clang-tidy findings.
- The Task 8 dependency gate passed.
- `git diff --check` passed for all reviewed Task 11 and review-record files.

### Verdict

**GO**

## Task 12 — Round 1 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Findings

- **Medium:** `src/frontend/parser/parser.cpp:1135`: `(UnsignedInteger)`,
  `(ImmutableObject)`, and `(NullObject)` are recognized as cast starts and then receive
  `invalid cast type`. Plan §4.3 says only the six named `castType` alternatives are valid,
  while §4.10, M9, §5.2, and T5-CAST-9 define `invalid cast type` specifically for `?` and
  `Object`; they do not define the observable result for these other type-word tokens. The
  implementation therefore invents language behavior rather than selecting a plan-supported
  reading. **This finding needs a developer decision, not a code fix:** decide the syntax and
  diagnostic for these three forms, then update the approved requirements and tests before
  revising the parser.

- **Medium:** `tests/unit/analysis/semantic_analyzer/validator_test.cpp:1492`: the
  `expressionHeight` visitor switches on `NodeKind` but has no `CastExpr` case, so it silently
  treats a cast as a leaf despite the Task 12 switch-inventory requirement and the user's
  requirement that every `NodeKind` switch handle `CastExpr`. Add final `CastExpr` handling that
  visits its operand, and add or use a cast-height assertion that exercises this path.

The remaining Task 12 implementation satisfies the reviewed requirements. Casts are parsed in
the existing iterative prefix loop with `!` and unary `-`; each cast enters and releases one
nesting level and contributes one expression-height level. `CastExpr` has matching iterative
destructor and `detachChildren` behavior. Validation checks the operand, gives the cast its target
static type, and supports module initializers without rejecting type pairs. Evaluation takes the
depth guard, evaluates the operand once into an owning local, preserves same-type identity, uses
the Task 10 conversion helpers for the three valid conversions, and reports `CastType` at the
operand for every other pair. Every production exhaustive `NodeKind` switch has final
`CastExpr` handling; the existing `Module::load` switches retain their authorized rejecting
`default` behavior.

All Task 12 changed files were audited with read-only `git diff`. The `parseUnary` restructuring
is required to integrate casts into the iterative prefix loop. No unauthorized deletion, move,
rename, regrouping, re-indentation, or reformatting was found.

### Verification

- `.github/scripts/philios-build-all --clean asan`: passed.
- JSON summary: ASan configured and built without errors or warnings; 1275/1275 tests passed,
  with no failed or not-run tests and no sanitizer reports.
- No clang-tidy findings were reported.
- `git diff --check`: passed before the review-record update.

### Verdict

**NO-GO**

## Task 12 — Round 2 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Triage of round 1 findings

- **Medium (`tests/unit/analysis/semantic_analyzer/validator_test.cpp:1492`, the
  `expressionHeight` visitor treats a cast as a leaf): Fixed.** A `NodeKind::CastExpr` case
  (now line 1501, directly after the `UnaryExpr` case) visits the cast's operand exactly as the
  `UnaryExpr` case does. The new test case “Plan 0005 each cast contributes one
  expression-height level” (line 3653) exercises this path: `(Integer) (Boolean) (Function) s`
  has height 3, `-(Float) -n` has height 3, `(String) (n + 1)` has height 2, and 255 casts in a
  function body validate and have height 255. No other line changed.
- **Medium (`src/frontend/parser/parser.cpp:1135`, `(UnsignedInteger)`, `(ImmutableObject)`,
  and `(NullObject)` give `invalid cast type`): Not changed — needs developer decision.** The
  round 1 review states that this needs a developer decision about the syntax and diagnostic of
  these three forms and an update to the approved requirements and tests before the parser is
  revised. It is outside the scope of this revision and is recorded as a blocker.

### Verification

- `.github/scripts/philios-build-all` (full run, no `-R`): `ok: true`.
- Debug, Release, and ASan each passed 1275/1275 tests, with no failed or not-run tests, no
  errors, no warnings, and no sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD`: 0 findings (0 new).
- `git diff --check` on `tests/unit/analysis/semantic_analyzer/validator_test.cpp`: passed.

## Task 12 — Revision (developer decisions) (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Developer decisions

1. **`(ImmutableObject)`:** `Object` and `ImmutableObject` are abstract classes, so no value can
   have those types. `(ImmutableObject)` is treated like `(Object)`: a cast start that fails with
   `invalid cast type` at the type word.
2. **`(NullObject)`: not decided.** Plan §4.10 defines six cast types and says `null` is not a
   cast type; it gives no operand or result rule for a `NullObject` cast. No behavior is
   implemented or invented, and the current parser, validator, and evaluator behavior is left
   unchanged. This is an open decision.
3. **`(UnsignedInteger)`:** planned but undefined (bit width open). No conversion is implemented.
   `(UnsignedInteger)` is `invalid cast type` at the type word, like `(ImmutableObject)`. The
   existing syntax error for `UnsignedInteger` as a declared type (plan 0004 D2) is unchanged.

### Status of round 1 findings

- **Medium (`src/frontend/parser/parser.cpp:1135`, `(UnsignedInteger)`, `(ImmutableObject)`, and
  `(NullObject)` give `invalid cast type`):**
  - `(ImmutableObject)` and `(UnsignedInteger)`: **Resolved by decisions 1 and 3.** Plan
    §4.3 (cast-start rule), §4.10 (cast-type rule), and the §5.2 M9 row now list both type words.
    The parser already reports `invalid cast type` at the type word for both, so no parser change
    was needed. New tests: two T5-PARSE-7 sections in
    `tests/unit/frontend/parser/parser_test.cpp` and the CLI cases
    `t5_cast_9_immutable_object` and `t5_cast_9_unsigned_integer`.
  - `(NullObject)`: **Open (decision 2).** Plan §4.10 records “NullObject: not defined; open
    decision.” The current behavior (a cast start that gives `invalid cast type` at `NullObject`)
    is unchanged and no test asserts it.
- **Medium (`tests/unit/analysis/semantic_analyzer/validator_test.cpp:1492`):** Fixed in round 2
  (unchanged here).

### Verification

- `.github/scripts/philios-build-all` (full run, no `-R`): `ok: true`. Debug, Release, and ASan
  each passed 1277/1277 tests, with no failed or not-run tests, no errors, no warnings, and no
  sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings (0 new).
- `git diff --check` on `plans/0005.md`, `tests/cli/cli_cases.cmake`, and
  `tests/unit/frontend/parser/parser_test.cpp`: passed.

## Task 12 — Round 3 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Findings

- **Open decision:** `src/frontend/parser/parser.cpp:42` and
  `src/frontend/parser/parser.cpp:1135`: `TypeNullObject` is explicitly included in cast-start
  detection, and `parseCastType()` implements the observable result `invalid cast type` at
  `NullObject`. This is `NullObject` cast behavior even though the developer decision says that
  the language behavior is open and must not be invented. No Task 12 test asserts this result.
  **This needs a developer decision, not a code fix selected by the reviewer:** decide the
  syntax and diagnostic for `(NullObject)`, then update the approved requirements and tests
  before revising the parser.

- **Medium:** `plans/0005.md:473` and `plans/0005.md:1267`: §4.10 now says
  “NullObject: not defined; open decision,” but §10 still says “None” and that no item in the
  plan is open, proposed, or deferred; the header likewise still describes revision 7 as an
  approved plan with no open question. Make the plan status, history, and §10 agree with the
  recorded open developer decision while it remains unresolved.

- **Medium:** `plans/0005.md:470`, `plans/0005.md:716`, and `plans/0005.md:1203`: the new
  `ImmutableObject` and `UnsignedInteger` rules are not consistently recorded. §4.10 attributes
  both to OQ-4 and gives the `Object`/nullable rationale instead of the recorded reasons
  (abstract type and undefined unsigned type); the canonical M9 row in §5.0 and T5-CAST-9 in
  §9.7 still name only `?` and `Object`, while §5.2 and the new tests include all four rejected
  forms. Minimally update the rationale/decision attribution, the M9 catalog row, and T5-CAST-9
  so they match §4.3, §4.10, §5.2, and the authorized tests.

The `ImmutableObject` and `UnsignedInteger` parser behavior itself matches the recorded developer
decisions: both are cast starts that fail with `invalid cast type` at the type word. Their two
parser sections and two CLI cases are focused and assert the required class, location, message,
and exit status. The Round 1 `CastExpr` visitor finding remains fixed.

The rest of Task 12 remains correct against the cited plan sections and project guidelines.
Every Task 12 changed file was re-audited with read-only `git diff`; the revision adds only the
developer-directed plan lines and the focused `ImmutableObject`/`UnsignedInteger` tests and
registrations. No unauthorized deletion, move, rename, regrouping, re-indentation, reformatting,
API-contract violation, lifetime issue, const-correctness issue, or unrelated dependency was
found.

### Verification

- Reused the revision's full `.github/scripts/philios-build-all` result: Debug, Release, and
  ASan each passed 1277/1277 tests, with no failed or not-run tests, errors, warnings, or
  sanitizer reports.
- The revision reported no clang-tidy findings.
- `git diff --check` passed for the Task 12 files before this review-record update.

### Verdict

**NO-GO**

## Task 12 — Revision (round 3 plan findings) (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Triage of round 3 findings

- **Medium (`plans/0005.md:473` and `plans/0005.md:1267`, §4.10 records an open `NullObject`
  decision but §10 says “None”): Fixed in §10.** §4.10 still records “NullObject: not defined;
  open decision.” The first line of §10 now reads “One open decision: the `(NullObject)` cast is
  not defined (§4.10; developer decision, 2026-12-26).”, and “No item in” now reads “No other
  item in”. No other §10 line changed. `NullObject` is not decided. The header's status and
  history lines are not changed, because the handoff limited the fix to §4.10 and §10. They are
  recorded in `plans/0005-implementation_notes.md` for the planning workflow.
- **Medium (`plans/0005.md:470`, `plans/0005.md:716`, and `plans/0005.md:1203`, the
  `ImmutableObject` and `UnsignedInteger` rules are recorded inconsistently): Fixed.**
  - §4.10: the `(?T) x` and `(Object) x` sentence is back to its original text (OQ-4). A new
    sentence says that `(ImmutableObject) x` and `(UnsignedInteger) x` are also
    `invalid cast type` at the type word, and gives the developer's reasons: `Object` and
    `ImmutableObject` are abstract classes, so no value can have those types, and
    `UnsignedInteger` is planned but undefined, so no conversion to it is implemented.
  - §5.0 M9 row: now says “the `?`, the `Object`, the `ImmutableObject`, or the
    `UnsignedInteger`”, and its examples add `(ImmutableObject) x` and `(UnsignedInteger) x`.
  - T5-CAST-9 (§9.7): adds `(ImmutableObject) x` at `ImmutableObject` and `(UnsignedInteger) x`
    at `UnsignedInteger`, citing the developer decisions and §4.10.
  - §4.3 and the §5.2 row are unchanged. Both still cite “OQ-4” for all four forms. This is
    recorded in the implementation notes.
- **Open decision (`src/frontend/parser/parser.cpp:42` and `:1135`, `(NullObject)` behavior):
  Not changed — needs a developer decision.** No C++ code or test changed.

### Verification

- `.github/scripts/philios-build-all` (full run, no `-R`): `ok: true`. Debug, Release, and ASan
  each passed 1277/1277 tests, with no failed or not-run tests, no errors, no warnings, and no
  sanitizer reports. No clang-tidy findings were reported.
- `git diff --check plans/0005.md`: passed.

## Task 12 — Round 4 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Findings

- **Open decision:** `plans/0005.md:476`, `plans/0005.md:1272`,
  `src/frontend/parser/parser.cpp:43`, and `src/frontend/parser/parser.cpp:1136`:
  `(NullObject)` remains an open developer decision. The plan now identifies the gap consistently
  in §4.10 and §10, while the current parser recognizes `NullObject` as a cast-start type word and
  reports `invalid cast type` at that word. No test asserts this behavior. **This is not a code-fix
  request and this review does not decide it:** the developer must decide the syntax and diagnostic
  for `(NullObject)` before the approved requirements, tests, or parser behavior are revised.

No Critical, High, Medium, or Low findings.

### Round 3 finding verification

- **Resolved — Round 3 Medium (`plans/0005.md:476` and `plans/0005.md:1272`, §4.10 versus §10
  open-decision mismatch).** §4.10 says `NullObject` is not defined and is an open decision. §10 now
  identifies that same single open decision and says no other item is open, proposed, or deferred.
- **Resolved — Round 3 Medium (`plans/0005.md:470`, `plans/0005.md:716`, and
  `plans/0005.md:1204`, inconsistent `ImmutableObject` and `UnsignedInteger` requirements).**
  §4.10 gives the developer's abstract-class and undefined-unsigned-type rationales and requires
  `invalid cast type` at the type word. The canonical M9 row and T5-CAST-9 now list both forms and
  the same locations.

The implementation matches those two decided behaviors. `isCastStart()` recognizes both type
words, and `parseCastType()` reports `invalid cast type` at the consumed type token. The two
focused parser sections assert line 2, column 13; the two CLI cases assert line 3, column 22,
syntax class, exact message, and exit 65. The full verification recorded for the developer
decision passed all 1277 tests in Debug, Release, and ASan with no failed or not-run tests,
errors, warnings, sanitizer reports, or clang-tidy findings.

The Round 3 plan-only revision and the previously reviewed Task 12 changed lines were audited
with read-only `git diff`. The plan changes are limited to the required cast rules, M9 row,
T5-CAST-9 alignment, and §10 open-decision statement. No unauthorized deletion, move, rename,
regrouping, re-indentation, reformatting, requirement gap, API-contract violation, RAII or
lifetime issue, const-correctness issue, guideline deviation, scope expansion, or reliance on
incomplete unrelated work was found. `git diff --check` passed for the reviewed files.

### Verdict

**GO**

## Task 13 — Round 1 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 13, “Comparison operators, end to end”

### Findings

- **Medium:** `plans/0005.md:1225` and
  `plans/0005-implementation-tasks.md:753`: the required diagnostic for a bare symbol comparison
  operand is internally inconsistent. Plan §4.17, OQ-14, and the canonical §5.3 row require M15
  (`operand of <op> must be Integer or Float`), which is what the implementation and tests use,
  but T5-CMP-3 says “M15 … (or `symbol not allowed here`)” and the Task 13 scope likewise says
  both M15 and “with `symbol not allowed here`.” **This finding needs a developer decision:**
  choose the one observable diagnostic, then make T5-CMP-3 and the Task 13 record unambiguous
  before revising code or tests if the decision differs from M15.

- **Low:** `src/runtime/evaluator/evaluate.cpp:23`: Task 13 added `<compare>` after `<optional>`,
  so the standard-library include group is not alphabetically sorted as required by the C++ style
  guide. Move `#include <compare>` before `#include <cstdint>`.

The comparison implementation otherwise satisfies the reviewed requirements. The lexer uses
bounded one-byte lookahead and covers every required negative-literal context. The parser inserts
the non-associative comparison level between additive and equality and reports M14 at the second
operator. Validation produces static `Boolean`, supports module initializers, and leaves
`Object` and dynamic operands to runtime checks. Evaluation takes the depth guard, evaluates and
checks the left operand before evaluating the right, uses `compareIntegerToFloat` for mixed
operands in both orders, and returns a `Boolean`.

The changed `"1.5 >= o"` expectation is correct: in
`"    return 1.5 >= o"`, the expression starts at column 12, `>=` occupies columns 16–17, the
space is column 18, and the offending `o` starts at column 19. This matches the plan's
“offending operand's first byte” location rule.

All Task 13 changed lines and fixtures were audited with read-only `git diff`. The existing-line
changes to comparison dispatch and precedence are required by the task, and no unauthorized
deletion, move, rename, regrouping, re-indentation, or reformatting was found.

### Verification

- `.github/scripts/philios-build-all --clean asan`: passed.
- JSON summary: ASan configured and built without errors or warnings; 1286/1286 tests passed,
  with no failed or not-run tests and no sanitizer reports.
- No clang-tidy findings were reported.
- `git diff --check`: passed before the review-record update.

### Verdict

**NO-GO**

## Task 12 — Revision (developer ruling 2, `(NullObject)` cast) (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Ruling recorded

- **Round 4 open decision (`(NullObject)` behavior): decided by the developer and recorded in the
  plan.** Ruling 2: `(NullObject) x` is a cast that accepts any operand, and its result is
  `null`. Plan changes: the `castType` rule in §4.3 adds `'NullObject'`; §4.10 names `NullObject`
  as a cast type with its own rule and replaces “NullObject: not defined; open decision.” with
  the `NullObject` cast rule (syntax, operand, static type `null`, the existing `null` target
  rules, and runtime evaluation that returns the context's single `null`); a bare symbol operand
  is still `symbol not allowed here`; §9.7 adds T5-CAST-10 and T5-CAST-11; the §9.0 Part C
  row now lists T5-CAST-1 to T5-CAST-11; §10 replaces the open-decision line with a recorded
  decision line. `(ImmutableObject)` and `(UnsignedInteger)` stay `invalid cast type`; the M9
  row, the §4.3 cast-start rule, and T5-CAST-9 are unchanged.
- **Plan-text-only step.** No C++ code or test changed. The parser still reports
  `invalid cast type` at `NullObject`, so the code and the tests T5-CAST-10 and T5-CAST-11 must
  be revised in a later implementation step. The round 4 verdict is not changed by this entry.

### Verification

- `git diff --check plans/`: passed. No build was run, because no C++ code changed.

## Task 13 — Revision (developer ruling 1, bare symbol comparison operand) (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 13, “Comparison operators, end to end”

### Ruling recorded

- **Round 1 Medium (bare symbol comparison operand diagnostic): decided by the developer and
  recorded in the plan.** Ruling 1: a bare symbol operand of `<`, `<=`, `>`, or `>=` is M15,
  `operand of <op> must be Integer or Float`. Plan change: T5-CMP-3 no longer offers the
  alternative “(or `symbol not allowed here`)”. OQ-14 (§4.1), §4.17, the M15 row of §5.0, and
  the §5.3 comparison row already require M15 for a bare symbol and are unchanged. The §5.3
  bare-symbol row does not list comparison operands and is unchanged. §10 records the decision.
  The implementation and tests already use M15, so no code change follows from this ruling.
- **Not addressed in this step.** The Task 13 scope text in
  `plans/0005-implementation-tasks.md` still says “(with `symbol not allowed here` for a bare
  symbol)”; the handoff limited this step to the plan text and the review records. The round 1
  Low finding (`#include <compare>` order in `src/runtime/evaluator/evaluate.cpp`) is not
  addressed, because this step changes no C++ code. The round 1 verdict is not changed by this
  entry.

### Verification

- `git diff --check plans/`: passed. No build was run, because no C++ code changed.

## Task 12 — Revision (`(NullObject)` cast implemented) (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Changes

- **Ruling 2 follow-up (`(NullObject)` cast): implemented as §4.3, §4.10, T5-CAST-10, and
  T5-CAST-11.**
  - `src/frontend/parser/parser.cpp` (`parseCastType`): `NullObject` is accepted as a cast type
    and maps to `TypeName::Null`. `ImmutableObject`, `UnsignedInteger`, `Object`, and `?` are
    still `invalid cast type` at that token. The declared-type error for `UnsignedInteger` and
    `NullObject` is unchanged.
  - `src/frontend/ast/ast.{hpp,cpp}`: the `CastExpr` constructor accepts `TypeName::Null`.
  - `src/runtime/evaluator/evaluate.cpp` (`CastExpr::evaluate`): the `TypeName::Null` case
    returns the context's single `null`, after the existing depth guard and the existing
    single evaluation of the operand. `CastType` is never raised for it.
  - Validator: no code change; the static type `null` comes from the target type, and the
    existing operand checks (including `symbol not allowed here`) apply.
  - Tests: `ast_test.cpp` (the `TypeName::Null` expectation only), new T5-CAST-10 and
    T5-CAST-11 cases in `parser_test.cpp`, `validator_test.cpp`, and `evaluate_test.cpp`, and
    four `t5_cast_10_*` and `t5_cast_11_*` CLI cases.
- No recursion was added; the iterative prefix loop, the nesting and height rules, and the depth
  guard are shared with every other cast. Details are in `plans/0005-implementation_notes.md`.

### Verification

- `.github/scripts/philios-build-all` (full run): Debug, Release, and ASan each 1290/1290 passed;
  no not-run tests, warnings, errors, or sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: `unique_findings: 0`.
- `git diff --check`: passed.

## Task 12 — Round 5 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Findings

- **Medium:** `src/frontend/ast/ast.hpp:1497`: the `CastExpr` API overview still says that the
  cast types are only `Integer`, `Float`, `String`, `Boolean`, `Symbol`, and `Function`, that
  every other type pair is a runtime error, and that every cast's static type is `T`. This
  contradicts the approved `NullObject` rule even though the later constructor and `evaluate`
  documentation describe that rule correctly. Revise the overview to include `NullObject` and
  state its exceptional static type and runtime result: static type `null`, any checked operand,
  the context's single `null`, and no `CastType`.
- **Low:** `src/runtime/evaluator/evaluate.cpp:1039`,
  `tests/unit/frontend/parser/parser_test.cpp:6003`, and
  `tests/unit/analysis/semantic_analyzer/validator_test.cpp:3662`: these newly added or
  Task-12-owned lines are 106, 101, and 103 columns respectively, exceeding the C++ style
  guide's 100-column limit. Reflow these lines without changing behavior.

The four `t5_cast_10_*` and `t5_cast_11_*` CLI fixtures have the expected source text, Unix line
endings, final newlines, and no trailing whitespace. Their content is what the create tool would
produce, so the implementer's use of Bash `printf` does not create the conditional process
finding requested by the handoff.

The parser maps `TypeNullObject` to `TypeName::Null` while continuing to reject `?`, `Object`,
`ImmutableObject`, and `UnsignedInteger` with `invalid cast type` at the required token. The
validator derives static type `null` and still validates the operand. The evaluator takes the
existing depth guard, evaluates the operand once into owning locals, and then returns
`context.nullObject()` without a `CastType` path. The iterative prefix loop, nesting and height
checks, and iterative `CastExpr` destruction add no recursion. The focused parser, validator,
evaluator, AST, and CLI tests cover these contracts.

All Task 12 files were re-audited with read-only `git diff`. The latest revision changes only
the authorized `NullObject` cast behavior and its tests; the broader Task 12 cast work and its
authorized restructuring were already audited in rounds 1 through 4. No unauthorized deletion,
move, rename, regrouping, re-indentation, or reformatting was found.

### Verification

- `.github/scripts/philios-build-all`: Debug, Release, and ASan each passed 1290/1290 tests,
  with no failed or not-run tests, errors, warnings, or sanitizer reports.
- The build reported no clang-tidy findings.
- `git diff --check` on the Task 12 source, tests, CLI registration, and plan: passed.

### Developer decision

No finding needs a developer decision. Both findings are implementation revisions under the
approved `NullObject` rule.

### Verdict

**NO-GO**

## Task 12 — Round 6 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Findings

- **Low:** `tests/unit/frontend/parser/parser_test.cpp:5865`: this Task-12-owned line is 102
  columns, exceeding the C++ style guide's 100-column limit:
  `checkBinaryAt(power, BinaryOperator::Power, SourceLocation{2, 20}, SourceLocation{2, 22});`.
  Reflow the call without changing behavior.

### Round 5 finding verification

- **Resolved — Medium (`src/frontend/ast/ast.hpp:1497`).** The `CastExpr` overview now includes
  `NullObject` and documents its exception: any checked operand, static type `null`, the
  execution context's single `null` result, and no `CastType`.
- **Resolved — Low (`src/runtime/evaluator/evaluate.cpp:1039`,
  `tests/unit/frontend/parser/parser_test.cpp:6003`, and
  `tests/unit/analysis/semantic_analyzer/validator_test.cpp:3662`).** All three cited lines were
  reflowed to at most 100 columns without behavioral changes.

The `NullObject` implementation matches plan §4.3, §4.10, T5-CAST-10, T5-CAST-11, and the
developer ruling in the implementation notes. The parser accepts `NullObject` as a cast target;
the validator checks its operand and assigns static type `null`; evaluation takes the depth
guard, evaluates the operand exactly once, and returns `context.nullObject()` without a
`CastType` path. The focused parser, validator, evaluator, AST, and CLI tests cover the required
behavior.

All Task 12 changed files were audited with read-only `git diff`. No unauthorized deletion,
move, rename, regrouping, re-indentation, or reformatting was found.

### Verification

- `.github/scripts/philios-build-all`: Debug, Release, and ASan each passed 1290/1290 tests,
  with no failed or not-run tests, errors, warnings, or sanitizer reports.
- The build reported no clang-tidy findings.
- `git diff --check` on the Task 12 files passed.

### Verdict

**NO-GO**

## Task 12 — Revision (round 5 findings) (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Changes

- `src/frontend/ast/ast.hpp` (`CastExpr` class overview comment only): the cast types now
  include `NullObject`, and the overview states that the `NullObject` cast (TypeName::Null)
  accepts any checked operand, has static type `null`, returns the context's single `null`
  instance, and never raises `CastType` (plan 0005 §4.10). The other overview sentences are
  unchanged apart from the line breaks needed to fit the added text.
- `src/runtime/evaluator/evaluate.cpp` (the `Integer` to `Float` return in
  `CastExpr::evaluate`), `tests/unit/frontend/parser/parser_test.cpp` (the `(NullObject) -x`
  check), and `tests/unit/analysis/semantic_analyzer/validator_test.cpp` (the
  `if (NullObject) b:` check): each line is reflowed to at most 100 columns. Line breaks only;
  behavior and test meaning are unchanged.
- No plan text changed. Other pre-existing lines over 100 columns that the round 5 finding did
  not name are recorded in `plans/0005-implementation_notes.md` and left unchanged.

### Verification

- `.github/scripts/philios-build-all` (full run): Debug, Release, and ASan each 1290/1290 passed;
  no failed or not-run tests, errors, warnings, or sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: `unique_findings: 0`.
- `git diff --check` on `src/` and `tests/`: passed.

## Task 12 — Revision (round 6 finding) (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Changes

- `tests/unit/frontend/parser/parser_test.cpp` (the `checkBinaryAt(power, ...)` call in the
  `(Float) x ** 2 is a cast of x ** 2` section): the call is split after
  `SourceLocation{2, 20},` so that both lines are at most 100 columns. Line breaks only; the
  arguments and the test's meaning are unchanged.
- No other line changed. Other lines over 100 columns that the round 6 finding did not name
  stay unchanged.

### Verification

- `.github/scripts/philios-build-all debug`: 1290/1290 passed; no failed or not-run tests,
  errors, warnings, or sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: `unique_findings: 0`.
- `git diff --check` on `tests/unit/frontend/parser/parser_test.cpp`: passed.

## Task 12 — Round 7 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Findings

- **Low:** `tests/unit/runtime/evaluator/evaluate_test.cpp:6341`: the Task-12-added
  `environment->define("i", integer, BindingKind::Variable, DeclaredType{TypeName::Integer, false});`
  line is 101 columns, exceeding the C++ style guide's 100-column limit. Reflow the call without
  changing behavior.

### Earlier finding and requirement verification

- **Resolved — Round 6 Low (`tests/unit/frontend/parser/parser_test.cpp:5865`).** The
  `checkBinaryAt(power, ...)` call is split after `SourceLocation{2, 20},`; both resulting lines
  are at most 100 columns and the arguments and test meaning are unchanged.
- **Round 5 fixes still hold.** The `CastExpr` overview includes `NullObject` and documents its
  exceptional static type and runtime result. The three Round 5 overlong lines remain reflowed to
  at most 100 columns.
- **`NullObject` rule confirmed.** The parser maps `TypeNullObject` to `TypeName::Null`; the AST
  accepts that target; validation checks the operand and gives the expression static type
  `null`; evaluation takes the depth guard, evaluates the operand exactly once, and returns the
  context's single `null` without raising `CastType`. The focused AST, parser, validator,
  evaluator, and CLI tests cover the accepted operands, bare-symbol error, nullable target,
  non-nullable mismatch, single evaluation, and result identity required by plan §4.3, §4.10,
  T5-CAST-10, T5-CAST-11, and the developer ruling in the implementation notes.

All Task 12 changed lines were re-audited with read-only `git diff`. Only Task-12-added or
Task-12-changed lines were considered for line length. The other over-100-column lines examined
were pre-existing or owned by other tasks and were not findings. No unauthorized deletion,
move, rename, regrouping, re-indentation, reformatting, requirement gap, API-contract violation,
RAII or lifetime issue, const-correctness issue, scope expansion, or reliance on incomplete
unrelated work was found.

### Verification

- Fresh `.github/scripts/philios-build-all` full run: Debug, Release, and ASan each passed
  1290/1290 tests, with no failed or not-run tests, errors, warnings, or sanitizer reports.
- The build reported no clang-tidy findings.
- `git diff --check`: passed before this review-record update.

### Verdict

**NO-GO**

## Task 12 — Revision (round 7 finding) (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Changes

- `tests/unit/runtime/evaluator/evaluate_test.cpp:6341` (the `environment->define("i", ...)`
  call in the same-type `CastExpr` identity test): the call is split after
  `BindingKind::Variable,` so that both lines are at most 100 columns. Line breaks only; the
  arguments and the test's meaning are unchanged.
- Every added line in Task 12's files was checked with read-only `git diff -U0`. No other Task 12
  C++ line exceeds 100 columns. The other added C++ lines over 100 columns belong to other tasks
  and are listed in `plans/0005-implementation_notes.md`. Two Task 12 non-C++ lines over 100
  columns (`tests/cli/cli_cases.cmake:3302`, a single `STDOUT_HEX` argument, and
  `tests/cli/cases/t5_nest_10_mixed_eval.phil:3`, the one-line prefix run that T5-NEST-10
  requires) are recorded there and left unchanged, because splitting them would change the test
  data.

### Verification

- `.github/scripts/philios-build-all debug`: 1290/1290 passed; no failed or not-run tests,
  errors, warnings, or sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: `unique_findings: 0`.
- `git diff --check` on `tests/unit/runtime/evaluator/evaluate_test.cpp`: passed.

## Task 12 — Round 8 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The Round 7 Low finding is resolved. The Task-12-added
`environment->define("i", ...)` call in
`tests/unit/runtime/evaluator/evaluate_test.cpp:6341` is split after
`BindingKind::Variable,`; both resulting lines are within the 100-column C++ limit and the
arguments are unchanged.

Every Task-12-added line was rechecked with read-only `git diff -U0` and direct reads of the
untracked Task 12 fixtures. No Task 12 C++ line exceeds 100 columns. The overlong added C++
lines reported by the audit belong to earlier or later tasks, not Task 12. The two Task 12
non-C++ lines named in the implementation notes are acceptable:
`tests/cli/cli_cases.cmake:3302` is one `STDOUT_HEX` argument, and
`tests/cli/cases/t5_nest_10_mixed_eval.phil:3` is the required one-line mixed-prefix test
expression. The C++ style guide's 100-column rule applies only to C++ source and header files,
not `.cmake` or `.phil` files, so neither line is a style finding.

The `NullObject` cast still matches plan §4.3, §4.10, T5-CAST-10, T5-CAST-11, and the developer
ruling in the implementation notes. The parser maps `TypeNullObject` to `TypeName::Null`; the
AST accepts that target; validation checks the operand and gives the cast static type `null`;
evaluation takes the depth guard, evaluates the operand exactly once, and returns the execution
context's single `null` without raising `CastType`. The focused AST, parser, validator,
evaluator, and CLI tests cover accepted operands, the bare-symbol error, nullable and
non-nullable targets, single evaluation, result identity, nesting, and error propagation.

All Task 12 changed files were re-audited with read-only `git diff`. The Round 7 revision is an
authorized line reflow only. No unauthorized deletion, move, rename, regrouping,
re-indentation, reformatting, requirement gap, API-contract violation, RAII or lifetime issue,
const-correctness issue, scope expansion, or reliance on incomplete unrelated work was found.

### Verification

- The latest full recorded build before the line-only revision passed in Debug, Release, and
  ASan: 1290/1290 tests in each variant, with no failed or not-run tests, errors, warnings, or
  sanitizer reports.
- The post-revision Debug run passed 1290/1290 tests with no failed or not-run tests, errors,
  warnings, or sanitizer reports.
- The post-revision clang-tidy summary reported zero findings.
- `git diff --check` passed for all Task 12 files.

### Verdict

**GO**

## Task 13 — Revision (round 1 findings) (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 13, “Comparison operators, end to end”

### Changes

- **Round 1 include order:** `src/runtime/evaluator/evaluate.cpp`: `#include <compare>` moved to
  its sorted position before `#include <cstdint>`. No other line changed.
- **Developer ruling 1 follow-up:** `plans/0005-implementation-tasks.md` (Task 13 scope,
  Validator bullet): the parenthetical “(with `symbol not allowed here` for a bare symbol)” now
  reads “(M15 only for a bare symbol)”. No other scope text changed. `plans/0005.md` was not
  edited; T5-CMP-3, §4.17, §5.0 M15, §5.3, and §10 already require M15 consistently. The
  implementation and tests already use M15, so no code or test changed for this ruling.

### Verification

- `.github/scripts/philios-build-all debug`: configured and built with no errors or warnings;
  1290/1290 tests passed; no not-run tests or sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: `unique_findings: 0`.
- `git diff --check`: passed.

## Task 13 — Round 2 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 13, “Comparison operators, end to end”

### Triage of round 1 findings

- **Medium (bare-symbol diagnostic): Fixed.** Developer ruling 1 is recorded in plan §10 and the
  implementation notes. The affected records are `plans/0005.md` and
  `plans/0005-implementation-tasks.md`.
  Plan §4.17, §5.0 M15, §5.3, T5-CMP-3, and the Task 13 scope now consistently require M15,
  `operand of <op> must be Integer or Float`, for every comparison operator with a bare-symbol
  operand. The validator implements that rule for both operands.
- **Low (`src/runtime/evaluator/evaluate.cpp`, `<compare>` include order): Fixed.**
  `#include <compare>` now precedes `#include <cstdint>` in the sorted standard-library group.

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The comparison parser remains level 8 and non-associative: it accepts at most one ungrouped
comparison and reports M14 at a second comparison operator. Validation returns static `Boolean`,
uses M15 for disjoint, nullable, and bare-symbol operands, and leaves `Object` and dynamic
operands for runtime checks. Evaluation owns and checks the left operand before evaluating the
right, checks the right at its own location, and uses `compareIntegerToFloat` in both mixed
`Integer`/`Float` orders without rounding.

All Task 13 changed files and the round 1 revision were re-audited with read-only `git diff`.
Only Task 13-added or changed lines were assessed for the 100-column and C++ style rules. No
unauthorized deletion, move, rename, regrouping, re-indentation, reformatting, requirement gap,
API-contract violation, RAII or lifetime issue, const-correctness issue, scope expansion, or
dependency on incomplete unrelated work was found.

### Verification

- Current targeted ASan build and test run: configured and built without errors or warnings;
  9/9 selected Task 13 tests passed, with no failed or not-run tests and no sanitizer reports.
- Round 1 clean ASan run passed 1286/1286 tests with no errors, warnings, failed or not-run
  tests, clang-tidy findings, or sanitizer reports.
- The revision's Debug run passed 1290/1290 tests, and its clang-tidy summary reported zero
  findings.
- `git diff --check`: passed before this review-record update.

### Verdict

**GO**

## Task 14 — Round 1 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 14, “Concatenation `.`, end to end, with the functional test”

### Findings

- **Medium — `plans/0005-implementation-tasks.md:808`: the active Task 14 scope contradicts the
  developer's 2026-12-26 ruling.** It first includes a bare symbol among operands requiring M16
  but then says “with `symbol not allowed here` for a bare symbol.” The approved plan, the
  implementation notes, the validator, the M16-only T5-CAT-2 unit test, and
  `t5_cat_2_bare_symbol` consistently require only M16. Revise the Task 14 scope to state that a
  bare-symbol operand fails only with M16 at the operand's first byte.
- **Low — `src/frontend/lexer/lexer.hpp:55`: a Task-14-changed documentation line is 101
  columns.** Reflow “The expression-start context also follows … and the keywords” to at most
  100 columns without changing its content.
- **Low — `tests/unit/runtime/evaluator/evaluate_test.cpp:7174`: a Task-14-added test declaration
  is 101 columns.** Reflow the `TEST_CASE` declaration to at most 100 columns without changing
  the test name or behavior.

### Review

The implementation otherwise conforms to plan §4.18, §5.0 M16, §5.3, T5-CAT-1 through
T5-CAT-5, T5-NEST-7, T5-MOD-2, and T5-FUNC-1/2. Validation checks the left operand before the
right and emits M16 at the offending operand, including M16 only for bare symbols. Evaluation
owns and checks the left value before evaluating the right, reports `OperandType` for invalid
runtime `Object` values, and calls `concatenatedLength` before reserving or appending. Parsing is
left-associative at additive precedence. Lexing preserves the Float-first behavior for `1.5.2`
and `1.-2`, emits `Dot` elsewhere, and includes `.` as a negative-literal context. The 255/256
nesting boundary and the functional and CLI cases are covered.

The implementation notes contain the 2026-12-26 Task 14 ruling and its test follow-up. All Task
14 changed files and untracked fixtures were audited with read-only Git commands and direct
reads. No unauthorized deletion, move, rename, regrouping, re-indentation, reformatting, API
contract violation, RAII or lifetime issue, const-correctness issue, scope expansion, or
reliance on incomplete unrelated work was found.

### Verification

- `.github/scripts/philios-build-all --clean asan`: passed 1305/1305 tests with no failed or
  not-run tests, build errors, compiler warnings, or sanitizer reports.
- The build reported no clang-tidy findings.
- `git diff --check`: passed before this review-record update.

### Verdict

**NO-GO**

## Task 14 — Revision (round 1 findings) (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 14, “Concatenation `.`, end to end, with the functional test”

### Changes

- **Round 1 scope text (developer ruling, 2026-12-26):** `plans/0005-implementation-tasks.md`
  (Task 14 scope, Validator bullet): the parenthetical “(with `symbol not allowed here` for a
  bare symbol)” now reads “(M16 only for a bare symbol)”. The rest of that bullet was reflowed
  to fit 100 columns with no other wording change. `plans/0005.md` was not edited. The
  implementation and tests already use M16 only, so no code or test changed for this finding.
- **Round 1 width, `src/frontend/lexer/lexer.hpp:55`:** “the keywords” moved to the start of the
  next documentation line. Only the line break changed.
- **Round 1 width, `tests/unit/runtime/evaluator/evaluate_test.cpp:7174`:** the `TEST_CASE`
  declaration now breaks after `TEST_CASE(`, with the unchanged name string on the next line.
  The test name and behavior are unchanged.

### Verification

- `.github/scripts/philios-build-all` (Debug, Release, ASan): each variant configured and built
  with no errors or warnings and passed 1305/1305 tests, with no failed or not-run tests and no
  sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: `unique_findings: 0`.
- `git diff --check`: passed.

## Task 14 — Round 2 (2026-12-26)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 14, “Concatenation `.`, end to end, with the functional test”

### Findings

No Critical, High, Medium, or Low findings.

Both Round 1 findings are resolved. The Task 14 validator scope now states that a bare-symbol
`.` operand fails only with M16, matching the developer ruling of 2026-12-26, plan §4.18,
§5.0 M16, T5-CAT-2, the validator, and the unit and CLI expectations. The two cited C++ lines
were reflowed without changing content, and every Task-14-added or changed C++ line is within
the 100-column limit. Pre-existing long lines were excluded as required.

The full Task 14 contract was rechecked against plan §4.18, §5.0 M16, T5-CAT-1 through
T5-CAT-5, T5-NEST-7, T5-MOD-2, and T5-FUNC-1/2. Lexing, left-associative parsing, static and
runtime operand checks, module initializers, evaluation order and ownership, checked
concatenation length, nesting limits, the 1 MiB case, and both functional outcomes conform.
The changed-line audit found no unauthorized deletion, move, rename, regrouping,
re-indentation, reformatting, scope expansion, API-contract issue, lifetime issue, or
const-correctness issue.

### Verification

- The revision's full `.github/scripts/philios-build-all` run passed Debug, Release, and ASan,
  1305/1305 tests per variant, with no errors, warnings, failed or not-run tests, sanitizer
  reports, or clang-tidy findings.
- Current `.github/scripts/philios-build-all asan`: passed 1305/1305 tests with no errors,
  warnings, failed or not-run tests, or sanitizer reports.
- `git diff --check`: passed.

### Verdict

**GO**

## Task 15 — Round 1 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 15, “Checkpoint C”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The CP-C record in `plans/0005-implementation_notes.md` satisfies Task 15. It records a full
`.github/scripts/philios-build-all` run without `-R`: Debug, Release, and ASan/UBSan each
configured, built, and passed 1305/1305 tests with no failed or not-run tests, warnings, or
sanitizer reports.

The Part C coverage claims were checked against plan §9.0 and §5. All 40 listed Part C test IDs
were found in test source or CLI registration files. Concrete spot checks found
`T5-PARSE-6`, `T5-CAST-11`, `T5-CMP-6`, `T5-CAT-5`, `T5-FUNC-1`, and `T5-MOD-2`.
The §5 Part C diagnostics M9, M10, M13, M14, M15, and M16 have test coverage, including the
2026-12-26 developer rulings: comparison bare symbols produce M15; concatenation bare symbols
produce M16 only; `(NullObject)` accepts its operand and produces `null`; and
`ImmutableObject`/`UnsignedInteger` remain invalid cast types.

The AC-2 allocation was also verified. The reserved-word table/count update is identified as
Task 1 work, while the T4-FLT-LEX-6 unit expectations and the `.5`, `1 .5`, and `1.5.2` CLI
expectations are identified as Task 14 work. No other plan 0005 AC-2 update was found.

Task 15 changed only its checkpoint record. All changed source and test files in the workspace
were audited with read-only `git diff`; no deletion, move, rename, regrouping, re-indentation,
or reformatting attributable to Task 15 exists.

### Verification

- Fresh `.github/scripts/philios-build-all --clean asan`: passed.
- JSON summary: ASan configured and built without errors or warnings; 1305/1305 tests passed,
  with no failed or not-run tests and no sanitizer reports.
- `git diff --check`: passed before the review-record update.

### Verdict

**GO**

## Task 16 — Round 1 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 16, “Documentation”

### Findings

- **Medium:** `docs/language-users/reference/source-files.md:91`: The new `.` rule says that
  every dot that is not both preceded and followed by digits is a concatenation token. That is
  not the current lexer behavior: a dot directly after a digit run starts a `Float` literal,
  and `1.`, `1.x`, and `1. 5` remain lexical errors
  (`float literal requires a digit after the decimal point`). Revise the text to distinguish a
  dot directly after a digit run from a dot in all other positions, preserving those malformed
  `Float` cases.
- **Medium:** `docs/language-users/reference/errors-and-limits.md:195`: The added conditions
  section does not satisfy the §9.10 requirement to describe every §5 condition. Its syntax
  table omits, among others, reserved words in name positions, absent conditions, missing or
  empty suites, module-level control flow, missing ternary parts, stray `then`, missing cast or
  binary operands, casts in exponent position, and the new nesting-error locations. Its
  declaration and runtime tables also omit the block-scope/name errors, nullable-constant
  errors, context type failures, module-initializer rejection, `ConstantReassignment`,
  selected-ternary context errors, evaluation-depth errors, and concatenation out-of-memory
  behavior listed in §5.3–§5.4. Add the omitted §5 conditions with their classes, locations,
  and messages.
- **Medium:** `docs/language-users/reference/types.md:28`: The casts section lists the supported
  conversion pairs but does not document their specified behavior. In particular, it omits the
  decimal formatting rules for `Integer` to `String`, the shortest round-tripping,
  non-exponent form for `Float` to `String`, nearest/ties-to-even rounding for `Integer` to
  `Float`, identity preservation for same-type casts, and that otherwise-valid unsupported
  pairs are runtime failures. Expand the casts-and-conversions documentation to match the
  implemented conversion behavior.

The required ternary warning appears verbatim. The documentation also matches the developer
rulings that comparison bare symbols produce M15, concatenation bare symbols produce M16 only,
`(NullObject)` accepts any operand and yields `null`, and `(ImmutableObject)` and
`(UnsignedInteger)` are invalid cast types. The block-scope additions and the amended
`docs/sitemap.xml` change are within the Task 16 developer-authorized scope. The updated
`errors-and-limits.md` dot row correctly replaces the stale concatenation behavior.

The pre-existing plan reference at
`docs/language-users/reference/errors-and-limits.md:84` was not changed by Task 16 and is an
observation only, not a finding.

Every Task 16 changed line was audited with read-only `git diff`. The deletions and replacements
are required documentation updates; no unauthorized deletion, move, rename, regrouping,
re-indentation, reformatting, source change, or test change is attributable to Task 16.

### Verification

- `.github/scripts/philios-build-all --clean asan`: passed.
- JSON summary: ASan configured and built without errors or warnings; 1305/1305 tests passed,
  with no failed or not-run tests and no sanitizer reports.
- No clang-tidy findings were reported.
- `git diff --check` passed for the Task 16 documentation and records before this report update.

### Verdict

**NO-GO**

## Task 16 — Revision (round 1 findings) (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 16, “Documentation”

### Changes

- `docs/language-users/reference/source-files.md:91`: The one `.` bullet is replaced by two
  bullets. A `.` directly after a digit run always starts a float literal and needs a digit
  after it (`1.`, `1.x`, `1."a"`, `1. 5`, and `1.-2` give
  `float literal requires a digit after the decimal point` at the literal's first byte). Every
  other `.` is the concatenation token, including the `.` after a complete float literal
  (`1.5.2` lexes as `1.5`, `.`, `2`). This matches the lexer in `src/frontend/lexer/lexer.cpp`
  and plan §4.2 and §4.18. Checked with the Debug binary: `1.-2` gives the fraction-digit
  error, and `1.5.2` lexes as concatenation (it reports `operand of . must be String` at `1.5`).
- `docs/language-users/reference/errors-and-limits.md` (the control-flow, cast, comparison, and
  concatenation section): Rows were added for the §5.1 to §5.4 conditions that were missing.
  The lexical list now notes that the `Float` literal errors are unchanged and that `then`,
  `while`, and `bound` are reserved. The syntax table adds reserved words in name positions,
  missing conditions, a ternary used as a statement, `else if`, missing or empty suites,
  misplaced `elseif` and `else`, module-level control flow (`invalid module item`), a ternary
  `elseif`, missing ternary parts, ungrouped ternary operands, stray `then`, casts with no
  operand, casts in the exponent position, statements that start with a cast, missing
  comparison or `.` operands, comparison and `.` statements, and the two nesting rows. The
  declaration table adds the non-`Boolean` condition types, bare symbols, the block-scope name
  errors, `statement after return`, the definitely assigned nullable constant write, `type
  mismatch`, and module-level initializers. The runtime table adds `ConstantReassignment`, the
  context errors for a ternary's selected value, and `EvaluationDepthExceeded`, and a note
  covers concatenation out of memory. Every message was checked against `src/`. Existing rows
  are unchanged.
- `docs/language-users/reference/types.md`: A "Conversion Rules" subsection was added after the
  existing cast bullets. It covers same-type identity, `Integer` to `String` decimal text,
  shortest round-trip non-exponent `Float` to `String` text, nearest and ties-to-even `Integer`
  to `Float`, `(NullObject)` accepting any operand and giving `null`, and `value cannot be cast
  to <T>` for every other pair, with examples. It also states that `(ImmutableObject)` and
  `(UnsignedInteger)` are `invalid cast type`, that validation does not reject a cast because
  of its type pair, the cast's static type, bare symbol operands, and that there is no implicit
  conversion apart from the existing mixed `Integer`/`Float` arithmetic rule. Existing lines
  are unchanged.
- No added documentation line cites a plan number, a plan section, or a decision ID. Checked
  with `grep` over the added lines of `git diff`.

### Verification

- `.github/scripts/philios-doc`: exit 0.
- `.github/scripts/philios-build-all debug`: passed, 1305/1305. No failed or not-run tests,
  errors, warnings, or sanitizer reports. No clang-tidy findings.
- `git diff --check -- docs`: passed.

## Task 16 — Round 2 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 16, “Documentation”

### Findings

- **Medium:** `docs/language-users/reference/variables-and-constants.md:60`: The revised
  “Scope and name resolution” section introduces suite block scopes but retains only the old
  function-scope-to-module-scope resolution rule. It does not say that lookup searches active
  suite scopes from innermost to outermost before function and module scope, or that a suite
  declaration may not reuse any visible enclosing block or function-scope name, including a
  parameter. This leaves the block-scoping contract incomplete. Revise this section to document
  innermost-first active-suite lookup and the no-shadowing rule for visible enclosing names.

All three Round 1 findings are otherwise fixed. `source-files.md` now distinguishes a dot after
a digit run from every other dot and preserves the malformed-float errors while documenting
`1.5.2` correctly. `errors-and-limits.md` contains the conditions from plan §5 with the required
classes, locations, and diagnostic text; its quoted messages agree with the strings in `src/`.
`types.md` documents same-type identity, all supported conversion behavior, and unsupported-pair
runtime failures consistently with the implementation.

The AC-5 ternary warning appears verbatim:
`Branching ternaries are strongly discouraged!!!!!!`. The edits to
`variables-and-constants.md` and `docs/sitemap.xml` are within the developer-authorized Task 16
scope recorded in `plans/0005-implementation_notes.md`. The current `.` row in
`errors-and-limits.md` describes concatenation-token behavior. No added documentation line cites
a plan number or plan file. The pre-existing plan references and older section titles in
`errors-and-limits.md` were not changed by Task 16 and are not findings.

Every Task 16 documentation change was audited with read-only `git diff`. No unauthorized
deletion, move, rename, regrouping, re-indentation, reformatting, source change, or test change
is attributable to Task 16.

### Verification

- Reused Round 1's clean ASan result: configured and built without errors or warnings; 1305/1305
  tests passed, with no failed or not-run tests and no sanitizer reports.
- The revision's `.github/scripts/philios-build-all debug` run passed 1305/1305 tests with no
  errors, warnings, failed or not-run tests, sanitizer reports, or clang-tidy findings.
- `.github/scripts/philios-doc`: exit 0.
- `git diff --check -- docs`: passed.

### Verdict

**NO-GO**

## Task 16 — Revision (round 2 findings) (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 16, “Documentation”

### Changes

- `docs/language-users/reference/variables-and-constants.md:71-84` (“Scope and name
  resolution”): The code was checked first. In `src/analysis/semantic_analyzer/validator.cpp`,
  `collectBlockScopeNames` checks each name declared directly in a block against the module
  names (`name must not match a module-level declaration`), the block's own names, and every
  currently visible enclosing name, including parameters (`duplicate declaration`).
  `validateStatements` runs this check when it reaches a block, before any statement in it.
  `resolveIdentifierInFunction` and `validateAssignTarget` resolve visible local names first,
  report `used before declaration` for a name declared later in an active scope, and then fall
  back to module scope. Because shadowing is rejected, this is innermost-first lookup.
  - Added a bullet stating that suite names may not reuse a module-level declaration name.
  - Added a bullet for the enclosing-name rule: a suite declaration may not reuse a name visible
    at that point from an enclosing suite or the function scope, including a parameter, and it
    reports `duplicate declaration` at the inner name.
  - Added a bullet stating that names that are not visible may be declared again: sibling suites,
    and a name declared again after its suite has ended.
  - Replaced the old function-scope-then-module-scope lookup bullet with innermost-first lookup:
    active suite scopes from innermost to outermost, then function scope, then module scope.
    The bullet also states that names are visible in nested suites and that assignment can
    target an enclosing `let` or parameter.
  - Added a bullet for the per-suite check order, with the check-order example. It reports
    `duplicate declaration` at line 5, column 13, not `type mismatch` at line 3.
  - The other lines on the page are unchanged. No added line cites a plan number, a plan
    section, or a decision ID.
- These behaviors were checked with the Debug binary on scratch programs, and the scratch
  directory was then deleted. A suite use of a function-scope name declared later gives
  `used before declaration`. A nested suite reads names from an enclosing suite, the function
  scope, and module scope. A nested suite that redeclares an enclosing suite's name gives
  `duplicate declaration` at the inner name. The documented example gives `5:13`
  `duplicate declaration`.

### Verification

- `.github/scripts/philios-doc`: exit 0.
- `.github/scripts/philios-build-all debug`: passed, 1305/1305. No failed or not-run tests,
  errors, warnings, or sanitizer reports. No clang-tidy findings.
- `git diff --check -- docs`: passed.

## Task 16 — Round 3 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 16, “Documentation”

### Findings

No Critical, High, Medium, or Low findings.

The Round 2 finding is fixed. `variables-and-constants.md` now documents lookup through active
suite scopes from innermost to outermost, then function scope and module scope. It documents
that a suite declaration cannot reuse a visible enclosing-suite or function-scope name,
including a parameter, while sibling and ended-suite names may be reused. It also documents the
validator's per-suite pre-check order and gives the required example, whose first diagnostic is
`duplicate declaration` at line 5, column 13 rather than the earlier `type mismatch`.

These statements agree with plan §4.4 and `validator.cpp`: `collectBlockScopeNames` runs before
the suite's statements, rejects module-level and currently visible enclosing names, and detects
same-suite duplicates; identifier and assignment resolution prefer visible local bindings,
detect declarations later in active scopes as `used before declaration`, and otherwise use
module scope. Because visible names cannot be shadowed, the flat visible-name table implements
the documented innermost-first result.

The Round 1 fixes still hold. `source-files.md` preserves malformed-float behavior for a dot
directly after a digit run and correctly describes other dots, including `1.5.2`.
`errors-and-limits.md` documents the required control-flow, cast, comparison, concatenation,
scope, constant, context, nesting, and runtime conditions. `types.md` documents same-type
identity, every supported conversion rule, and unsupported-pair runtime failures. The required
ternary warning remains verbatim.

Every Task 16 documentation change was re-audited with read-only `git diff`. The changed and new
documentation contains no citation to a plan number, plan file, or plan section. The deletions
and replacements are required documentation updates, and no unauthorized deletion, move,
rename, regrouping, re-indentation, reformatting, source change, or test change is attributable
to Task 16. Pre-existing text and unrelated workspace changes were not treated as findings.

### Verification

- Reused Round 1's clean ASan result: configured and built without errors or warnings; 1305/1305
  tests passed, with no failed or not-run tests and no sanitizer reports.
- Reused the revision's Debug result: 1305/1305 tests passed with no errors, warnings, failed or
  not-run tests, sanitizer reports, or clang-tidy findings.
- `.github/scripts/philios-doc`: passed.
- `git diff --check -- docs`: passed.

### Verdict

**GO**

## Task 17 — Round 1 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 17, “Final verification”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The final clean verification recorded in `plans/0005-implementation_notes.md` passed for Debug,
Release, and ASan/UBSan: each variant configured and built with zero warnings, passed all
1305/1305 tests with no failed or not-run tests, and reported no sanitizer issue. The build
reported no clang-tidy finding. A fresh reviewer run of
`.github/scripts/philios-build-all --clean asan` independently passed 1305/1305 tests with no
error, warning, skipped test, or sanitizer report.

The developer exception dated 2026-12-27 is recorded in the notes. The resulting change at
`tests/unit/runtime/numeric/rounding_test.cpp:320` replaces one range insertion with a loop that
`push_back`s each `PrecisionCase` from the same table traversal. It preserves every element and
their order, changes no expected value or test meaning, and is confined to the warning site.

The notes support AC-1 through AC-7: CP-A, CP-B, and CP-C record their complete test inventories
and passing checkpoint builds; §5 diagnostic coverage and the AC-2 allocations are recorded;
the deep AST, parser, prefix, loop, and unwind tests support AC-3; the final clean builds and
zero clang-tidy findings support AC-4; the required AC-5 sentence is recorded verbatim; the
Task 17 exception and workspace attribution are recorded for AC-6; and all three checkpoints
passed in dependency order for AC-7. Read-only diff checks confirm that `AGENTS.md` and
`docs/language_rules.md` are unchanged.

Every Task 17-caused changed line was audited with read-only `git diff`. The modifications to
`.github/agents/implementation-loop.agent.md` and `plans/0006.md` are the developer's
pre-existing out-of-scope changes identified in the handoff and are not plan 0005 findings.
Other changes not caused by Task 17 were likewise excluded as directed. No unauthorized
deletion, move, rename, regrouping, re-indentation, or reformatting attributable to Task 17 was
found.

### Verification

- Recorded full clean build: Debug, Release, and ASan/UBSan each passed 1305/1305 tests with
  zero warnings, failed or not-run tests, and sanitizer reports.
- Fresh `.github/scripts/philios-build-all --clean asan`: passed with the same test count and
  zero errors, warnings, skipped tests, or sanitizer reports.
- `AGENTS.md` and `docs/language_rules.md`: unchanged.

### Verdict

**GO**

## Final review — Revision (100-column findings F-1 to F-7) (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Source:** `plans/0005-final-code-review.md`, findings F-1 to F-7
- **Tasks:** Task 4, Task 5, Task 7, and Task 10

### Changes

Only line breaks changed. No token, identifier, test name, or behavior changed.

- Task 4: `src/runtime/evaluator/evaluate.cpp:906-907`, `:927-928`, and `:941-942`
(`IfStmt::evaluate`). The condition evaluation is broken after `=`. The two completion-kind
checks are broken after `&&`.
- Task 10: `src/runtime/numeric/conversion.cpp:33-34`. The `std::to_chars` arguments are broken
after `buffer.size(),` and aligned with the open parenthesis.
- Task 5: `tests/unit/cli/interrupt_test.cpp:162-163`. The `::write` call is on a continuation
line after `=`.
- Task 7: `tests/unit/analysis/semantic_analyzer/validator_test.cpp:3431-3432`. The line is broken
after `TEST_CASE(`, and the name is unchanged on the next line.
- Task 4: `tests/unit/runtime/evaluator/evaluate_test.cpp:6179-6180`. The line is broken after
`TEST_CASE(`, and the name is unchanged on the next line.
- Task 4: `tests/unit/frontend/ast/ast_test.cpp:1572-1573`. The line is broken after
`TEST_CASE(`, and the name is unchanged on the next line. The Task 4 record owns the `IfStmt`
part of T5-NEST-8 Part A.
- F-7: not changed. Read-only `git blame` shows that every listed line is committed content
that predates plan 0005. The justification is in `plans/0005-implementation_notes.md`.

### Verification

- `.github/scripts/philios-build-all`: Debug, Release, and ASan/UBSan each passed 1305/1305,
with no failed or not-run tests, errors, warnings, or sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: no findings.
- `git diff --check` on the changed files: passed.

## Task 4 — Round 3 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 4, “`if`/`elseif`/`else` and conditions, end to end”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The final-review revision changes only line breaks in the Task 4 lines named by F-1, F-5, and
F-6. In `IfStmt::evaluate`, the condition evaluation is split after `=`, and both
completion-kind checks are split after `&&`. The two test titles are split after `TEST_CASE(`;
their text is unchanged. The resulting token sequences and behavior are unchanged.

All uncommitted lines in Task 4's declared source and test scope were checked against the
100-column limit. No Task 4-added line exceeds 100 columns. The remaining over-limit
uncommitted lines are outside Task 4's owned sections. The Task 4 contract still holds:
`IfStmt` remains iterative in parsing, validation, evaluation, and destruction; conditions
remain Boolean-only with runtime defense in depth; selected suites retain fresh owned
environments and completion propagation; and nullable-constant branch merging remains as
required by plan §4.11.

Every changed Task 4 line was audited with read-only `git diff`. The reviewed revision contains
no unauthorized deletion, move, rename, regrouping, re-indentation, reformatting, behavior
change, API-contract violation, lifetime issue, const-correctness issue, scope expansion, or
reliance on incomplete unrelated work.

### Verification

- Reused the final-review revision's full `.github/scripts/philios-build-all` result: Debug,
  Release, and ASan/UBSan each passed 1305/1305 tests, with no failed or not-run tests, errors,
  warnings, or sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: no findings.
- `git diff --check` on the reviewed files: passed.

### Verdict

**GO**

## Task 5 — Round 4 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 5, “The `while` loop, end to end, with the Part A cross-statement and
  interrupt tests”

### Findings

- **Low:** `tests/unit/frontend/parser/parser_test.cpp:5309`: this Task 5-added T5-PARSE-2 line
  is 101 columns, exceeding the C++ style guide's 100-column limit. Reflow the `parseSource`
  initialization without changing its source string or behavior.
- **Low:** `tests/unit/runtime/evaluator/evaluate_test.cpp:5762`: this Task 5-added
  `makeCyclingSuites` line is 102 columns, exceeding the C++ style guide's 100-column limit.
  Reflow the `IfClause` initialization without changing its arguments or behavior.
- **Low:** `tests/unit/runtime/evaluator/evaluate_test.cpp:6043`: this Task 5-added T5-NEST-11
  line is 101 columns, exceeding the C++ style guide's 100-column limit. Reflow the `LetDecl`
  arguments without changing their values or behavior.

The final-review F-3 revision itself is correct. In
`tests/unit/cli/interrupt_test.cpp:162-163`, the `::write` call is split after `=`; removing
whitespace yields the same token sequence as the original line, and both resulting lines are
within 100 columns. No behavior changed.

The substantive Task 5 contract still holds: `WhileStmt` retains iterative parsing, validation,
evaluation, and destruction; conditions remain Boolean-only with runtime defense in depth; each
iteration uses and releases a fresh owned environment; return and runtime-error unwinding remain
intact; and the dedicated interrupt test still verifies default `SIGINT` termination without a
signal handler, interrupt flag, or iteration limit. No requirement gap, API-contract violation,
RAII or lifetime issue, const-correctness issue, scope expansion, incomplete-task dependency, or
unauthorized deletion, move, rename, regrouping, re-indentation, or reformatting was found.

### Verification

- Reused the final-review revision's full `.github/scripts/philios-build-all` result: Debug,
  Release, and ASan/UBSan each passed 1305/1305 tests, with no failed or not-run tests, errors,
  warnings, or sanitizer reports.
- The same revision recorded no new clang-tidy findings.
- `git diff --check` passed for the reviewed workspace.

### Verdict

**NO-GO**

## Task 5 — Revision (round 4 findings) (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Task:** Task 5

### Changes

Only line breaks changed. No token, identifier, test name, test ID, or behavior changed.

- `tests/unit/frontend/parser/parser_test.cpp:5309-5310` (T5-PARSE-2). The `bare` initialization
  is broken after `=`, with `parseSource(...)` on a continuation line, as the adjacent `grouped`
  initialization already is.
- `tests/unit/runtime/evaluator/evaluate_test.cpp:5762-5763` (`makeCyclingSuites`). The
  `IfClause` initializer is broken after its first member, and `std::move(block)});` is aligned
  with the first member. The `clauses.push_back(` line is unchanged.
- `tests/unit/runtime/evaluator/evaluate_test.cpp:6043-6044` (T5-NEST-11). The `LetDecl`
  arguments are broken after `DeclaredType{TypeName::Integer, false},`, and the
  `makeIdentifier(...)` argument is on its own continuation line.

All touched lines are within 100 columns (longest: 84).

### Verification

- `.github/scripts/philios-build-all`: Debug, Release, and ASan/UBSan each passed 1305/1305,
  with no failed or not-run tests, errors, warnings, or sanitizer reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.
- `git diff --check` on the two changed test files: passed.

## Task 5 — Round 5 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 5, “The `while` loop, end to end, with the Part A cross-statement and
  interrupt tests”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

All three round 4 findings are resolved. The changes at
`tests/unit/frontend/parser/parser_test.cpp:5309-5310`,
`tests/unit/runtime/evaluator/evaluate_test.cpp:5762-5763`, and
`tests/unit/runtime/evaluator/evaluate_test.cpp:6043-6044` only split existing initializations
across lines; their token sequences, arguments, and behavior are unchanged. The touched lines
are within the C++ style guide's 100-column limit (the longest is 84 columns).

The substantive Task 5 contract still holds. `WhileStmt` retains iterative destruction and
complete parser, validator, and evaluator handling; conditions remain Boolean-only with runtime
defense in depth; each iteration uses a fresh owned environment; return and error unwinding
remain bounded; and the dedicated 10-second interrupt test verifies default `SIGINT`
termination without adding a signal handler, interrupt flag, or iteration limit. The Task 5
changes were re-audited with read-only `git diff`. No requirement gap, API-contract violation,
RAII or lifetime issue, const-correctness issue, guideline deviation, scope expansion,
incomplete-task dependency, or unauthorized deletion, move, rename, regrouping,
re-indentation, or reformatting was found.

`tests/cli/cli_cases.cmake:3305` is not a Task 5-added line and is not a Task 5 finding.

### Verification

- Reused the round 4 revision's full `.github/scripts/philios-build-all` result: Debug, Release,
  and ASan/UBSan each passed 1305/1305 tests, with no failed or not-run tests, errors, warnings,
  or sanitizer reports.
- The revision's `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only` result
  reported 0 findings.
- The three revised line ranges were read directly and checked for width; `git diff --check`
  passed for the reviewed plan records and test files.

### Verdict

**GO**

## Task 7 — Round 3 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 7, “The ternary expression, end to end”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The final-review revision at
`tests/unit/analysis/semantic_analyzer/validator_test.cpp:3431-3432` only splits the existing
`TEST_CASE` invocation after `TEST_CASE(`. Its test name, tokens, and behavior are unchanged.
The revised lines are 10 and 96 columns, within the 100-column limit.

The substantive Task 7 contract still holds: ternary parsing, static condition and branch-type
validation, iterative AST destruction, evaluation-depth guarding, runtime condition checking,
short-circuit evaluation, branch-value identity, module-initializer support, and the required
Task 7 tests remain unchanged. No requirement gap, API-contract violation, RAII or lifetime
issue, const-correctness issue, guideline deviation, scope expansion, incomplete-task
dependency, or unauthorized deletion, move, rename, regrouping, re-indentation, or reformatting
was found on the Task 7 revision lines.

### Verification

- Reused the final-review revision's full `.github/scripts/philios-build-all` result: Debug,
  Release, and ASan/UBSan each passed 1305/1305 tests, with no failed or not-run tests, errors,
  warnings, or sanitizer reports.
- The revision's `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only` result
  reported 0 findings.
- The revised lines were read directly and measured; `git diff --check` passed for the target
  test file.

### Verdict

**GO**

## Task 10 — Round 2 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 10, “Numeric conversions”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The final-review revision at `src/runtime/numeric/conversion.cpp:33-34` only splits the existing
`std::to_chars` argument list after `buffer.size(),`, as F-2 requested. The token sequence and
behavior are unchanged. The revised lines are 67 and 55 columns, within the C++ style guide's
100-column limit. This authorized line break introduces no deletion, move, rename, regrouping,
or unrelated reformatting.

The Task 10 contract still holds. The three pure helpers remain independent of the AST and object
model; Integer formatting covers the full `std::int64_t` range with checked `std::to_chars`;
Float formatting uses checked fixed-format `std::to_chars`, appends `.0` when needed, and has a
fixed local buffer large enough for every finite `double`; and Integer-to-Float delegates to the
existing shared conversion. The T5-CAST-1, T5-CAST-2, and T5-CAST-3 tests still cover the required
values, Float-literal shape and bit-exact round trip, extreme finite Floats, ties-to-even
boundaries, and positive zero. No requirement gap, API-contract violation, RAII or lifetime
issue, const-correctness issue, guideline deviation, scope expansion, or incomplete-task
dependency was found on the Task 10 revision lines.

### Verification

- Reused the final-review revision's full `.github/scripts/philios-build-all` result: Debug,
  Release, and ASan/UBSan each passed 1305/1305 tests, with no failed or not-run tests, errors,
  warnings, or sanitizer reports.
- The revision's `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only` result
  reported 0 findings.
- The revised lines were read directly and measured; direct whitespace checks passed for the
  reviewed plan records and source file.

### Verdict

**GO**

## Task 12 — Revision (final review 100-column finding, `cli_cases.cmake:3305`) (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Source:** `plans/0005-final-code-review.md`, the finding at `tests/cli/cli_cases.cmake:3305`
- **Selected task:** Task 12, “Casts, end to end”

### Changes

- `tests/cli/cli_cases.cmake:3305-3306` (`t5_cast_2_float_text`, T5-CAST-2): the 122-column
  `STDOUT_HEX` line now spans two lines. The recommended fix, moving the hex string to its own
  continuation line, could not meet the 100-column limit, because the string alone is 107
  characters. The argument is now a quoted argument with a CMake line continuation (`\` at the
  end of the line). CMake removes the backslash and the newline, so the value is unchanged. The
  break is after `...3420`, the space byte between two numbers. The continuation line starts in
  column 1, because any indentation would become part of the value.
- No other line changed. The registration name, the fixture, `STATUS`, `KIND`, and the expected
  bytes are unchanged.

### Verification

- The generated `CTestTestfile.cmake` in `build`, `build-release`, and `build-asan` registers
  `EXPECT_STDOUT_HEX` with the original 107-character string.
- Touched line widths: 75 and 50 columns.
- `.github/scripts/philios-build-all`: Debug, Release, and ASan/UBSan each passed 1305/1305,
  with no failed or not-run tests, errors, warnings, or sanitizer reports. No `clang-tidy`
  findings were reported.
- `git diff --check tests/cli/cli_cases.cmake`: passed.

## Task 12 — Round 9 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 12, “Casts, end to end”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The Task-12 revision at `tests/cli/cli_cases.cmake:3305-3306` changes only the line wrapping of
the T5-CAST-2 `STDOUT_HEX` argument. CMake joins the quoted backslash-newline continuation
without inserting a byte. The resulting value is:

`302e30202d312e3520302e333030303030303030303030303030303420313030303030303030303030303030303030303030302e30`

That is the unchanged encoding of
`0.0 -1.5 0.30000000000000004 1000000000000000000000.0`, and all three generated
`CTestTestfile.cmake` files contain that exact value. The value has 106 hexadecimal characters
(53 encoded bytes), not 107. The 108-character pattern supplied in the review handoff contains
an extra `34` byte pair and is not the original T5-CAST-2 expectation. This discrepancy is not
an implementation finding: the changed lines preserve the correct pre-revision test value and
the Task 12 contract.

The revised source lines are 75 and 50 columns, both within 100 columns. No unauthorized
deletion, move, rename, regrouping, re-indentation, reformatting, requirement gap, API-contract
violation, lifetime issue, const-correctness issue, scope expansion, or incomplete-task
dependency was found on the changed lines.

### Verification

- Reused the revision's full `.github/scripts/philios-build-all` result: Debug, Release, and
  ASan/UBSan each passed 1305/1305 tests, with no failed or not-run tests, errors, warnings,
  sanitizer reports, or clang-tidy findings.
- Direct checks confirmed the joined value and line widths above.
- `git diff --check` passed for the reviewed files.

### Verdict

**GO**

## Task 17 — Revision (developer ruling, -Wstringop-overflow repair, final review F-9) (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 17, "Final verification"

### Changes
- `tests/unit/runtime/numeric/rounding_test.cpp`: the element-wise `push_back` workaround is
  removed. The HEAD line `cases.insert(cases.end(), table.begin(), table.end());` is restored
  exactly. Added lines 316-321 (`kPrecisionCaseCount`, 84) and lines 325-328 (a comment and
  `cases.reserve(kPrecisionCaseCount);`). The diff against HEAD only adds lines.
- Added a regression test at lines 540-582: "allPrecisionCases lists every precision table case
  once, in table order". It checks the total, each element in table order (bit-exact), and the
  first and last cases.
- Cause: no plan 0005 source, header, or flag change affects this translation unit. Its inputs
  and its Release compile command match HEAD. The warning first appeared in the first `--clean`
  Release run of plan 0005. Earlier runs were incremental and didn't recompile the unchanged
  file. GCC 13 was upgraded on 2026-12-13. The evidence is in
  `plans/0005-implementation_notes.md`, in "Task 17 - Developer ruling repair of
  -Wstringop-overflow".
- No suppression was used: no pragma, `-Wno-` flag, `NOLINT`, or warning-filter change.

### Verification
- `.github/scripts/philios-build-all --clean`: `ok: true`. Debug, Release, and ASan/UBSan each
  passed 1305/1305 tests, with no failed or not-run tests, errors, warnings, or sanitizer
  reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.

This entry records the revision for the Task 17 review gate to re-check. It is not a review
verdict.

## Task 17 — Round 2 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 17, “Final verification”

### Findings

- **Medium:** `tests/unit/runtime/numeric/rounding_test.cpp:573-580`: the new endpoint checks
  invent expected field values (`3.6`, `0`, `kAway`, `4.0`, `kSmallestSubnormal`, `322`,
  `kAway`, and `0.0`) instead of deriving them from `kPrecisionF1Cases` and
  `kPrecisionBoundaryCases`, contrary to the developer's review criterion. Remove these
  redundant hard-coded endpoint checks, or compare the endpoints against references obtained
  from the source tables so every expected `PrecisionCase` comes from those tables.

The table walk at lines 549-569 otherwise checks all 84 cases against the seven source tables,
in exact table order. `cases.at(index)` makes every indexed access bounds-checked, and the two
successful `REQUIRE` checks establish the non-empty size before the later `front()` and `back()`
calls. The optional-presence check precedes the bit-exact `value_or(0.0)` comparison, so absent
and present-zero values cannot be confused.

The reserve repair is correct and its comment is accurate. `kPrecisionCaseCount` is the exact
sum of all appended table sizes; `reserve(kPrecisionCaseCount)` therefore guarantees that none
of the seven inserts reallocates. The original `cases.insert` line is restored byte-for-byte.
The diff against HEAD has 52 additions and no deletion, move, rename, regrouping,
re-indentation, or reformatting. No pragma, warning option, `NOLINT`, or warning filter was
added, and every added line is within 100 columns.

### Verification

- Fresh `.github/scripts/philios-build-all --clean release`: passed 1305/1305 tests with no
  failed or not-run tests, errors, warnings, or sanitizer reports.
- The revision record's full clean Debug, Release, and ASan/UBSan build passed 1305/1305 tests
  in every variant with no errors, warnings, skipped tests, or sanitizer reports.
- `git diff --check HEAD -- tests/unit/runtime/numeric/rounding_test.cpp`: passed.

### Verdict

**NO-GO**

## Task 17 — Revision (round 2 finding) (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 17, "Final verification"

### Changes
- `tests/unit/runtime/numeric/rounding_test.cpp`, test "allPrecisionCases lists every precision
  table case once, in table order": removed `REQUIRE(kPrecisionCaseCount == 84);` and replaced
  the eight hard-coded endpoint checks with bit-exact checks of `cases.front()` against
  `kPrecisionF1Cases.front()` and of `cases.back()` against `kPrecisionBoundaryCases.back()`
  (lines 572-584). `REQUIRE(cases.size() == kPrecisionCaseCount);` is kept. No other line
  changed. Details are in `plans/0005-implementation_notes.md`, in "Task 17 - Review round 2
  revision (2026-12-27)".

### Verification
- `.github/scripts/philios-build-all --clean`: `ok: true`. Debug, Release, and ASan/UBSan each
  passed 1305/1305 tests, with no failed or not-run tests, errors, warnings, or sanitizer
  reports.
- `.github/scripts/philios-sort-clang-tidy-output --base HEAD --new-only`: 0 findings.

This entry records the revision for the Task 17 review gate to re-check. It is not a review
verdict.

## Task 17 — Round 3 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 17, “Final verification”

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The round 2 finding is resolved. The endpoint checks now derive their expected cases from
`kPrecisionF1Cases.front()` and `kPrecisionBoundaryCases.back()` and compare every field using
the same bit-exact treatment as the complete table walk. `REQUIRE(cases.size() ==
kPrecisionCaseCount)` establishes the non-empty destination before `cases.front()` and
`cases.back()`; both source tables are non-empty fixed-size arrays. The table walk uses
`cases.at(index)`, and the destination size equals the sum of the traversed table sizes, so its
indexed access is bounds-checked and safe.

The repair remains within the developer ruling. `kPrecisionCaseCount` sums the seven source
table sizes, `reserve(kPrecisionCaseCount)` prevents reallocation during their inserts, and the
original `cases.insert` line is unchanged from HEAD. The diff contains 55 additions and no
deletions or other unauthorized changes. No pragma, warning suppression, `NOLINT`, compiler
warning option, or warning filter was added. Every added line is at most 100 columns.

### Verification

- Fresh `.github/scripts/philios-build-all --clean release`: passed 1305/1305 tests with no
  failed or not-run tests, errors, warnings, or sanitizer reports.
- Reused the revision's full clean verification: Debug, Release, and ASan/UBSan each passed
  1305/1305 tests with no failed or not-run tests, errors, warnings, sanitizer reports, or
  clang-tidy findings.
- `git diff --check HEAD -- tests/unit/runtime/numeric/rounding_test.cpp`: passed.

### Verdict

**GO**

## Task 11 — Revision reconciliation (final review Round 3 CMake findings) (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 11, "Exact mixed comparison and concatenation length check"
- **Source:** `plans/0005-final-code-review.md`, Round 3, the Low findings at
  `CMakeLists.txt:16` and `CMakeLists.txt:17` (lines over 100 columns in the T11A sanitizer
  option lists).

### Changes
- None in this reconciliation. The working tree already wrapped the `add_compile_options`
  (lines 16-19) and `add_link_options` (lines 20-23) calls one flag per line, as the final
  review recommended. This entry records that wrap as the fix for both findings. Details are in
  `plans/0005-implementation_notes.md`, in "Task 11 - Revision reconciliation for final review
  CMake finding (2026-12-27)".

### Verification
- `git diff HEAD -- CMakeLists.txt`: both calls list exactly
  `-fsanitize=address,undefined,float-cast-overflow`, `-fno-sanitize-recover=all`, and
  `-fno-omit-frame-pointer`. The last two flags are unchanged from HEAD.
- Every added line in `CMakeLists.txt` is at most 100 columns (longest: 97). The lines over
  100 columns (71, 99, 144, 184, 187) are HEAD lines 65, 86, 131, 171, and 174, not plan 0005
  additions.
- `git diff --check HEAD -- CMakeLists.txt`: passed.
- `build-asan/compile_commands.json`, regenerated after the wrap: all 58 entries carry
  `-fsanitize=address,undefined,float-cast-overflow`.

This entry records the revision for the review gate to re-check. It is not a review verdict.

## Task 11 — Round 4 (2026-12-27)

- **Confirmed plan ID:** `0005`
- **Confirmed plan path:** `plans/0005.md`
- **Selected task:** Task 11, "Exact mixed comparison and concatenation length check"

### Findings

No Critical, High, Medium, or Low findings. No revision item is required.

The final-review CMake findings are resolved. Both sanitizer option lists contain
`-fsanitize=address,undefined,float-cast-overflow`, retain the other HEAD flags unchanged, and
are wrapped with every added line at most 100 columns. All 58 regenerated ASan compile commands
contain the combined sanitizer option.

Task 11 was re-reviewed against its acceptance criteria, the approved plan, architecture
decisions, implementation notes, and project guidelines. The comparison helper follows the
five-step exact mixed-comparison contract, including its finite check, half-open conversion
guard, and single three-way result. T5-CMP-6 covers the specified bounds, fractions,
subnormals, and extremes in both operand orders. The concatenation helper checks the sum against
`max_size()` before addition or allocation and throws `std::bad_alloc`; T5-CAT-4 covers excess
and exact-boundary lengths.

All Task 11 changed lines were re-audited. The CMake replacement and wrapping are explicitly
authorized, and the helper and unit-test files are additive within Task 11's declared scope. No
unauthorized deletion, move, rename, regrouping, re-indentation, reformatting, requirement gap,
API-contract violation, RAII or lifetime issue, const-correctness issue, guideline deviation,
scope expansion, or reliance on incomplete unrelated work was found.

### Verification

- Fresh `.github/scripts/philios-build-all` full run: passed. Debug, Release, and ASan each
  passed 1305/1305 tests, with no failed or not-run tests, errors, warnings, or sanitizer
  reports.
- The build reported no clang-tidy findings.
- `git diff --check` passed for the reviewed Task 11 files.

### Verdict

**GO**
