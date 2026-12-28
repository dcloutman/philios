# Plan 0005 Implementation Security Review

**Plan:** 0005 (`plans/0005.md`)
**Tasks record:** `plans/0005-implementation-tasks.md`
**Implementation notes:** `plans/0005-implementation_notes.md`
**Code review log:** `plans/0005-code_review.md`

Preflight: the `tasks` gate (`.github/scripts/philios-extract-verdicts --gate tasks 0005`) passed before the audit. All 17 tasks have a latest task review of GO. This report was not produced by reading the task record.

Scope: the C++ files that plan 0005 modified or created, as listed in the implementation notes and the Task entries. The areas audited were the numeric helpers (`src/runtime/numeric/conversion.*`, `comparison.*`), the lexer, token, and error changes (`src/frontend/lexer/`, `src/common/errors.hpp`), the AST node additions and iterative destructors (`src/frontend/ast/ast.cpp`, `ast.hpp`), the evaluator (`src/runtime/evaluator/evaluate.cpp`, `execution_context.*`), the parser nesting and height rules (`src/frontend/parser/parser.cpp`), the semantic validator if/while state merging (`src/analysis/semantic_analyzer/validator.cpp`), and the CLI fixture generator and interrupt test (`tests/cli/run_case.cmake`, `tests/unit/cli/interrupt_test.cpp`).

Out of scope and not modified by this review: `.github/agents/implementation-loop.agent.md` and `plans/0006.md`, which the developer changed before this run.

## Round 1

Audit categories checked: buffer overflows; use-after-free; dangling references and views; integer overflow and underflow; uninitialized memory; race conditions; untrusted input handling.

Key observations (no findings):
- Float-to-integer casts and `compareIntegerToFloat` are range-guarded before conversion. `Float::create` rejects non-finite values, so the throw in that comparison is not reachable from user input.
- Concatenation computes the combined length and checks the limit before `reserve` or allocation.
- Environment and scope state used by `if`, `while`, and ternary evaluation is held by owning copies. The validator's if and while merges copy state maps rather than holding references into them. Their recursion is bounded by the parser nesting limit of 256.
- The lexer guards `tokens.back()` with an emptiness check before the negative-literal context test. The `indentStack` pop loop cannot pop the base level.
- The AST iterative destructors (`pushOntoWorklist`/`destroyWorklist`) move child links out before destruction, so deep trees do not recurse.
- Recursion depth is bounded by `kMaxCallDepth` (1000), `kMaxEvalDepth` (10000), and `kMaxParseNesting` (256), with RAII restoration of counters on every exit path.
- Native stack use for the new IfStmt, WhileStmt, and CastExpr frames at the evaluation depth limit is covered by the deep-nesting CLI cases (`deep_unwind_return`, `deep_unwind_error`, `while_nesting`, `cast_nesting`, `if_nesting`, `bound_nesting`) that the implementation notes record as passing in the ASan build with no sanitizer reports. This review did not re-run them.
- `SIGINT` handling for infinite `while` loops follows the developer-accepted decision in plan 0005 §4.7 and §6.2. Cooperative cancellation is not added. This is accepted design risk, not a memory-safety defect.

Limits of this review: no build or sanitizer run was performed here. Under the agent rules, only the gate script may be run, so the audit is static, supplemented by the developer's recorded verification results.

Findings: None.

Re-checked findings: None (first round).

Blockers: None.

Verdict: GO

## Round 2

**Plan:** 0005 (`plans/0005.md`)
**Report:** `plans/0005-security_review.md`
**Trigger:** the change set changed after round 1. Line-break-only revisions were made in `src/runtime/evaluator/evaluate.cpp`, `src/runtime/numeric/conversion.cpp`, `tests/unit/cli/interrupt_test.cpp`, `tests/unit/analysis/semantic_analyzer/validator_test.cpp`, `tests/unit/runtime/evaluator/evaluate_test.cpp`, `tests/unit/frontend/ast/ast_test.cpp`, and `tests/unit/frontend/parser/parser_test.cpp`. Task 17 changed `tests/unit/runtime/numeric/rounding_test.cpp` from `insert` to a `push_back` loop. The whole plan 0005 C++ change set was re-audited, with focus on those lines.

Excluded from scope: `.github/agents/implementation-loop.agent.md` and `plans/0006.md`, which are the developer's edits. They were not read for this review and were not modified.

Preflight: the `tasks` gate passed. Round 1 was read. It had no open findings, so there was nothing to re-check.

Audit categories checked: buffer overflows; use-after-free; dangling references and views; integer overflow and underflow; uninitialized memory; race conditions; untrusted input handling.

Files reviewed in this round:
- `src/runtime/numeric/conversion.cpp` and `comparison.cpp`, read in full. Their buffers are sized for the worst case: 20 bytes for `INT64_MIN`, and 384 bytes for `DBL_MAX` and the smallest subnormal. Float-to-integer conversion is range-checked before the cast.
- `src/runtime/evaluator/evaluate.cpp`, read in full. Concatenation checks the length against `max_size()` before `reserve`. Depth is bounded by `EvaluationDepthGuard` (10000) and `CallDepthGuard` (1000), with RAII restoration.
- `src/runtime/evaluator/execution_context.*`, depth guards: no findings.
- `src/frontend/ast/ast.cpp`, destructors and `detachChildren` for IfStmt, WhileStmt, ConditionalExpr, CastExpr, and BoundStmt. Children are moved onto the worklist before destruction, so there is no unbounded recursion.
- `src/frontend/parser/parser.cpp`, lines 106–186 and 250–390, and the ternary at 514–540. `peek()` throws `InternalError` rather than reading past the token span. Every recursive path I checked goes through `enterNesting` (block, suite, ternary, call, unary, and binary operators). The if and while suite recursion goes through `parseBlock`, so it is bounded by the 256-level nesting limit. The `elseif` loop is iterative.
- `src/frontend/lexer/lexer.cpp` and `integer_literal.cpp`: negative-literal guard, indent stack, and numeric literal overflow. No findings.
- `src/analysis/semantic_analyzer/validator.cpp`, if and while state merges and name-view keys. Maps are copied by value, and string views point to AST-owned names. No findings.
- `tests/unit/runtime/numeric/rounding_test.cpp`, Task 17 `push_back` loop. No findings.
- `tests/unit/cli/interrupt_test.cpp`: a test-only, hidden (`[.]`) fork-based case. The child restores `SIGINT` to `SIG_DFL` and unblocks it before running the interpreter. The product installs no signal handler, and `src/cli/standard_output.cpp` only sets `SIGPIPE` to `SIG_IGN`. The `EINTR` retry loops are correct. No findings.

Line-break-only revisions: a targeted review found that the changed lines are formatting-only. They do not alter any bounds check, ownership transfer, lifetime, or error path that was reviewed in round 1.

Observations (not findings):
- `src/runtime/evaluator/evaluate.cpp`, `computeArithmetic`: the `throwArithmeticError` lambda is not marked `[[noreturn]]`, so the Remainder branch falls through lexically to `case Divide:` after the call. Execution cannot reach that fallthrough, because the lambda always throws. This is a code-clarity or `-Wimplicit-fallthrough` point, not a security defect, so it is not recorded as a finding.
- The interrupt test depends on a single-threaded test process at fork time. This is stated in the test's own comment. It is test-only and is not reachable from the product.

Limits of this review: static reading only. No build, sanitizer, or test run was performed by this agent, because the agent rules allow only the gate script to run. The deep-nesting ASan results in the implementation notes are developer-recorded and were not re-run.

Findings: None.

Re-checked findings: None (no open findings in round 1).

Blockers: None.

Verdict: GO

## Round 3

**Plan:** 0005 (`plans/0005.md`)
**Report:** `plans/0005-security_review.md`
**Tasks record:** `plans/0005-implementation-tasks.md`
**Trigger:** the change set changed after round 2. Task 17 changed `tests/unit/runtime/numeric/rounding_test.cpp`. Task 11 changed the sanitizer option lists in `CMakeLists.txt`.

Preflight: `.github/scripts/philios-extract-verdicts --gate tasks 0005` passed (`pass: true`, `reasons: []`). Round 2 was read. It had no open findings, so there was nothing to re-check.

Tooling: the review was static. Bash was used only for read-only git and the gate script. A read-only grep of `build-asan/CMakeCache.txt` confirmed the compiler (`/usr/bin/c++`) and `PHILIOS_SANITIZE=ON`. No build, test, or sanitizer run was performed by this agent.

Audit categories checked: buffer overflows; use-after-free; dangling references and views; integer overflow and underflow; uninitialized memory; race conditions; untrusted input handling.

Files reviewed in this round (git diff, read-only):
- `tests/unit/runtime/numeric/rounding_test.cpp`, lines 316–320 (`kPrecisionCaseCount`), 327–329 (`cases.reserve`), and 542–586 (new regression test). The count is a constant `std::size_t` sum of the sizes of constexpr `std::array` tables, so it cannot overflow. `reserve` is called once before the `insert` calls, so it does not change behavior. The regression test indexes with `cases.at(index)`, which throws rather than reading out of bounds. `front()` and `back()` are used only on non-empty constexpr arrays. The `bitsOf` comparisons avoid undefined behavior from floating-point `==` on NaN. The `std::optional` `value_or` calls are defined for empty optionals.
- `CMakeLists.txt`, lines 15–23. The wrapped lines carry the same flags as before, plus `float-cast-overflow`. The compiler is GCC or Clang; both accept this sanitizer name. `-fno-sanitize-recover=all` keeps the check fatal. This adds detection of out-of-range float-to-integer conversions. It does not add any new code path to the product.
- `CMakeLists.txt`, lines 76–80 (`t5_while_3_interrupt`). The test-case name is passed as one argument, so no shell or argument splitting occurs. The timeout is 10 seconds.

Observations (not findings):
- The `float-cast-overflow` check is now fatal in the ASan build. Round 2 confirmed that the product's float-to-integer conversions are range-checked before the cast, so this check should not fire on valid input. If it fires, it indicates a real undefined-behavior path that the review would have to record.

Findings: None.

Re-checked findings: None (no open findings in round 2).

Blockers: None.

Verdict: GO

## Round 4

**Plan:** 0005 (`plans/0005.md`)
**Report:** `plans/0005-security_review.md`
**Tasks record:** `plans/0005-implementation-tasks.md`
**Trigger:** final implementation security review after all 17 tasks, including the Task 16 revisions in `plans/0005-implementation_notes.md` and the "Developer decisions - 2026-12-27 (final gate)" section. Per the developer's binding scope, the stringop fix in `tests/unit/runtime/numeric/rounding_test.cpp` and the `docs/sitemap.xml` control-flow entry were not raised, and `.github/**` and `plans/0006.md` were excluded.

Preflight: `.github/scripts/philios-extract-verdicts --gate tasks 0005` passed (`pass: true`, `reasons: []`). The plan ID `0005` and plan path `plans/0005.md` match the handoff. Round 3 had no open findings, so there was nothing to re-check.

Tooling: the review was static. Bash was used only for read-only Git, read-only `grep`, and the gate script. No build, test, sanitizer, or network operation was performed, and no scratch files were created.

Audit categories checked: buffer overflows; use-after-free; dangling references and views; integer overflow and underflow; uninitialized memory; race conditions; untrusted input handling.

Files reviewed in this round:
- `src/runtime/evaluator/evaluate.cpp`: depth guards, concatenation length checks, owning copies, constant checks, cast and arithmetic paths. No defects.
- `src/runtime/environment/environment.cpp`, `Environment::assign`: re-checks constness at write time, so the RHS evaluation in AssignStmt has no time-of-check/time-of-use gap.
- `src/runtime/numeric/{rounding,conversion,comparison}.{cpp,hpp}`: fixed-capacity buffers, precision clamped to ±400, float-to-integer casts range-checked before conversion, `to_chars` results handled. No defects.
- `src/frontend/lexer/{lexer,token,integer_literal,float_literal}.*`, `errors.hpp`: all byte access is bounds-checked through `peek()`, the indentation stack base cannot be popped, and literal overflow is rejected. No defects.
- `src/frontend/parser/parser.cpp`: `peek()` throws on an out-of-range index. Every recursive path (blocks, groups, calls, ternary, cast and `!`/`-` prefix chains, the negated exponent) calls `enterNesting` or `checkExpressionHeight`, which bounds recursion depth. The loop-built left-associative binary chains are limited by the same height check. No defects.
- `src/frontend/ast/ast.{hpp,cpp}`: destruction is iterative through the intrusive worklist (`pushOntoWorklist`, `destroyWorklist`), so a deep tree cannot exhaust the stack on destruction. No defects.
- `src/analysis/semantic_analyzer/validator.cpp`: `string_view` keys refer to AST-owned names, which outlive validation. Scope release and the if/while constant-state merge are consistent, the duplicate-name check prevents outer-name shadowing, and an `InternalError` guards any missed lookup. Any validator error would be a correctness issue, not a memory-safety issue, because the runtime re-check backstops it. No defects.
- `tests/unit/cli/interrupt_test.cpp`: the directory comes from `mkdtemp` (mode 0700), and the file is opened with `O_CREAT|O_TRUNC|O_CLOEXEC` inside it, so there is no symlink race. The child resets SIGINT to `SIG_DFL` and unblocks it before running the CLI. The test is fork-based and test-only.
- `CMakeLists.txt`: adds `float-cast-overflow` to the sanitizer lists, and adds `t5_while_3_interrupt` with a 10-second timeout. The test name is passed as a single argument.
- `tests/cli/run_case.cmake`: new fixture generators that write only to the case's own file in a test directory, using `string(REPEAT)` and `math(EXPR)` over bounded integers. No defects.

Observations (not findings):
- The `throwArithmeticError` lambda in `computeArithmetic` is not `[[noreturn]]`. The Remainder branch falls through lexically to `case Divide`, but the lambda always throws, so no path reaches the fallthrough. This is a maintainability note only.
- Deep-nesting and ASan results in the implementation notes are developer-recorded and were not re-run.

Findings: None.

Re-checked findings: None (no open findings in round 3).

Open findings requiring revision: None.

Blockers: None.

Verdict: GO
