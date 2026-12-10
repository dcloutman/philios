# Code Review — Plan 0004

## Task 1 — Round 1 (2026-12-05)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 1, “Lexer: `Float` literals and rounding reserved words”

### Findings

No Critical, High, Medium, or Low findings.

The implementation satisfies the Task 1 scope and acceptance criteria. The changed and new lexer, token, unit-test, CLI-registration, and fixture files were audited against the approved plan, architecture decisions, task record, implementation notes, `AGENTS.md`, `docs/language_rules.md`, and the C++ style guide. No unauthorized deletion, movement, renaming, regrouping, re-indentation, reformatting, API-contract violation, lifetime issue, const-correctness issue, or unrelated-task dependency was found.

### Non-blocking developer question

As already recorded, plan §4.4/§5.1 does not define diagnostic precedence when one literal violates multiple rules at the same location, such as `-00.0`. The implemented order is shape, leading zero, fraction digit, identifier, negative zero, range. This review does not block on that pending language-behavior question.

### Verification

- `cmake --build build-asan --clean-first`: passed.
- `cmake --build build`: passed.
- `ctest --test-dir build --output-on-failure`: passed, 690 tests.
- `ctest --test-dir build-asan --output-on-failure`: passed, 690 tests; no sanitizer failure.
- `cmake --build build-tidy`: passed with no diagnostics.
- `git diff --check` for Task 1 files: passed.

### Verdict

**GO**

## Task 4 - Round 1 (2026-12-06)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 4, `Object model: Float class, value(), and type checks of Float values`

### Findings

No Critical, High, Medium, or Low findings.

The implementation satisfies the Task 4 scope and acceptance criteria. All listed source and test files, including the untracked `float_object.hpp` and `float_object.cpp`, were audited. No unauthorized deletion, movement, renaming, regrouping, re-indentation, reformatting, API-contract violation, lifetime issue, const-correctness issue, or unrelated-task dependency was found.

### Verification

- `cmake --build build-asan --clean-first`: passed.
- The ASan suite passed 689 of 690 tests. Only the documented flaky `t_parse_5_long_line` timeout failed; it also timed out on a targeted retry and a full-suite retry. `philios_tests`, including all Task 4 unit tests, passed with no sanitizer report.
- `git diff --check` for Task 4 files: passed.

### Verdict

**GO**



## Task 2 - Round 1 (2026-12-06)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 2, `Float` as a declared type

### Findings

No Critical, High, Medium, or Low findings.

The implementation satisfies the Task 2 scope and acceptance criteria. All Task 2 source, test, CLI registration, and untracked fixture changes were audited. The changes preserve exact declared-type matching, nullable handling, existing non-declarable types, and the required validator runtime masks. No unauthorized deletion, movement, renaming, regrouping, re-indentation, reformatting, API-contract violation, lifetime issue, const-correctness issue, or dependency on incomplete unrelated tasks was found.

### Verification

- `cmake --build build-asan --clean-first`: passed.
- Parallel ASan suite: all tests passed except the documented flaky `t_parse_5_long_line` timeout.
- `ctest --test-dir build-asan --rerun-failed --output-on-failure`: passed, 1/1.
- Task 2 unit filter: passed, 14 test cases and 250 assertions.
- `git diff --check` for Task 2 tracked files and whitespace checks for its untracked fixtures: passed.

### Verdict

**GO**


## Task 3 - Round 1 (2026-12-06)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 3, `Float` literals from AST through evaluation

### Findings

- **Low - `src/frontend/ast/ast.cpp:68-69`:** The completed implementation still labels the `FloatLiteral` members as a "task 3 stub" and states that `FloatLiteral::evaluate` is a stub. `FloatLiteral::evaluate` is now fully implemented in `evaluate.cpp`, so this comment is stale and incorrectly describes the implementation state. Remove the stub label and the false statement, while retaining any useful description of the final AST members.

No Critical, High, or Medium findings. No unauthorized deletion, movement, renaming, regrouping, re-indentation, or reformatting was found in the Task 3 changes. The implementation otherwise satisfies the declared scope, API, lifetime, const-correctness, and acceptance requirements.

### Verification

- `cmake --build build-asan --clean-first`: passed.
- Full ASan/UBSan suite: 712/713 passed; only the documented flaky `t_parse_5_long_line` timed out.
- Targeted rerun of `t_parse_5_long_line`: passed.
- `philios_tests` and all Task 3 CLI cases passed.
- `git diff --check` for Task 3 tracked files: passed.

### Verdict

**NO-GO**


## Task 3 - Round 2 (2026-12-06)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 3, `Float` literals from AST through evaluation

### Findings

No Critical, High, Medium, or Low findings.

The Round 1 Low finding is resolved. `src/frontend/ast/ast.cpp` now accurately states that `FloatLiteral` stores its value and has no children, with no stale stub claim. The revision changed no code, and no regression or unauthorized scope change was found in Task 3.

### Verification

- `cmake --build build-asan -j "$(nproc)"`: passed.
- ASan/UBSan suite: 712/713 passed. Only the documented unrelated flaky `t_parse_5_long_line` timeout failed; its targeted retry also timed out. `philios_tests` and all Task 3 CLI cases passed with no sanitizer report.
- `git diff --check` for Task 3 tracked files: passed.

### Verdict

**GO**


## Task 5 - Round 1 (2026-12-06)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 5, `Rounding core`

### Findings

- **High - `src/runtime/numeric/rounding.cpp:179-230`:** `roundToPrecision` is declared `noexcept`, but it allocates through three `std::string` objects and performs throwing operations including `reserve`, `append`, `substr`, and `insert`. An allocation failure therefore calls `std::terminate` instead of reaching the interpreter exception boundary, violating the `noexcept` API contract, the project rule that resource exhaustion must be caught at `main`, and the plan requirement to round in bounded buffers. Revise the digit rounding and reconstruction to use fixed-capacity bounded storage and checked indices, with no potentially throwing operation on the `noexcept` path.

No unauthorized deletion, movement, renaming, regrouping, re-indentation, or reformatting was found. The precision clamp, integer range guards before casts, digit-rounding decisions, `to_chars` source-buffer capacity, and implementation ban on `<cfenv>` otherwise conform to Task 5.

### Verification

- `cmake --build build-asan --clean-first`: passed.
- ASan/UBSan suite: 712/713 passed; only the documented flaky `t_parse_5_long_line` timed out.
- Targeted rerun of `t_parse_5_long_line`: passed.
- `philios_tests`, including all Task 5 rounding tests, passed.
- `git diff --check` for Task 5 files: passed.

### Verdict

**NO-GO**

## Task 5 - Round 2 (2026-12-06)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 5, `Rounding core`

### Findings

No Critical, High, Medium, or Low findings.

The Round 1 High finding is resolved. `roundToPrecision` now uses fixed-capacity `BoundedText` storage with checked appends, zero filling, truncation, and carry insertion. The capacity calculations cover the source digits, sign, decimal point, up to 400 padding zeros, and carry digit. All indices and prefix removals are bounded by previously computed string-view sizes. No allocating `std::string` operation, throwing `substr`, or other potentially throwing operation remains on the `noexcept` rounding paths. Rounding behavior, overflow handling, and Task 5 scope remain unchanged.

### Verification

- `cmake --build build-asan -j "$(nproc)"`: passed.
- ASan/UBSan suite: 712/713 passed. Only the documented unrelated flaky `t_parse_5_long_line` timeout failed; two isolated retries also timed out. The aggregate `philios_tests` passed with no sanitizer report.
- Task 5 rounding unit tests under ASan: passed, 14 test cases and 1352 assertions.
- `cmake --build build-tidy -j "$(nproc)"`: passed with no clang-tidy findings.
- `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure`: passed, 713/713.
- `git diff --check` for Task 5 files: passed.

### Verdict

**GO**


## Task 6 - Round 1 (2026-12-07)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 6, `round()` and `round_banker()` from AST through evaluation

### Findings

No Critical, High, Medium, or Low findings.

The implementation satisfies Task 6 scope and acceptance criteria. The statement form `round(1.5)` is authorized by plan section 4.7.1, which adopts every existing pseudo-function rule, and by the existing pseudo-function reference allowing pseudo-calls as statements. Error kinds, messages, locations, evaluation order, depth guards, iterative destruction, and exhaustive enum handling conform to the plan. All Task 6 tracked changes and 39 untracked CLI fixtures were audited; no existing test weakening or unauthorized deletion, movement, renaming, regrouping, re-indentation, or reformatting was found.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- ASan/UBSan suite: 751/752 passed; only the documented flaky `t_parse_5_long_line` timed out.
- Targeted rerun of `t_parse_5_long_line`: passed.
- `philios_tests` and all Task 6 CLI cases passed with no sanitizer report.

### Verdict

**GO**


## Task 7 - Round 1 (2026-12-07)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 7, `Object model: Integer::value()`

### Findings

- **Low - `src/runtime/object_model/integer.hpp:39`:** The added documentation line is 108 columns, exceeding the C++ style guide 100-column limit. Reflow the sentence without changing its content.

No Critical, High, or Medium findings. The accessor has the required public, `[[nodiscard]]`, `const`, and `noexcept` contract, returns the private stored value by value, and leaves the constructor, `equals`, and `exitStatus` unchanged. The tests cover the required values and API properties. No unauthorized deletion, movement, renaming, regrouping, re-indentation, reformatting, lifetime issue, or unrelated-task dependency was found.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- ASan/UBSan suite: 751/752 passed. Only the documented flaky `t_parse_5_long_line` timed out; its targeted retry also timed out. `philios_tests`, including all Task 7 tests, passed with no sanitizer report.
- `git diff --check` for Task 7 files: passed.

### Verdict

**NO-GO**

## Task 7 - Round 2 (2026-12-07)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 7, `Object model: Integer::value()`

### Findings

No Critical, High, Medium, or Low findings.

The Round 1 Low finding is resolved. The `Integer::value()` documentation in
`src/runtime/object_model/integer.hpp` is now reflowed within the 100-column limit. The wording,
API, implementation, and tests are unchanged, and no regression or unauthorized scope change was
found.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- ASan/UBSan suite: 751/752 passed. Only the documented unrelated flaky
  `t_parse_5_long_line` failed; its targeted retry passed.
- `git diff --check` and the 100-column check for all Task 7 files: passed.

### Verdict

**GO**



## Task 8 - Round 1 (2026-12-07)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 8, `round_float()` and `round_float_banker()` from AST through evaluation

### Findings

No Critical, High, Medium, or Low findings.

The implementation satisfies Task 8 scope and acceptance criteria. Error kinds, messages, and locations conform to plan section 5 and the developer arity-message decision. Precision uses `Integer::value()` and `roundToPrecision(value, tieRule, precision)`, including extreme and negative precision. Evaluation order, owning lifetimes, zero normalization, depth guards, static types, and module-level rejection are correct. All listed tracked changes and 29 untracked CLI fixtures were audited; no unauthorized deletion, movement, renaming, regrouping, re-indentation, reformatting, or unrelated scope change was found.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- ASan/UBSan suite: 780/781 passed; only the documented flaky `t_parse_5_long_line` timed out. Its targeted rerun passed.
- `philios_tests` and all Task 8 CLI cases passed with no sanitizer report.
- `git diff --check` for Task 8 tracked files: passed.

### Verdict

**GO**


## Task 6 - Round 2 (2026-12-07)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 6, `round()` and `round_banker()` from AST through evaluation

### Findings

No Critical, High, Medium, or Low findings.

The revision is correct, test-only, and complete. The parser unit test now checks the exact
`pseudo-call requires exactly one argument` message for both pseudo-functions in statement,
`return`, and `typeof(...)` contexts across all covered wrong arities. The four Task 6 CLI
wrong-arity cases now pin the same exact message while preserving class, location, and status.
The trailing-comma behavior is unchanged. No source change, test weakening, unrelated scope
change, or unauthorized deletion, movement, reformatting, or regrouping was found.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- ASan/UBSan suite: 780/781 passed; only the documented flaky `t_parse_5_long_line` timed out. Its targeted retry passed.
- Revised parser test: passed, 61 assertions.
- Four revised CLI cases: passed, 4/4.
- `git diff --check` for the revised tests and task record: passed.

### Verdict

**GO**

## Task 9 - Round 1 (2026-12-07)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 9, `Part 1 completion check`

### Findings

No Critical, High, Medium, or Low findings.

Sections 9.1 through 9.5 and every Part 1 row of section 5 are covered with the required test class, location, exit status, stdout, and specified message. The Task 6 arity-message gap is resolved. The only changed existing expectations are the three plan-authorized PF-1 updates; all other test changes add Part 1 coverage or its required long-float fixture mode. Task 9 changed no source or test file itself.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed without warnings.
- Debug suite: 781/781 passed.
- ASan/UBSan suite: 780/781 passed initially; only the documented flaky `t_parse_5_long_line` failed, and its targeted rerun passed. No sanitizer report occurred.
- `cmake --build build-tidy -j "$(nproc)"`: passed with no clang-tidy findings.
- Tidy configuration suite: 781/781 passed.
- `git diff --check` for all changed tracked tests: passed.

### Verdict

**GO**

## Task 10 - Round 1 (2026-12-07)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 10, `Lexer: operator tokens, MinusMinus, new negative-literal positions`

### Findings

No Critical, High, Medium, or Low findings.

The lexer implements maximal munch for `**` and `MinusMinus`, checks comments before `Slash`,
and safely handles operators at end of input. The negative-literal contexts exactly match plan
section 4.8.2, and lexical and syntax diagnostics match section 5. The only changed existing
expectations in Task 10 are the two AC-2 updates. The 100,000-dash path is iterative and linear,
with no recursion or rescanning. The developer-authorized `long_line` timeout change to 90
seconds was accepted. No unauthorized deletion, movement, renaming, regrouping, re-indentation,
or reformatting was found.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- `build`: build passed; single full gate passed, 793/793 tests.
- `build-asan`: build passed; single full gate passed, 793/793 tests, with no sanitizer report.
- `build-tidy`: build passed with no clang-tidy findings; single full gate passed, 793/793 tests.
- No test was excluded or rerun.
- `git diff --check` for the Task 10 tracked files: passed.

### Verdict

**GO**


## Task 11 - Round 1 (2026-12-07)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 11, `Grouping parentheses and the expression tree-height rule`

### Findings

No Critical, High, Medium, or Low findings.

The implementation satisfies Task 11 scope and acceptance criteria. Groups create no AST node, call and pseudo-call parentheses remain distinct, malformed-group diagnostics and locations match the plan, and block level plus bottom-up expression height is enforced at the required tokens. The existing top-down nesting checks remain in place, including bounded rejection of 100,000 opening parentheses. The parser, test additions, CLI driver modes, registrations, and all Task 11 fixtures were audited. Existing CLI behavior is preserved, and no unauthorized expectation change, deletion, movement, renaming, regrouping, re-indentation, reformatting, API-contract violation, lifetime issue, or unrelated-task dependency was found.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- `build`: build passed; the single full gate passed, 826/826 tests.
- `build-asan`: build passed; the single full gate passed, 826/826 tests, with no sanitizer report.
- `build-tidy`: build passed with no clang-tidy findings; the single full gate passed, 826/826 tests.
- No test was excluded or rerun.
- `git diff --check` for the Task 11 tracked files: passed.

### Verdict

**GO**

## Task 13 - Round 1 (2026-12-07)

- **Confirmed plan ID:** 0004
- **Confirmed plan path:** plans/0004.md
- **Selected task:** Task 13, Arithmetic core

### Findings

No Critical, High, Medium, or Low findings.

The implementation satisfies Task 13 scope and acceptance criteria. Wrapping arithmetic uses
uint64_t bit patterns, all exceptional remainder and division cases are checked before the C++
operation, and power loops are bounded. The negative Integer exponent clamp is exactly -1100,
as required and justified by plan section 4.8.5 because a base magnitude of at least 2 rounds to
zero at exponents at or below that bound. Float operations enforce the required zero-divisor and
finite-result rules. The core is noexcept, non-allocating, and independent of the AST and object
model, with no floating-point environment, errno, floating-point flag, unsafe float-to-integer
cast, or signed overflow path. Tests cover the plan values and boundary cases. All three Task 13
files are new, so there are no unauthorized deletions, moves, renames, regrouping, re-indentation,
or reformats of existing lines.

### Verification

- cmake --build build-asan --clean-first: passed.
- build: 826/826 passed, 0 failed.
- build-asan: 826/826 passed, 0 failed; no sanitizer report.
- build-tidy: 826/826 passed, 0 failed; build passed with no clang-tidy findings.
- Each gate used exactly one mandated full parallel ctest run after its mandated parallel build,
  with no timeout, exclusion, or rerun.
- git diff --check and the 100-column check for Task 13 files: passed.

### Verdict

**GO**

## Task 12 - Round 1 (2026-12-07)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 12, `+`, `-`, `*`, `/`, `%` from AST through evaluation

### Findings

- **Low - `src/runtime/evaluator/evaluate.cpp:164`:** The newly added `integerRemainder` declaration is 101 columns, exceeding the C++ style guide 100-column limit. Reflow the declaration without changing behavior.

No Critical, High, or Medium findings. Precedence, left associativity, tree-height enforcement and locations, operand checks, left-before-right evaluation, error classes and locations, Task 13 core use, Integer versus Float results, `StaticTypeKind::IntegerOrFloat`, and bounded parser, validator, and evaluator recursion conform to the plan. The four AC-2 registration changes and the corrected T2-LEX-3 comment are authorized; no other existing expectation was changed by Task 12. No unauthorized deletion, movement, renaming, regrouping, re-indentation, reformatting, API-contract violation, or lifetime issue was found.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- `build`: build passed; the single full gate passed, 938/938 tests, 0 failed.
- `build-asan`: build passed; the single full gate passed, 938/938 tests, 0 failed, with no sanitizer report.
- `build-tidy`: build passed with no clang-tidy findings; the single full gate passed, 938/938 tests, 0 failed.
- No test was excluded or rerun, and no ctest timeout was added.
- `git diff --check` for the Task 12 tracked files: passed.

### Verdict

**NO-GO**

## Task 12 - Round 2 (2026-12-07)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 12, `+`, `-`, `*`, `/`, `%` from AST through evaluation

### Findings

No Critical, High, Medium, or Low findings.

The Round 1 Low finding is resolved. The `integerRemainder` result declaration in
`src/runtime/evaluator/evaluate.cpp` is now split across lines within the 100-column limit. The
revision changes no behavior, and no regression or unauthorized scope change was found in Task 12.

### Verification

- `cmake --build build-tidy -j "$(nproc)"`: passed with no clang-tidy findings.
- Full `build-tidy` suite: 938/938 passed, 0 failed (100%).
- `git diff --check` and the 100-column check for Task 12 files: passed.

### Verdict

**GO**


## Task 14 - Round 1 (2026-12-08)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 14, `**` from AST through evaluation

### Findings

- **High - `build-asan`, test `t_parse_4_deep_well_formed`:** The mandatory single full ASan gate failed because the interpreter timed out after 10 seconds. The gate passed 983 of 984 tests. Under the strict gate rule, no rerun can replace this result. Diagnose and revise the timeout or performance behavior as authorized by the project requirements, then run a new review round.
- **Medium - `tests/cli/cli_cases.cmake:2386-2409`:** The four negative-literal-base CLI cases pin only one half of the required DQ-18 diagnostic. The plan and task record require the section 5.2 message text for these CLI cases. CMake can preserve the semicolon: escape `CASE_MESSAGE` before appending `-DEXPECT_MESSAGE`, as the same harness already does for `CASE_ARGS`, and register the complete message in every affected case. Keep the unit tests that pin the complete message.
- **Low - `src/frontend/parser/parser.cpp:924,930`:** The Task 14 additions are 101 and 113 columns, exceeding the C++ style guide 100-column limit. Reflow the negative-literal condition and the diagnostic construction without changing text or behavior.

No unauthorized deletion, movement, renaming, regrouping, re-indentation, reformatting, or existing expectation change was found in Task 14. Apart from the findings above, right associativity, precedence, negative-literal-base location, tree-height enforcement, bounded chain parsing, result classes, error locations, and left-to-right evaluation conform to the plan.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- `build`: build passed; the single full gate passed 984/984, 0 failed.
- `build-asan`: build passed; the single full gate passed 983/984, 1 failed. The failure was `t_parse_4_deep_well_formed`, which timed out. No rerun was performed.
- `build-tidy`: build passed with no clang-tidy findings; the single full gate passed 984/984, 0 failed.
- Each gate used `ctest --test-dir <dir> -j "$(nproc)" --output-on-failure` with no added timeout, exclusion, or rerun.
- `git diff --check` for the Task 14 tracked files passed.

### Verdict

**NO-GO**

## Task 14 - Round 2 (2026-12-08)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 14, `**` from AST through evaluation

### Findings

No Critical, High, Medium, or Low findings.

All three Round 1 findings are resolved. The developer-authorized `generated_mode_regex` gives 90 seconds to exactly the generated-input modes listed in the implementation notes, including the specified `_module`, `_double`, and `_after` forms; every other mode retains the 10-second default. The four negative-literal-base CLI cases pin the complete diagnostic with `\;`, and the Task 14 parser additions are reflowed within 100 columns. No regression, unauthorized scope change, API-contract violation, lifetime issue, const-correctness issue, or unrelated-task dependency was found.

### Verification

- `build`: build passed; the single full gate passed 984/984, 0 failed.
- `build-asan`: build passed; the single full gate passed 984/984, 0 failed, with no sanitizer report. `t_parse_4_deep_well_formed` passed in 2.36 seconds.
- `build-tidy`: build passed with no clang-tidy findings; the single full gate passed 984/984, 0 failed.
- Each gate used `ctest --test-dir <dir> -j "$(nproc)" --output-on-failure` with no added timeout, exclusion, or rerun.
- `git diff --check` for the Task 14 tracked files passed.

### Verdict

**GO**

## Task 15 — Round 1 (2026-12-08)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 15, “Unary minus from AST through evaluation”

### Findings

- **Medium — `src/frontend/parser/parser.cpp:373-382`, `:456-465`, `:503-512`:**
  `MinusMinus` is not remapped to the mandatory DQ-21/DQ-22 diagnostic at every parser
  position. In particular, after a completed call or pseudo-call argument, these loops pass the
  token directly to `expect(RightParen, "expected ) after arguments")`. A program containing
  `return f(1--2)` therefore reports `expected ) after arguments` at the `--`, rather than
  `-- is not an operator; put a space between the two - signs`. Similar uncovered routes remain
  at expression-statement terminators and other parser contexts. This violates the requirement
  that a `MinusMinus` token **anywhere** always receives the accepted DQ-21 message. Ensure every
  syntax-error route that can encounter `MinusMinus` checks/remaps it (preferably through a
  centralized mechanism), while preserving existing diagnostics for other tokens. Add parser and
  CLI regression coverage for `--` after a completed argument and other previously uncovered
  contexts.

No unauthorized deletion, movement, renaming, regrouping, re-indentation, reformatting, or
restructuring attributable to Task 15 was found. The two known stale comments above the
T2-LEX-3 and T3-LEX-5 CLI blocks remain untouched as required.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- Debug suite: 1075/1075 passed.
- ASan/UBSan suite: 1075/1075 passed with no sanitizer report.
- clang-tidy build and suite: passed; 1075/1075 tests.
- `git diff --check` for Task 15 tracked files: passed.
- Independent DQ-21 probe `return f(1--2)`: reproduced the incorrect message above.

The iterative prefix parsing, 256-level bounds, missing-operand locations, DQ-19 behavior,
operand diagnostics, AC-2 updates, exhaustive `UnaryOperator` switches without `default:`,
wrapping integer negation without C++ unary `-` on `std::int64_t`, and Float zero
normalization otherwise conform to Task 15.

### Verdict

**NO-GO**

## Task 15 — Round 2 (2026-12-08)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 15, “Unary minus from AST through evaluation”

### Findings

No Critical, High, Medium, or Low findings.

The Round 1 Medium finding is resolved. `ParserImpl::expect()` now remaps every mismatched
`MinusMinus` token to the required DQ-21 message, and the remaining direct parser routes that
report a reached `MinusMinus` token call `rejectMinusMinus()` first. The added parser coverage
exercises calls, pseudo-calls, numeric pseudo-calls, groups, expression statements, declarations,
function headers and blocks, and module items. The three added CLI cases pin class, location,
status, and message. The earlier unary-minus implementation was re-audited with no requirement,
API, ownership/lifetime, const-correctness, style, or scope finding. No unauthorized deletion,
movement, renaming, regrouping, re-indentation, reformatting, or restructuring attributable to
Task 15 was found; the two intentionally stale CLI comments remain unchanged.

No unanswered Philios language-behavior question was found. Per the supplied interpretation,
earlier errors at a keyword or non-adjacent `?` before the parser reaches `--` are conforming.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- Debug, ASan/UBSan, and clang-tidy builds: passed without diagnostics.
- Full suites: 1078/1078 passed in each of `build`, `build-asan`, and `build-tidy`; no sanitizer
  report.
- Independent `return f(1--2)` probe: required syntax message at 2:15, exit 65.
- `git diff --check` for Task 15 tracked files: passed.

### Verdict

**GO**



## Task 16 — Round 1 (2026-12-08)

- **Confirmed plan ID:** 0004
- **Confirmed plan path:** plans/0004.md
- **Selected task:** Task 16, Part 2 completion check

### Findings

- **Medium — tests/cli/cli_cases.cmake:492-497 (owning task: Task 15):** The two updated AC-2 registrations t2_lex_3_minus_abc and t2_lex_3_minus_end_of_line pin class, location, and status but omit the required new messages. The AC-2 allocation specifies “undefined identifier” for the former, and plan §5.2/T4-NEG-11 specifies “invalid expression” for the latter. Add the corresponding MESSAGE fields, then rerun the gates.

No other findings were identified. The Part 2 §9.6–§9.10, §9.14, and §9.15 coverage, Part 2 AC-1 rows, stdout, result values/classes, locations, and allocated AC-2 behavior were otherwise confirmed. Read-only git diff found no changed existing CLI fixture content and no unallocated removal from existing unit tests or registrations. Task 16 itself changed no source or test file and introduced no deletion, reordering, or reformatting. No unanswered Philios language-behavior question was found.

### Verification

- Clean ASan rebuild: passed.
- Plain configured-timeout suites passed 1078/1078 in build, build-asan, and build-tidy.
- The ASan aggregate philios_tests completed in 147.35 seconds with no sanitizer report; therefore the generator's earlier command-line 90-second timeout was artificial, not a project gate failure.
- Debug, ASan/UBSan, and clang-tidy builds passed without diagnostics.

### Verdict

**NO-GO**


## Task 15 — Round 3 (2026-12-08)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 15, “Unary minus from AST through evaluation”

### Findings

No Critical, High, Medium, or Low findings.

Revision 2 resolves the Task 16 Round 1 finding owned by Task 15. The
`t2_lex_3_minus_abc` registration now pins `MESSAGE "undefined identifier"`, matching AC-2,
and `t2_lex_3_minus_end_of_line` now pins `MESSAGE "invalid expression"`, matching AC-2 and
§5.2. Both preserve the required class, location, and exit status and pass with the configured
120-second timeout. The Revision 2 test change is limited to those two message additions; no
source, fixture, or other test behavior changed. The two intentionally stale comments above the
T2-LEX-3 and T3-LEX-5 blocks remain unchanged.

Task 15 as a whole continues to satisfy its record. The previously reviewed unary-minus parser,
validator, evaluator, AST, unit-test, generated-input, and CLI work remains conforming, with no
new requirement, API, ownership/lifetime, const-correctness, style, scope, or unauthorized-change
finding.

### Verification

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- Debug, ASan/UBSan, and clang-tidy builds: passed without diagnostics.
- Plain configured-timeout suites in `build`, `build-asan`, and `build-tidy`: 1078/1078 passed in
  each; no sanitizer report.
- Targeted verbose run confirmed both registrations pass the exact required `EXPECT_MESSAGE`.
- `git diff --check` for Task 15 tracked files: passed.

### Verdict

**GO**


## Task 16 — Round 2 (2026-12-08)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 16, “Part 2 completion check”

### Findings

- **High — `tests/cli/cli_cases.cmake:487-488` (owning task: Task 12):** Task 12 changed an existing T2-LEX-3 documentation line even though AC-2 authorizes only the four allocated registration updates and does not authorize changing this comment. The task record’s preservation rule forbids changing existing content unless the plan names that exact change. Restore the original lines exactly:

  ```cmake
  # Plan 0002 T2-LEX-3 (§3.2, §4, D5, D22): every `-` that does not begin a negative literal is a
  # Minus token, a syntax error at the (first) `-`.
  ```

The Round 1 Medium finding owned by Task 15 is resolved: `t2_lex_3_minus_abc` now pins `MESSAGE "undefined identifier"`, and `t2_lex_3_minus_end_of_line` now pins `MESSAGE "invalid expression"`. Their class, location, status, fixtures, and required behavior remain correct.

The Part 2 §9.6–§9.10, §9.14, and §9.15 coverage and fidelity, Part 2 §5 AC-1 coverage, and AC-2 allocations otherwise remain complete. No other new gap, source change attributable to Task 16, or unanswered Philios language-behavior question was found.

### Verification

- Debug, ASan/UBSan, and clang-tidy builds passed without diagnostics.
- Plain configured-timeout `ctest -j "$(nproc)" --output-on-failure` passed in `build`, `build-asan`, and `build-tidy` (1078/1078 each); no sanitizer report.
- `ctest -N -V` confirms both repaired registrations pass the exact required `EXPECT_MESSAGE`.
- `git diff --check` for the allocated existing test files passed.

### Verdict

**NO-GO**

## Task 12 - Round 3 (2026-12-08)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 12, `+`, `-`, `*`, `/`, `%` from AST through evaluation

### Findings

No Critical, High, Medium, or Low findings.

Revision 2 resolves the Task 16 Round 2 High finding owned by Task 12. Read-only
`git diff HEAD -- tests/cli/cli_cases.cmake` shows both original T2-LEX-3 comment lines as
unchanged context, and a byte comparison confirms line 488 is identical to `HEAD`:

```cmake
# Minus token, a syntax error at the (first) `-`.
```

The revision is limited to restoring that line; no source, fixture, registration, or other
existing content changed in Revision 2.

Task 12 as a whole continues to satisfy its record. Its four AC-2 registration updates are the
only Task 12 changes to existing CLI registrations and are explicitly authorized. The remaining
Task 12 source, unit-test, generated-input, and CLI changes were rechecked with read-only
`git diff HEAD`; no further unauthorized deletion, rewording, reordering, reformatting, or
comment/content modification was found. No requirement, API-contract, ownership/lifetime,
const-correctness, style, scope, or unrelated-task dependency finding was found.

### Verification

- `build`: plain `ctest -j "$(nproc)" --output-on-failure` passed, 1078/1078.
- `build-asan`: plain `ctest -j "$(nproc)" --output-on-failure` passed, 1078/1078; no sanitizer report.
- `build-tidy`: plain `ctest -j "$(nproc)" --output-on-failure` passed, 1078/1078.
- `git diff --check` for Task 12 tracked files passed.

### Verdict

**GO**



## Task 16 — Round 3 (2026-12-09)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 16, “Part 2 completion check”

### Findings

No Critical, High, Medium, or Low findings.

The Round 2 High finding is resolved. At `tests/cli/cli_cases.cmake:487-488`, owning Task 12 Revision 2 restored the original T2-LEX-3 comment exactly; both lines now match `HEAD`. The intentionally unchanged T3-LEX-5 comment above its block also matches `HEAD`.

The Part 2 §9.6–§9.10, §9.14, and §9.15 cases and the two Part 2 T4-FLT-LEX-2 cases remain present and faithful. Part 2 §5 AC-1 coverage is complete. Read-only `git diff HEAD` confirms that existing test expectation changes are limited to the AC-2 allocations for Tasks 2, 10, 12, and 15; no existing CLI fixture changed. No other unauthorized Part 2 content change, API-contract, ownership/lifetime, const-correctness, scope, or guideline issue was found.

No unanswered Philios language-behavior question was found.

### Verification

- `build`: requested plain parallel `ctest` command passed, 1078/1078.
- `build-asan`: requested plain parallel `ctest` command passed, 1078/1078; no sanitizer report.
- `build-tidy`: requested plain parallel `ctest` command passed, 1078/1078.

### Verdict

**GO**

## Task 17 — Round 1 (2026-12-09)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 17, `floor()` and `ceil()`

### Findings

1. No actionable findings.

The implementation satisfies Task 17 scope and acceptance criteria. The lexer, AST, parser, validator, rounding core, evaluator, unit tests, CLI registrations, and all 35 `t4_fc_*` fixtures conform to the approved plan. The exact range guard precedes every `double` to `std::int64_t` conversion; evaluation order, ownership, error kinds, messages, and locations are correct. No unauthorized deletion, movement, renaming, regrouping, re-indentation, reformatting, existing-test change, API-contract violation, lifetime issue, const-correctness issue, or unrelated-task dependency was found.

### Gate results

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- `build`: build passed; plain parallel `ctest` passed 1113/1113. The aggregate `philios_tests` took 33.63 seconds.
- `build-asan`: build passed; plain parallel `ctest` passed 1113/1113 with no sanitizer report. The aggregate took 148.30 seconds; `t_parse_5_long_line` took 46 seconds.
- `build-tidy`: build passed with no clang-tidy findings; plain parallel `ctest` passed 1113/1113. The aggregate took 36.76 seconds.

The generator-reported 90-second ASan timeout is an imposed command-line timeout, not evidence of a Task 17 performance regression. The same aggregate took 147.35 seconds in the recorded Task 16 review before Task 17, versus 148.30 seconds here. The unmodified configured timeout allows the plain gate to pass. The stub-stage failures were expected Task 17 stub failures and do not contradict this result.

### Language-behavior questions

None.

### Verdict

**GO**

## Task 18 — Round 1 (2026-12-09)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 18, `intdiv()`

### Findings

1. **High — `src/frontend/ast/ast.hpp:568`:** Task 18 corrupted and re-indented the pre-existing shared `NumericCall::evaluate` `@throws` documentation:
   ```cpp
   ///    /// @throws RuntimeError of kind ArgumentType at the first argument's first byte if its value
   ```
   The plan does not authorize reformatting this existing line, and the extra `///    ` prevents Doxygen from recognizing the directive. Restore the original line exactly:
   ```cpp
   /// @throws RuntimeError of kind ArgumentType at the first argument's first byte if its value
   ```

The implementation otherwise conforms to the approved `intdiv()` behavior: exact floor division, guarded exceptional division cases, left-to-right argument evaluation, runtime argument checks, static type, module-level rejection, exhaustive enum handling, and required error mappings are correct.

Moving the `intdiv(7, 2)` case out of T4-GRP-6 is explicitly authorized by plan revision 6 (§9.12 and §9.14) and the Task 18 allocation in `plans/0004-implementation-tasks.md`.

### Gate results

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- `build`: build passed; full parallel `ctest` passed 1144/1144.
- `build-asan`: clean build passed; full parallel `ctest` passed 1144/1144 with no sanitizer report.
- `build-tidy`: build passed with no clang-tidy findings; full parallel `ctest` passed 1144/1144.
- `git diff --check` for Task 18 files: passed.

### Language-behavior questions

None.

### Verdict

**NO-GO**

## Task 18 — Round 2 (2026-12-09)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 18, `intdiv()`

### Findings

No Critical, High, Medium, or Low findings.

The Round 1 High finding is resolved. `src/frontend/ast/ast.hpp` restores the shared documentation line exactly:

```cpp
/// @throws RuntimeError of kind ArgumentType at the first argument's first byte if its value
```

No Task 18 source or test regression was found. Workspace timestamps and revision records show that the only Task 18 source change after Round 1 was this correction; the other changes were record-keeping. The previously approved behavior, tests, and authorized relocation of `intdiv(7, 2)` from T4-GRP-6 remain intact.

### Gate results

- `cmake --build build -j "$(nproc)"`: passed.
- `ctest --test-dir build -j "$(nproc)" --output-on-failure`: 1144/1144 passed.
- `cmake --build build-asan -j "$(nproc)"`: passed.
- `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure`: 1144/1144 passed; no sanitizer report.
- `cmake --build build-tidy -j "$(nproc)"`: passed with no clang-tidy findings.
- `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure`: 1144/1144 passed.
- `git diff --check` for Task 18 files: passed.

### Language-behavior questions

None.

### Verdict

**GO**

## Task 19 — Round 1 (2026-12-09)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 19, Documentation and `AGENTS.md`

### Findings

1. **High — Existing operator documentation was removed without authorization.** `docs/end-users/src/reference/operators.md:5-33`. Plan §8 TF1; Task 19 preservation requirement; AC-4. The rewrite removed the existing Logical NOT (`!`), Equality (`==`), Inequality (`!=`), and detailed evaluation-order documentation (left operand fully evaluated first; left failure skips right; assignment ordering; assignment is a statement, not an expression operator). TF1 requires adding arithmetic documentation, not deleting unrelated existing material. Restore these original lines while integrating the new content.
2. **High — Existing maximal-munch examples were removed without authorization.** `docs/end-users/src/reference/source-files.md:118`. Plan §8 TF1; Task 19 preservation requirement. Restore the original examples (`===` lexes as `==` then `=`, `!==` lexes as `!=` then `=`) alongside the expanded token list.
3. **High — `errors-and-limits.md` does not list every plan §5 row.** `docs/end-users/src/reference/errors-and-limits.md:139-167`. Plan §8 TF1; §9.13; AC-4. Missing conditions include malformed Float forms, `.` errors, pseudo-function reservation and arity errors, `echo(Float literal)`, unary-plus errors, missing arithmetic operands, negative-literal `**` bases, unmatched parentheses, numeric pseudo-calls in module initializers, binary and `%` operand errors, and runtime `ArgumentType`, `OperandType`, `AssignmentType`, and `ReturnType` rows. Add every row from plan §5.1–§5.4 with its specified location and message.
4. **High — The retained Plan 0002 syntax bullet falsely says unary-minus forms are errors.** `docs/end-users/src/reference/errors-and-limits.md:54`. Plan §8 TF1; §7; AC-4. The page still says `- 1` is invalid and groups `--1` under the obsolete "does not begin a valid negative literal" rule. `- 1` is valid unary minus, while `--1` has the dedicated DQ-21 error. Remove the obsolete unsupported-unary-minus statement; retain only `pass -1` through an accurate statement-start rule.
5. **Medium — Documented `IntegerRange` message disagrees with implementation and tests.** `docs/end-users/src/reference/errors-and-limits.md:167`. Plan §5.4; §8 TF1; AC-4. Documentation says `result is outside Integer range`; the implemented and tested message is `result out of Integer range`.
6. **Medium — The pseudo-function error table remains stale.** `docs/end-users/src/reference/functions.md:113-115`. Plan §8 TF1; §9.13; AC-4. The table still describes every pseudo-call as rejecting more than one argument and only names `echo`/`typeof` locations, and omits grouped and Float literal rejection by `echo`. Revise it for all seven numeric pseudo-functions and their actual arities.
7. **Medium — Arithmetic operator behavior is materially incomplete.** `docs/end-users/src/reference/operators.md:25-34`. Plan §8 TF1; AC-4. The page lists operand classes but does not document the behavior of `+`, binary `-`, `*`, `/`, or `%`, including Integer wrapping, `/` returning `Float`, remainder sign, and exceptional cases.

### Preservation and Scope Audit

- `types.md`: no unauthorized deletion found.
- `docs/language_rules.md` and plans 0001–0003 are unchanged.
- `AGENTS.md` Document Precedence text and Core Architectural Constraint 1 text are unchanged; the exact §7 recursion note is present.
- The aggregate `AGENTS.md` diff contains extensive non-TF1 agent-configuration restructuring that predates Task 19; not attributed to Task 19.
- `git diff --check` reports pre-existing `AGENTS.md` trailing whitespace and a blank line at EOF.

### Gate Results

- `cmake --build build-asan --clean-first -j "$(nproc)"`: passed
- `cmake --build build -j "$(nproc)"`: passed
- Full `ctest --test-dir build -j "$(nproc)" --output-on-failure`: passed
- `build-asan` `^t2_doc_`: 2/2 passed
- `build-tidy` `^t2_doc_`: 2/2 passed

### Language Questions

None.

### Verdict

**NO-GO**

## Task 19 — Round 2 (2026-12-09)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 19, Documentation and `AGENTS.md`

### Round 1 Resolution Check

Findings 1–7 are otherwise resolved:

1. Existing operator sections and evaluation-order text were restored.
2. Existing maximal-munch examples were restored.
3. All 37 §5 rows are present; messages and locations match implementation/tests.
4. The obsolete negative-literal bullet was correctly rewritten.
5. `IntegerRange` now uses `result out of Integer range`.
6. The pseudo-function error table now covers all required functions and errors.
7. Arithmetic behavior is now documented comprehensively.

The declared changes to the operator list and Float equality are authorized by TF1 and §4.5. Removing "Every other use of `-` is a syntax error" is required by the new subtraction and unary-minus behavior. The misplaced-grouping row now correctly reflects contextual enclosing-rule diagnostics.

### Findings

1. **High — `docs/end-users/src/reference/operators.md:38`: unauthorized deletion of the original precedence list.** Plan §8 TF1 and §9.13 require adding the §4.8.1 precedence table, but do not explicitly authorize replacing or deleting the existing list. The Task 19 preservation rule therefore requires retaining these original lines:

   ```markdown
   1. `!`
   2. `==` and `!=`
   ```

   Restore them exactly while retaining the required precedence table. This unauthorized deletion makes the verdict NO-GO.

No other unauthorized deletion, movement, heading/list change, regrouping, re-indentation, or reformatting was found. The out-of-scope pre-existing `AGENTS.md` agent-configuration changes were disregarded as instructed.

### Gate Results

- `cmake --build build -j "$(nproc)"`: passed.
- Full Debug suite: 1144/1144 passed.
- `build-asan` `^t2_doc_`: 2/2 passed.
- `build-tidy` `^t2_doc_`: 2/2 passed.
- Documentation `git diff --check`: passed.

### Verdict

**NO-GO**

## Task 19 — Round 3 (2026-12-09)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 19, Documentation and `AGENTS.md`

### Round 2 Resolution Check

The Round 2 High finding is resolved.

Replacing the original two-item precedence list with the §4.8.1 table is the plan-named change, not an unauthorized deletion. The section describes "Precedence in this version"; retaining the obsolete list would falsely describe current behavior and violate AC-4. Section 8 TF1 requires the precedence table, and §9.13 specifically requires the table from §4.8.1. This is equivalent to the accepted in-place Float equality update: the plan changes the behavior that the existing line describes.

No Critical, High, Medium, or Low findings.

### Tree Check

Read-only `git diff` confirmed the same five reference-document changes reviewed in Round 2. File timestamps also show that none of `docs/end-users/src/reference/*.md` changed after the Round 2 review and Revision 2 records.

### Gate Results

- `cmake --build build -j "$(nproc)"`: passed.
- Full Debug suite: 1144/1144 passed.
- `build-asan` `^t2_doc_`: 2/2 passed.
- `build-tidy` `^t2_doc_`: 2/2 passed.
- Documentation `git diff --check`: passed.

### Verdict

**GO**

## Task 20 — Round 1 (2026-12-09)

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Selected task:** Task 20, `Verification`

### Findings

No Critical, High, Medium, or Low findings.

Task 20 is commands-only and introduced no source or test changes. Its task-record and implementation-notes entries were inspected directly; they are untracked, so read-only `git diff` produced no content.

### Gate results

- Preflight `cmake --build build-asan --clean-first -j "$(nproc)"`: passed.
- `build`: build passed warning-free; full suite passed, 1144/1144.
- `build-asan`: build passed warning-free; full suite passed, 1144/1144.
- `build-tidy`: clean build passed without clang-tidy diagnostics; full suite passed, 1144/1144.
- Exactly one full parallel `ctest` run was performed per configuration, without exclusions or reruns.
- Logs: `build-scratch/task20-review-ctest-build.log`, `build-scratch/task20-review-ctest-build-asan.log`, `build-scratch/task20-review-ctest-build-tidy.log`

### Configuration checks

- All configurations use `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`.
- `build-asan` uses `-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer`.
- `ASAN_OPTIONS` and `UBSAN_OPTIONS` were unset.
- `.clang-tidy` enables `cert-*` and `bugprone-*` with `WarningsAsErrors: '*'`.
- `PHILIOS_CLANG_TIDY=ON` in all three configurations.

### Sanitizer stress cases

The ASan/UBSan run passed: `t4_op_n_2_plus_100000`, `t4_op_n_2_power_100000`, `t4_grp_n_2_open`, `t4_grp_n_2_pairs`, `t4_neg_n_2_100000`, `t4_neg_10_unspaced_100000`. No ASan, LeakSanitizer, UBSan, signed-overflow, float-cast-overflow, division-by-zero, or stack-overflow report appeared.

### AC-1 spot-check

Concrete CLI tests were confirmed for these §5 rows, including required class, location, status, and specified message:

1. §5.1 missing fraction digit — `t4_flt_lex_3_no_fraction_digit`.
2. §5.1 leading zero — `t4_flt_lex_4_negative_double_zero`.
3. §5.1 identifier after Float — `t4_flt_lex_5_letters`.
4. §5.1 Float overflow — `t4_flt_lex_7_ten_to_309`.
5. §5.1 negative zero — `t4_flt_lex_9_negative_zero`.
6. §5.2 wrong `floor` arity — `t4_fc_3_floor_none`.
7. §5.2 wrong `intdiv` arity — `t4_idiv_4_one_argument`.
8. §5.3 module-level numeric pseudo-call — `t4_fc_3_module_level`.
9. §5.3 static type mismatch — `t4_idiv_4_float_target`.
10. §5.4 `ceil` IntegerRange — `t4_fc_2_ceil_two_pow_63`.
11. §5.4 `floor` ArgumentType — `t4_fc_3_floor_integer`.
12. §5.4 `intdiv` DivisionByZero — `t4_idiv_3_zero_divisor`.
13. §5.4 `intdiv` IntegerRange — `t4_idiv_3_int64_min_by_minus_one`.
14. §5.4 `intdiv` ArgumentType — `t4_idiv_4_float_divisor`.

The full §5 mapping in the implementation notes and task traceability was also checked; no coverage gap was found.

### Verdict

**GO**
