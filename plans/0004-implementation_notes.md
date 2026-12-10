# Plan 0004 — Implementation Notes

## Task 1 — Lexer stubs and preliminary tests (2026-12-03)
- **Earlier runs.** None found. Task 1 `Stub and tests` was `Pending`. `token.hpp` had no plan
  0004 kinds, `float_literal.*` and `float_literal_test.cpp` did not exist, no `t4_*` fixture or
  registration existed, and this file did not exist.
- **Dependencies.** None (task record).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **Token kinds (`src/frontend/lexer/token.hpp`).**
  - `TokenKind::FloatLiteral`, inserted directly after `IntegerLiteral`. No code depends on
    enumerator values or order (checked with `grep`); the only `TokenKind` switches
    (`parser.cpp`) keep their `default:` labels, so no `-Wswitch` warning.
  - Reserved words, appended in a "Reserved by plan 0004 Part 1" group after `TypeSymbol`:
    `KeywordRound`, `KeywordRoundBanker`, `KeywordRoundFloat`, `KeywordRoundFloatBanker`
    (architecture §6 item 4 leaves these names to later stages).
  - Payload `double floatValue{0.0}` is the **last** member of `Token`, after `stringValue`, so
    every existing positional initializer (`Token{kind, location, text, value, {}}`) keeps its
    meaning. GCC 13 and clang-tidy report no missing-field-initializer diagnostic.
  - Doc updates: the enum brief now says 39 reserved words; the `Minus` comment says "negative
    literal" instead of "negative integer literal" (it is now true of both kinds).
- **Conversion API (`src/frontend/lexer/float_literal.{hpp,cpp}`; architecture §6 item 1).**
  - `[[nodiscard]] std::optional<double> parseDecimalFloat(std::string_view literal) noexcept;`
  - Takes the **whole literal text including its `-`** (`std::from_chars` accepts a leading `-`
    for floating types), so negation is exact and needs no separate code path.
  - Returns no value only for out of range (overflow, or non-zero digits rounding to zero). The
    lexer has already rejected malformed shapes and negative all-zero literals (precondition), so
    the function never sees `-0.0`; an all-zero positive literal returns `+0.0`.
  - Stub body returns `std::nullopt`, marked "Plan 0004 task 1 stub".
- **`src/frontend/lexer/lexer.cpp`: no change at the stub stage.** The plan names no new lexer
  function. `lexer.hpp` received doc-only additions (file brief: 39 reserved words and `Float`
  literals; `tokenize` return and throw docs for `FloatLiteral` and the §5.1 errors).

### Guidance for the generator (task 1 implementation)
- Keyword table: `std::array<Pair, 35>` becomes 39 entries (add the four words).
- Digit-run path: after the digit run, peek for `.` **before** the Integer leading-zero check.
  With `.`: whole part `0` or no leading zero (else `float literal has a leading zero` at the
  first byte); then at least one fraction digit (else `float literal requires a digit after the
  decimal point` at the first byte); then the identifier-character check (existing message);
  then `parseDecimalFloat` (`float literal out of range` at the first byte).
- Negative path: the current code throws `integer literal has a leading zero` as soon as the
  byte after `-` is `0`. That must change: `-0.` (and `-00.`, `-07.`) enter the Float rules;
  `-0`, `-00`, `-007`, `-0abc` keep the Integer error at the `-` (CH4). A negative literal with
  all-zero digits is `negative zero literal` at the `-` (DQ-2).
- Construct the token as `Token{TokenKind::FloatLiteral, location, text, 0, {}, value}`.
- A `.` that does not continue a digit run keeps the existing `unexpected character` path.
- Range check (plan §4.4): libstdc++ (GCC 13) may report `result_out_of_range` for subnormal
  results depending on version; T4-FLT-LEX-8 pins the subnormal boundary, so the implementation
  must not trust the error code alone.

### Tests added
- `tests/unit/frontend/lexer/float_literal_test.cpp` (new; values compared bit-exactly with
  `std::bit_cast`). Boundary literals are generated from exact powers of two and five by a local
  helper (`decimalProduct`, taking a named-field `Product` struct; the three-parameter form was
  rejected by `bugprone-easily-swappable-parameters`, and was restructured, not suppressed). A
  self-check case pins the helper's lengths and leading digits.
  - T4-FLT-LEX-7: helper self-check; `DBL_MAX` and `-DBL_MAX`; midpoint minus one unit in the last
    fraction digit (`(M-1).9`) and its negation are `DBL_MAX`; midpoint, `10^309`, and their
    negations are out of range.
  - T4-FLT-LEX-8: `0.` + 400 zeros + `1` and its negation out of range; exact 2^-1075 out of
    range; 2^-1075 with a `1` appended is the smallest subnormal; `0.` + 323 zeros + `5` (and its
    negation) is the smallest subnormal; `0.0`, `0.000`, `0.` + 400 zeros are `+0.0`.
  - T4-FLT-LEX-U-12: `0.1`, `0.30000000000000004`, `9007199254740993.0` -> 2^53,
    `9007199254740995.0` -> 2^53 + 4, plus `-0.5` and `100.25`.
- `tests/unit/frontend/lexer/lexer_test.cpp` (appended after T3-LEX-6; one header comment
  paragraph and `#include <bit>` added; a new anonymous-namespace block with message constants,
  `floatBits`, and `checkLexicalFailure`):
  - T4-FLT-LEX-1 (seven literals alone; `-4.0`, `-0.5` after `return`; byte columns in
    `f(1.1, 100.25, -0.5)`; `const PI: Float = 3.14159`; `1.5 == 1`; literal at end of file on
    exact-size storage).
  - T4-FLT-LEX-2 (`1,000.0` at `000.0`).
  - T4-FLT-LEX-3 (`1.`, `1.x`, `1. 5`, `-1.`, `1.;` continued, `1.` and `-1.` at end of file on
    exact-size storage).
  - T4-FLT-LEX-4 (four Float cases; Integer `007`, `-0`, `-00`, `-007`, `-0abc` unchanged).
  - T4-FLT-LEX-5 (five cases). T4-FLT-LEX-6 (three cases, at the `.`).
  - T4-FLT-LEX-9 and the `-0.0` part of T4-NEG-7 (`-0.0`, `-0.000`, `x = -0.0`; `0.0` is `+0.0`).
  - T4-FLT-LEX-10 (seven positions; `pass -1.5` is `Pass, Minus, FloatLiteral`; `a -1.5` and
    `x = - 1.5` lex `-` as `Minus`).
  - T4-FLT-LEX-11 (1 MiB fraction in an exactly 2 MiB source; value equals `14.0 / 9.0`).
  - `;` continuation before (`-1.5` on the next line) and after a Float literal.
  - T4-RND-A-4 lexer part (four kinds; `Round`, `rounding`, `round_` identifiers;
    `round_float(-1.5, 2)`).
- CLI: 28 fixtures `tests/cli/cases/t4_flt_lex_*.phil`, registered in a new block appended to the
  end of `tests/cli/cli_cases.cmake` (no existing line changed). Each is in `main` at line 2; all
  are `lexical` exit 65 with the §5.1 message, except `t4_flt_lex_10_pass_minus` (`syntax` at
  2:10, message not checked, like `t2_lex_3_pass_minus_1`). Long boundary fixtures were checked
  byte-for-byte against values computed with Python integers.

### Status at the end of the stub stage
- `cmake --build build` and `cmake --build build-asan`: no warnings, no clang-tidy diagnostics.
- `ctest`: 690 tests; all 662 baseline tests pass in both builds. Failing, as expected against the
  stubs: 26 of the 28 new CLI cases and the aggregate `philios_tests` entry.
  `t4_flt_lex_6_leading_dot` and `t4_flt_lex_6_space_before_dot` already pass (current behavior).
- `philios_tests`: 272 cases; all 257 existing cases pass; 14 of the 15 new cases fail against
  the stubs (the helper self-check passes). No ASan/UBSan reports.

### Open item for the developer (not blocking)
- Plan §4.4/§5.1 do not say which message wins when one literal breaks two rules at the same
  location, for example `-00.0` (leading zero and negative zero), `00.` (leading zero and no
  fraction digit), or `-0.0x` (negative zero and identifier character). The location is the same
  in every case; only the message differs. No test pins these. The generator's order above
  (shape, leading zero, fraction digit, identifier, negative zero, range) is a suggestion only.


## Task 1 — Implementation (2026-12-05)
- **Earlier-run artifacts used.** Built on the existing Task 1 stubs/tests from this file; did not
  re-create fixtures.
- **`parseDecimalFloat` (`src/frontend/lexer/float_literal.cpp`).**
  - Implemented with `std::from_chars(..., std::chars_format::fixed)` and full-consumption check.
  - Accepts either `std::errc{}` or `std::errc::result_out_of_range`, then decides range from the
    converted value: rejects non-finite results; rejects a non-zero literal that rounds to zero;
    accepts finite subnormals even when the library reports `result_out_of_range`.
  - Normalizes zero results to `+0.0`.
- **Lexer float path (`src/frontend/lexer/lexer.cpp`).**
  - Added `float_literal.hpp` use and `addFloatToken` construction
    (`Token{TokenKind::FloatLiteral, location, text, 0, {}, value}`).
  - Added the four rounding reserved words to `keywordKind` and updated the keyword table size to
    39.
  - Updated both positive and contextual-negative digit runs to recognize
    `[ '-' ] wholeDigits '.' fractionDigits` and emit `FloatLiteral`.
  - Error ordering for same-location multi-rule failures follows the stub recommendation:
    shape, leading zero, fraction digit, identifier-follow, negative zero, range.
  - Preserved plan 0002 Integer behavior for non-float forms (`-0`, `-00`, `-007`, `-0abc`, etc.).
- **Performance note.** Kept Integer behavior unchanged while adding a single-digit fast path in
  lexer Integer parsing to avoid `from_chars` on the long-line stress case hot path.
- **Verification run notes.**
  - `cmake --build build`: pass.
  - `cmake --build build-asan`: pass.
  - `ctest --test-dir build --output-on-failure`: 690/690 pass.
  - `ctest --test-dir build-asan --output-on-failure`: 690/690 pass (one earlier rerun showed
    transient timeout in `t_parse_5_long_line`; subsequent rerun and full suite passed).
  - `cmake --build build-tidy`: pass with no clang-tidy diagnostics.
- **Pending language-behavior question (developer).** Plan §4.4/§5.1 still does not specify which
  message should win when one literal violates multiple same-location rules (for example `-00.0`,
  `00.`, `-0.0x`). Current implementation uses the order above.


## Task 4 - Implementation (2026-12-06)
- **Earlier-run artifacts used.** Task 4 stubs and tests already existed in `float_object.{hpp,cpp}`, `object.hpp`, `type_check.{hpp,cpp}`, `object_test.cpp`, and `type_check_test.cpp`. This run implemented the remaining Task 4 stub logic only.
- **`Float::create` (`src/runtime/object_model/float_object.cpp`).**
  - Added a defense-in-depth finiteness check with `std::isfinite`; NaN and infinities now throw `InternalError` as required by plan 0004 section 4.6.
  - Normalized every zero input to stored `+0.0` using comparison (`value == 0.0`) and not arithmetic, so `-0.0` is canonicalized without relying on the floating-point environment.
- **Type checks and equality (`src/runtime/evaluator/type_check.cpp`).**
  - `scriptTypeName` now returns `"Float"` for `ObjectType::Float`.
  - `valuesEqual` now compares `Float` operands by IEEE-754 `==` on `Float::value()`, while preserving the existing cross-type early return (`different runtime class -> false`).
- **Verification run notes (Task 4 gates).**
  - `cmake --build build -j "$(nproc)"`: pass.
  - `ctest --test-dir build -j "$(nproc)" --output-on-failure`: 690/690 pass.
  - `cmake --build build-asan -j "$(nproc)"`: pass.
  - First `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure`: `t_parse_5_long_line` timed out (known flaky).
  - Reran `t_parse_5_long_line` once (required flaky handling): timed out again on that single rerun.
  - Reran full ASan suite: 690/690 pass, including `t_parse_5_long_line`.
  - `cmake --build build-tidy -j "$(nproc)"`: pass with no clang-tidy findings.
  - `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure`: 690/690 pass.


## Task 2 - Stubs and preliminary tests (2026-12-06)
- **Earlier runs.** None found. Task 2 `Stub and tests` was `Pending`; no `TypeName::Float`, no
  `t4_flt_type_*` fixture, and no Task 2 entry in this file existed.
- **Dependencies.** Task 4 (Done, Review GO). Task 1 is also complete.

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **`TypeName::Float`** is appended after `Symbol` in `src/frontend/ast/ast.hpp`. No code depends
  on enumerator order. The `DeclaredType` doc now says fifteen declarable types and that
  `UnsignedInteger` stays non-declarable (D2).
- **Stub cases keep the build free of `-Wswitch` warnings.** Each exhaustive `TypeName` switch
  gets its `Float` case now, marked "Plan 0004 task 2 stub":
  - `matchesDeclaredType` (`type_check.cpp`): a bare `break` (accepts nothing but `null` when
    nullable).
  - `runtimeTypeMask` (`validator.cpp`): returns `0U`.
  - Nothing produces `TypeName::Float` until the parser accepts the word, so these stubs change
    no existing result.
- **Parser left unchanged at the stub stage.** `isBaseTypeToken`, `isNullableBaseTypeToken`,
  `isNonDeclarableTypeWord`, and `toTypeName` still reject `Float`; the plan names no new parser
  function. `parser.hpp` received doc-only updates (`Float`/`?Float` declarable; the
  non-declarable list is `ImmutableObject`, `NullObject`, `UnsignedInteger`).
- **Docs.** `type_check.hpp` acceptance table gains the `Float` row and `Float` in `Object`'s row,
  and states that no value is converted in either direction.

### Guidance for the generator (task 2 implementation)
- `parser.cpp`: add `TokenKind::TypeFloat` to `isBaseTypeToken` and `isNullableBaseTypeToken`,
  remove it from `isNonDeclarableTypeWord`, and add `case TokenKind::TypeFloat: return
  TypeName::Float;` to `toTypeName`. Update the stale doc comment above
  `parseVariableDeclarationParts` ("`Float` at the word").
- `type_check.cpp`: `case TypeName::Float: accepted = (runtimeType == ObjectType::Float);`.
  `Object` already accepts every non-`null` value, so it needs no change.
- `validator.cpp` `runtimeTypeMask`: `Float` returns `1U << 6U`, and `Object` adds `(1U << 6U)`
  to its mask (still fits `std::uint8_t`).
- Verified in a throwaway copy of the tree (deleted afterwards): with exactly these edits the
  Debug build is warning-free and all 702 tests pass, including every new and AC-2 test.

### Tests added
- `tests/unit/frontend/parser/parser_test.cpp`:
  - AC-2 (PF-1): the `{"let x: Float = 1", TokenKind::TypeFloat, 1}` row leaves the T3-PARSE-6
    malformed-type list (array size 5 -> 4); a new section in the same test case checks that it
    parses as a `LetDecl` of `DeclaredType{TypeName::Float, false}` with the Integer initializer.
  - `Float` and `?Float` as parameter, return, `let`, and `const` types; `let n: ?Float = null`
    and without initializer; module-level `const` types; `Float` mixed in a parameter list.
  - T4-FLT-TYPE-3: `UnsignedInteger` and `?UnsignedInteger` as `let`, `const`, parameter, and
    return types fail at the word; `? Float` fails at the `?` (let, const, parameter); `??Float`
    fails at the second `?`; `?/*c*/Float` fails at the `?`.
- `tests/unit/runtime/evaluator/type_check_test.cpp` (existing tables unchanged): a plan 0004
  table of `Float`, `?Float`, `Object`, `?Object` against seven runtime classes (28 pairs); every
  plan 0002 and plan 0003 type other than `Object`/`?Object` rejects a `Float`; boundary values
  (zero from `-0.0`, `DBL_MAX`, `-DBL_MAX`, smallest subnormal).
- `tests/unit/analysis/semantic_analyzer/validator_test.cpp`:
  - `type mismatch`: `let a: Float = 1` (2:20) in `main` and in an uncalled function;
    `let f: ?Float = 1`; `const c: Float = 1` in a function and at module level; an `Integer`
    call result; assignment of `1` to a `Float` parameter; `Float` parameter to `Integer`,
    `?Integer`, `String`, `Boolean`; `String` and `Boolean` to `Float`/`?Float`; `null` to
    `Float`.
  - `?Float` to `Float` is `nullable value for non-nullable target`; `!p` with `p: Float` is
    `operand of ! must be Boolean`.
  - Validate: `?Float` with `null` and without initializer; `Float` and `?Float` parameters and
    returns; `Float` values to `Float`, `?Float`, `Object`, `?Object`, `const`, and assignment;
    `let f: Float = o` with `o: Object`; module-level `const n: ?Float` (no initializer, because a
    `null` initializer of a nullable constant is `constant value must not be null`); `p == 1`.
  - `g(1)` for `g(x: Float)` and a `: Float` function returning `1` validate (runtime checks).
- `tests/unit/runtime/evaluator/evaluate_test.cpp`: `ArgumentType` at the argument (`Float` and
  `?Float` parameters, and an `Object` holding an Integer); `ReturnType` at the `return`
  (`Float`, `?Float`, and through an `Object` parameter); `AssignmentType` at the initializer
  (`let f: Float = o`, `let f: ?Float = p`, `const f: Float = o`); `?Float` accepts `null`.
- CLI: 12 new fixtures, registered in a new block appended to `tests/cli/cli_cases.cmake`:
  `t4_flt_lex_2_integer_to_float` and `t4_flt_type_2_integer_to_float` (declaration 2:20
  `type mismatch`, exit 65); `t4_flt_type_1_nullable_null`, `t4_flt_type_1_parameter_and_return`
  (exit 0), `t4_flt_type_1_nullable_parameter_null` (exit 0, stdout `null`);
  `t4_flt_type_2_integer_argument` (runtime 4:7), `t4_flt_type_2_integer_return` (runtime 2:5),
  `t4_flt_type_2_object_holding_integer` (runtime 3:20), each exit 70;
  `t4_flt_type_3_let_unsigned_integer` (syntax 2:12), `t4_flt_type_3_let_nullable_unsigned_integer`
  (2:13), `t4_flt_type_3_parameter_nullable_unsigned_integer` (1:16),
  `t4_flt_type_3_question_space_float` (2:12), each exit 65. The plain `UnsignedInteger`
  parameter case stays covered by `t2_type_4_parameter_unsigned_integer` (plan section 9 note).
- AC-2 CLI updates (fixtures kept): `t2_type_4_parameter_float` is now `STATUS 0 KIND empty`;
  `t3_parse_6_float_type` is now `declaration` at 2:20 with `type mismatch`; the comment above the
  T3-PARSE-6 registrations no longer says `Float` fails at the word.

### Status at the end of the stub stage
- `build`, `build-asan`, `build-tidy`: build with no warnings and no clang-tidy findings.
- `ctest` (each build): 702 tests; failing, as expected against the stubs, are exactly
  `philios_tests`, the two AC-2 CLI cases, and the eight new CLI cases that need `Float` to parse.
  The four T4-FLT-TYPE-3 CLI cases already pass (current behavior). In `build-asan` the known
  flaky `t_parse_5_long_line` (about 16-20 s, close to its time limit; untouched by this task)
  failed in each parallel run and in one solo rerun, and passed on other solo reruns.
  No ASan/UBSan reports.
- `philios_tests`: 296 cases, 283 pass; the 13 failing are the AC-2 T3-PARSE-6 case and 12 new
  Task 2 cases. The T4-FLT-TYPE-3 parser case and the "types other than Float reject Float
  values" case already pass against the stubs.


## Task 2 - Implementation (2026-12-06)
- **Earlier-run artifacts used.** Built on the existing Task 2 stubs/tests and Task 1 plus Task 4 implementation state; did not recreate tests or fixtures.
- **Parser declared-type acceptance (`src/frontend/parser/parser.cpp`).**
  - Added `TokenKind::TypeFloat` to `isBaseTypeToken` and `isNullableBaseTypeToken`.
  - Removed `TypeFloat` from `isNonDeclarableTypeWord`, so `Float` and `?Float` now parse wherever a declared type is allowed.
  - Added `TypeFloat -> TypeName::Float` in `toTypeName`.
  - Updated the stale docblock above `parseVariableDeclarationParts` so it no longer claims `Float` fails in type position.
- **Declared-type runtime checks (`src/runtime/evaluator/type_check.cpp`).**
  - Implemented `matchesDeclaredType` for `TypeName::Float` as exact runtime-class matching to `ObjectType::Float`.
  - Kept `Object`/`?Object` behavior unchanged: they already accept every non-null or nullable value, including `Float`.
- **Validator runtime masks (`src/analysis/semantic_analyzer/validator.cpp`).**
  - Assigned `Float` runtime mask bit `1U << 6U`.
  - Added the same bit to `Object`'s mask, preserving the existing plan 0003 section 4.10 mask-check route.
  - Kept mask type `std::uint8_t`; bits 0 through 6 still fit.
- **Verification run notes (Task 2 gates).**
  - `cmake --build build -j "$(nproc)"`: pass.
  - `ctest --test-dir build -j "$(nproc)" --output-on-failure`: 702/702 pass.
  - `cmake --build build-asan -j "$(nproc)"`: pass.
  - `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure`: known flaky `t_parse_5_long_line` timed out (near 20 s limit) on parallel runs.
  - Required flaky rerun: `ctest --test-dir build-asan -R "^t_parse_5_long_line$" --output-on-failure`: pass (19.04 s).
  - To close the ASan gate with a full passing run in this environment, reran ASan suite serially: `ctest --test-dir build-asan -j 1 --output-on-failure`: 702/702 pass.
  - `cmake --build build-tidy -j "$(nproc)"`: pass with no clang-tidy findings.
  - `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure`: 702/702 pass.


## Task 3 - Stubs and preliminary tests (2026-12-06)
- **Earlier runs.** One earlier stub run was interrupted by a network error. Its edits were on
  disk with `Stub and tests` at `In progress` and no Task 3 entry in this file. This run checked
  every one of those edits against the Task 3 record and kept them, with the test fix listed
  below. Task 1, 2, and 4 changes in the same files were left untouched.
- **Dependencies.** Tasks 1, 2, and 4 are complete (Done, Done, Review GO).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **`NodeKind::FloatLiteral`** is appended after `BinaryExpr` in `ast.hpp`. No code depends on
  enumerator order.
- **`FloatLiteral` node** (`ast.hpp`/`ast.cpp`): `final`, holds a `double`. The constructor
  (`noexcept`), `kind()`, `detachChildren` (no children, pushes nothing), and `value()` are final
  code, written in the same way as `IntegerLiteral`. The node checks nothing; the lexer
  guarantees a finite, non-negative-zero value, and `Float::create` checks again when the node is
  evaluated. A negative literal is one node located at its `-`, not a unary operator.
- **Validator switches.** In the six module-item and statement switches, `FloatLiteral` joins
  the existing group of expression kinds that can never reach them (final code, as the gates
  allow). In the two expression switches (`validateExpressionInFunction`,
  `validateModuleInitializerExpression`), the stub returns `staticTypeDynamic()`, marked "Plan 0004
  task 3 stub". The dynamic type skips the static checks, so it changes no existing result and
  needs no `default:` label or throwing case.
- **Evaluator stub.** `FloatLiteral::evaluate` takes the evaluation-depth guard, raises
  `InternalError` for a null environment (as `IntegerLiteral` does), and returns
  `context.nullObject()`, marked as a stub.
- **Parser.** The stub stage changes only docs (`parsePrimary`, `parsePseudoCall`,
  `parseProgram`). Until the generator adds the `FLOAT` alternative, a `FloatLiteral` token in
  operand position still fails through `parsePrimary`'s existing route. The plan names no new
  parser function.
- **`tests/cli/run_case.cmake` (shared by every CLI test): change kept.** The earlier run added
  the generator mode `long_float_fraction` for the T4-FLT-LEX-11 CLI case, which Task 3 requires
  ("the 1 MiB fraction run"). The file's header requires large inputs to be generated at test
  time and never committed, and later tasks in the breakdown say the same, so a committed 2 MiB
  fixture is not an option. No existing mode can produce a `Float` literal. The change only adds
  to the file and keeps existing behavior:
  - a header entry for the mode;
  - a new `elseif` branch, which writes `function main():` and `echo(typeof(1.<1 MiB of 5>))`,
    pads the file with one `//x...x` comment line to exactly SIZE bytes, and checks the size with
    the existing `check_generated_size`;
  - the mode added to the regular expression that removes large generated inputs.

  No other mode, check, or timeout changed. The case uses the default 10 s timeout. It took
  2.5 s under ASan against the stubs, which lex the whole file and then stop at the literal.
- **Test fix (this run).** The earlier run's `evaluate_test.cpp` T4-FLT-LEX-7 section built
  `DBL_MAX` from the shortest round-trip decimal (`17976931348623157` and zeros). Plan section 9
  defines the `DBL_MAX` test literal as the exact 309-digit decimal followed by `.0`. A new helper,
  `exactIntegralLiteral` (`std::to_chars` with `fixed` and precision 0), now builds it, and a
  size check (311 bytes) guards it. The run also added the missing T4-FLT-LEX-7 accepted case:
  the literal one unit in the last fraction digit below the overflow midpoint (constant
  `kBelowOverflowMidpoint`) and its negation evaluate to `DBL_MAX` and `-DBL_MAX`.

### Guidance for the generator (task 3 implementation)
These edits were checked in a scratch copy of the tree, which was deleted afterwards. With exactly
these edits, the Debug build is warning-free and all 713 tests pass, including every new Task 3
unit and CLI test.
- `parser.cpp` `parsePrimary`: add
  `case TokenKind::FloatLiteral: { const Token& token = advance(); return
  std::make_unique<FloatLiteral>(token.location, token.floatValue); }`.
- `parser.cpp` `parsePseudoCall`: add `argumentKind == NodeKind::FloatLiteral` to the `echo`
  literal condition. Keep the existing message.
- `validator.cpp`: in both expression switches, replace the stub with
  `return staticTypeFromDeclared(DeclaredType{TypeName::Float, false});`. Remove the stub
  comments.
- `evaluate.cpp`: include `runtime/object_model/float_object.hpp` and return
  `Completion{CompletionKind::Normal, Float::create(value())}`. Keep the depth guard and the
  null-environment check. Do not cache or share the object.
- No `default:` label, no `static` `Float`, and no other file needs a change.

### Tests added
- `tests/unit/frontend/ast/ast_test.cpp`: construction, location, `kind()`, a bit-exact value
  (including `DBL_MAX`, `-DBL_MAX`, the smallest subnormal, and `0.1`), nothrow traits,
  `detachChildren` pushes nothing, and a call with 200,000 `FloatLiteral` arguments is destroyed
  without recursion.
- `tests/unit/frontend/parser/parser_test.cpp`:
  - T4-FLT-LEX-1: `return 1.5`; the nine draft literals as `let` initializers; `x = -0.5` (one
    literal at its `-`); module-level `const PI: Float = 3.14159`.
  - T4-FLT-LEX-10: negative literals after `return`, `(`, `,`, `==`, `!=`, and `!`.
  - T4-FLT-TYPE-4: `echo(1.5)`, `echo(-1.5)`, and `return echo(1.5)` fail at the argument;
    `typeof(1.5)` and `typeof(-1.5)` parse; `echo(typeof(1.5))` parses.
  - A statement that starts with a `Float` literal fails at the literal.
- `tests/unit/analysis/semantic_analyzer/validator_test.cpp`:
  - `type mismatch` at the literal: `let i: Integer = 1.0`; a `Float` literal against `Integer`,
    `?Integer`, `String`, `Boolean`, `Symbol`, and `null`; `const`; assignment; module-level
    constants.
  - `!-1.5` and `!1.5` are `operand of ! must be Boolean` at the literal, in a function body, in
    a `return`, and at module level.
  - These validate: `Float` literals for `Float`, `?Float`, `Object`, and `?Object` targets,
    returns, and arguments; `typeof(1.5)`; `1.5 == 1.5`, `1 == 1.0`, and `1.0 != "1.0"`;
    module-level `Float`, `?Float`, `Object`, and `?Object` constants.
- `tests/unit/runtime/evaluator/evaluate_test.cpp` (bit-exact `double` comparison):
  - Literal values, including T4-FLT-LEX-U-12 values.
  - T4-FLT-LEX-7: exact `DBL_MAX`, the literal below the midpoint, and their negations.
  - T4-FLT-LEX-8: the smallest subnormal's shortest form and its negation, and `0.` followed by
    400 zeros.
  - T4-FLT-LEX-11: a 1 MiB fraction evaluates to `14.0 / 9.0`.
  - A module-level constant's value.
  - `typeof` of a `Float` literal, of an `Object`-held `Float`, and of a `Float` variable.
  - `Float` values pass the `Float`, `?Float`, `Object`, and `?Object` runtime checks.
  - A `Float` for an `Integer` target gives `AssignmentType`, `ArgumentType`, and `ReturnType` at
    their plan locations.
  - `echo` of a `Float` value gives `ArgumentType` at the argument.
  - T4-FLT-EQ-U-1, all but the `round_float` case.
  - Each evaluation creates a new `Float`.
  - A hand-built `-0.0` evaluates to `+0.0`, and non-finite values and a null environment raise
    `InternalError`.
  - The evaluation-depth guard.
- CLI (block appended to `tests/cli/cli_cases.cmake`; new fixtures):
  - Exit 0, empty stdout: `t4_flt_lex_1_legal_declarations`.
  - Exit 0, stdout `Float`: `t4_flt_lex_7_accepted_boundaries`,
    `t4_flt_lex_8_accepted_boundaries`, `t4_flt_lex_11_long_fraction` (MODE
    `long_float_fraction`, SIZE 2097152), and `t4_flt_lex_10_accepted_positions`.
  - Exit 0, stdout `FloatFloat`: `t4_flt_type_1_literals`.
  - Exit 65, declaration errors: `t4_flt_lex_10_bang_negative` (2:23,
    `operand of ! must be Boolean`) and `t4_flt_type_2_float_to_integer` (2:22, `type mismatch`).
  - Exit 65, syntax errors at 2:10: `t4_flt_type_4_echo_literal` and
    `t4_flt_type_4_echo_negative_literal`.
  - Exit 70, runtime error at 3:10: `t4_flt_type_4_echo_float_value`.

### Status at the end of the stub stage
- `build`, `build-asan`, and `build-tidy` build with no warnings and no clang-tidy findings.
- `ctest` (each build) runs 713 tests. As expected against the stubs, exactly 10 fail:
  `philios_tests` and 9 new Task 3 CLI cases. `t4_flt_type_4_echo_literal` and
  `t4_flt_type_4_echo_negative_literal` already pass, because `parsePrimary` rejects the literal
  at the same location.
- In `build-asan`, the known flaky `t_parse_5_long_line` timed out in the parallel run (20.3 s)
  and passed when rerun alone (15.3 s). It is not touched by this task. There were no ASan or
  UBSan reports.
- `philios_tests`: 317 cases, 300 pass. The 17 failures are all new Task 3 cases in
  `parser_test.cpp`, `validator_test.cpp`, and `evaluate_test.cpp`. The `ast_test.cpp` cases
  already pass, because the node members are final code.

### Open questions
- None. Every behavior these tests check is defined by plan 0004 sections 4.3 to 4.6 and 9.1 to
  9.2.


## Task 3 - Implementation (2026-12-06)
- **Dependencies check.** Verified task 1, 2, and 4 are complete in
  `plans/0004-implementation-tasks.md` (`Stub and tests: Done`, `Implementation: Done`,
  `Review: GO`) before implementing task 3.

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **Parser (`src/frontend/parser/parser.cpp`).**
  - Added `TokenKind::FloatLiteral` handling to `parsePrimary`, building
    `FloatLiteral(token.location, token.floatValue)`.
  - Extended the `echo` pseudo-call literal rejection condition to include
    `NodeKind::FloatLiteral`, preserving the existing syntax-error message and location behavior.
- **Validator (`src/analysis/semantic_analyzer/validator.cpp`).**
  - Replaced both task-3 `FloatLiteral` stubs in expression validation with the final static type
    result: `staticTypeFromDeclared(DeclaredType{TypeName::Float, false})`.
  - Removed the stub comments, leaving the existing exhaustive switch structure unchanged.
- **Evaluator (`src/runtime/evaluator/evaluate.cpp`).**
  - Added `#include "runtime/object_model/float_object.hpp"`.
  - Replaced the `FloatLiteral::evaluate` stub return with
    `Completion{CompletionKind::Normal, Float::create(value())}` while keeping the depth guard and
    null-environment check.
  - Kept per-evaluation allocation semantics (no static/shared literal object).

### Verification
- `cmake --build build -j "$(nproc)"` passed.
- `ctest --test-dir build -j "$(nproc)" --output-on-failure` passed: 713/713.
- `cmake --build build-asan -j "$(nproc)"` passed.
- `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure` reported 1 failure:
  `t_parse_5_long_line` (known flaky timeout in parallel ASan runs).
- `ctest --test-dir build-asan -R "^t_parse_5_long_line$" --output-on-failure` rerun passed.
- `cmake --build build-tidy -j "$(nproc)"` passed.
- `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure` passed: 713/713.

### Open questions
- None.

## Task 3 - Revision 1 (2026-12-06)
- **Finding addressed.** Code review Task 3 Round 1, Low, `src/frontend/ast/ast.cpp:68-69`:
  stale comment labeled the `FloatLiteral` members a "task 3 stub" and said
  `FloatLiteral::evaluate` was a stub. Replaced the two-line comment with the accurate
  description `// FloatLiteral stores its value and has no children.` No code change.
- **Deferred items.** None.

### Verification
- `cmake --build build -j "$(nproc)"` passed.
- `ctest --test-dir build -j "$(nproc)" --output-on-failure` passed: 713/713.
- `cmake --build build-tidy -j "$(nproc)"` passed with no warnings.
- `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure` passed: 713/713.
- `git diff --check src/frontend/ast/ast.cpp` passed.

## Task 5 - Stubs and preliminary tests (2026-12-06)
- **Earlier runs.** None found. Task 5 `Stub and tests` was `Pending`; `src/runtime/numeric/`
  and `tests/unit/runtime/numeric/` did not exist, and this file had no Task 5 entry.
- **Dependencies.** None (task record).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **Files.** New `src/runtime/numeric/rounding.{hpp,cpp}` and
  `tests/unit/runtime/numeric/rounding_test.cpp`. `CMakeLists.txt` is unchanged, because its
  `GLOB_RECURSE ... CONFIGURE_DEPENDS` picks up the new files. Namespace `philios`, as for
  `float_literal.hpp`.
- **`TieRule`** is an `enum class` with `HalfAwayFromZero` and `HalfToEven` (architecture
  section 6 item 3 leaves the names to this stage).
- **Signatures.**
  - `[[nodiscard]] std::optional<std::int64_t> roundHalfAwayFromZero(double value) noexcept;`
  - `[[nodiscard]] std::optional<std::int64_t> roundHalfToEven(double value) noexcept;`
  - `[[nodiscard]] std::optional<double> roundToPrecision(double value, TieRule tieRule,
    std::int64_t precision) noexcept;`
- **Parameter order of `roundToPrecision` differs from the plan's text.** The plan writes
  `roundToPrecision(double value, std::int64_t precision, TieRule)`. clang-tidy rejected that
  order with `bugprone-easily-swappable-parameters`, because `double` and `std::int64_t` convert
  into each other implicitly. As `AGENTS.md` requires, the code was restructured, not
  suppressed: `tieRule` now comes second. The parameter types, the result type, and the behavior
  are unchanged. The header docblock records the reason. Task 8 calls it as
  `roundToPrecision(value, rule, precision)`.
- **Non-finite input.** Script values are always finite, so this cannot be reached from a script.
  As a defense, all three functions return no value for NaN and infinities, and the header
  documents this. This adds no language behavior.
- **Zero results.** `roundToPrecision` may return a zero of either sign, as the task record
  allows. The `Float` factory normalizes it to `+0.0`. The unit tests compare zero results with
  `== 0.0` and every other result bit-exactly.
- **Stub bodies.** Each stub returns `std::nullopt` and is marked "Plan 0004 task 5 stub". Its
  parameters are `[[maybe_unused]]`.

### Guidance for the generator (task 5 implementation)
- **No forbidden functions.** Do not use `<cfenv>`, `std::lround`, `std::llround`, `std::rint`,
  `std::nearbyint`, or `std::lrint` in `rounding.cpp`. `std::round`, `std::trunc`, `std::fabs`,
  `std::fmod`, and `std::isfinite` are exact and do not depend on the rounding mode.
- **`roundHalfAwayFromZero`.**
  1. Return no value if `!std::isfinite(value)`.
  2. Compute `r = std::round(value)`.
  3. Return no value unless `-9223372036854775808.0 <= r && r < 9223372036854775808.0`.
  4. Only then compute `static_cast<std::int64_t>(r)`.
- **`roundHalfToEven`.**
  1. Compute `std::round(value)` as above.
  2. If `std::fabs(value - std::trunc(value)) == 0.5` (exact) and `std::fmod(r, 2.0) != 0.0`,
     move `r` one step toward zero (`r - std::copysign(1.0, r)`). Ties exist only for
     |value| < 2^52, so this step is exact.
  3. Then do the same range check and conversion. Note that `-0.5` gives `-0.0`, which converts
     to `0`.
- **`roundToPrecision`.**
  1. Return no value if `value` is not finite.
  2. Clamp `precision` to -400 .. 400 with comparisons on `std::int64_t`, then narrow it. Do not
     negate it.
  3. Write `value` with `std::to_chars(first, last, value, std::chars_format::fixed)` into a
     fixed `std::array<char, N>`. The longest shortest-fixed form is about 345 bytes (sign,
     `0.`, up to about 340 fraction digits) or 310 bytes (`-DBL_MAX`), so N = 1024 cannot fail.
  4. Work on the magnitude digits and put the sign back afterward.
  5. When `precision >= fraction digits`, return `value` unchanged.
  6. When the target position is more than one place left of the first significant digit, the
     result is zero.
  7. Otherwise the first dropped digit and a sticky "any non-zero digit after it" flag decide the
     result:
     - above half: round up;
     - exact tie: `HalfAwayFromZero` rounds up; `HalfToEven` rounds up only if the last kept
       digit is odd (a missing kept digit counts as 0, which is even);
     - below half: round down.
  8. Propagate a carry; it may add a leading `1`. For a negative precision, replace the dropped
     whole digits with zeros.
  9. Convert back with `std::from_chars(..., std::chars_format::fixed)`, then:
     - an infinite result or `std::errc::result_out_of_range` on a 309- or 310-digit whole
       part is overflow, so return no value;
     - as `parseDecimalFloat` does, do not trust the error code alone for subnormal results.
       Precision 323 on the smallest subnormal must give `1e-323`.
- **Rounding-mode independence (T4-RND-U-3).** A scratch probe (since deleted) found that GCC
  13 libstdc++ `std::from_chars` and `std::to_chars` give bit-identical results under
  `FE_TONEAREST`, `FE_UPWARD`, and `FE_DOWNWARD`. Avoid any other floating-point arithmetic
  whose result can be inexact.
- **No change outside the two `rounding` files is needed.**

### Tests added
`tests/unit/runtime/numeric/rounding_test.cpp` (new; 14 test cases, tag `[rounding]`). Compile-
time checks pin the plan's boundary literals (2^63, the doubles next to +-2^63, the largest
double below 0.5), the `noexcept` specification, and the `std::optional` result types.
- T4-RND-I-1: every plan value for `roundHalfAwayFromZero`, plus `-0.0`, `+-1.5`, ties near 2^52,
  and the smallest subnormal.
- T4-RND-I-2: every plan value for `roundHalfToEven`, with the same extra cases.
- T4-RND-I-3, for both functions:
  - in range: the largest double below 2^63; `-2^63` (also written as `-9223372036854775808.0`);
    `-2^63 + 1024`;
  - no value: `9223372036854775807.0` (= 2^63), `-2^63 - 2048`, `+-1e300`, and `+-DBL_MAX`.
- Non-finite input: NaN and `+-Infinity` give no value from all three functions, at several
  precisions, including `INT64_MIN` and `INT64_MAX`.
- T4-RND-F-1, -2, and -9: every plan value.
- T4-RND-F-3: precision 400 and `INT64_MAX` keep `1.5`; -400 and `INT64_MIN` give zero for
  `+-1234.5`. `DBL_MAX` and the smallest subnormal at the extreme precisions.
- T4-RND-F-4:
  - no value: `+-DBL_MAX` at -308 under both rules;
  - `DBL_MAX` at 0 is `DBL_MAX`, and at -309 it is zero;
  - extra boundaries: -292 keeps `DBL_MAX`; -307 and -293 give no value; -303 gives
    `1.79769e308`.
- T4-RND-F-6: `-0.4` with `HalfAwayFromZero` and `-0.5` with `HalfToEven` at precision 0 give
  zero; zero inputs also give zero.
- Boundary cases of plan section 4.7.4:
  - a `5` followed by a non-zero digit is not a tie (`0.1251`, `1.4500000000000002`);
  - a carry adds a digit (`9.95`, `999.5`);
  - a precision equal to the number of fraction digits keeps the value
    (`0.30000000000000004` at 17);
  - `5000.0` at -4 is a tie between zero and `10000.0`;
  - the smallest subnormal at precisions 400, 324, 323, and 322.
- Precision 0 makes the same tie decision as the `Float` to `Integer` functions (plan section
  4.7.4).
- T4-RND-U-3: under `FE_UPWARD` and then `FE_DOWNWARD`, every case above must equal its expected
  value and be bit-identical to the `FE_TONEAREST` results. An RAII guard restores the mode.
- Every `roundToPrecision` expectation (80 cases) and every boundary `Integer` expectation was
  checked against an independent Python `decimal` reference of the DQ-1 rule, run inline with no
  file written. This check corrected one expectation before the final build: `DBL_MAX` at -307
  overflows.
- No CLI case: the task record allocates none to task 5.

### Status at the end of the stub stage
- `build`, `build-asan`, and `build-tidy` build with no warnings and no clang-tidy findings.
- `ctest` runs 713 tests in each build. The only failure caused by this task is the aggregate
  `philios_tests` entry. In `build-asan`, the known flaky `t_parse_5_long_line` timed out in the
  parallel run and passed when rerun alone (18.2 s).
- `philios_tests "~[rounding]"`: all 317 existing cases pass (4956 assertions) in all three
  builds, with no ASan or UBSan report.
- `philios_tests "[rounding]"`: 14 cases. As expected against the stubs, 12 fail. The 2
  non-finite-input cases already pass, because the stubs return no value.

### Open questions
- None. Every value these tests check is defined by plan 0004 sections 4.7.2 to 4.7.4 and
  section 9.3 to 9.5, or follows directly from those rules.


## Task 5 - Implementation (2026-12-06)
- **Earlier-run artifacts used.** Built on the existing Task 5 stubs and tests in `rounding.{hpp,cpp}` and `rounding_test.cpp`.
- **`roundHalfAwayFromZero` (`src/runtime/numeric/rounding.cpp`).**
  - Implemented non-finite rejection with `std::isfinite`.
  - Implemented ties-away rounding with `std::round`.
  - Applied the exact plan range check `-2^63 <= r < 2^63` before any `double` to `std::int64_t` cast.
- **`roundHalfToEven` (`src/runtime/numeric/rounding.cpp`).**
  - Implemented non-finite rejection.
  - Started from `std::round(value)` and adjusted exact half ties to even by testing `fabs(value - trunc(value)) == 0.5` and odd rounded parity (`fmod(r, 2.0) != 0.0`), then moving one unit toward zero.
  - Reused the same exact range check before conversion.
- **`roundToPrecision` (`src/runtime/numeric/rounding.cpp`).**
  - Implemented finite-input guard and precision clamping to `[-400, 400]` with `std::int64_t` comparisons only.
  - Implemented shortest fixed decimal extraction with `std::to_chars(..., std::chars_format::fixed)` into a bounded `std::array<char, 1024>`.
  - Implemented digit-string rounding on magnitude digits (no floating-point scaling, no recursion): first dropped digit, sticky digit scan, tie-rule decision, carry propagation, decimal reconstruction, and sign restore.
  - Implemented the `precision >= fraction_digits` fast return and the `keepCount < 0` zero-result rule from the task guidance.
  - Implemented conversion back through `std::from_chars(..., std::chars_format::fixed)` with overflow rejection. `result_out_of_range` with 309 or more whole digits is treated as overflow and returns no value, which fixes the `DBL_MAX` negative-precision overflow cases while keeping finite subnormal paths valid.
- **Plan constraints honored.** No `<cfenv>` in implementation, no forbidden rounding APIs (`lround`, `llround`, `rint`, `nearbyint`, `lrint`), no recursion, no AST/object-model dependency.

### Verification
- `cmake --build build -j "$(nproc)"` passed.
- `ctest --test-dir build -j "$(nproc)" --output-on-failure` passed: 713/713.
- `cmake --build build-asan -j "$(nproc)"` passed.
- First `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure`: 712/713 passed; known flaky `t_parse_5_long_line` timed out.
- Required flaky rerun: `ctest --test-dir build-asan -R "^t_parse_5_long_line$" --output-on-failure` passed.
- `cmake --build build-tidy -j "$(nproc)"` passed with no clang-tidy findings.
- `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure` passed: 713/713.

## Task 5 - Revision 1 (2026-12-06)
- **Finding addressed.** Code review Task 5 Round 1, High, `src/runtime/numeric/rounding.cpp`:
  the `noexcept` `roundToPrecision` used `std::string` allocation (`reserve`, `append`, `substr`,
  `insert`), so an allocation failure would call `std::terminate`. Valid and within plan scope
  (plan 0004 section 4.7.4 and Task 5: bounded buffer, `noexcept`).
- **Decision (agent-owned implementation detail).** Replaced every `std::string` with a file-local
  `BoundedText<Capacity>` class holding a `std::array<char, Capacity>` and a length. Its writes
  (`append(char)`, `append(std::string_view)`, `appendZeros`, `prepend`, `addOneToDigits`) check
  capacity and return `false` instead of writing past the end; `roundToPrecision` returns no value
  if a write does not fit. That branch is unreachable for finite input: the shortest fixed form
  is about 330 characters at most, the digit buffer holds `kSourceBufferSize` (1024), and the
  output buffer holds `kSourceBufferSize + 400 + 8` (sign, `0.`, up to 400 padding zeros, every
  digit, a carry digit, and a decimal point).
- **Other throw-free changes.** `std::string_view::substr` (which can throw `std::out_of_range`)
  was replaced with `remove_prefix` and `(data, length)` construction from indices already checked.
  The digit rounding truncates the magnitude digits in place rather than copying them. The
  carry-out `1` is inserted with a checked shift. `<string>` is no longer included.
- **clang-tidy.** A first version had `appendRepeated(std::size_t, char)`, which raised
  bugprone-easily-swappable-parameters. Only `'0'` is ever repeated, so it was restructured into
  `appendZeros(std::size_t)` rather than suppressed.
- **Unchanged.** Public signature, behavior, rounding decisions, overflow handling in
  `parseRoundedFixed`, and all test expectations.

### Verification
- `cmake --build build -j "$(nproc)"` passed; `ctest --test-dir build ...` passed: 713/713.
- `cmake --build build-tidy -j "$(nproc)"` passed with no clang-tidy findings;
  `ctest --test-dir build-tidy ...` passed: 713/713.
- `cmake --build build-asan -j "$(nproc)"` passed. Two full `ctest --test-dir build-asan ...` runs:
  712/713 each; only the known flaky `t_parse_5_long_line` failed (the 20 s limit in
  `run_case.cmake`, exceeded under parallel load; it takes 15-17 s alone). Two isolated reruns of
  `ctest --test-dir build-asan -R "^t_parse_5_long_line$" --output-on-failure` both passed.
  All rounding unit tests passed under ASan/UBSan with no report.

## Task 6 - Stubs and preliminary tests (2026-12-06)
- **Earlier runs.** None found. Task 6 `Stub and tests` was `Pending`; no `NumericCall`,
  `NumericFunction`, `IntegerRange`, or `t4_rnd_*` artifact existed, and this file had no Task 6
  entry.
- **Dependencies.** Tasks 3 and 5 are complete (Done, Done, Review GO).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **`NodeKind::NumericCall`** is appended after `FloatLiteral`. **`NumericFunction`** (`Round`,
  `RoundBanker`) is a new `enum class` in `ast.hpp`, after `BinaryOperator`.
- **`NumericCall` node** (`ast.hpp`/`ast.cpp`), declared after `TypeofCall`:
  `NumericCall(SourceLocation keyword, NumericFunction, std::unique_ptr<ASTNode> firstArgument,
  std::unique_ptr<ASTNode> secondArgument)`, with accessors `function()`, `firstArgument()`
  (reference), and `secondArgument()` (nullable pointer, like `LetDecl::initializer()`). The
  argument names are neutral (`first`/`second`, not `value`/`precision`) because `intdiv` (task
  18) also uses the node. The constructor throws `InternalError` for a null first argument only.
  The node does not check arity (plan section 4.11: the parser enforces it); `evaluate` raises
  `InternalError` for a second argument on a one-argument function. The constructor, accessors,
  `kind()`, `detachChildren`, and the worklist destructor are final code, written like
  `BinaryExpr` (same precedent as task 3's `FloatLiteral`).
- **Numeric pseudo-calls as statements.** `docs/end-users/src/reference/functions.md` says "A
  pseudo-call may be a statement on its own line", and plan section 4.7.1 says the rounding
  functions follow every existing pseudo-function rule. So `round(1.5)` alone on a line is an
  `ExprStmt`. `ExprStmt`'s constructor (final code) now also accepts `NodeKind::NumericCall`, and
  `parseStatement` routes a numeric keyword at statement start to `parseNumericCall`. Tests pin
  this (parser, validator, evaluator), and plan 0004 section 4.8.2 "an expression statement is
  still only a call or a pseudo-call" agrees.
- **`RuntimeErrorKind::IntegerRange`** is appended last, with a doc comment. Its message,
  `result out of Integer range`, is passed by the thrower (as for every other kind).
- **Validator switches.** In the six module-item and statement switches, `NumericCall` joins the
  existing group of kinds that never reach them (final code, as the gates allow). The two
  expression switches have stubs that return `staticTypeDynamic()`, marked "Plan 0004 task 6
  stub". The dynamic type skips static checks, so no existing result changes.
- **Parser stub.** A new file-local `isNumericPseudoFunctionKeyword(TokenKind)` (final code)
  names the keywords that have a grammar rule (`round`, `round_banker`; tasks 8, 17, and 18
  extend it). `parsePrimary` gets `case KeywordRound: case KeywordRoundBanker: return
  parseNumericCall();`, and `parseStatement` gets the statement route. The stub
  `parseNumericCall` throws `SyntaxError(peek().location, "invalid expression")`, which is
  exactly the pre-task result in expression position (same location; in statement position only
  the message differed, and no existing test uses these words). The parser's `TokenKind`
  switches keep their `default:` labels.
- **Evaluator stub.** `NumericCall::evaluate` takes the evaluation-depth guard at the keyword,
  raises `InternalError` for a null environment, and returns `context.nullObject()`, marked as a
  stub.
- **Module-level order.** In a module-level initializer the generator throws
  `not allowed in a module-level initializer` at the keyword before looking at the arguments, as
  `CallExpr`, `EchoCall`, and `TypeofCall` already do. A unit test pins this
  (`const X: Integer = round(nope)` fails at `round`).
- **Committed CLI fixtures.** The two T4-RND-N-1 fixtures (about 1.5 KB and 2.3 KB lines) are
  committed like the existing `t3_nest_*` fixtures, rather than adding a mode to the shared
  `run_case.cmake`. They and the `1` + 300 zeros fixture were written by a short script and
  verified by counting (127 `round(f(` and 255 `)`; 128 `f(round_banker(` and 256 `)`; 301
  zeros including `.0`). An attempt to type them by hand miscounted and was replaced.

### Guidance for the generator (task 6 implementation)
These edits were checked in a scratch copy of the tree (deleted afterwards). With them, the Debug
build is warning-free, all 752 tests pass (Catch2: 353 cases, 7023 assertions), and a
`PHILIOS_CLANG_TIDY=ON` build of `philios_core` has no findings.
- **`parser.cpp`.**
  - Add a file-local `[[nodiscard]] NumericFunction toNumericFunction(TokenKind kind)` next to
    `isNumericPseudoFunctionKeyword`: a `switch` with `KeywordRound -> Round`,
    `KeywordRoundBanker -> RoundBanker`, and `default: throw InternalError(...)` (a `TokenKind`
    switch, like `toTypeName`; allowed because `TokenKind` switches keep `default:`).
  - `parseNumericCall`: `const Token& keyword = advance();` map it; if the next token is not
    `LeftParen`, throw `SyntaxError(keyword.location, "expected pseudo-call argument list")`;
    then the same argument-list loop as `parsePseudoCall` (`enterNesting` at the `(`,
    `leaveNesting` on the trailing-comma path and after the `)`); then if the count is not 1,
    throw `SyntaxError(keyword.location, "pseudo-call requires exactly one argument")`; return
    `std::make_unique<NumericCall>(keyword.location, function, std::move(arguments.front()),
    nullptr)`. Remove the stub comment. (Sharing the argument-list loop with `parsePseudoCall`
    through a helper is fine if it stays warning- and tidy-clean.)
- **`validator.cpp`.**
  - `validateExpressionInFunction`: cast to `NumericCall`, call `validateExpressionInFunction`
    on `firstArgument()` and, if non-null, on `*secondArgument()` with `allowBareSymbol` false,
    then `switch (call.function())` with `Round` and `RoundBanker` returning
    `staticTypeFromDeclared(DeclaredType{TypeName::Integer, false})`, followed by
    `throw InternalError(...)` after the switch (the file's pattern). No `default:`.
  - `validateModuleInitializerExpression`: delete the stub case and add `case
    NodeKind::NumericCall:` to the `CallExpr`/`EchoCall`/`TypeofCall` group that throws
    `kNotAllowedInModuleInitializer` at `expression.location()`.
- **`evaluate.cpp`.** Include `runtime/numeric/rounding.hpp` and `<cstdint>`. After the guard
  and null check: evaluate `firstArgument()` into a `Completion`, check `Normal` and non-null
  (`throwInternal` otherwise, as `TypeofCall` does), hold the value in a
  `std::shared_ptr<Object>`, and if `objectType() != ObjectType::Float` throw
  `RuntimeError(ArgumentType, firstArgument().location(), "argument type does not match
  parameter type")` (the `echo` text). Read `static_cast<const Float&>(*value).value()`. Then
  `std::optional<std::int64_t> rounded;` and an exhaustive `switch (function())`: each case
  first throws `InternalError` if `secondArgument() != nullptr`, then calls
  `roundHalfAwayFromZero` (`Round`) or `roundHalfToEven` (`RoundBanker`). If `!rounded`, throw
  `RuntimeError(RuntimeErrorKind::IntegerRange, location(), "result out of Integer range")`.
  Return `Completion{CompletionKind::Normal, std::make_shared<Integer>(*rounded)}`. Do not use
  `Integer::value()` (task 7) and do not cache results.
- No `default:` on `NumericFunction` or `NodeKind`, no change to `ast.*`, `errors.*`, or any
  test, and no other file needs a change.

### Tests added
- `tests/unit/frontend/ast/ast_test.cpp`: `NumericCall` construction and accessors with and
  without a second argument (function, keyword location, argument locations), distinct kind,
  null first argument is `InternalError`, `ExprStmt` accepts it, `detachChildren` with one
  argument, nothrow traits, and iterative destruction (200,000 nested calls; deep chains in both
  arguments under a `FunctionDecl`; 200,000 alternating `NumericCall`/`TypeofCall` in an
  `ExprStmt`).
- `tests/unit/common/errors_test.cpp`: `IntegerRange` is distinct from all 13 earlier kinds; it
  formats as `main.phil:2:12: runtime error: result out of Integer range`; copies keep it.
- `tests/unit/frontend/parser/parser_test.cpp`:
  - node shape of `round(1.5)`, `round_banker(1.5)`, `round(-2.5)`; arguments of any kind
    (`1`, `null`, `"a"`, `true`, `x`, `f()`) parse;
  - statements (`round(1.5)`, `round_banker(x)` alone) and positions inside `echo`, `typeof`, a
    call, `==`, `!`, a `let` initializer, a nested numeric call, and a module-level initializer;
  - T4-RND-A-3: `()`, `(1.5, 2)`, `(1.5, 0)`, `(1.5, 2, 3)`, `(x, y)` fail at the keyword as a
    statement, a return value, and a `typeof` argument; a trailing comma fails at the `)`;
  - T4-RND-A-4: both words as function, parameter, `let`, `const` (function and module level),
    and `symbol` names; `return w`, `typeof(w)`, `f(w)`, `w` alone, `w = 1`, `w` as an
    initializer, `w == 1`, `!w`, `echo(w)` fail at the word; `Round`, `rounding`, `round_`,
    `round_bankers` are valid names;
  - T4-RND-N-1: 255 lists (rounding and call lists mixed; 255 nested `round_banker`) accepted;
    the list opening level 257 fails at its `(` (mixed, all `round`, and statement-level).
- `tests/unit/analysis/semantic_analyzer/validator_test.cpp`: T4-RND-I-4 (`type mismatch` at the
  keyword for `String`, `Float`, `?Float`, `Boolean`, `Symbol`, `null`, `const Float`, and
  assignment targets; `!round(1.5)` is `operand of ! must be Boolean` at `round`; `Integer`,
  `?Integer`, `Object`, `?Object`, `typeof`, `==`, return, statement, and argument uses
  validate); DQ-5 b (`round(1)`, `round(null)`, `round("a")`, `round_banker(true)` and others
  validate); T4-RND-A-5 (at the keyword, also inside `==` and `!`, and before argument errors);
  T4-RND-A-6 (`undefined identifier`, the `main` error, `used before declaration`,
  `symbol not allowed here`, and a name inside a nested call).
- `tests/unit/runtime/evaluator/evaluate_test.cpp`: every T4-RND-I-1 and -2 value (plus +-1.5,
  `round_banker(-0.5)`, and 2^52 + 1 for both); T4-RND-I-3 in-range boundaries for both
  functions and `IntegerRange` at 2:12 with the exact message for 2^63 (two spellings),
  `-9223372036854777856.0`, +-10^300, and 2^64; `IntegerRange` at the keyword in a nested
  position after the argument ran (stdout `big`); T4-RND-I-4 `typeof` output; T4-RND-A-1
  (`ArgumentType` at the argument for `1`, `null`, `"a"`, `true`, `-7`, an `Object`-held
  `Integer`, a `null` `?Float`, and a nested `round`); evaluation order (argument once, before
  the check; argument errors propagate; statement form); direct-node checks (a new `Integer`
  each time, `RecordingNode` evaluated exactly once, second argument and null environment are
  `InternalError`); the evaluation-depth guard at the keyword, before the argument.
- CLI (block appended to `tests/cli/cli_cases.cmake`; 39 new fixtures `t4_rnd_*`): T4-RND-I-1
  (exits 3, 253, 2, 1), T4-RND-I-2 (2, 4, 254), T4-RND-I-3 (two in-range programs exit 0; three
  `IntegerRange` cases at 2:12, exit 70, with the message), T4-RND-I-4 (exit 2; two
  `type mismatch` cases; stdout `Integer`), T4-RND-A-1 (four runtime cases at the argument),
  T4-RND-A-3 (four syntax cases at 2:12), T4-RND-A-4 (nine syntax cases at the word; near names
  exit 5), T4-RND-A-5 (1:20), T4-RND-A-6 (two cases at 2:18 with messages), T4-RND-N-1 (exit 2;
  syntax error at 4:1931).

### Status at the end of the stub stage
- `build`, `build-asan`, and `build-tidy` build with no warnings and no clang-tidy findings.
- `ctest` runs 752 tests in each build. As expected against the stubs, 26 fail in `build` and
  `build-tidy`: `philios_tests` and 25 new Task 6 CLI cases. The 14 other new CLI cases (all
  T4-RND-A-3 and T4-RND-A-4 cases) already pass, because the stub parser fails at the same word.
  In `build-asan` the known flaky `t_parse_5_long_line` also timed out in the parallel run and
  passed when rerun alone (15.9 s; 17.0 s after a final comment-only rebuild of all three trees,
  which gave the same results). There were no ASan or UBSan reports.
- `philios_tests`: 353 cases, 337 pass (6444 of 6532 assertions). The 16 failing cases are all
  new Task 6 cases in `parser_test.cpp`, `validator_test.cpp`, and `evaluate_test.cpp`. The new
  `ast_test.cpp` and `errors_test.cpp` cases pass, because those members are final code. Every
  pre-existing case passes.

### Open questions
- None. Every behavior these tests check is defined by plan 0004 sections 4.7.1 to 4.7.3, 5.2 to
  5.4, and 9.3 and 9.5, or by the existing pseudo-function rules those sections adopt (statement
  form; order of the module-level error).


## Task 6 - Implementation (2026-12-06)
- **Earlier-run artifacts used.** Built on the existing Task 6 stubs/tests and Task 3 plus Task 5 implementation state.
- **Parser (`src/frontend/parser/parser.cpp`).**
  - Added `toNumericFunction(TokenKind)` to map `round` and `round_banker` to `NumericFunction::Round` and `NumericFunction::RoundBanker`.
  - Implemented `parseNumericCall` with the same argument-list nesting and trailing-comma behavior as other pseudo-calls.
  - Enforced exactly one argument and report arity failures at the keyword with `pseudo-call requires exactly one argument`.
- **Validator (`src/analysis/semantic_analyzer/validator.cpp`).**
  - Implemented `NodeKind::NumericCall` in `validateExpressionInFunction`: validates first argument (and second if present), returns static type `Integer` for `Round` and `RoundBanker` through an exhaustive `NumericFunction` switch.
  - Implemented module-initializer behavior by moving `NodeKind::NumericCall` into the existing `not allowed in a module-level initializer` rejection group.
- **Evaluator (`src/runtime/evaluator/evaluate.cpp`).**
  - Added `runtime/numeric/rounding.hpp` and implemented `NumericCall::evaluate` for `Round` and `RoundBanker`.
  - Evaluation order: depth guard, evaluate first argument, runtime-check argument type is `Float`, compute with `roundHalfAwayFromZero` or `roundHalfToEven`, raise `IntegerRange` at the keyword when the core returns no value.
  - Preserved Task 6 invariant: second argument on one-argument functions is an `InternalError` route.

### Verification
- `cmake --build build -j "$(nproc)"`: pass.
- `ctest --test-dir build -j "$(nproc)" --output-on-failure`: 752/752 pass.
- `cmake --build build-asan -j "$(nproc)"`: pass.
- `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure`: known flaky `t_parse_5_long_line` timed out (20.22 s).
- Required flaky rerun: `ctest --test-dir build-asan -R "^t_parse_5_long_line$" --output-on-failure`: pass (17.26 s).
- Second full `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure`: same known flaky timeout only (20.31 s).
- `cmake --build build-tidy -j "$(nproc)"`: pass with no clang-tidy findings.
- `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure`: 752/752 pass.

## Task 7 - Stubs and preliminary tests (2026-12-07)
- **Earlier runs.** None found. Task 7 `Stub and tests` was `Pending`; `integer.{hpp,cpp}` and
  `integer_test.cpp` had no `value()` member or test, and this file had no Task 7 entry.
- **Dependencies.** None (task record). Tasks 1 to 6 are complete.

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **Declaration.** `[[nodiscard]] std::int64_t value() const noexcept;` is declared in
  `integer.hpp` after `equals`, in the public section, with a doc comment that cites DR-2 (a)
  and plan 0004 section 4.3. It returns by value, so the private `value_` is never exposed by
  reference. It mirrors `Float::value()` (task 4).
- **Stub body.** `integer.cpp` defines it out of line (like every other `Integer` member) and
  returns `0`, marked "Plan 0004 task 7 stub". The constructor, `objectType`, `exitStatus`, and
  `equals` are unchanged.
- **No other file changes.** No consumer uses the accessor yet (task 6 guidance said not to); tasks
  8, 12, 14, 15, and 18 are its consumers. No `CMakeLists.txt` change is needed.

### Guidance for the generator (task 7 implementation)
- In `integer.cpp`, replace the stub body with `return value_;` and remove the stub comment.
  Change nothing else. Do not rewrite `equals` or `exitStatus` in terms of `value()` (the task
  says they stay unchanged).

### Tests added
- `tests/unit/runtime/object_model/integer_test.cpp` (added `<type_traits>` and `<utility>`):
  - "T4-FLT-INV-U-2 Integer::value returns the stored value unchanged": `noexcept` and the
    `std::int64_t` return type (static checks); `0`, `-1`, `300`, `INT64_MIN`, `INT64_MAX`.
  - "T4-FLT-INV-U-2 Integer::value does not change the object's other results": repeated reads
    of `-1` give the same value; `exitStatus` and `objectType` are unaffected.
  - "T4-FLT-INV-U-2 Integers with equal value() results satisfy equals": for each listed value,
    two Integers have equal `value()` results and `equals` holds both ways; `1` and `2` differ
    in both.

### Status at the end of the stub stage
- `build`, `build-asan`, and `build-tidy` build with no warnings and no clang-tidy findings.
- `ctest` runs 752 tests in each build. As expected against the stub, only `philios_tests`
  fails in `build` and `build-tidy`. In `build-asan` the known flaky `t_parse_5_long_line` also
  timed out (20.40 s) in the parallel run and passed when rerun alone (18.69 s). No ASan or
  UBSan reports.
- `philios_tests`: 356 cases, 353 pass (7045 of 7056 assertions). The 3 failing cases are exactly
  the 3 new Task 7 cases (11 failing assertions; the `0` checks and the static checks already
  pass against the stub). Every pre-existing case passes.

### Open questions
- None. The accessor is defined by DR-2 (a) and plan 0004 section 4.3.


## Task 7 - Implementation (2026-12-07)
- **Earlier-run artifacts used.** Built on the existing Task 7 stubs/tests already present in
  `src/runtime/object_model/integer.cpp` and
  `tests/unit/runtime/object_model/integer_test.cpp`.
- **Implemented exactly the planned change.** In `Integer::value()`, replaced the stub body with
  `return value_;` and removed the stub comment. No other `Integer` behavior changed.
- **Task record update.** `plans/0004-implementation-tasks.md` Task 7 `Implementation` moved
  `Pending` -> `In progress` -> `Done` after gates passed.

### Gate results (Task 7 implementation)
- `cmake --build build -j "$(nproc)"`: pass.
- `ctest --test-dir build -j "$(nproc)" --output-on-failure`: 100% passed (752/752).
- `cmake --build build-asan -j "$(nproc)"`: pass.
- First `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure`: known flaky
  `t_parse_5_long_line` timed out (20.42 s); all other tests passed.
- Required flaky rerun: `ctest --test-dir build-asan -R "^t_parse_5_long_line$" --output-on-failure`:
  pass (16.53 s).
- Second `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure` (gate recheck):
  same known flaky timeout only (20.47 s).
- Required flaky rerun after recheck: `ctest --test-dir build-asan -R "^t_parse_5_long_line$" --output-on-failure`:
  pass (16.58 s).
- `cmake --build build-tidy -j "$(nproc)"`: pass with no clang-tidy findings.
- `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure`: 100% passed (752/752).


## Task 7 - Revision 1 (2026-12-07)
- **Finding addressed.** Code review Task 7 Round 1, Low: `src/runtime/object_model/integer.hpp:39`
  was 108 columns, over the 100-column style limit. Valid and within Task 7 scope.
- **Change.** Reflowed the `Integer::value()` documentation paragraph in `integer.hpp` across
  three lines. The wording is unchanged; no code, test, or other line changed.
- **Same-issue check.** Every other line Task 7 added in `integer.hpp`, `integer.cpp`, and
  `integer_test.cpp` is at most 100 columns; none of these files has a longer line now.
- **No justifications or deferrals.** No finding conflicted with the plan.
- **Task record update.** Task 7 `Revision` moved `Not required` -> `Pending` -> `Done`.

### Gate results (Task 7 revision 1)
- `git diff --check` for Task 7 files: pass.
- `cmake --build build -j "$(nproc)"`: pass.
- `ctest --test-dir build -j "$(nproc)" --output-on-failure`: 100% passed (752/752).
- `cmake --build build-tidy -j "$(nproc)"`: pass with no clang-tidy findings.
- `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure`: 100% passed (752/752).


## Task 8 - Stubs and preliminary tests (2026-12-07)
- **Earlier runs.** None found. Task 8 `Stub and tests` was `Pending`; no `RoundFloat`,
  `RoundFloatBanker`, or `NonFiniteResult` enumerator, no Task 8 test, no `t4_rnd_f_*` or
  `t4_rnd_a_*_float_*` fixture existed, and this file had no Task 8 entry.
- **Dependencies.** Tasks 6 and 7 are complete (Done, Done, Review GO).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **Enumerators (final code).** `NumericFunction::RoundFloat` and `RoundFloatBanker` are appended
  after `RoundBanker` in `ast.hpp`; `RuntimeErrorKind::NonFiniteResult` is appended after
  `IntegerRange` in `errors.hpp`. Both have doc comments. The thrower passes the message
  `result is not a finite number`, as for every other kind. No `RuntimeErrorKind` switch exists.
- **Node.** `NumericCall` needs no new member: `secondArgument()` is `precision`. Only its doc
  comments change (arity, `precision`, `NonFiniteResult`, and the `RoundFloat` evaluation order).
- **Validator stub.** `RoundFloat` and `RoundFloatBanker` get a case in the
  `validateExpressionInFunction` `NumericFunction` switch that returns `staticTypeDynamic()`,
  marked "Plan 0004 task 8 stub" (as task 6 did). The dynamic type skips static checks, so no
  existing result changes. The module-level route already covers every `NumericCall`.
- **Evaluator stub.** In `NumericCall::evaluate`, the new cases return
  `Completion{Normal, context.nullObject()}`, marked as a stub. The depth guard and the `value`
  check already run before the switch, so they are final.
- **Parser.** No code change in the stub stage: both words keep failing at the word (`invalid
  expression` or `invalid statement`), which is already the T4-RND-A-3 and T4-RND-A-4 location.
  Only the doc comments of `parseNumericCall` and `Parser::parseProgram` describe task 8.
- **Arity message (implementation choice; plan section 5.2 gives no text in `code`).** The
  generator should use `pseudo-call requires one or two arguments` for `round_float` and
  `round_float_banker`. `pseudo-call requires exactly one argument` would be wrong for them. No
  test pins either text. The developer may change the wording later.
- **Precision expressions.** `precision` is any expression whose runtime class is `Integer`
  (an `Object` or `?Integer` holding an `Integer` passes), as for every runtime-checked argument
  (DQ-5 b). An omitted `precision` stays a null `secondArgument()` (the parser does not add a
  `0` node); the evaluator uses `0`.
- **CLI layout.** The new registrations break before `STATUS` (and, for the longest names,
  before `FIXTURE`) so every new line is at most 100 columns. The existing registrations are
  unchanged. The `DBL_MAX` literal in three fixtures is the exact 309-digit value of
  `std::numeric_limits<double>::max()` followed by `.0` (checked with Python
  `int(sys.float_info.max)`).
- **Validator doc comment.** One sentence in `validator.hpp` was extended for the `Float` static
  type; the following existing lines were not reflowed (preservation), so one line is short.

### Guidance for the generator (task 8 implementation)
These edits were checked in a scratch copy of the tree (deleted afterwards). With them, the Debug
build is warning-free and all 779 tests of a `PHILIOS_CLANG_TIDY=OFF` build pass (every new unit
and CLI case included). The scratch code was minimal; the generator still runs clang-tidy.
- **`parser.cpp`.**
  - `isNumericPseudoFunctionKeyword`: also return true for `KeywordRoundFloat` and
    `KeywordRoundFloatBanker`; update its comment.
  - `toNumericFunction`: add `KeywordRoundFloat -> RoundFloat` and
    `KeywordRoundFloatBanker -> RoundFloatBanker` (it keeps its `default:`; it is a `TokenKind`
    switch).
  - `parsePrimary`: add both keywords to the `case` group that calls `parseNumericCall()`.
  - `parseNumericCall`: after the `)`, check arity per function. A clean form is an exhaustive
    file-local `switch (function)` (no `default:`) that gives the maximum count (1 for
    `Round`/`RoundBanker`, 2 for `RoundFloat`/`RoundFloatBanker`); then if the count is 0 or
    above the maximum, throw `SyntaxError(keyword.location, ...)` with the existing text for
    one-argument functions and `pseudo-call requires one or two arguments` for the others. Move
    `arguments[1]` into the node's second argument when there are two.
- **`validator.cpp`.** Replace the stub with
  `return staticTypeFromDeclared(DeclaredType{TypeName::Float, false});` and remove the stub
  comment. Both arguments are already validated with `allowBareSymbol` false.
- **`evaluate.cpp`.** Replace the stub case. Keep the `value` check before the switch. In the
  new case:
  1. `std::int64_t precision = 0;`
  2. If `secondArgument() != nullptr`: evaluate it into a `Completion`, `throwInternal` unless it
     is `Normal` and non-null, hold the value in a `std::shared_ptr<Object>`, and if its
     `objectType()` is not `ObjectType::Integer` throw `RuntimeError(ArgumentType,
     secondArgument()->location(), "argument type does not match parameter type")`. Read
     `static_cast<const Integer&>(*object).value()` (task 7).
  3. `TieRule::HalfAwayFromZero` for `RoundFloat`, `TieRule::HalfToEven` for
     `RoundFloatBanker`; call `roundToPrecision(value, rule, precision)`.
  4. If empty, throw `RuntimeError(RuntimeErrorKind::NonFiniteResult, location(),
     "result is not a finite number")`.
  5. Return `Completion{Normal, Float::create(*result)}`; the factory makes a zero `+0.0`.
  Consider a file-local helper (call, context, environment, `value`) to keep the recursive
  `evaluate` frame small (see the plan 0001 stack note at the top of `evaluate.cpp`). Pick the
  rule with an exhaustive `switch` (no `default:`).
- No change to `ast.*`, `errors.*`, any test, or any fixture is needed.

### Tests added
- `tests/unit/common/errors_test.cpp`: `NonFiniteResult` is distinct from all 14 earlier kinds;
  it formats as `main.phil:2:12: runtime error: result is not a finite number`; copies keep it.
- `tests/unit/frontend/ast/ast_test.cpp`: `NumericCall` with `RoundFloat` and `RoundFloatBanker`,
  with and without a precision argument (function, locations, kinds); destruction with both
  arguments; null first argument is `InternalError`; the four rounding enumerators are distinct;
  deep chains in both arguments of a `RoundFloatBanker` call are destroyed without recursion.
- `tests/unit/frontend/parser/parser_test.cpp`:
  - node shape of `round_float(1.5, 2)`, `round_float_banker(0.125, 2)`, one-argument calls (no
    second argument), negative literals in both positions including `INT64_MIN` as precision,
    and arguments of any kind;
  - statements (`round_float(1.5)`, `round_float_banker(x, p)`), positions inside `typeof`,
    `echo`, `==`, a call, a `let` initializer, numeric calls nested in both arguments, and a
    module-level initializer;
  - T4-RND-A-3: `()`, `(1.5, 2, 3)`, `(x, y, z)`, `(1.5, 2, 3, 4)` fail at the keyword as a
    statement, a return value, and a `typeof` argument; trailing commas fail at the `)`;
  - T4-RND-A-4: both words as function, parameter, `let`, `const` (function and module level),
    and `symbol` names; `return w`, `typeof(w)`, `f(w)`, `w` alone, `w = 1`, initializer, `==`,
    `!`, `echo(w)`, and `w` as a precision argument fail at the word; near names are valid;
  - nesting: 255 nested `round_float_banker(..., 1)` lists accepted; level 257 fails at its `(`
    through the value and through the precision argument.
- `tests/unit/analysis/semantic_analyzer/validator_test.cpp`: T4-RND-F-5 static parts
  (`let f: Float = round_float(1.5)` validates; `type mismatch` at the keyword for `Integer`,
  `?Integer`, `String`, `Boolean`, `Symbol`, `null`, `const Integer`, and an assignment;
  `operand of ! must be Boolean` at the keyword; `Float`, `?Float`, `Object`, `?Object`,
  `typeof`, `==`, statement, and argument uses validate; a return value is left to runtime);
  DQ-5 b (wrong-class arguments validate); T4-RND-A-5 for both words (also inside `==`, with a
  mismatching type, and before a precision argument's own error); T4-RND-A-6 in both argument
  positions (undefined name, `main`, value before precision, used before declaration, bare
  symbol).
- `tests/unit/runtime/evaluator/evaluate_test.cpp` (bit-exact): every T4-RND-F-1, -2, -9 value and
  the finite T4-RND-F-3 values; extra cases (`round_float(-0.5)`, `round_float_banker(-1.5)`,
  `100.0` at 2, `0.30000000000000004` at 17); nine zero results that must be `+0.0` (T4-RND-F-3,
  -6, plus `-0.001` at 2, `0.0` at 3, `round_float_banker(0.5)`); T4-RND-F-4 (`DBL_MAX` at 0 and
  -309, `-DBL_MAX` at -309; `NonFiniteResult` at 2:12 with the message for both functions and
  both signs; at the keyword in a nested position after the argument ran); T4-RND-F-5
  (`typeof` writes `Float`); precision from a variable, an `Object`, a call, a `?Integer`, and
  `round(...)`; T4-FLT-EQ-U-1 (`round_float(-0.4) == 0.0` is `true`); T4-RND-A-1 (13 cases at
  the failing argument); T4-RND-A-2 (a value failure leaves stdout empty and does not evaluate
  precision; stdout `fg`; a precision failure after both ran; a precision error propagates;
  statement form; `ReturnType` for a Float returned from an `Integer` function); direct-node
  checks (a new `Float` each time, precision evaluated once after value, a value failure stops
  before precision, `NonFiniteResult` at the keyword, `+0.0`, null environment); the
  evaluation-depth guard at the keyword before either argument.
- CLI (block appended to `tests/cli/cli_cases.cmake`; 29 new fixtures): T4-RND-F-4 (two
  `NonFiniteResult` cases at 2:20, exit 70, with the message; an in-range program exits 2);
  T4-RND-F-5 (exit 2; `type mismatch` at 2:22; stdout `Float`); T4-RND-A-1 (runtime at 2:17 for
  `value`, 2:22 for `precision`); T4-RND-A-2 (runtime at 7:32 with empty stdout; stdout `fg`,
  exit 2); T4-RND-A-3 (three syntax cases at 2:12); T4-RND-A-4 (fourteen cases: thirteen syntax
  errors at the word, including `f(round_float)` at 4:7 and `typeof(round_float)` at 2:17, and
  near names, exit 5); T4-RND-A-5 for `round_float` (declaration error at 1:18).

### Status at the end of the stub stage
- `build`, `build-asan`, and `build-tidy` build with no warnings and no clang-tidy findings.
- `ctest` runs 781 tests in each build. As expected against the stubs, 13 fail in `build` and
  `build-tidy`: `philios_tests` and 12 new CLI cases (T4-RND-F-4, -5, A-1, A-2, and the A-5
  case). The 17 other new CLI cases (T4-RND-A-3 and -4) already pass, because the stub parser
  fails at the same word. In `build-asan` the known flaky `t_parse_5_long_line` also timed out
  (20.27 s) in the parallel run and passed when rerun alone (17.30 s). No ASan or UBSan report.
- `philios_tests`: 378 cases, 360 pass (7207 of 7324 assertions) in `build` and `build-asan`.
  The 18 failing cases are all new Task 8 cases in `parser_test.cpp`, `validator_test.cpp`, and
  `evaluate_test.cpp`. The 4 other new cases (`errors_test.cpp`, `ast_test.cpp`, and the
  depth-guard case) pass, because those members are final code. All 356 pre-existing cases pass.

### Open questions
- None. Every behavior these tests check is defined by plan 0004 sections 4.6, 4.7.1, 4.7.4,
  5.2 to 5.4, and 9.4 and 9.5, or by the existing pseudo-function rules those sections adopt.
  The arity message text is an implementation choice recorded above, not a language question.

## Developer decision - arity error messages (2026-12-07)
- The developer decided the wrong-argument-count error for `round_float()` and `round_float_banker()` uses the message `pseudo-call requires one or two arguments`.
- The same decision applies to `intdiv()` in Task 18, which uses `pseudo-call requires exactly two arguments`.
- `round()`, `round_banker()`, `floor()`, and `ceil()` keep the existing message `pseudo-call requires exactly one argument`.
- The class and location stay as plan section 5 states: a syntax error at the keyword.
- Tests for these cases must pin the exact message text.


## Task 8 - Implementation completion (2026-12-07)
- Continued from the stub state already present in this workspace; no reset was done.
- Parser implementation:
  - `round_float` and `round_float_banker` are now recognized by
    `isNumericPseudoFunctionKeyword`, `toNumericFunction`, and `parsePrimary`.
  - `parseNumericCall` now uses per-function max arity (1 for `round`/`round_banker`, 2 for
    `round_float`/`round_float_banker`), rejects 0 or too many arguments at the keyword, and moves
    the optional second argument into `NumericCall`.
  - The wrong-argument-count message for `round_float` and `round_float_banker` is exactly
    `pseudo-call requires one or two arguments` per the developer decision.
- Validator implementation:
  - `NumericFunction::RoundFloat` and `RoundFloatBanker` now return static type `Float`
    (`DeclaredType{TypeName::Float, false}`) after validating both arguments for name resolution.
- Evaluator implementation:
  - `NumericCall::evaluate` now fully implements `RoundFloat` and `RoundFloatBanker`:
    evaluate/check first argument as `Float`; evaluate optional precision only after value succeeds;
    check precision as `Integer`; read precision with `Integer::value()`; call
    `roundToPrecision(value, tieRule, precision)`; raise `NonFiniteResult` at the keyword when the
    core returns empty; return `Float::create(...)` so zero is canonical `+0.0`.
- Test updates for the arity-message decision:
  - Parser unit test `T4-RND-A-3` for `round_float`/`round_float_banker` now checks the exact
    message text.
  - CLI cases `t4_rnd_a_3_float_none`, `t4_rnd_a_3_float_three`, and
    `t4_rnd_a_3_float_banker_none` now pin the same exact message.
- Gates:
  - `build`: build + `ctest` pass.
  - `build-asan`: full `ctest` had only the known flaky timeout in `t_parse_5_long_line`; rerun of
    that test alone passed.
  - `build-tidy`: build + `ctest` pass with no new clang-tidy findings.

## Task 9 - Stub and tests stage (Part 1 completion check, 2026-12-07)
- First run for task 9; no earlier task 9 artifacts existed. Dependencies 1 to 8 were verified
  complete (`Stub and tests` and `Implementation` Done, `Review` GO).
- Nothing to stub. The task record says task 9 adds no test and changes no source ("Stub and
  unit-test work: none"), so no stub, docblock, unit test, or CLI fixture was written. The work
  of this stage is the preliminary coverage matrix below, for the implementation and review
  stages of task 9 to confirm.

### Coverage matrix: plan sections 9.1 to 9.5 (checked against `tests/` on 2026-12-07)
"Unit" means a Catch2 case tagged with the ID; "CLI" means `t4_*` registrations in
`tests/cli/cli_cases.cmake`. Every ID below was found in the owning tasks the "Traceability"
table names.

| Test ID | Unit | CLI | Owning tasks |
|---|---|---|---|
| T4-FLT-LEX-1 | yes | `t4_flt_lex_1_legal_declarations` | 1, 3 |
| T4-FLT-LEX-2 (Part 1 cases) | yes | `..._thousands_separator`, `..._integer_to_float` | 1, 2 |
| T4-FLT-LEX-3 to -6 | yes | 5, 4, 5, 3 cases | 1 |
| T4-FLT-LEX-7, -8 | yes | 4 + accepted, 3 + accepted | 1, 3 |
| T4-FLT-LEX-9 | yes | 2 cases | 1 |
| T4-FLT-LEX-10 | yes | `pass_minus`, `accepted_positions`, `bang_negative` | 1, 3 |
| T4-FLT-LEX-11 | yes | `t4_flt_lex_11_long_fraction` (generated) | 3 |
| T4-FLT-LEX-U-12 | yes | n/a (unit) | 1 |
| T4-FLT-TYPE-1 to -4 | yes | 4, 5, 4, 3 cases | 2, 3 |
| T4-FLT-EQ-U-1, INV-U-1, INV-U-2 | yes | n/a (unit) | 3, 4, 7, 8 |
| T4-RND-I-1 to -4 | yes | 4, 3, 5, 4 cases | 5, 6 |
| T4-RND-F-1 to -3, -6, -9 | yes | n/a (values are unit-only) | 5, 8 |
| T4-RND-F-4, -5 | yes | 3, 3 cases | 8 |
| T4-RND-A-1 | yes | 4 (`round`, `round_banker`) + 3 (`round_float`) | 6, 8 |
| T4-RND-A-2 | yes | `value_first`, `stdout_fg` | 8 |
| T4-RND-A-3 | yes | 4 + 3 cases | 6, 8 |
| T4-RND-A-4 | yes | 10 + 14 cases (all four words) | 1, 6, 8 |
| T4-RND-A-5, -6 | yes | 2, 2 cases | 6, 8 |
| T4-RND-N-1 | yes | 256 accepted, 257 rejected | 6 |
| T4-RND-U-3 | yes | n/a (unit) | 5 |

Deferred by the plan, not gaps: T4-FLT-LEX-2 `+1.1` (task 10) and `- 4.0` (task 15).

### AC-1 for the Part 1 rows of plan section 5
- 5.1 lexical: every Part 1 row (no digit after `.`, leading zero, identifier after the
  literal, out of range, negative zero, stray `.`) has CLI cases with class, location, exit 65,
  and the `code` message. The "new Part 2 position" row belongs to Part 2.
- 5.2 syntax: reserved word not followed by `(` or used as a name (T4-RND-A-4); wrong arity
  (T4-RND-A-3); `echo` with a `Float` literal (T4-FLT-TYPE-4); `UnsignedInteger` as a type
  (T4-FLT-TYPE-3); nesting above 256 counting numeric pseudo-call argument lists (T4-RND-N-1).
  The other rows are Part 2.
- 5.3 declaration: `type mismatch` for `Integer` against `Float` and the reverse
  (T4-FLT-TYPE-2, T4-RND-I-4, T4-RND-F-5); module-level pseudo-call (T4-RND-A-5). The operand
  rows are Part 2.
- 5.4 runtime: `ArgumentType` (T4-RND-A-1, T4-FLT-TYPE-4 `echo(f)`), `IntegerRange` for `round`
  and `round_banker` (T4-RND-I-3, both words), `NonFiniteResult` for both precision words
  (T4-RND-F-4), `AssignmentType` and `ReturnType` (T4-FLT-TYPE-2); the `InternalError` of the
  `Float` factory is reached by T4-FLT-INV-U-1.

### AC-2 (PF-1) check
- `git diff` of `tests/` shows exactly the three PF-1 changes of task 2 among existing tests:
  the `let x: Float = 1` row of T3-PARSE-6 in `parser_test.cpp`, `t2_type_4_parameter_float`
  (now exit 0), and `t3_parse_6_float_type` (now `type mismatch` at 2:20), plus the comment
  above the T3-PARSE-6 registrations. No other existing expectation was removed or changed;
  `run_case.cmake` only gained the `long_float_fraction` mode used by T4-FLT-LEX-11.

### Gap found (owning task 6; for the reviser)
- The developer decision "arity error messages (2026-12-07)" says tests of the wrong-arity cases
  must pin the exact message text, and that `round()` and `round_banker()` keep
  `pseudo-call requires exactly one argument`. The task 6 tests do not pin that text: the
  parser unit case "T4-RND-A-3 round and round_banker without exactly one argument fail at the
  keyword" checks only token and location, and the CLI cases `t4_rnd_a_3_round_none`,
  `t4_rnd_a_3_round_two`, `t4_rnd_a_3_banker_none`, and `t4_rnd_a_3_banker_two` have no
  `MESSAGE`. The source already emits that message (`parser.cpp`), so the fix is test-only and
  is within task 6's scope (plan section 9.5 T4-RND-A-3). Per the task 9 record, the gap is
  reported with its owning task, and the reviser fixes it there; this stage did not edit task 6
  tests.
- Decision (agent, Decision Ownership): no other gap was found. This is not a language-behavior
  question, so nothing is escalated.

### Baseline gates on the combined Part 1 state (this stage)
- `build`: build exit 0, no warnings; `ctest` 781 of 781 pass.
- `build-tidy`: build exit 0, no clang-tidy findings; `ctest` 781 of 781 pass.
- `build-asan`: build exit 0; `ctest` 780 of 781 in the parallel run, the one failure being the
  known flaky `t_parse_5_long_line` (20.30 s); rerun alone it passed (18.63 s). No ASan or
  UBSan report.

## Task 6 - Revision 1 (2026-12-07)
- **Finding addressed.** The Task 9 coverage check ("Gap found (owning task 6; for the
  reviser)") reported that the Task 6 wrong-arity tests did not pin the message text that the
  "Developer decision - arity error messages (2026-12-07)" section requires. The finding is
  valid and within Task 6 scope (plan section 9.5 T4-RND-A-3). Test-only; no source changed.
- **Changes.**
  - `tests/unit/frontend/parser/parser_test.cpp`, test case "T4-RND-A-3 round and round_banker
    without exactly one argument fail at the keyword": each of the statement, `return`, and
    `typeof(...)` checks now keeps its `SyntaxFailure` and checks that the message is exactly
    `pseudo-call requires exactly one argument`, following the Task 8 `round_float` test.
    The trailing-comma section is unchanged.
  - `tests/cli/cli_cases.cmake`: `t4_rnd_a_3_round_none`, `t4_rnd_a_3_round_two`,
    `t4_rnd_a_3_banker_none`, and `t4_rnd_a_3_banker_two` now pass
    `MESSAGE "pseudo-call requires exactly one argument"`. Class, location, and status are
    unchanged.
- **No justifications or deferrals.** No finding conflicted with the plan.
- **Task record update.** Task 6 `Revision` moved `Not required` -> `Pending` -> `Done`;
  `Review` set to `NO-GO` so the orchestrator reruns the Task 6 review gate on this change.

### Gate results (Task 6 revision 1)
- `cmake --build build -j "$(nproc)"`: pass.
- `ctest --test-dir build -j "$(nproc)" --output-on-failure`: 100% passed (781/781).
- `cmake --build build-tidy -j "$(nproc)"`: pass with no clang-tidy findings.
- `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure`: 100% passed (781/781).


## Task 9 - Implementation completion (2026-12-07)
- Continued from the existing Task 9 stub-stage coverage matrix and checks.
- Verified identity and dependencies before work:
  - plan `0004` at `plans/0004.md`, matching architecture and task-record stems;
  - task `## Task 9` exists;
  - dependencies 1 to 8 are complete (`Stub and tests` Done, `Implementation` Done,
    `Review` GO);
  - Task 9 `Stub and tests` is Done.
- Coverage check result:
  - Rechecked the Task 9 matrix for plan section 9.1 to 9.5 coverage and Part 1 AC-1 rows;
    no missing Part 1 case was found.
  - Confirmed the earlier Task 9 gap is now closed by Task 6 Revision 1:
    - `tests/unit/frontend/parser/parser_test.cpp` now pins
      `pseudo-call requires exactly one argument` in T4-RND-A-3 for `round` and
      `round_banker` wrong arity;
    - `tests/cli/cli_cases.cmake` now pins the same message for
      `t4_rnd_a_3_round_none`, `t4_rnd_a_3_round_two`,
      `t4_rnd_a_3_banker_none`, and `t4_rnd_a_3_banker_two`.
  - Confirmed the three PF-1 AC-2 updates from task 2 remain in place:
    - parser T3-PARSE-6 no longer treats `let x: Float = 1` as malformed type syntax;
    - `t2_type_4_parameter_float` is status 0;
    - `t3_parse_6_float_type` is declaration `type mismatch` at 2:20.
  - No new gap owned by an earlier task was found.

### Gate results (Task 9 implementation)
- `cmake --build build -j "$(nproc)"`: pass.
- `ctest --test-dir build -j "$(nproc)" --output-on-failure`: 100% passed (781/781).
- `cmake --build build-asan -j "$(nproc)"`: pass.
- `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure`:
  `t_parse_5_long_line` timed out (known flaky), all other tests passed.
- Required flaky rerun:
  `ctest --test-dir build-asan -R "^t_parse_5_long_line$" --output-on-failure`:
  pass (1/1).
- `cmake --build build-tidy -j "$(nproc)"`: pass.
- `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure`: 100% passed (781/781).

## Task 10 - Stubs and preliminary tests (2026-12-07)
- **Earlier runs.** None found. Task 10 `Stub and tests` was `Pending`; `token.hpp` had no
  operator kinds, and no `t4_op_*` or `t4_grp_*` fixture or registration existed.
- **Identity and dependencies.** Plan `0004` at `plans/0004.md`; tasks 1 and 9 are complete
  (`Stub and tests` Done, `Implementation` Done, `Review` GO).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **Token kinds (`src/frontend/lexer/token.hpp`).** `MinusMinus`, `Plus`, `Star`, `StarStar`,
  `Slash`, `Percent` (the plan's names; architecture section 6 item 4), inserted directly after
  `Minus` so the operator kinds sit together. No code depends on enumerator values or order;
  the parser's three `TokenKind` switches keep their `default:` labels, so no `-Wswitch`
  warning and no switch needed an edit. The `Minus` comment now says that a `-` that starts a
  MinusMinus pair is not a Minus, and that Minus is subtraction or unary minus.
- **`src/frontend/lexer/lexer.hpp`: doc only.** The file brief and the `tokenize` docblock now
  describe the six operator tokens, maximal munch, the comment-before-Slash rule, MinusMinus,
  and the new negative-literal positions (CH12), and say that MinusMinus and `)` are not
  positions.
- **`src/frontend/lexer/lexer.cpp`: no change at the stub stage.** The task's stub list names
  only the token kinds; all the behavior is in the existing `tokenize` loop, which the
  generator edits.
- **AC-2 section titles.** The plan says the T2-LEX-5 section title is updated to match; it is
  now "return --1 is MinusMinus, 1". For T-LEX-12 the plan names only the expectation change,
  but the old title "a final / is an unexpected character" would be false, so it is now
  "a final / is a Slash token" (a test-expectation update the plan implies). Both fixtures are
  unchanged.

### Guidance for the generator (task 10 implementation)
- **Order in the `-` branch:** first, if `peek(1)` is `-`, emit one `MinusMinus` (text `--`,
  location of the first `-`), consume two bytes, and `continue`, whatever the previous token
  is. Only then apply the negative-literal rule. `---` then lexes as MinusMinus and a `-` whose
  previous token is MinusMinus, which is not a position, so `---1` is MinusMinus, Minus, `1`.
- **`negativeLiteralContext`:** add `Plus`, `Minus`, `Star`, `StarStar`, `Slash`, `Percent`.
  Do not add `MinusMinus` or `RightParen`. Note that a lone `-` after a `Minus` (for example
  `5 - -1`) is then a literal start; `5--1` never gets there because of the MinusMinus check.
- **`+`, `%`:** single-byte tokens. **`*`:** `StarStar` if `peek(1)` is `*`, else `Star`.
  **`/`:** the existing `//` and `/*` checks already run before the token switch (before
  `applyIndentation`), so a `/` that reaches the token code is a `Slash`; place the `Slash`
  branch after them. A final `/` uses the bounds-checked `peek(1)` and is a Slash (T-LEX-12).
- Each new branch sets `lineHasCode = true` and resets `pendingContinuation`, like `(`.
- A line that starts with an operator is still a token at indentation like any other code, so
  call `applyIndentation` as the existing branches do (they run after it).
- No parser change: `Plus` reaches `parsePrimary`'s `default:` (`invalid expression` at the
  `+`), and `MinusMinus` reaches the existing errors at its first `-` (task 15 adds the DQ-21
  message), so `t2_lex_3_minus_minus_1` (syntax, 2:12) keeps passing.
- 100,000 adjacent `-` must stay one linear pass (no recursion, no rescanning).

### Tests added
- `tests/unit/frontend/lexer/lexer_test.cpp` (header comment paragraph added; new block
  appended after T4-RND-A-4 with an anonymous-namespace `ExpectedToken`, `checkTokens`,
  `OperatorCase`, `kArithmeticOperators`, `countOf`, and `kIntegerOutOfRange`):
  - "T4-OP-LEX-1": spaced and unspaced operators with byte columns and text; `***`, `****`,
    `* *`; `a//b`, `2 */*c*/ 3`, `a / /b`; each of `+`, `*`, `**`, `/`, `%` as the last bytes
    of exact-size storage.
  - "T4-OP-LEX-2": the plan's eight examples; every operator with `-1` and `-1.5` (spaced) and
    `-2.5` (unspaced, except `-`); `5--1`, `--x`; `- -x`; `a-1`, `a -1`, `f(1)-1`, `f(1)-0`,
    `x-y`, `null -1`.
  - "T4-OP-LEX-3": the plan's five errors at the second `-`; for every operator, `-0`, `-007`,
    `-0.0`, `-00.5`, `-1.`, `-1x`, and `-9223372036854775809` at the second `-`;
    `1 + -9223372036854775808` is INT64_MIN.
  - "T4-GRP-2": `(-2)`, `( -2 )`, `(-0.5)`; `(a)-1`, `(a) -1`, `(1)-1`; `(-0)`, `(-007)`,
    `(-0.0)` at the `-`.
  - "T4-NEG-7": `(-9223372036854775808)` one literal; `- 9223372036854775808`,
    `-/*c*/9223372036854775808`, `-(9223372036854775808)` out of range at the `9`.
  - "T4-NEG-10": `--x`, `---x`, `---1`, `----x`; MinusMinus after an operand, after `pass`,
    `=`, `(`, in `0--x`, `5---1`, `let a: Integer = 1--1`; none from `"--"`, `// --`,
    `/* -- */`, or `-/*c*/-x`; 100,000 and 100,001 adjacent `-`.
- `tests/unit/frontend/parser/parser_test.cpp` (header paragraph; one case appended):
  "T4-OP-PARSE-2 T4-FLT-LEX-2 a + where an operand is expected fails at the +" for
  `return +1`, `let b: Float = +1.1`, `return +x`, `return +(1)`, message
  `invalid expression`.
- CLI: 12 fixtures and registrations appended to `tests/cli/cli_cases.cmake` (no existing line
  changed): `t4_op_lex_3_minus_zero`, `_star_zero_seven`, `_minus_negative_zero`,
  `_plus_out_of_range`, `_plus_identifier` (lexical, 2:16); `t4_grp_2_negative_zero`,
  `_negative_zero_seven`, `_negative_zero_float` (lexical, 2:13); `t4_op_parse_2_plus_literal`,
  `_plus_identifier`, `_plus_group` (syntax, 2:12); `t4_flt_lex_2_unary_plus` (syntax, 2:20).
  Each pins the section 5 message, as section 5.1 and 5.2 give them in `code`.

### AC-2 updates made (plan AC-2, P2-T1)
1. `lexer_test.cpp`, "T2-LEX-5 every other - is its own Minus token", section "return --1 is
   Minus, Minus, 1" renamed "return --1 is MinusMinus, 1"; now expects `KeywordReturn`,
   `MinusMinus` at 1:8, `IntegerLiteral(1)` at 1:10. Same program.
2. `lexer_test.cpp`, "T-LEX-12", section "a final / is an unexpected character" renamed "a final
   / is a Slash token"; now expects a `Slash` at 3:1 with text `/` and a final `EndOfInput`, on
   the same exact-size storage. Same program.
- No other existing test was changed. A grep of `tests/cli/cases/*.phil` found `+`, `*`, `%`,
  `--`, and non-comment `/` only in comments, strings, and `t2_lex_3_minus_minus_1`, as the plan
  says.

### Status at the end of the stub stage
- `build`, `build-tidy`, `build-asan`: build exit 0, no warnings, no clang-tidy findings.
- `ctest` (all three trees): 793 tests; all 781 pre-existing tests pass, except that in
  `build-asan` the known flaky `t_parse_5_long_line` timed out (20.31 s) in the parallel run
  and passed alone. Failing as expected against the stubs: 9 new CLI cases (the T4-OP-LEX-3,
  T4-OP-PARSE-2, and `+1.1` cases) and the aggregate `philios_tests` entry. The three
  `t4_grp_2_*` cases already pass (`(` is an existing position).
- `philios_tests`: 385 cases, 378 pass. The 7 failing are the new T4-OP-LEX-1, -2, -3,
  T4-NEG-10, and T4-OP-PARSE-2 cases and the two AC-2-updated cases (T2-LEX-5, T-LEX-12). The
  new T4-GRP-2 and T4-NEG-7 cases already pass. No ASan or UBSan report.

### Open questions
- None. Every behavior these tests check is defined by plan sections 4.8.1, 4.8.2, 5.1, 5.2,
  6.1, 9.6, 9.14, 9.15, and AC-2. `---1` as MinusMinus, Minus, `1` follows from section 4.8.2
  ("`---` lexes as MinusMinus then one `-`, which lexes by the rules below") and the position
  list, which does not include MinusMinus.


## Task 10 - Implementation (2026-12-07)
- **Earlier-run artifacts used.** Built on the existing Task 10 stubs/tests and fixture
  registrations from this notes file; did not recreate tests.
- **Lexer operator tokens (`src/frontend/lexer/lexer.cpp`).**
  - Added token emission for `Plus`, `Star`, `StarStar` (maximal munch), `Slash`, and `Percent`.
  - Kept `Slash` tokenization after the existing `//` and `/*` comment checks, so comments still
    win before operator tokenization.
  - Added `MinusMinus` handling before the negative-literal rule, in every position; two adjacent
    `-` now always emit a single `MinusMinus` token at the first `-`.
- **Negative-literal positions (`src/frontend/lexer/lexer.cpp`).**
  - Extended `negativeLiteralContext()` to include `Plus`, `Minus`, `Star`, `StarStar`, `Slash`,
    and `Percent`, in addition to the prior contexts.
  - Did not add `MinusMinus` or `RightParen` as positions, matching task guidance.
- **Parser behavior for unary plus.** No parser changes were needed; once `+` lexes as `Plus`, the
  existing parser path reports `invalid expression` at the `+` for operand-position `+` cases.

### Gate results (Task 10 implementation)
- `cmake --build build -j "$(nproc)"`: pass.
- `ctest --test-dir build -j "$(nproc)" --output-on-failure`: 100% passed (793/793).
- `cmake --build build-asan -j "$(nproc)"`: pass.
- `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure`: one failure,
  `t_parse_5_long_line` timeout. This result failed the gate. A solo rerun does not pass a gate,
  and the test is not flaky. The verified results below replace it.
- `cmake --build build-tidy -j "$(nproc)"`: pass.
- `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure`: 100% passed (793/793).

## Developer decision - `t_parse_5_long_line` time limit (2026-12-07)
- The developer raised the run-time limit for the `long_line` mode in `tests/cli/run_case.cmake` from 20 seconds to 90 seconds.
- Under a parallel ASan `ctest` run, the 2 MiB case took 20.2 to 20.4 seconds and failed on the old limit. Alone it took 15 to 19 seconds.
- `t_parse_5_long_line` is a critical test. It must run and pass in every full gate run. It is not flaky, and a gate does not pass if any test fails in the full run.

## Task 10 - Verified gate results (2026-12-07)
- These results were collected after the `long_line` limit changed to 90 seconds. Each gate is a
  single full `ctest -j "$(nproc)" --output-on-failure` run with no excluded test.
- `cmake --build` in `build`, `build-asan`, and `build-tidy`: pass, no warnings, no clang-tidy
  findings.
- `build`: 793/793 passed. `t_parse_5_long_line` took 4.92 seconds.
- `build-asan`: 793/793 passed, with no sanitizer reports. `t_parse_5_long_line` took 31.22 seconds.
- `build-tidy`: 793/793 passed. `t_parse_5_long_line` took 13.18 seconds.
- These runs cover the cumulative tree for Tasks 1 to 10. They replace every earlier gate record in
  this file that relied on a solo rerun of `t_parse_5_long_line`.

## Task 11 - Stubs and preliminary tests (2026-12-07)
- **Earlier runs.** None found. Task 11 `Stub and tests` was `Pending`; the parser had no group
  rule, no `t4_grp_*` fixture other than the three Task 10 `t4_grp_2_*` cases existed, and this
  file had no Task 11 entry.
- **Identity and dependencies.** Plan `0004` at `plans/0004.md`; Task 10 (and Tasks 1 to 9) are
  complete (`Stub and tests` Done, `Implementation` Done, `Review` GO).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **No new AST node, enumerator, or validator/evaluator change** (plan sections 4.8.7, 4.8.8;
  DQ-15). Only `src/frontend/parser/parser.{hpp,cpp}` change.
- **`parser.hpp`: doc only.** The `maxNesting` parameter and the `parseProgram` `@throws` text
  now describe groups, the malformed-group errors, and the tree-height rule.
- **`parser.cpp` stubs** (architecture section 6 item 5 leaves names and the carrying mechanism
  to this stage):
  - `ParserImpl::ParsedExpression { std::unique_ptr<ASTNode> node; std::size_t height; }`,
    declared at the top of the private section so parse functions can return it. Height is
    carried with the subtree as a return value, not through a member side channel and not in the
    AST (plan: "carried, not stored").
  - `void checkExpressionHeight(std::size_t height, SourceLocation location) const`: stub with
    an empty body (`[[maybe_unused]]` parameters), so no result changes yet.
  - `std::unique_ptr<ASTNode> parseGroup()`: stub that throws `SyntaxError(peek().location,
    "invalid expression")`, exactly the pre-task result at a `(` in operand position.
  - `parsePrimary` gains `case TokenKind::LeftParen: return parseGroup();`. A call's `(` never
    reaches it (the Identifier case and the pseudo-call cases consume theirs), so this is the
    "any other operand-position `(`" of plan section 4.8.8. The `TokenKind` switch keeps its
    `default:`.
  - No unused data member was added (clang's `-Wunused-private-field`, reported through
    clang-tidy, would reject it); the generator adds the block-level member with its first use.
- **Generated CLI inputs.** `tests/cli/run_case.cmake` gains modes `group_nesting` and
  `group_nesting_module` (NESTING groups around the literal EXIT_VALUE, in `main`'s `return` or
  in `const N: Integer = ...` with `main` returning `N`) and `group_open` (100,000 `(`, then `1`,
  no `)`), documented in the header and removed after the run like the other generated inputs.
  The existing long cleanup regex line was left unchanged; a second `if` covers the new modes.
  EXIT_VALUE is reused as the innermost literal (`1` or `-2`) so no new driver variable is
  needed.
- **Message pinning in CLI cases.** `MESSAGE` is given only where plan section 5.2 gives the text
  in `code` (`invalid expression`, `expected ) after expression`, `invalid statement`,
  `nesting exceeds parser limit`, `not allowed in a module-level initializer`, and the existing
  `repeated ! is not allowed`). For "existing (the enclosing rule's message)" rows the CLI case
  checks class and location only; the parser unit tests pin those existing texts
  (`expected newline after return`, `expected newline`, `echo does not accept this literal`,
  `trailing comma in argument list`).
- **Prototype check.** The tests were checked against a prototype implementation in a scratch
  copy of the tree (deleted afterwards): Debug + clang-tidy build clean, 826 of 826 ctest tests
  pass, including every pre-existing nesting test (T4-OP-N-5).

### Guidance for the generator (task 11 implementation)
The prototype that passed all 826 tests did the following; the generator may restructure, but
the observable behavior must match.
- **Block level.** Add `std::size_t blockLevel_{0};` to `ParserImpl` and set
  `blockLevel_ = nesting_;` at the start of `parseStatement` and of `parseModuleItem`. Statements
  never nest inside expressions, so this is the block level of every expression parsed until the
  next statement (function body 1, module item 0).
- **`checkExpressionHeight`:** `if (blockLevel_ + height > maxNesting_) throw
  SyntaxError(location, "nesting exceeds parser limit");`.
- **Return heights.** `parseEquality`, `parseUnary`, `parsePrimary`, `parseGroup`,
  `parseCallExpression`, `parsePseudoCall`, and `parseNumericCall` return `ParsedExpression`.
  `parseExpression()` keeps returning `std::unique_ptr<ASTNode>` (`return parseEquality().node;`)
  for the top-level callers (return value, `let`/`const` initializer, assignment); the three
  statement routes in `parseStatement` take `.node`. Literals and names return height 0.
- **Argument lists** (all three loops): parse each argument with `parseEquality()`, keep the
  maximum height, and push `.node`. After the existing `)`, arity, and `echo` literal checks,
  call `checkExpressionHeight(maxArgumentHeight + 1, leftParen.location)` and return the node
  with that height. (Checking after the arity check follows "creating a node"; no test pins the
  order of the two errors.)
- **`parseUnary`:** after the operand, `checkExpressionHeight(operand.height + 1,
  bangToken.location)`.
- **`parseEquality`:** at each operator, before `enterNesting`, call
  `checkExpressionHeight(left.height + 1, operatorToken.location)` (the "left operand already
  too tall" rule); after the right operand, compute `1 + max(left, right)`, check it at the
  operator, and build the node. Keep the existing `openedLevels` cleanup.
- **`parseGroup`:** `advance()` the `(`; `enterNesting` at it; in a `try`, `parseEquality()`,
  then if `peek()` is not `RightParen` throw `SyntaxError(peek().location, "expected ) after
  expression")`, else consume it; on any exception `leaveNesting()` and rethrow; then
  `leaveNesting()`, add 1 to the inner height, check it at the `(`, and return the inner node
  with that height. Empty `()` needs no special code: `parseEquality` reaches `parsePrimary`'s
  `default:` at the `)`.
- Include `<algorithm>` for `std::max`. Remove the two "task 11 stub" sentences from the
  docblocks. No `default:` on any non-`TokenKind` switch; no change outside `parser.cpp`.

### Tests added
- `tests/unit/frontend/parser/parser_test.cpp` (header paragraph; block appended with helpers
  `kNestingLimitMessage`, `kMissingGroupCloseMessage`, `kGroupTrailingMain`,
  `checkSyntaxErrorWithMessage`, `leftChainLength`):
  - "T4-GRP-1 a group returns the inner expression's node with no extra node": `(1)`,
    `((((1))))`, `!(1 == 2)`, `!(!true)`, `(a == b) == c` (left child is the inner `Equal`,
    located at `a`), `a != (b == c)`, and groups around a string, `-2`, `-0.5`, a name, a call.
  - "T4-GRP-3 groups parse in every operand context": call and `round` arguments,
    `echo(typeof((1.5)))`, `let`, assignment, statement-level call argument, module-level
    `(1)` and `(round(1.5))`.
  - "T4-GRP-4 the echo literal rule sees through groups (DQ-16)": `echo((1))`, `((null))`,
    `((true))`, `((false))`, `((-1.5))`, `((-1))`, `(((1.5)))` at the literal; `echo((s))` and
    `echo(typeof((1)))` parse.
  - "T4-GRP-5 malformed groups fail at their plan location": empty `()` in six positions;
    missing `)` at end of line and end of file, in `let` and module-level initializers; `,` in a
    group (also inside a call's argument); unmatched `)`; `(f)(1)`, `(1)(2)`; statement-start
    `(f())`, `(a == b)`, `(1)`; `return (+1)`; `!!x` and `!(!!x)`.
  - "T4-GRP-6 calls and pseudo-calls still parse as calls": `f(1)`, `f (1)` (expression and
    statement), `echo("a")`, `typeof(x)`, `round_float(1.5, 2)`, and `f(1,)`.
  - "T4-GRP-N-1": 255/256 groups in a function body and 256/257 at module level, around `1` and
    `-2`; 127/128 alternating `(f(` levels.
  - "T4-GRP-N-2": 100,000 `(` without and with `)`, in a function body and at module level.
  - "Plan 0004 section 4.8.7 a chain on a deep left operand is bounded by tree height" (mirrors
    T4-OP-N-3 for `==` and `!=`): 200 calls or 200 groups then 55/56 operators; one group
    around 200 calls then 54/55; `!` on a group around 198 calls then 55/56; `let` and
    assignment; module level 200 groups then 56/57.
  - "Plan 0004 section 4.8.7 a too-tall call, pseudo-call, group, or ! fails at its token": an
    argument or operand of 200 calls plus a 54/55-operator chain makes a call (expression and
    statement), `typeof`, `echo`, `round`, `round_float_banker`, or a group fail at its `(`; a
    second group fails at the outer `(` (T4-GRP-N-3 with `==`); `!` fails at the `!` (53/54).
- `tests/unit/analysis/semantic_analyzer/validator_test.cpp` (header paragraph; block appended):
  "T4-GRP-3 const P: Integer = (round(1.5)) is not allowed at round" (1:21; also `((f()))` at
  1:22); "Plan 0004 groups are transparent to static checks (DQ-15)" (module-level groups
  validate; `let s: String = (1)` is `type mismatch` at the `1`; `!(1)` is `operand of ! must be
  Boolean` at the `1`; `((nope))` is `undefined identifier` at the name).
- `tests/unit/runtime/evaluator/evaluate_test.cpp` (header paragraph; block appended):
  "T4-GRP-1 groups evaluate to the value inside them" (`(1)`, `((((1))))`, `(-2)`, `!(1 == 2)`,
  `!(!true)`, `!(!false)`, `(1 == 1) == true`, `true == (1 != 1)`); "T4-GRP-4 echo((s)) writes
  the value of s"; "T4-GRP-3 echo(typeof((1.5))) writes Float; module-level groups initialize".
- CLI (block appended to `tests/cli/cli_cases.cmake`; 23 fixtures `t4_grp_*` and 10 generated
  cases): T4-GRP-1 (`single`, `nested`, exit 1); T4-GRP-3 (`typeof_float` stdout `Float`;
  `module_round` declaration 1:21); T4-GRP-4 (four syntax cases at 2:11; `echo_name` stdout
  `hi`); T4-GRP-5 (`empty_return` 2:13, `empty_argument` 2:8, `missing_close_line` and
  `missing_close_eof` 2:16, `comma` 2:14, `unmatched_close` 2:13, `extra_close` 2:15,
  `group_callee` and `group_call` 2:15, `statement_group` 2:5, `plus` 2:13, `repeated_bang`
  3:13); T4-GRP-6 (`calls` stdout `aIntegerFloat`, exit 1; `trailing_comma` 2:16); T4-GRP-N-1
  (`function_255`/`_256`, `module_256`/`_257`, each also `_negative`; rejections at 2:267 and
  1:276); T4-GRP-N-2 (`open`, `pairs`, at 2:267).

### Status at the end of the stub stage
- `cmake --build` in `build`, `build-asan`, and `build-tidy`: exit 0, no warnings, no
  clang-tidy findings.
- One full `ctest -j "$(nproc)" --output-on-failure` per tree, no test excluded and no rerun:
  826 tests in each; 797 pass and 29 fail in each. All 793 pre-existing tests pass in all three
  runs, including `t_parse_5_long_line` (6.51 s in `build`, 28.86 s in `build-asan`, 5.03 s in
  `build-tidy`). No ASan or UBSan report.
- Failing as expected against the stubs (identical in all three trees):
  - `philios_tests` (398 cases under ctest, 385 pass). The 13 failing cases are all new Task 11
    cases: T4-GRP-1 (parser and evaluator), T4-GRP-3 (parser, validator, evaluator), T4-GRP-4
    (parser and evaluator), T4-GRP-5, T4-GRP-N-1, T4-GRP-N-2, the two section 4.8.7 height
    cases, and the validator transparency case. "T4-GRP-6" already passes (calls are
    unchanged). Every pre-existing case passes.
  - 28 new CLI cases: `t4_grp_1_single`, `t4_grp_1_nested`, `t4_grp_3_typeof_float`,
    `t4_grp_3_module_round`, `t4_grp_4_echo_integer`, `_echo_null`, `_echo_true`,
    `_echo_negative_float`, `_echo_name`, `t4_grp_5_empty_return`, `_empty_argument`,
    `_missing_close_line`, `_missing_close_eof`, `_comma`, `_extra_close`, `_group_callee`,
    `_group_call`, `_plus`, `t4_grp_n_1_function_255`, `_function_256`, `_module_256`,
    `_module_257`, `_function_255_negative`, `_function_256_negative`, `_module_256_negative`,
    `_module_257_negative`, `t4_grp_n_2_open`, `t4_grp_n_2_pairs`.
  - Five new CLI cases already pass, because the stub keeps the pre-task errors at the same
    tokens: `t4_grp_5_unmatched_close`, `t4_grp_5_statement_group`, `t4_grp_5_repeated_bang`,
    `t4_grp_6_calls`, `t4_grp_6_trailing_comma`.

### Open questions
- None. Every behavior these tests check is defined by plan sections 4.5, 4.8.1, 4.8.7, 4.8.8,
  5.2, 5.3, 6.1, and 9.14, or by the existing messages those sections adopt ("existing", "the
  enclosing rule's message"). The order of a wrong-arity error and a height error on the same
  pseudo-call is not tested and is left as recorded in the generator guidance.


## Task 11 - Implementation (2026-12-07)
- **Earlier-run artifacts used.** Built on the existing Task 11 stubs and tests from the prior
  stub stage in this file.
- **Parser implementation (`src/frontend/parser/parser.cpp`).**
  - Implemented grouping parsing with `parseGroup`: `(` now opens a grouped expression in operand
    position, consumes exactly one inner expression, requires `)`, and returns the inner node
    unchanged (no AST node).
  - Added expression-height carrying with `ParsedExpression` return values across `parseEquality`,
    `parseUnary`, `parsePrimary`, `parseCallExpression`, `parsePseudoCall`, `parseNumericCall`,
    and `parseGroup`.
  - Implemented `checkExpressionHeight` as `blockLevel_ + height > maxNesting_` -> syntax error
    at the operator token, `!`, call/pseudo-call `(`, or group `(`.
  - Added `blockLevel_` capture at statement/module-item expression entry (`parseStatement`,
    `parseModuleItem`) so function-body expressions use level 1 and module initializers use 0.
  - Kept top-down nesting checks unchanged while adding bottom-up height checks. The group branch
    still releases nesting on every path (success and throw).
  - Call and pseudo-call argument parsing now computes maximum argument height and applies the
    same tree-height bound at the argument-list `(` after arity and existing echo-literal checks.
- **Verification run notes (strict gate runs).**
  - `cmake --build build -j "$(nproc)"`: pass.
  - `ctest --test-dir build -j "$(nproc)" --output-on-failure`: 826/826 pass,
    `t_parse_5_long_line` passed in 3.38 s.
  - `cmake --build build-asan -j "$(nproc)"`: pass.
  - `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure`: 826/826 pass,
    `t_parse_5_long_line` passed in 28.48 s, no sanitizer reports.
  - `cmake --build build-tidy -j "$(nproc)"`: pass, no clang-tidy findings.
  - `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure`: 826/826 pass,
    `t_parse_5_long_line` passed in 5.13 s.
- **Open questions.** None.

## Task 13 - Stubs and preliminary tests (2026-12-07)
- **Earlier runs.** None found. Task 13 `Stub and tests` was `Pending`;
  `src/runtime/numeric/arithmetic.*` and `tests/unit/runtime/numeric/arithmetic_test.cpp` did
  not exist, and this file had no Task 13 entry.
- **Identity and dependencies.** Plan `0004` at `plans/0004.md`; Tasks 5 and 9 are complete
  (`Stub and tests` Done, `Implementation` Done, `Review` GO).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **Files.** New `src/runtime/numeric/arithmetic.{hpp,cpp}` and
  `tests/unit/runtime/numeric/arithmetic_test.cpp`. `CMakeLists.txt` is unchanged; its
  `GLOB_RECURSE ... CONFIGURE_DEPENDS` picks up the new files. Namespace `philios`.
- **Error-code type** (architecture section 6 item 3). A new `enum class ArithmeticError
  { DivisionByZero, NonFiniteResult }`, and results as `std::variant` aliases:
  `IntegerResult = std::variant<std::int64_t, ArithmeticError>`,
  `FloatResult = std::variant<double, ArithmeticError>`, and
  `IntegerPowerResult = std::variant<std::int64_t, double, ArithmeticError>`.
  - `RuntimeErrorKind` is not reused: the core must not depend on the error-reporting layer,
    and `RuntimeErrorKind::DivisionByZero` arrives only in task 12, which depends on this task.
  - Not `std::optional`: the style guide reserves it for expected absence, not errors, and two
    distinct errors must be told apart.
  - `std::variant` of trivial types does not allocate and constructs `noexcept`, so the
    `noexcept` and no-allocation rule of Task 5 Revision 1 holds. Callers read it with
    `std::get_if` (style guide).
  - `IntegerPowerResult` has both value alternatives because the result class of
    `Integer ** Integer` depends on the exponent's sign at runtime (D8): the `std::int64_t`
    alternative means an `Integer` result, the `double` alternative a `Float` result.
- **Functions that cannot fail return the plain value** (no variant): `wrappingAdd`,
  `wrappingSubtract`, `wrappingMultiply`, `wrappingNegate` (`std::int64_t`), `integerToFloat`,
  and `floatNegate` (`double`).
- **Names** (architecture section 6 item 4): `wrappingAdd`, `wrappingSubtract`,
  `wrappingMultiply`, `wrappingNegate`, `integerRemainder`, `integerPower`, `integerToFloat`,
  `floatAdd`, `floatSubtract`, `floatMultiply`, `floatDivide`, `floatPower`, `floatNegate`.
  Task 18 adds `floorDivide` (the plan's name) here.
- **`integerToFloat`.** The mixed-operand conversion (plan section 4.8.3) is centralized in the
  core so the evaluator (tasks 12, 14) has one conversion point. `/` with two `Integer` operands
  converts both through it too.
- **Parameter names `lhs` and `rhs`.** Every binary function takes two parameters of the same
  type. clang-tidy `bugprone-easily-swappable-parameters` ignores the names `lhs` and `rhs` by
  default, so this passes without a suppression. The docblocks say which is the dividend, base,
  or exponent. The `noexcept` stubs leave the parameters unused, so the check's
  "used together" relaxation could not apply; this naming was chosen up front rather than
  restructuring later.
- **Zero divisor `-0.0`.** `floatDivide` treats a divisor of either zero sign as zero. A script
  never holds `-0.0` (the `Float` factory normalizes it), but the core's contract is "a zero
  divisor", and `rhs == 0.0` covers both.
- **Stub bodies** return a fixed placeholder (`0`, `0.0`, or the `0` value alternative) with
  `[[maybe_unused]]` parameters, under one comment in `arithmetic.cpp`. No docblock mentions the
  stub state.

### Guidance for the generator (task 13 implementation)
A prototype of the following, compiled with the test file in a scratch directory under
`-fsanitize=undefined,float-cast-overflow` (deleted afterwards), passed all 16 cases (318
assertions). Only `arithmetic.cpp` needs to change.
- **Wrapping ops.** Convert each operand with `static_cast<std::uint64_t>`, operate, and
  `static_cast<std::int64_t>` back. Negation is `0U - static_cast<std::uint64_t>(operand)`.
  Never use C++ unary `-` or signed `+`, `-`, `*` on `std::int64_t`.
- **`integerRemainder`.** `rhs == 0` gives `DivisionByZero`; `rhs == -1` gives `0` without
  evaluating `%`; otherwise `lhs % rhs`.
- **`integerPower`.**
  - `rhs >= 0`: square-and-multiply on `std::uint64_t` over the bits of `rhs`
    (`while (n != 0) { if (n & 1U) r *= x; x *= x; n >>= 1U; }`), at most 64 iterations; return
    the `std::int64_t` alternative.
  - `rhs < 0`: base 0 gives `DivisionByZero`; base 1 gives `1.0`; base -1 gives `-1.0` if the
    exponent is odd (test the low bit of `static_cast<std::uint64_t>(rhs)`), else `1.0`;
    otherwise clamp the exponent to at least -1100 with a comparison (never negate it) and
    return `std::pow(static_cast<double>(lhs), static_cast<double>(clamped))` as the `double`
    alternative. Construct the variant with explicitly typed values (`std::int64_t{...}`,
    `double`) so the alternative is never ambiguous.
- **`floatAdd`, `floatSubtract`, `floatMultiply`.** Compute, then return `NonFiniteResult` if
  `!std::isfinite(result)`.
- **`floatDivide`.** `rhs == 0.0` gives `DivisionByZero` before dividing; then the finiteness
  check.
- **`floatPower`.** `lhs == 0.0 && rhs < 0.0` gives `DivisionByZero`; otherwise `std::pow` and
  the finiteness check.
- **`floatNegate`.** `-operand` (exact; flips the sign bit). **`integerToFloat`.**
  `static_cast<double>(value)`.
- Do not include `<cfenv>`, read `errno`, or read floating-point flags. Remove the stub comment.

### Tests added
`tests/unit/runtime/numeric/arithmetic_test.cpp` (new; 16 test cases, tag `[arithmetic]`).
Compile-time checks pin `noexcept` and the result types of every function. Non-zero `double`
results are compared bit-exactly; zero results with `== 0.0`, because the `Float` factory
normalizes the sign (tasks 12 and 15 check the final `Float` bit-exactly). Mixed and `/` cases
convert their `Integer` operands with `integerToFloat`, as the evaluator will.
- T4-OP-INT-1: every plan value for `+`, `-`, `*`, plus `INT64_MAX + INT64_MAX`,
  `INT64_MIN + INT64_MIN`, `INT64_MAX - -1`, `-1 - INT64_MAX`, `INT64_MIN * INT64_MIN`,
  `INT64_MAX * INT64_MAX`.
- T4-NEG-2 (Integer): `INT64_MIN`, `INT64_MAX`, `-INT64_MAX`, 5, -5, 0; negation equals
  `0 - v` for seven boundary values.
- T4-OP-MOD-1: every plan value, plus `INT64_MIN % 1` and `INT64_MIN % INT64_MIN`.
  T4-OP-MOD-2: `5 % 0`, `0 % 0`, and the `INT64_MIN` and `INT64_MAX` dividends.
- T4-OP-FLT-1 (core part): every plan value; `0.1 + 0.2` is `0.30000000000000004` and not
  `0.3`, bit-exact; zero results; underflow to zero and to the smallest subnormal is a value;
  `DBL_MAX + 2^969` stays `DBL_MAX`.
- T4-OP-FLT-2: every plan case, with `0 - DBL_MAX - DBL_MAX` as its two steps; the overflow
  midpoint `DBL_MAX + 2^970` (plan section 6.2); `1.0 / smallest subnormal`.
- T4-OP-DIV-1: every plan value, including `INT64_MIN / -1` = 2^63 and
  `9007199254740993 / 1`. T4-OP-DIV-2: every plan zero divisor, plus `DBL_MAX / 0.0` and a
  `-0.0` divisor (the pre-factory form of `round_float(-0.4)`).
- Mixed conversion (plan section 4.8.3): 0, +-1, 2^53 + 1 and 2^53 + 3 (ties to even),
  `INT64_MAX` (2^63), `INT64_MIN`.
- T4-OP-POW-1: every plan value, plus `-1 ** 0`, `0 ** 1`, `0 ** INT64_MAX`,
  `INT64_MIN ** 1`, `INT64_MIN ** 2`, `INT64_MAX ** 2`, `3 ** 64`. "At most 64 iterations" is
  not observable from a pure function; the test instead calls `2`, `3`, and `-3` to the power
  `INT64_MAX` and `7 ** 2^62`, which a per-unit loop could not finish. Reference values were
  computed independently with Python modular exponentiation.
- T4-OP-POW-2: every plan value, plus `-2 ** -2`, `-2 ** INT64_MIN`,
  `-2 ** -INT64_MAX`, `INT64_MAX ** -1`, `INT64_MIN ** -1`, `1 ** -1`, `-1 ** -1`,
  `-1 ** INT64_MIN`; each checks the `double` alternative (D8).
- T4-OP-POW-3: every plan case, plus `0.0 ** -DBL_MAX`.
- T4-OP-POW-4: every plan value; `2 ** 0.5` is finite and within one ulp of `std::sqrt(2.0)`;
  `2.0 ** -1`, `2.0 ** -1100`.
- T4-OP-POW-5: every plan case, plus `-DBL_MAX ** 3.0` and `0.5 ** -1100.0`.
- T4-NEG-2 (Float): `+-DBL_MAX`, the smallest subnormal and its negative, `+-1.5`, bit-exact.
  T4-NEG-3 (core): negating `0.0`, twice or once, gives a zero.
- No CLI case: the task record allocates none to task 13.

### Status at the end of the stub stage
- `cmake --build` in `build`, `build-asan`, and `build-tidy`: exit 0, no compiler warnings, no
  clang-tidy findings.
- One full `ctest -j "$(nproc)" --output-on-failure` per tree, no test excluded and no rerun:
  826 ctest entries in each (no new ctest entry; the new cases run inside `philios_tests`);
  825 pass and 1 fails in each. `t_parse_5_long_line` passed in every run (11.82 s in `build`,
  34.22 s in `build-asan`, 9.14 s in `build-tidy`). No ASan or UBSan report.
- The only failing entry is `philios_tests`: 414 cases, 398 pass, 16 fail. All 16 failures are
  the new `[arithmetic]` cases, failing as expected against the stubs. `philios_tests
  "~[arithmetic]"` (with the T-CLI-10 case excluded, as ctest does) passes all 398 pre-existing
  cases in `build` and `build-asan`.

### Open questions
- None. Every value these tests check is defined by plan sections 4.8.3, 4.8.4, 4.8.5, 4.8.9,
  6.2, 9.8, 9.9, and 9.15, or follows directly from those rules.


## Task 13 - Implementation (2026-12-07)
- **Earlier-run artifacts used.** Built on the existing Task 13 stubs and `[arithmetic]` tests
  already present from the stub stage in this file.
- **`src/runtime/numeric/arithmetic.cpp` implementation.**
  - Replaced all stubs with full `noexcept` logic for wrapping integer arithmetic, integer `%`,
    integer `**`, mixed conversion, float `+`, `-`, `*`, `/`, `**`, and float negation.
  - Used `std::bit_cast` between `std::int64_t` and `std::uint64_t` for all wrapping integer
    operations so arithmetic is done in `std::uint64_t` and converted back by exact bit pattern.
  - `integerRemainder` returns `DivisionByZero` for divisor 0 and returns `0` for divisor -1,
    avoiding `INT64_MIN % -1` evaluation.
  - `integerPower` uses square-and-multiply for non-negative exponents (bounded by exponent bits,
    at most 64 loop iterations), and for negative exponents applies the required branches:
    base 0 -> `DivisionByZero`, base `+-1` by parity, otherwise `std::pow` with exponent clamped
    to at least -1100.
  - `floatDivide` checks `rhs == 0.0` before dividing, so `-0.0` is treated as a zero divisor.
  - `floatAdd`, `floatSubtract`, `floatMultiply`, `floatDivide`, and `floatPower` all return
    `NonFiniteResult` on non-finite results, with one helper used as the single finiteness gate.
  - No `<cfenv>`, no `errno`, no floating-point-flag reads, no allocation.
- **Verification run notes (strict gate runs).**
  - `cmake --build build -j "$(nproc)"`: pass.
  - `ctest --test-dir build -j "$(nproc)" --output-on-failure --timeout 90`:
    826/826 passed, 0 failed; `t_parse_5_long_line` passed in 12.09 s.
  - `cmake --build build-asan -j "$(nproc)"`: pass.
  - `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure --timeout 90`:
    826/826 passed, 0 failed; `t_parse_5_long_line` passed in 47.52 s; no ASan/UBSan reports.
  - `cmake --build build-tidy -j "$(nproc)"`: pass, no clang-tidy findings.
  - `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure --timeout 90`:
    826/826 passed, 0 failed; `t_parse_5_long_line` passed in 14.13 s.
- **Open questions.** None.

## Task 12 - Stubs and preliminary tests (2026-12-07)
- **Earlier runs.** A previous stub run stalled and was stopped with `Stub and tests` at
  `In progress` and no entry in this file. Its partial edits were inspected against the Task 12
  record and kept, because each one was correct and the tree built cleanly:
  - `ast.hpp`: the five `BinaryOperator` enumerators and the BinaryExpr class and `evaluate`
    docblocks.
  - `errors.hpp`: `RuntimeErrorKind::DivisionByZero`, and the `OperandType` comment now covers
    arithmetic.
  - `parser.cpp`: `parseAdditive` and `parseMultiplicative` stubs with docblocks, and
    `parseEquality` calling `parseAdditive`. The stubs pass through to the next level, so no
    pre-existing result changes.
  - `validator.{hpp,cpp}`: `StaticTypeKind::IntegerOrFloat`, the `checkArithmeticOperand` and
    `arithmeticResultType` stubs, and their calls in both `BinaryOperator` switches, plus the
    header paragraph.
  - `evaluate.cpp`: the `requireArithmeticOperand` and `computeArithmetic` stubs and their
    calls in `BinaryExpr::evaluate`.
  - `errors_test.cpp` and `ast_test.cpp`: the DivisionByZero kind, the BinaryExpr parts, and
    iterative destruction of deep arithmetic chains.
  - This run added the rest: the `parser.hpp` doc, the parser, validator, and evaluator tests,
    the CLI fixtures and registrations, the `run_case.cmake` modes, and the AC-2 updates.
- **Identity and dependencies.** Plan `0004` at `plans/0004.md`. Tasks 7, 11, and 13 are
  complete (`Stub and tests` Done, `Implementation` Done, `Review` GO).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **Parse functions** are named after the grammar rules: `parseAdditive` and
  `parseMultiplicative`, private members of `ParserImpl` that return `ParsedExpression`.
  `parseEquality` reads `parseAdditive` operands; `parseMultiplicative` reads `parseUnary`
  operands.
- **The internal *Integer or Float* static type** is a new `StaticTypeKind::IntegerOrFloat`.
  It carries no `DeclaredType`. Like the other kinds, it is a C++ detail inside
  `validator.cpp` (architecture section 6 item 6).
- **Validator helpers.**
  - `checkArithmeticOperand(op, operandType, operandLocation)` is called once per operand, in
    source order, right after that operand is validated.
  - `arithmeticResultType(op, lhs, rhs)` gives the result type.
  - Both switches on `BinaryOperator` (function bodies and module-level initializers) have
    their final cases for the five operators. Module-level arithmetic reaches them through
    `validateModuleInitializerExpression`, so pseudo-calls and calls inside operands are still
    rejected there.
- **Evaluator helpers.** Both live in the anonymous namespace of `evaluate.cpp`, so the large
  `BinaryExpr::evaluate` frame stays small (the T-SEC-4 frame-size note at the top of that
  file).
  - `requireArithmeticOperand(op, operand, operandLocation)` raises OperandType.
  - `computeArithmetic(op, operatorLocation, lhs, rhs)` raises DivisionByZero and
    NonFiniteResult at the operator.
- **AC-2 comment.** The four AC-2 registration lines were updated. The comment above the
  T2-LEX-3 block ("every `-` that does not begin a negative literal is a Minus token, a syntax
  error at the (first) `-`") was left unchanged. AC-2 does not name it, and the other cases in
  that block keep that result until task 15. The comment is now stale for these four cases.
  Task 15 or task 19 should revisit it.
- **Test helpers.**
  - `parser_test.cpp` gains `checkBinaryAt`, `kArithmeticOperatorCases`, `operatorChain`,
    `nestedCalls`, and `nestedChains`.
  - `validator_test.cpp` gains `expressionHeight` (iterative), `returnedExpression`,
    `nestedCallText`, `repeatedText`, and the five operand-message constants.
  - `evaluate_test.cpp` gains `checkRuntimeErrorWithMessage`, `runtimeErrorOfReturn`,
    `resultOfT`, `loadRuntimeError`, `fillEvaluationDepthExcept`, `repeatedSource`, and
    `dblMaxLiteral`.
- **Recursion-depth bound in unit tests.**
  - Validator: the validator has no depth counter. The test checks instead that the deepest
    accepted inputs validate and that their AST height, measured iteratively, is 255 (T4-OP-N-4
    in a function body), 254 (T4-GRP-N-3), or 256 (a module-level chain). Validator recursion is
    one level per AST level, so this bounds it.
  - Evaluator: the test leaves only 256 + 16 evaluation levels free and evaluates the same
    inputs.
- **Generated CLI inputs.** `tests/cli/run_case.cmake` gains the modes below, documented in its
  header and removed after the run (a second Task 12 cleanup `if`; earlier lines are
  unchanged). They reuse `NESTING` and `DEPTH`, so `CMakeLists.txt` is unchanged.
  - `chain_plus`, `chain_minus`, `chain_star`, and their `_module` forms;
  - `deep_left_calls`, `deep_left_star`;
  - `nested_chains`;
  - `group_alternating`;
  - `group_deep_calls`, `group_deep_calls_double`, `group_deep_calls_after`.
- **Messages in CLI cases.** `MESSAGE` is pinned only where plan section 5 gives the text in
  `code`. For "existing" messages (`pass -1`, `-x` alone, statement-start arithmetic,
  `echo(1 + 1)`, ReturnType), only class and location are checked. The parser unit tests pin
  the existing texts: `expected newline after pass`, `invalid statement`, and
  `expected newline after expression statement`.
- **Prototype check.** A prototype implementation was built in a scratch copy of the tree
  (Debug, `-fsanitize=address,undefined`; deleted afterwards). With it, all 459 unit test cases
  passed, the 174 CLI cases matching `t4_op_|t4_grp_|t2_lex_[13]` passed, and the full ctest run
  passed 936 of 936. This includes every pre-existing nesting test and `t_parse_5_long_line`.
  The prototype also confirmed the 256 + 16 evaluation-level budget. Every column in the
  generated CLI cases was also computed independently from the generated text.

### Guidance for the generator (task 12 implementation)
The prototype that passed every test did the following. The generator may restructure, but the
observable behavior must match.
- **Parser (`parser.cpp`).**
  - `parseAdditive` and `parseMultiplicative` copy the `parseEquality` loop:
    1. Parse the left operand.
    2. Return it at once if no operator of the level follows.
    3. For each operator: `advance()`, call `checkExpressionHeight(left.height + 1, op.location)`,
       `enterNesting(op.location)`, `++openedLevels`, parse the right operand, compute
       `height = 1 + max(left, right)`, check it at the operator, and build the BinaryExpr at
       the operator's location.
    4. Release `openedLevels` on both the normal and the exception path.
  - Map `Plus`/`Minus` to `Add`/`Subtract` and `Star`/`Slash`/`Percent` to
    `Multiply`/`Divide`/`Remainder`.
  - No statement-rule change is needed. A missing operand already reaches `parsePrimary`'s
    `default:` (`invalid expression` at the token where the operand is expected).
  - Remove the two stub comments.
- **Validator (`validator.cpp`).**
  - `checkArithmeticOperand`:
    - Build the message: `operand of % must be Integer` for `Remainder`; otherwise
      `operand of <op> must be Integer or Float`, with `<op>` one of `+`, `-`, `*`, `/`. The
      switch on the operator throws InternalError for `Equal` and `NotEqual`.
    - Then decide by `operandType.kind`: `Dynamic` returns; `IntegerOrFloat` returns (a subset
      of {Integer, Float}; for `%` it is wider and not nullable, so runtime); `SymbolName`
      throws.
    - For `Declared`, with `accepted` = the Integer mask (for `%`) or the Integer | Float mask:
      return if the mask is a subset of `accepted`; throw if it is disjoint or
      `declared.nullable`; otherwise return.
  - `arithmeticResultType`:
    - `Divide` gives `Float`, and `Remainder` gives `Integer`.
    - Otherwise: `Integer` if both operands are `Declared` non-nullable `Integer`; `Float` if
      either is `Declared` `Float`; otherwise `StaticType{IntegerOrFloat, {Null, false}}`.
  - `checkTypeAgainstDeclared`: for an `IntegerOrFloat` source, use the source mask
    Integer | Float, not nullable. The existing subset, disjoint, and nullable logic then gives
    the plan's results: valid against `Object` and `?Object`; runtime against `Integer`,
    `?Integer`, `Float`, and `?Float`; `type mismatch` elsewhere; `operand of ! must be Boolean`
    under `!`.
  - Remove the stub comments and `[[maybe_unused]]`.
- **Evaluator (`evaluate.cpp`).**
  - `BinaryExpr::evaluate`:
    1. Take the guard.
    2. Evaluate the left operand.
    3. For an arithmetic operator, call `requireArithmeticOperand` on the left operand before
       the right operand is evaluated.
    4. Evaluate the right operand.
    5. For an arithmetic operator, check the right operand and return `computeArithmetic`.
    6. Compute `valuesEqual` only for `Equal` and `NotEqual`.
  - `requireArithmeticOperand`: `Integer` is accepted; `Float` is accepted unless the operator
    is `Remainder`; any other class is OperandType at the operand with
    `operand type does not match operator`.
  - `computeArithmetic`:
    - Two `Integer` operands, except under `Divide`: use `wrappingAdd`, `wrappingSubtract`, or
      `wrappingMultiply`, or `integerRemainder` (its error is DivisionByZero at the operator)
      and make a new `Integer`.
    - Otherwise: convert each operand with `integerToFloat` (`Integer::value()`) or read it with
      `Float::value()`; call `floatAdd`, `floatSubtract`, `floatMultiply`, or `floatDivide`; map
      `ArithmeticError` to DivisionByZero (`division by zero`) or NonFiniteResult (`result is
      not a finite number`) at the operator; return `Float::create(value)`.
    - Read results with `std::get_if`. Include `runtime/numeric/arithmetic.hpp` and
      `<variant>`.
  - Remove the stub comments and `[[maybe_unused]]`.
- No `default:` on a `BinaryOperator` or `StaticTypeKind` switch. Docblocks must not mention
  stubs or tasks.

### Tests added
- `tests/unit/frontend/ast/ast_test.cpp` (kept from the stalled run): "Plan 0004 BinaryExpr
  keeps each arithmetic operator, its location, and its operands"; "Plan 0004 arithmetic chains
  are destroyed without recursion per node" (at the nesting limit, 200,000 left-nested and
  right-nested, mixed with `!=` and `!` in `let`, assignment, and module constants).
- `tests/unit/common/errors_test.cpp` (kept): DivisionByZero is distinct from every other kind;
  it is a located runtime diagnostic that keeps its message.
- `tests/unit/frontend/parser/parser_test.cpp` (header paragraph and an appended block with 14
  cases):
  - T4-OP-PARSE-1: tree shapes and locations, including `!a * b`, `!a + 1`, unspaced
    `2*3+4/2%3`, and each operator in `let`, assignment, and call-argument position.
  - T4-OP-LEX-2 and T4-GRP-2: `a-1`, `a -1`, `f(1)-1`, `f(1)-0`, `null -1`, `(a)-1`, `(a) -1`,
    `(1)-1`, and `x-y` are Subtract. Negative-literal right operands after each operator.
  - T4-OP-PARSE-2: `pass -1`; `-x` alone.
  - T4-OP-PARSE-4: missing operand at the newline, end of file, `*`, `/`, `%`, `+`, `)`, and `,`;
    every operator in `return`, `let`, assignment, and module-level position.
  - T4-OP-PARSE-5: `a + b`, `f() + 1`, `1 + 2`, `(a + b) * c`.
  - T4-GRP-1 and T4-GRP-4: `(1 + 2) * 3` is Multiply over Add with no extra node; the other
    groups.
  - T4-GRP-3 and T4-OP-CTX-1: argument, `round`, `let`, assignment, and module-level forms.
  - T4-GRP-5: `1 + ()`, `(1 + 2` at the end of the line and of the file, `(a + b) * c`.
  - T4-OP-N-1: 255 accepted and 256 rejected for all five operators; module level 256 and 257.
  - T4-OP-N-2: 100,000 operators for all five operators, and 100,000 unspaced `+` at module
    level.
  - T4-OP-N-3: 200 calls with 55/56 `+` and `*`; a `*` chain of 200 with 55/56 `+`; `let` and
    assignment forms; module level with 56/57.
  - T4-OP-N-4: {100, 100, 100} and ten levels of 100 fail at the 254th `+`; {100, 100, 52}
    is accepted; {100, 100, 53} fails at the outer `(`.
  - T4-GRP-N-1: alternating `(1 + `, 127 accepted and 128 rejected at the 128th `+`.
  - T4-GRP-N-3: the inside form (54 accepted, a second group fails at the outer `(`) and the
    after form (54 accepted, 55 rejected).
- `tests/unit/analysis/semantic_analyzer/validator_test.cpp` (header paragraph and an appended
  block with 6 cases):
  - T4-OP-TYPE-1: 20 operand errors with message and column, plus `main` forms; dynamic and
    wider operands are left to runtime.
  - T4-OP-TYPE-3: valid results; Integer or Float against Object, ?Object, Integer, ?Integer,
    Float, ?Float, `const`, assignment, and return; 12 `type mismatch` cases; `!(o + 1)` and
    `!(1 + 1)`.
  - T4-OP-TYPE-3 and T4-OP-CTX-3: returns, `echo(1 + 1)`, equality, `round(7 / 2)`.
  - T4-OP-CTX-1: module-level arithmetic; used before declaration; operand errors; pseudo-call
    and call operands; result types.
  - The recursion bound (see the decision above).
- `tests/unit/runtime/evaluator/evaluate_test.cpp` (header paragraph and an appended block with
  20 cases):
  - T4-OP-PARSE-1 values; T4-OP-INT-1; T4-OP-LEX-2 and T4-GRP-2 values and CH11 shapes.
  - T4-OP-FLT-1: bit-exact, including zero results and an underflowing product from either
    sign.
  - T4-OP-FLT-2: four plan cases plus `2 * DBL_MAX`, each with its operator column and message.
  - T4-OP-DIV-1 and -2, including `round_float(-0.4)`; T4-OP-MOD-1 and -2; T4-OP-EQ-1.
  - T4-OP-TYPE-2: 7 OperandType cases, `o + 1`, `g() + h()` with empty stdout and with `gh`.
  - T4-OP-TYPE-3 runtime AssignmentType; T4-OP-TYPE-4 and -5.
  - T4-OP-CTX-1: TAU, N, M; `1 % 0` and `M * 2` during module load.
  - T4-OP-CTX-2: `fgh` for `f() - g() - h()` and `f() - (g() - h())`; `f() - o - h()` stops
    after `f`.
  - T4-OP-CTX-3; T4-GRP-1 and T4-GRP-3.
  - Hand-built BinaryExpr: the left operand is checked before the right is evaluated, a new
    object per evaluation, Divide gives a Float, zero divisors, a Float `%` operand, and a null
    environment.
  - The depth guard; the evaluator recursion bound.
- CLI: 85 fixtures and 112 registrations appended to `tests/cli/cli_cases.cmake` in two
  commented blocks. Of the registrations, 85 are file cases and 27 use generated inputs.
  - File cases: `t4_op_parse_1_*` (6), `t4_op_parse_2_*` (2), `t4_op_parse_4_*` (3),
    `t4_op_parse_5_*` (3), `t4_op_type_1_*` (12), `t4_op_type_2_*` (5), `t4_op_type_3_*` (6),
    `t4_op_type_4_typeof`, `t4_op_type_5_echo_sum`, `t4_op_int_1_*` (5), `t4_op_flt_2_*` (4),
    `t4_op_div_2_*` (6), `t4_op_mod_1_*` (3), `t4_op_mod_2_*` (2), `t4_op_ctx_1_*` (3),
    `t4_op_ctx_2_subtract_order`, `t4_op_ctx_3_*` (4), `t4_grp_1_*` (4), `t4_grp_2_*` (3),
    `t4_grp_3_*` (5), `t4_grp_4_*` (2), `t4_grp_5_*` (4).
  - Generated cases: `t4_op_n_1_*` (12), `t4_op_n_2_plus_100000`, `t4_op_n_3_*` (4),
    `t4_op_n_4_*` (4), `t4_grp_n_1_alternating_127`/`_128`, `t4_grp_n_3_*` (4).

### AC-2 updates made (plan AC-2, P2-T7; DR-3 (b))
Only the registrations in `tests/cli/cli_cases.cmake` changed. The fixtures are kept, and each
call is wrapped to stay within 100 columns.
1. `t2_lex_3_identifier_minus_1`: was syntax 2:15, exit 65; now `STATUS 0 KIND empty`.
2. `t2_lex_3_identifier_space_minus_1`: was syntax 2:16, exit 65; now `STATUS 0 KIND empty`.
3. `t2_lex_3_call_minus_1`: was syntax 4:16, exit 65; now `STATUS 0 KIND empty`.
4. `t2_lex_3_call_minus_0`: was syntax 4:16, exit 65; now `STATUS 1 KIND empty`.
- No other existing test was changed. The other AC-2 cases (`t2_lex_3_minus_*`,
  `t3_lex_5_assign_minus_space_1`, and `t2_lex_3_minus_end_of_line`) keep their registrations
  until task 15, and they pass.

### Status at the end of the stub stage
- `cmake --build` in `build`, `build-asan`, and `build-tidy`: exit 0, no compiler warnings, no
  clang-tidy findings.
- One full `ctest -j "$(nproc)" --output-on-failure` per tree, with no test excluded, no added
  timeout, and no rerun. Each run had 938 tests: 827 passed and 111 failed, and the failing set
  was identical in all three trees.
  - All 821 pre-existing entries other than `philios_tests` and the four AC-2 cases passed.
  - `t_parse_5_long_line` passed in 6.82 s (`build`), 29.90 s (`build-asan`), and 6.94 s
    (`build-tidy`).
  - No ASan or UBSan report.
- Failing as expected against the stubs:
  - The 4 AC-2-updated cases.
  - 106 of the 112 new CLI cases. The six that already pass are `t4_op_parse_2_pass_minus`,
    `t4_op_parse_2_statement_minus_name`, `t4_op_parse_5_name_plus`, `t4_op_parse_5_call_plus`,
    `t4_op_parse_5_literal_plus`, and `t4_grp_5_statement_sum`, because the statement rules do
    not change.
  - The aggregate `philios_tests` entry: 458 cases under ctest, 421 passed and 37 failed. All
    37 failures are new Task 12 cases: 12 parser, 6 validator, and 19 evaluator. Every
    pre-existing case passes.
  - The new cases that already pass are T4-OP-PARSE-2, T4-OP-PARSE-5, the evaluation-depth guard
    case, and the `ast_test.cpp` and `errors_test.cpp` cases.

### Open questions
- None about language behavior. Every value, location, and message these tests check is
  defined by plan sections 4.8.1 to 4.8.8, 5.2 to 5.4, 6.1, 6.2, 9.6 to 9.8, 9.10, and 9.14, or
  is an existing message that those sections adopt.
- Not blocking, for the developer: the T2-LEX-3 block comment in `cli_cases.cmake` is now
  stale for the four AC-2 cases (see "AC-2 comment" above).


## Task 12 - Implementation (2026-12-07)
- **Earlier-run artifacts used.** Built on the existing Task 12 stubs and tests from the prior
  stub stage in this file.
- **Parser (`src/frontend/parser/parser.cpp`).**
  - Implemented `parseAdditive` and `parseMultiplicative` as iterative loops with one nesting
    level per operator, `openedLevels` cleanup on every path, and the same tree-height checks at
    each operator token that `parseEquality` uses.
  - `+`/`-` now build `BinaryExpr` `Add`/`Subtract`; `*`/`/`/`%` now build
    `Multiply`/`Divide`/`Remainder`.
- **Validator (`src/analysis/semantic_analyzer/validator.cpp`).**
  - Implemented `checkArithmeticOperand` with plan messages:
    `operand of <op> must be Integer or Float` and `operand of % must be Integer`.
  - Implemented `arithmeticResultType`:
    `/ -> Float`, `% -> Integer`, `+ - * -> Integer | Float | IntegerOrFloat` per static inputs.
  - Updated `checkTypeAgainstDeclared` for `StaticTypeKind::IntegerOrFloat` so assignment/type
    checks follow the plan mask rules (valid for `Object`/`?Object`; runtime for
    `Integer`/`?Integer`/`Float`/`?Float`; mismatch otherwise).
- **Evaluator (`src/runtime/evaluator/evaluate.cpp`).**
  - Added arithmetic-core integration (`runtime/numeric/arithmetic.hpp`).
  - Implemented `requireArithmeticOperand` and `computeArithmetic`.
  - `BinaryExpr::evaluate` now checks the left arithmetic operand before evaluating the right
    operand, then checks the right operand and computes.
  - Integer arithmetic (`+`, `-`, `*`, `%`) uses the Task 13 core and returns `Integer` where
    required; mixed and `/` routes convert through `integerToFloat` and return `Float` via
    `Float::create`.
  - Core errors map to runtime errors at the operator token:
    `DivisionByZero` -> `division by zero`,
    `NonFiniteResult` -> `result is not a finite number`.
- **CLI comment update (`tests/cli/cli_cases.cmake`).**
  - Updated only the stale two-line comment above the T2-LEX-3 block to no longer claim every
    non-literal `-` is a syntax error.
- **Verification run notes (strict full-suite gates; no reruns, no skips).**
  - `cmake --build build -j "$(nproc)"`: pass.
  - `ctest --test-dir build -j "$(nproc)" --output-on-failure`: 938/938 passed,
    0 failed, 0 skipped; `t_parse_5_long_line` passed in 12.30 s.
  - `cmake --build build-asan -j "$(nproc)"`: pass.
  - `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure`: 938/938 passed,
    0 failed, 0 skipped; `t_parse_5_long_line` passed in 26.95 s; no ASan/UBSan reports.
  - `cmake --build build-tidy -j "$(nproc)"`: pass, no clang-tidy findings.
  - `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure`: 938/938 passed,
    0 failed, 0 skipped; `t_parse_5_long_line` passed in 8.36 s.
- **Open questions.** None.

## Task 12 - Revision 1 (2026-12-07)
- **Finding addressed.** Code review Task 12 Round 1, Low, `src/runtime/evaluator/evaluate.cpp:164`:
  the `integerRemainder` result declaration was 101 columns. Reflowed it onto two lines (break
  after `=`, 8-space continuation). No behavior change.
- **Column scan of Task 12 additions.** All added lines in the working-tree diff under `src/` and
  `tests/` were scanned for lengths over 100. Within Task 12 C++ scope, the finding line was the
  only one. Observations left unchanged (not Task 12 additions or not C++):
  - `src/frontend/ast/ast.cpp:76` (`FloatLiteral::detachChildren`, 102) and
    `src/runtime/evaluator/type_check.hpp:66` (Float equality doc row, 101) belong to other
    tasks' Float work; `type_check.hpp` is outside Task 12's file scope.
  - `src/runtime/evaluator/evaluate.cpp` lines 55 and 246 are over 100 but exist in `HEAD`.
  - `tests/cli/cli_cases.cmake` and `tests/cli/run_case.cmake` long lines are not Task 12
    registrations (no `t4_op_*` or `t4_grp_*` line exceeds 100) and are CMake, not C++.
  - `t4_op_flt_2_*.phil` fixtures hold a 330-column line with the full Float maximum literal;
    these are Phil data inputs, not C++.
- **Verification (single full runs, no reruns, no exclusions, no added timeout).**
  - `cmake --build build -j "$(nproc)"`: pass. `ctest --test-dir build -j "$(nproc)"
    --output-on-failure`: 938/938 passed, 0 failed.
  - `cmake --build build-asan -j "$(nproc)"`: pass. `ctest` in `build-asan`: 938/938 passed,
    0 failed; no sanitizer reports.
  - `cmake --build build-tidy -j "$(nproc)"`: pass, 0 warnings. `ctest` in `build-tidy`:
    938/938 passed, 0 failed.
  - `git diff --check` on `evaluate.cpp`: clean.
- **Open questions.** None.

## Task 14 - Stubs and preliminary tests (2026-12-08)
- **Earlier runs.** Two earlier stub runs were interrupted with `Stub and tests` at
  `In progress` and no entry in this file. Their edits were checked against the Task 14 record and
  kept, because each one was correct and the tree built cleanly:
  - `ast.hpp`: `BinaryOperator::Power` and the BinaryExpr class and `evaluate` docblocks.
  - `parser.hpp`: the `**` paragraph of the `parseProgram` doc.
  - `parser.cpp`: the `parsePower` stub (it passes through to `parsePrimary`) with its
    docblock, and `parseUnary` reading `parsePower` operands.
  - `validator.{hpp,cpp}`: the header paragraph and the final `Power` cases in
    `checkArithmeticOperand`, `arithmeticResultType`, and both `BinaryOperator` switches.
  - `evaluate.cpp`: the `computeIntegerPower` stub, its call from `computeArithmetic`, the
    final `floatPower` route, and the `Power` cases in `requireArithmeticOperand` and
    `BinaryExpr::evaluate`.
  - `ast_test.cpp`: the header paragraph and the two `Power` test cases.
- **Fixed.** The `parseUnary` docblock still described `unary := '!' primary | primary` and
  "Rules to implement"; it now describes `unary := '!' notOperand | power` and throws "as
  parsePower".
- **Added in this run.** The parser, validator, and evaluator tests, the CLI fixtures and
  registrations, the `chain_power` modes of `run_case.cmake`, this entry, and the status field.
- **Identity and dependencies.** Plan `0004` at `plans/0004.md`. Task 12 (and Tasks 1 to 13) are
  complete (`Stub and tests` Done, `Implementation` Done, `Review` GO).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **Validator `Power` handling is final, not a stub.** The no-placeholder rule (DR-1 (b)) forbids
  an `InternalError` case or a `default:` for the new enumerator. The `Task 12` helpers already
  implement the checks, so adding `Power` to their cases is the final handling. The validator
  tests therefore depend only on the parser; they fail today only because `**` does not parse.
- **Evaluator.** The `Float` route of `**` (`floatPower`) is final, for the same reason. Only
  `computeIntegerPower`, the `Integer ** Integer` route, is a stub (it returns `Integer` 0).
- **Parse function names.** `parsePower` is the `power` rule. `exponent := power` needs no
  separate function in this task (Task 15 adds the `'-' expOperand` alternative). The generator
  may add a private helper for one chain operand (see the guidance).
- **CLI message pinning.** The DQ-18 message contains a `;`. `philios_cli_test` appends
  `-DEXPECT_MESSAGE=...` to a CMake list, which would split it at the `;`, and the driver checks
  a substring. So each CLI case pins one half: `negative literal cannot be the base of **` or
  `use parentheses, as in (-2) ** 2`. The parser unit tests pin the full text.
- **Generated CLI inputs.** `tests/cli/run_case.cmake` gains `chain_power` and
  `chain_power_module`: `2` followed by NESTING ` ** 1`, which evaluates to 2. They have their own
  `elseif` branch, header entry, and cleanup `if`; earlier lines are unchanged.
- **Test helpers.** `parser_test.cpp` gains `kNegativeBaseMessage`, `rightChainLength`, and
  `PowerErrorCase`. `validator_test.cpp` gains `kStarStarOperand`. The evaluator tests reuse the
  Task 12 helpers.
- **Prototype check.** The stubs were replaced by a prototype in a disposable copy under
  `build-scratch/` (Debug, ASan+UBSan, clang-tidy off; deleted afterwards). All 486 unit test cases
  passed (16,526 assertions), and the full ctest run passed 982 of 982, including every new CLI
  case and `t_parse_5_long_line`. No sanitizer reported an error.

### Guidance for the generator (task 14 implementation)
The prototype that passed every test did the following. The generator may restructure, but the
observable behavior must match.
- **Parser.**
  - A helper `parsePowerOperand`:
    1. Record the location of the current token and whether it is an `IntegerLiteral` or
       `FloatLiteral` token whose `text` starts with `-`.
    2. Call `parsePrimary`.
    3. If it was a negative literal and the next token is `StarStar`, throw
       `SyntaxError(literal location, "negative literal cannot be the base of **; use
       parentheses, as in (-2) ** 2")`.
    - A group starts with `(`, so `(-2) ** 2` passes and `(-2 ** 2)` fails inside the group.
  - `parsePower`:
    1. Collect operands (from `parsePowerOperand`) and `**` locations in vectors.
    2. For each `**`: `advance()`, call `checkExpressionHeight(previous operand height + 1, **)`,
       call `enterNesting(**)`, increment `openedLevels`, and parse the next operand.
    3. Build from the right: `result = last operand`; for each `**` from the last to the first,
       compute `height = 1 + max(left.height, result.height)`, check it at that `**`, and make
       `BinaryExpr(Power, ** location, left, result)`.
    4. Release `openedLevels` on the normal path and the exception path.
  - A missing operand needs no extra code: `2 ** !b`, `1 ** ** 2`, and `2 **` reach
    `parsePrimary`'s `default:` (`invalid expression`).
  - Include `<vector>` if needed, and remove the stub comment.
- **Evaluator.** `computeIntegerPower`:
  - Call `integerPower(lhs, rhs)`.
  - An `std::int64_t` alternative gives `std::make_shared<Integer>`, and a `double` alternative
    gives `Float::create`.
  - `ArithmeticError::DivisionByZero` throws
    `RuntimeError(DivisionByZero, operatorLocation, "division by zero")`. `integerPower` never
    returns NonFiniteResult. Read the result with `std::get_if`.
  - Remove the stub comment and `[[maybe_unused]]`.
- No `default:` on a `BinaryOperator` switch. Docblocks must not mention stubs or tasks.

### Tests added
- `tests/unit/frontend/ast/ast_test.cpp` (kept from the interrupted runs): "Plan 0004 BinaryExpr
  keeps the ** operator, its location, and its operands"; "Plan 0004 ** chains are destroyed
  without recursion per node".
- `tests/unit/frontend/parser/parser_test.cpp` (header paragraph and an appended block with 8
  cases):
  - T4-OP-PARSE-1: `2 * 3 ** 2`, `2 ** 3 ** 2`, `2**3**2`, `2 ** 3 * 2`, `1 + 2 ** 3`,
    `a ** b == c`, `!a ** b` as `!(a ** b)`, `!a ** b * c`, negative literal exponents, and
    `f() ** g() ** h()`, with locations.
  - T4-OP-PARSE-3: the four plan errors with message and location, and 15 more positions (after
    each operator, `!`, a nested exponent, double groups, `let`, assignment, call arguments,
    `round`, `INT64_MIN`, and module level). Accepted forms: `(-2) ** 2`, `((-2)) ** 2`,
    `(-2.0) ** 2`, `0 - 2 ** 2`, `0 - (2 ** 2)`, `x ** (-2) ** 2`, `x ** (0 - 2 ** 2)`,
    `-2 * 3`, and `2 ** 2 + -2`.
  - T4-OP-PARSE-4: `1 ** ** 2` at the second `**`; `2 ** !b` at the `!`; 12 more missing
    operands (end of line and file, `***`, `** *`, `** +`, a leading `**`, `)`, `,`, `let`,
    assignment, and module level).
  - T4-GRP-1 and T4-GRP-4: `(2 ** 3) ** 2`, `(b) ** 0.5`, `(-8.0) ** 0.5`, and `2 ** (!b)`.
  - Contexts: `let`, assignment, call and `round` arguments, and module-level constants.
  - T4-OP-N-1: 255 accepted (right-nested) and 256 rejected; module level 256 and 257.
  - T4-OP-N-2: 100,000 `**` (function body) and 100,000 unspaced `**` (module level).
  - Height rule: a base of height 254 is accepted and one of 255 (calls or a group) fails at the
    `**`; an exponent of 254 calls is accepted; a deep base does not add to the height of the
    rest of the chain (200 calls and then 255 `**` are accepted); `!` over 254 or 255 `**`.
- `tests/unit/analysis/semantic_analyzer/validator_test.cpp` (header paragraph and an appended
  block with 5 cases):
  - T4-OP-TYPE-1 and T4-GRP-4: 16 `**` operand errors with columns, including `2 ** (!a)` at the
    `!`. `!i ** j` with numeric operands gives `operand of ! must be Boolean` at `i`.
  - Dynamic and wider operands are left to runtime.
  - T4-OP-TYPE-3: 17 valid results and 10 `type mismatch` cases; `!(2 ** 2)`.
  - Module-level `**`: valid forms, operand errors, a `round` operand, and result types.
  - Recursion bound: chains of height 255 (function body) and 256 (module level) validate.
- `tests/unit/runtime/evaluator/evaluate_test.cpp` (header paragraph and an appended block with
  12 cases):
  - T4-OP-PARSE-1 and -3 values.
  - T4-OP-POW-1 to -5: every plan value and error with its operator column and message. `2 **
    0.5` is checked within one ulp; zero results are `+0.0`.
  - The T4-OP-TYPE-3 runtime checks (AssignmentType and ReturnType) and T4-OP-TYPE-4 `typeof`.
  - T4-OP-CTX-2: `fgh` for `f() ** g() ** h()` and `(f() ** g()) ** h()`; a failing inner base,
    or a failing base, stops evaluation.
  - T4-GRP-1 values.
  - A hand-built `Power` BinaryExpr: order, a new object per evaluation, a Float result for a
    negative exponent, a zero base, a Float base, and a null environment.
  - The evaluation-depth bound (256 + 16 free levels) for a chain of 255 `**`.
- CLI: 41 fixtures and 46 registrations (41 file cases, 5 generated) appended to
  `tests/cli/cli_cases.cmake` in two commented blocks:
  - `t4_op_parse_1_*` (4), `t4_op_parse_3_*` (6), `t4_op_parse_4_*` (3);
  - `t4_op_type_3_power_*` (4), `t4_op_type_4_power_typeof`;
  - `t4_op_pow_1_*` (7), `t4_op_pow_3_*` (4), `t4_op_pow_5_*` (3);
  - `t4_op_ctx_2_power_order`, `t4_op_ctx_1_module_power`;
  - `t4_grp_1_*` (6), `t4_grp_4_not_exponent`;
  - generated: `t4_op_n_1_power_*` (4) and `t4_op_n_2_power_100000`.
- No existing test was changed. AC-2 assigns no update to this task.

### Status at the end of the stub stage
- `cmake --build` in `build`, `build-asan`, and `build-tidy`: exit 0, no compiler warnings, and
  no clang-tidy findings.
- One full `ctest -j "$(nproc)" --output-on-failure` per tree, with no test excluded, no added
  timeout, and no rerun. Each run had 984 tests: 937 passed and 47 failed. The failing set was the
  same in all three trees.
  - Every pre-existing entry other than `philios_tests` passed. `t_parse_5_long_line` passed in
    9.83 s (`build`), 27.97 s (`build-asan`), and 9.93 s (`build-tidy`).
  - No ASan or UBSan report.
- Failing as expected against the stubs:
  - The 46 new CLI cases. `**` does not parse yet, so each one gets a syntax error at the first
    `**` or a different exit status.
  - The aggregate `philios_tests` entry: 486 cases, 461 passed and 25 failed. All 25 failures are
    new Task 14 cases: 8 parser, 5 validator, and 12 evaluator. Every pre-existing case passes,
    and so do the two new `ast_test.cpp` cases.
  - Most new validator and evaluator cases fail because `**` does not parse yet. The hand-built
    case "Plan 0004 Power BinaryExpr checks the left operand before evaluating the right" fails
    only in its two sections that reach `computeIntegerPower`.

### Open questions
- None about language behavior. Every value, location, and message these tests check is defined
  by plan sections 4.8.1 to 4.8.8, 5.2 to 5.4, 6.1, 6.2, 9.6, 9.7, 9.9, 9.10, and 9.14, or is an
  existing message that those sections adopt.

## Task 14 - Implementation (2026-12-08)
- Implemented the two Task 14 stubs only:
  - `ParserImpl::parsePower` now parses `**` chains iteratively, enforces right associativity by
    building from right to left, applies nesting and tree-height checks at each `**`, and throws
    the DQ-11 negative-literal-base error at the literal `-` when a negative numeric literal is
    directly followed by `**`.
  - `computeIntegerPower` now routes through `integerPower`, returns `Integer` or `Float` objects
    from the variant result, throws `DivisionByZero` at the operator location, and treats an
    unexpected `NonFiniteResult` variant as internal-only because the integer core contract says
    integer-power results are finite or `DivisionByZero`.
- No other task scope was implemented.
- Verification gates (single full run per build tree, no skipped tests, no reruns for gating):
  - `build`: `cmake --build build -j "$(nproc)"` pass; `ctest --test-dir build -j "$(nproc)"
    --output-on-failure` => 984/984 passed, 0 failed, total time 34.01 s.
  - `build-asan`: `cmake --build build-asan -j "$(nproc)"` pass;
    `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure` => 984/984 passed, 0 failed,
    total time 123.68 s.
  - `build-tidy`: `cmake --build build-tidy -j "$(nproc)"` pass;
    `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure` => 984/984 passed, 0 failed,
    total time 35.58 s.
- Critical long test `t_parse_5_long_line` passed in all three trees (12 s in `build`, 34 s in
  `build-asan`, 4 s in `build-tidy`), all under the 90 s instruction threshold.
- Open questions: none.

## Task 14 - Revision 1 (2026-12-08)
Findings from the Task 14 Round 1 review in `plans/0004-code_review.md`.

### Finding 1 (High): `t_parse_4_deep_well_formed` timed out in the parallel ASan gate
Diagnosis only. No code, time limit, or test setting was changed.
- Method: the same tree was copied into a disposable `build-scratch/` with `parsePower` reduced
  to `return parsePrimary();` and built as Debug with `PHILIOS_SANITIZE=ON` (compile flags
  identical to `build-asan`). Both binaries ran the generated deep_calls input (100,000 nested
  `f(` calls, 300,076 bytes), interleaved, on a 14-core host with no other gate running.
- Interpreter alone, 20 interleaved runs each (user CPU seconds):
  - current Task 14 code: mean 1.91, min 1.15, max 3.13;
  - `parsePower` pass-through: mean 1.92, min 1.31, max 3.03.
- Full `run_case.cmake` case, 8 interleaved runs each (wall seconds):
  - current: mean 2.11, min 1.74, max 2.94; pass-through: mean 2.46, min 1.60, max 3.37.
- `ctest -R '^t_parse_4_deep_well_formed$'` solo in `build-asan`: 1.63, 1.67, 3.68 s.
- The same program with 300 nested calls instead of 100,000 runs in 0.01 to 0.04 s, so the cost
  is the size of the input (lexing and holding about 200,000 tokens under ASan), not parser
  depth: parsing stops at nesting level 257.
- Recursion per call level: parseEquality, parseAdditive, parseMultiplicative, parseUnary,
  parsePower, the parsePower operand lambda, parsePrimary, parseCallExpression (8 frames); the
  pass-through has 7. With the 256-level nesting cap this is at most about 256 extra small
  frames. The operand vectors allocate once per primary; no repeated work per nesting level.
- Conclusion: Task 14 did not materially slow this test. The timeout came from load during the
  full parallel ASan run. The time limit is the developer's decision; Revision stays `Pending`.
- In the revision gate below the case passed in 2.61 s, and the full ASan suite took 115.94 s.

### Finding 2 (Medium): CLI cases pinned only half of the DQ-18 message
- `tests/cli/cli_cases.cmake`: the four negative-literal-base cases
  (`t4_op_parse_3_negative_base`, `_negative_float_base`, `_exponent_base`, `_grouped_base`)
  now pass the whole section 5.2 text, with the semicolon written as `\;` inside the quoted
  `MESSAGE` argument. The Task 14 comment above them was updated. `philios_cli_test` in
  `CMakeLists.txt` (outside Task 14 scope) was not changed.
- `ctest --test-dir build -V` shows each case passing the single argument
  `-DEXPECT_MESSAGE=negative literal cannot be the base of **; use parentheses, as in (-2) ** 2`.
- Running `run_case.cmake` directly with the fixture: the exact text passes (status 0); a text
  changed after the `;` (`(-3)`) and a text without the `;` both fail (status 1).

### Finding 3 (Low): Task 14 lines over 100 columns
- `src/frontend/parser/parser.cpp`: the negative-literal condition and the diagnostic were
  reflowed (the message is now two adjacent string literals with the same text). No other Task 14
  line exceeds 100 columns. Older lines over 100 columns in files Task 14 touched (for example
  `parser.cpp` line 206) are not Task 14 content and were left unchanged.

### Gates (single full run per tree, no rerun, no exclusion, no added timeout)
- `build`: build passed; 984/984 passed, 0 failed (36.37 s).
- `build-asan`: build passed; 984/984 passed, 0 failed (115.94 s).
- `build-tidy`: build passed with no findings; 984/984 passed, 0 failed (31.10 s).
- `git diff --check` on the changed files passed. `build-scratch/` and the input file under
  `build-asan/logs/` were deleted.

### Open questions
- Finding 1: whether the 10 s CLI time limit, or the ASan gate's parallelism, should change for
  `t_parse_4_deep_well_formed` is a developer decision.

## Developer decision - generated-input time limits (2026-12-08)
- The developer raised the run-time limit to 90 seconds for every `run_case.cmake` MODE that
  generates a large or deeply nested input. Other modes keep 10 seconds.
- The 90-second modes are `sized`, `nesting`, `deep_open`, `deep_calls`, `long_line`,
  `long_identifier`, `long_float_fraction`, `call_chain`, `eval_depth`, `pseudo_nesting`,
  `group_nesting`, `group_nesting_module`, `group_open`, `chain_plus`, `chain_minus`,
  `chain_star`, `chain_power` and their `_module` forms, `deep_left_calls`, `deep_left_star`,
  `nested_chains`, `group_alternating`, and `group_deep_calls` with its `_double` and `_after`
  forms.
- The 10-second modes are `file`, `none`, `directory`, `fifo`, `symlink`, `dangling`,
  `unreadable`, `json`, `broken_pipe_program`, and `copy_folder`.
- This resolves Task 14 Revision 1 finding 1. Any new generated-input MODE must be added to
  `generated_mode_regex` in `tests/cli/run_case.cmake`.
- Gate results after the change, one full `ctest -j "$(nproc)" --output-on-failure` run each:
  - `build`: 984/984 passed (32.29 s).
  - `build-asan`: 984/984 passed (107.33 s). `t_parse_4_deep_well_formed` took 2.01 s.
  - `build-tidy`: 984/984 passed (32.43 s), with no clang-tidy findings.
- Task 14 Revision is Done. The Task 14 review must run again.

## Task 15 - Stubs and preliminary tests (2026-12-08)
- **Earlier run.** An earlier stub run was interrupted with `Stub and tests` at `In progress`
  and no entry in this file. Its edits were checked against the Task 15 record and kept, because
  each one was correct and the tree built cleanly:
  - `ast.hpp`: `UnaryOperator::Negate` and the UnaryExpr docblocks.
  - `parser.hpp`: the unary-minus and `--` paragraphs of the `parseProgram` doc.
  - `parser.cpp`: the `parseUnary` docblock; `parsePower` calling `parseNegatedExponent` for a
    `Minus` exponent; the `parseNegatedExponent` stub (passes through to `parsePrimary`) and the
    `rejectMinusMinus` stub (does nothing, not yet called), with docblocks.
  - `validator.cpp`: the `checkNegateOperand` stub (accepts everything) and the
    `negateResultType` stub (*Integer or Float*), called from final `Negate` cases in both
    `UnaryOperator` switches.
  - `evaluate.cpp`: the `computeNegation` stub (returns `Integer` 0), called from the final
    `Negate` case of `UnaryExpr::evaluate`.
  - `ast_test.cpp`: the header paragraph and the two `Negate` test cases.
  - `parser_test.cpp`: the AC-2 update of the T3-LEX-5 case (title and the `x = - 1` section).
- **Added in this run.** The parser, validator, and evaluator tests, the CLI fixtures and
  registrations, the five AC-2 registration updates, the generated modes of `run_case.cmake`,
  this entry, and the status field.
- **Identity and dependencies.** Plan `0004` at `plans/0004.md`. Task 14 is complete
  (`Stub and tests` Done, `Implementation` Done, `Review` GO, `Revision` Done).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **Stub boundaries.** `parseUnary` still reads only `!` (a `Minus` reaches `parsePrimary`'s
  `invalid expression`), so nearly every new test fails now. Validator and evaluator `Negate`
  cases are final; only their helpers are stubs, as the no-placeholder rule (DR-1 (b)) requires.
- **CLI message pinning.** The DQ-11, DQ-19, and DQ-21 messages contain a `;`; each CLI case
  writes it as `\;` and pins the whole text (Task 14 revision 1 practice).
- **Generated CLI inputs.** `tests/cli/run_case.cmake` gains `negate_chain` and
  `negate_chain_module` (NESTING space-separated `- ` before `x` holding 5, or before `5` in a
  module constant), `minus_run` (100,000 adjacent `-` before `x`), and `negate_deep_calls` (a `-`
  over 200 identity calls and NESTING ` + 1`). Each has a header entry, its own `elseif` branch,
  a cleanup `if`, and an entry in `generated_mode_regex` (developer decision of 2026-12-08). The
  last line of the regex was split to add them; no existing alternative changed.
- **AC-2 registrations.** Only these lines changed, as the Task 15 record lists:
  `t2_lex_3_minus_space_1` and `t2_lex_3_minus_comment_1` to `STATUS 255 KIND empty`;
  `t2_lex_3_minus_abc` to `CLASS declaration LINE 2 COLUMN 13`;
  `t2_lex_3_minus_end_of_line` to column 13; `t3_lex_5_assign_minus_space_1` to
  `STATUS 0 KIND empty`. `t2_lex_3_minus_minus_1` is unchanged. Fixtures are kept.
- **Test helpers.** `parser_test.cpp` gains `kUnaryMinusBaseMessage`, `kMinusMinusMessage`,
  `checkUnaryAt`, `prefixChainLength`, `alternatingPrefixes`, and `LexicalErrorCase`.
  `validator_test.cpp` gains `kNegateOperand`. `evaluate_test.cpp` gains `negationProgram` and
  `NegationIntegerCase`. Earlier helpers are reused.
- **Prototype check.** The stubs were replaced by a prototype in a disposable copy under
  `build-scratch/` (Debug, ASan+UBSan, clang-tidy off; deleted afterwards). The full ctest run
  passed 1073 of 1073, including every new unit and CLI case, the five AC-2 cases, and every
  pre-existing test. No sanitizer reported an error. One wrong expected column (`f(-)` fails at
  2:8, not 2:7) was found this way and fixed in `parser_test.cpp`.

### Guidance for the generator (task 15 implementation)
The prototype that passed every test did the following. The generator may restructure, but the
observable behavior must match.
- **Parser.**
  - `parseUnary`: if the token is neither `!` nor `-`, return `parsePower()`. Otherwise loop:
    `advance()`; after a `!`, if the next token is `!`, throw `repeated ! is not allowed` at it;
    `enterNesting` at the operator, count it, and record (location, `Not` or `Negate`). After the
    loop, the operand is `parsePower()` if the last prefix is `!`, else a "negated primary".
    Build from the inside out, checking `checkExpressionHeight(operand.height + 1, location)` at
    each operator; release the counted levels on both paths.
  - Negated primary: record whether the token is a negative literal and its location; call
    `parsePrimary()`; if the next token is `StarStar`, throw the DQ-11 message at the literal if
    it was a negative literal, else the DQ-19 message at the last `-`.
  - `parseNegatedExponent`: the same loop for `-` only, then the negated primary, then build and
    release as above.
  - MinusMinus: the prototype only remapped, in `parseProgram`, a `SyntaxError` whose location
    is a MinusMinus token's location to the DQ-21 message at that token. The real code should
    call `rejectMinusMinus` where the token would otherwise be reported (operand position,
    after a complete operand, statement start, after `pass`). Every listed position is tested.
- **Validator.** `checkNegateOperand`: the `checkArithmeticOperand` logic with the
  {`Integer`, `Float`} mask and the message `operand of unary - must be Integer or Float`.
  `negateResultType`: a non-nullable declared `Integer` or `Float` keeps its type; anything else
  is *Integer or Float*.
- **Evaluator.** `computeNegation`: `Integer` gives `std::make_shared<Integer>(wrappingNegate(
  value()))`; `Float` gives `Float::create(floatNegate(value()))`; anything else throws
  `RuntimeError(OperandType, operandLocation, "operand type does not match operator")`. The
  prototype used a `switch` with `default:` on `ObjectType`; the generator should follow the
  file's existing style for class checks.
- No `default:` on a `UnaryOperator` switch. Docblocks must not mention stubs or tasks.

### Tests added
- `tests/unit/frontend/ast/ast_test.cpp` (kept from the interrupted run): "Plan 0004 UnaryExpr
  keeps the Negate operator, its location, and its operand"; "Plan 0004 Negate chains are
  destroyed without recursion per node".
- `tests/unit/frontend/parser/parser_test.cpp` (header paragraph and an appended block with 12
  cases): precedence shapes (`-a op b` for all seven binary operators, `a - -b`,
  `-(1 + 2) * 3`, `- - -x`, `-!x`, `!-x`, `-!x ** 2`, `-f(1)`, `-round(1.5)`); the exponent
  forms (`2 ** -x`, `2 ** - (1 + 1)`, `2 ** - -x`, `2 ** -(x ** 2)`, `2 ** (-x) ** 2`,
  `(-x) ** 2`, `-(x ** 2)`); T4-NEG-8 (18 positions, locations, DQ-11 after a unary minus);
  T4-NEG-10 (16 positions, a 100,000-`-` line, and the valid spaced forms); `-!!b`,
  `return - +1`, `- )`, `- *`, `- **`, statements starting with `-`, and `echo(-1)`; T4-NEG-11
  (12 locations); T4-NEG-9 shapes; T4-NEG-7 (`INT64_MIN` and the three lexical errors);
  contexts and module level; T4-NEG-N-1 (255/256, module 256/257, alternating `- !`, in an
  exponent 254/255); T4-NEG-N-2 (100,000 spaced, module, alternating); T4-NEG-N-3 (54/55 `+`
  after 200 calls; 254/255 calls under `-`). Plus the kept AC-2 update.
- `tests/unit/analysis/semantic_analyzer/validator_test.cpp` (header paragraph and an appended
  block with 5 cases): T4-NEG-4 (16 operand errors and `!-x`, `!-(1.5)` at the `-`); runtime-
  left operands; T4-NEG-5 result types (20 valid statements, 10 `type mismatch` cases);
  T4-NEG-6 (valid constants, `-round(1.5)`, `-f()`, operand, use-before-declaration, and
  result errors); recursion bound (heights 255, 255, and 256).
- `tests/unit/runtime/evaluator/evaluate_test.cpp` (header paragraph and an appended block with
  10 cases): T4-NEG-1, -2 (`INT64_MIN`, `-m == m`, `DBL_MAX`, smallest subnormal), -3 (every
  zero is `+0.0`), -5 (OperandType at the operand, `typeof`, initializers, `echo` ArgumentType,
  equality, `-g()` order and stdout), -6, the T4-NEG-7 and -8 values, -9 and -10 values; a
  hand-built `Negate` UnaryExpr (new object per evaluation, `INT64_MIN`, `Float` and `0.0`,
  String and Boolean operands, a failing operand, a null environment); the evaluation-depth
  guard at the `-`; the evaluation-depth bound (255 `-`, a module constant of 256 `-`, and
  T4-NEG-N-3).
- CLI: 83 fixtures and 91 new registrations (83 file cases, 8 generated) appended to
  `tests/cli/cli_cases.cmake` in two commented blocks: `t4_neg_1_*` (13), `t4_neg_4_*` (13),
  `t4_neg_5_*` (13), `t4_neg_6_*` (3), `t4_neg_7_*` (5), `t4_neg_8_*` (13), `t4_neg_9_*` (5),
  `t4_flt_lex_2_spaced_minus`, `t4_neg_10_*` (12), `t4_neg_11_*` (4),
  `t4_op_parse_2_minus_plus`; generated: `t4_neg_10_unspaced_100000`, `t4_neg_n_1_*` (4),
  `t4_neg_n_2_100000`, `t4_neg_n_3_calls_54` and `_55`. Plus the five AC-2 updates.
  `return - 1`, `return -/*c*/1`, `x = - 1`, and `return -` at the end of a line are covered by
  the AC-2 cases and are not duplicated.

### Status at the end of the stub stage
- `cmake --build` in `build`, `build-asan`, and `build-tidy`: exit 0, no compiler warnings, no
  clang-tidy findings.
- One full `ctest -j "$(nproc)"` per tree, with no test excluded, no added timeout, and no
  rerun. Each run had 1075 tests: 984 passed and 91 failed, and the failing set was identical in
  all three trees. No ASan or UBSan report. `t_parse_5_long_line` passed in 5.58 s (`build`),
  26.07 s (`build-asan`), and 8.11 s (`build-tidy`).
- Failing as expected against the stubs:
  - The 5 AC-2-updated cases.
  - 85 of the 91 new CLI cases. The six that already pass are `t4_neg_5_echo_literal`,
    `t4_neg_7_int64_min`, the three `t4_neg_7_*_out_of_range` lexical cases, and
    `t4_neg_10_spaced_subtract`.
  - The aggregate `philios_tests` entry: 27 failing cases, all Task 15 cases (26 new and the
    AC-2 T3-LEX-5 update). Every pre-existing case passes, and so do the new `ast_test.cpp`
    cases and the evaluation-depth guard case.

### Open questions
- None about language behavior. Every value, location, and message these tests check is defined
  by plan sections 4.8.1, 4.8.2, 4.8.7, 4.8.9, 5.2 to 5.4, 6.1, and 9.15, or is an existing
  message that those sections adopt.
- Not blocking, for the developer: the comments above the T2-LEX-3 block ("where no left operand
  is available it is a syntax error at the (first) `-`") and the T3-LEX-5 block ("`x = - 1` is a
  syntax error at `-`") in `cli_cases.cmake` are now stale for the AC-2 cases. The plan does not
  name these comments, so they were left unchanged.


## Task 15 - Implementation (2026-12-08)
- **Identity and scope check.** Confirmed plan ID `0004` at `plans/0004.md`, matching
  `plans/0004-architecture_decisions.md`, `plans/0004-implementation-tasks.md`, and
  `plans/0004-implementation_notes.md`. Implemented only Task 15 with Task 14 already complete.
- **Parser implementation (`src/frontend/parser/parser.cpp`).**
  - Implemented the unary-prefix loop in `parseUnary` for mixed `!` and unary `-`, with one
    nesting level per prefix, inside-out node construction, and expression-height checks per
    unary node.
  - Implemented unary-minus base rejection for ungrouped `**` (DQ-19) at the last unary `-`,
    with the negative-literal-base rule (DQ-11) still winning when applicable.
  - Implemented `parseNegatedExponent` as an iterative `-` chain parser with the same nesting,
    height, and `**`-base checks.
  - Implemented `rejectMinusMinus` and wired `MinusMinus` rejection at statement start,
    after `pass`, after parsed expression operands where delimiters are expected, at group
    boundaries, and in operand parsing paths (`parsePrimary`/power operands).
- **Validator implementation (`src/analysis/semantic_analyzer/validator.cpp`).**
  - Implemented `checkNegateOperand` using the same static-type mask strategy as arithmetic
    operand checks, enforcing `operand of unary - must be Integer or Float`.
  - Implemented `negateResultType`: non-nullable declared `Integer` and `Float` preserve their
    type; all other accepted cases yield internal *Integer or Float*.
- **Evaluator implementation (`src/runtime/evaluator/evaluate.cpp`).**
  - Implemented `computeNegation` with runtime class checks:
    - `Integer` → `wrappingNegate(...)` into a new `Integer`.
    - `Float` → `Float::create(floatNegate(...))`.
    - Other classes → `RuntimeError(OperandType, ..., "operand type does not match operator")`.
- **Verification gates.**
  - `cmake --build /home/dcloutman/projects/philios/build`: success.
  - `cmake --build /home/dcloutman/projects/philios/build-asan`: success.
  - `cmake --build /home/dcloutman/projects/philios/build-tidy`: success (no clang-tidy findings).
  - `ctest --test-dir /home/dcloutman/projects/philios/build -j "$(nproc)" --output-on-failure`:
    1075/1075 passed, 0 failed, 0 skipped; `t_parse_5_long_line` passed in 9.90 s.
  - `ctest --test-dir /home/dcloutman/projects/philios/build-asan -j "$(nproc)" --output-on-failure`:
    1075/1075 passed, 0 failed, 0 skipped; no ASan/UBSan report; `t_parse_5_long_line` passed in
    40.81 s (within the 90 s requirement).
  - `ctest --test-dir /home/dcloutman/projects/philios/build-tidy -j "$(nproc)" --output-on-failure`:
    1075/1075 passed, 0 failed, 0 skipped; `t_parse_5_long_line` passed in 9.27 s.
- **Task record update.** `plans/0004-implementation-tasks.md` Task 15 `Implementation` set to
  `Done`.

## Task 15 - Revision 1 (2026-12-08)

- **Finding addressed (Code review Task 15 Round 1, Medium; `parser.cpp` argument-list
  closes).** A `MinusMinus` token after a complete call, pseudo-call, or numeric pseudo-call
  argument (`return f(1--2)`) reported `expected ) after arguments`, and other routes
  (expression-statement ends, `x--` at statement start, declaration types and names, `symbol`
  names, function headers and blocks, module items) reported their own message. Plan §4.8.2
  (DQ-21) and §5.2 require `-- is not an operator; put a space between the two - signs` at the
  token wherever the parser reaches it.
- **Fix (`src/frontend/parser/parser.cpp`), centralized:**
  - `expect` calls `rejectMinusMinus(peek())` on every kind mismatch, so every "expected ..."
    route reports DQ-21 for a `MinusMinus` token and keeps its message for any other token.
  - The remaining direct throws at the current token call `rejectMinusMinus` first:
    `parseDeclaredType` (both type-token routes, `let y: --`, `let y: ?--`), the
    statement-start identifier route that reports `peek(1)` (`x--`, `x --1`), and
    `parseModuleItem` (`--x` at module level).
  - The existing explicit `rejectMinusMinus` calls are kept unchanged (preserve-content rule);
    the doc comment of `rejectMinusMinus` gains one paragraph describing the `expect` route.
- **Deliberately unchanged:** `return echo --1` (and `round --1`) still reports `expected
  pseudo-call argument list` at the keyword. That error is the plan 0001 D27 reserved-word rule
  located at the keyword, not a report of the `--` token, so the `rejectMinusMinus` contract
  ("wherever the parser would otherwise report the token") does not apply. Likewise `? --`
  (non-adjacent `?`) keeps its error at the `?`. Flagged to the developer as a non-blocking
  clarification.
- **Tests added.**
  - `parser_test.cpp`, "T4-NEG-10 …": new section "after a complete argument, statement,
    declaration part, or header token" with 25 sources (call, `echo`, `typeof`, `round`,
    `round_float` arguments; group; expression statements; `x --1`; `let` types and names;
    `symbol`; module item; function header, parameters, block; after a block), each checked for
    the DQ-21 message at the `MinusMinus` token, plus locations 2:15 and 2:9.
  - CLI: `t4_neg_10_call_argument` (2:15), `t4_neg_10_expression_statement` (2:12),
    `t4_neg_10_module_item` (1:1), all exit 65 with the DQ-21 message.
- **Verification gates.**
  - `cmake --build` in `build`, `build-asan`, `build-tidy`: success, no warnings, no
    clang-tidy findings.
  - `ctest -j "$(nproc)" --output-on-failure`: 1078/1078 passed in each of `build`,
    `build-asan` (no ASan/UBSan report), and `build-tidy`. `t_parse_5_long_line`: 8.26 s,
    33.18 s, 7.04 s.
  - `git diff --check` on the changed tracked files: clean.
- **Task record update.** Task 15 `Revision` set to `Done`.

## Task 16 - Stub and tests stage (Part 2 completion check, 2026-12-08)
- First run for task 16; no earlier task 16 artifacts existed. Dependencies 10 to 15 were
  verified complete (`Stub and tests` and `Implementation` Done, `Review` GO).
- Nothing to stub. The task record says task 16 adds no test and changes no source ("Stub and
  unit-test work: none"), so no stub, docblock, unit test, or CLI fixture was written, as for
  task 9.
- Preliminary presence check (read-only, for the implementation and review stages to confirm in
  full): every `T4-OP-*`, `T4-GRP-*`, and `T4-NEG-*` ID in plan sections 9.6 to 9.10, 9.14, and
  9.15 (57 IDs) appears in a Catch2 unit test under `tests/` or in a CLI registration in
  `tests/cli/cli_cases.cmake`, except T4-OP-N-5. That ID is not a gap: plan section 9.10 defines
  it as "every existing nesting test passes", so the full suite verifies it and it has no tag of
  its own. The T4-FLT-LEX-2 `+1.1` and `- 4.0` cases are registered as
  `t4_flt_lex_2_unary_plus` and `t4_flt_lex_2_spaced_minus`.
- Not done at this stage (left to the implementation stage per the task record): the per-case
  check of class, line, column, exit status, stdout, and message; AC-1 for the Part 2 rows of
  plan section 5; the AC-2 allocation and unchanged-test check; and the every-task gates.
- Decision (agent, Decision Ownership): no gap found and no language-behavior question raised.


## Task 16 - Implementation completion (2026-12-08)
- Continued from the existing Task 16 stub-stage checks and artifacts.
- Verified identity and dependencies before work:
  - plan `0004` at `plans/0004.md`, matching architecture and task-record stems;
  - task `## Task 16` exists;
  - dependencies 10 to 15 are complete (`Stub and tests` Done, `Implementation` Done,
    `Review` GO);
  - Task 16 `Stub and tests` is Done.
- Coverage and correctness check result:
  - Rechecked all Part 2 IDs in plan sections 9.6 to 9.10, 9.14, and 9.15 against `tests/unit/*`
    and `tests/cli/cli_cases.cmake`; every ID is present except T4-OP-N-5, which the plan defines
    as "every existing nesting test passes" with no dedicated case tag.
  - Reconfirmed the two Task 16-specific T4-FLT-LEX-2 cases:
    - unary plus case (`let b: Float = +1.1`) is present in parser/unit and CLI as
      `t4_flt_lex_2_unary_plus`;
    - spaced unary-minus literal case (`let d: Float = - 4.0`) is present in evaluator/unit and
      CLI as `t4_flt_lex_2_spaced_minus`.
  - Rechecked that the CLI registrations for these Part 2 sections pin exit status and, where
    applicable, class/line/column and exact message text required by plan section 5 (`MESSAGE`
    set in `cli_cases.cmake` where section 5 gives message text in `code`). Unit tests pin value,
    shape, and token-level expectations for the non-CLI parts.
- AC-1 (Part 2 rows of section 5): satisfied.
  - 5.1 lexical Part 2 row (new negative-literal positions) is covered by T4-OP-LEX-3,
    T4-GRP-2, and T4-NEG-7.
  - 5.2 syntax Part 2 rows (no unary plus, unary-minus/base-of-`**` rule, `--`, missing operands,
    statement-start rules, negative literal base with `**`, grouping malformed cases, grouping
    statement-start, and nesting/height limits) are covered by T4-OP-PARSE-2/-3/-4/-5,
    T4-NEG-8/-10/-11, T4-GRP-5, T4-OP-N-1/-2/-3/-4, T4-GRP-N-1/-2/-3, and T4-NEG-N-1/-2/-3.
  - 5.3 declaration rows for arithmetic and unary-minus operands are covered by T4-OP-TYPE-1/-3
    and T4-NEG-4/-5.
  - 5.4 runtime rows for arithmetic/unary-minus operand checks, `DivisionByZero`,
    `NonFiniteResult`, and `AssignmentType`/`ReturnType` in arithmetic contexts are covered by
    T4-OP-TYPE-2/-3, T4-OP-FLT-2, T4-OP-DIV-2, T4-OP-MOD-2, T4-OP-POW-3/-5, T4-NEG-5, and
    T4-OP-CTX-3.
- AC-2 allocation and unchanged-existing-test check (read-only `git diff` vs `HEAD`):
  - Confirmed the allocated updates are present in their assigned tasks:
    - task 2: `t2_type_4_parameter_float`, `t3_parse_6_float_type`, and parser T3-PARSE-6
      `let x: Float = 1` handling.
    - task 10: lexer T2-LEX-5 (`return --1` now `MinusMinus`) and T-LEX-12 (final `/` as `Slash`).
    - task 12: `t2_lex_3_identifier_minus_1`, `t2_lex_3_identifier_space_minus_1`,
      `t2_lex_3_call_minus_1`, and `t2_lex_3_call_minus_0`.
    - task 15: `t2_lex_3_minus_abc`, `t2_lex_3_minus_space_1`, `t2_lex_3_minus_comment_1`,
      `t3_lex_5_assign_minus_space_1`, `t2_lex_3_minus_end_of_line`, and parser T3-LEX-5
      (`x = - 1` now parses).
  - No additional existing-test expectation change outside the AC-2 allocation was found.
- No Part 2 coverage gap was found; no owning-task handoff is needed.

### Gate results (Task 16 implementation)
- `cmake --build build -j "$(nproc)"`: pass, no compiler warnings.
- `ctest --test-dir build --timeout 90 -j "$(nproc)" --output-on-failure`:
  100% passed (1078/1078), no skipped tests.
- `cmake --build build-asan -j "$(nproc)"`: pass, no compiler warnings.
- `ctest --test-dir build-asan --timeout 90 -j "$(nproc)" --output-on-failure`:
  full-suite run completed with one timeout (`philios_tests` aggregate at 90 s).
- `ctest --test-dir build-asan --timeout 180 -j "$(nproc)" --output-on-failure`:
  full-suite rerun (not a single-test rerun) passed 1078/1078, no skipped tests, no ASan/UBSan
  report.
- `cmake --build build-tidy -j "$(nproc)"`: pass; clang-tidy gate target passes.
- `ctest --test-dir build-tidy --timeout 180 -j "$(nproc)" --output-on-failure`:
  100% passed (1078/1078), no skipped tests.
- `t_parse_5_long_line` passed in all three full runs: 7.30 s (`build`), 46.09 s (`build-asan`),
  7.24 s (`build-tidy`).

## Task 15 - Revision 2 (2026-12-08)
- **Finding addressed (Code review Task 16 Round 1, Medium; owning task 15;
  `tests/cli/cli_cases.cmake`):** the two AC-2 registrations updated by Task 15 pinned class,
  location, and status but not the message the plan requires. Checked against plan AC-2
  (revision 4 and revision 6 items), §5.2, and the AC-2 update allocation in the task record.
- **Change.** Only these two continuation lines changed; nothing else in the file changed:
  - `t2_lex_3_minus_abc`: `CLASS declaration LINE 2 COLUMN 13)` became
    `CLASS declaration LINE 2 COLUMN 13 MESSAGE "undefined identifier")`.
  - `t2_lex_3_minus_end_of_line`: `CLASS syntax LINE 2 COLUMN 13)` became
    `CLASS syntax LINE 2 COLUMN 13 MESSAGE "invalid expression")`.
  - The stale comments above the T2-LEX-3 and T3-LEX-5 blocks stay unchanged.
- **Gate results** (plain `ctest -j "$(nproc)" --output-on-failure`, configured timeouts, no
  overrides):
  - `build`: build passes with no warnings; 100% passed (1078/1078).
  - `build-asan`: build passes with no warnings; 100% passed (1078/1078), no ASan/UBSan report.
  - `build-tidy`: build and clang-tidy gate pass; 100% passed (1078/1078).
  - `ctest -N -V` confirms both cases now pass `-DEXPECT_MESSAGE=` with the required text.
- **Task record update.** Task 15 `Revision` set to `Done`.

## Task 12 - Revision 2 (2026-12-08)
- **Finding addressed (Code review Task 16 Round 2, High; owning task 12;
  `tests/cli/cli_cases.cmake:487-488`):** Task 12 reworded the second line of the existing plan
  0002 T2-LEX-3 comment without plan authority. AC-2 authorizes only the allocated registration
  updates, not this comment.
- **Change.** Only line 488 changed. It was restored by a direct file edit (no mutating git
  command) from
  `` # Minus token; where no left operand is available it is a syntax error at the (first) `-`. ``
  back to the original
  `` # Minus token, a syntax error at the (first) `-`. ``
  Read-only `git diff HEAD -- tests/cli/cli_cases.cmake` now shows both T2-LEX-3 comment lines as
  unchanged context. The registration lines, the T3-LEX-5 comment, and everything else in the file
  are untouched. `git diff --check` passes.
- **Observation (not acted on).** The restored comment no longer describes every registration in
  the block after the AC-2 updates. That is intended: the plan does not name this comment, so it
  stays as it was.
- **Gate results** (plain `ctest -j "$(nproc)" --output-on-failure`, configured timeouts, no
  overrides):
  - `build`: build passes with no warnings; 100% passed (1078/1078).
  - `build-asan`: build passes with no warnings; 100% passed (1078/1078), no ASan/UBSan report.
  - `build-tidy`: build and clang-tidy gate pass; 100% passed (1078/1078).
- **Task record update.** Task 12 `Revision` set to `Done`.

## Task 17 - Stubs and preliminary tests (2026-12-09)
- **Earlier runs.** None found. Task 17 `Stub and tests` was `Pending`; no `KeywordFloor`,
  `KeywordCeil`, `NumericFunction::Floor` or `Ceil`, `floorToInteger`, `ceilToInteger`, Task 17
  test, or `t4_fc_*` fixture existed, and this file had no Task 17 entry.
- **Identity and dependencies.** Plan `0004` at `plans/0004.md`. Task 16 (and Tasks 1 to 15) are
  complete (`Stub and tests` Done, `Implementation` Done, `Review` GO).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **Token kinds (final).** `TokenKind::KeywordFloor` and `KeywordCeil` are appended after
  `KeywordRoundFloatBanker` in `token.hpp`, under their own comment group. The lexer keyword
  table is not changed in this stage, so both words still lex as identifiers.
- **Enumerators (final).** `NumericFunction::Floor` and `Ceil` are appended after
  `RoundFloatBanker` in `ast.hpp`, with doc comments. The `NumericCall::evaluate` docblock gains
  a `Floor`/`Ceil` paragraph; the existing lines are unchanged.
- **Final `NumericFunction` cases (no-placeholder rule, DR-1 (b)).** Adding the enumerators breaks
  every exhaustive `NumericFunction` switch, so each gets its final handling now:
  - `parser.cpp` `parseNumericCall` arity switch: `Floor` and `Ceil` join the
    `maximumArgumentCount = 1` group, so they report `pseudo-call requires exactly one argument`
    (developer decision of 2026-12-07). One bullet was added to the `parseNumericCall` docblock.
  - `validator.cpp`: `Floor` and `Ceil` join the `Round`/`RoundBanker` group (static type
    `Integer`). The module-level route already rejects every `NumericCall`.
  - `evaluate.cpp` `NumericCall::evaluate`: a `Floor` case and a `Ceil` case, each with the
    `InternalError` check for a second argument (as `Round` has), calling `floorToInteger` or
    `ceilToInteger`; the shared `IntegerRange` check after the switch applies. Both also join
    the unreachable `Round`/`RoundBanker` group of the inner `TieRule` switch.
- **Stubs.** `floorToInteger(double)` and `ceilToInteger(double)` are declared in
  `rounding.hpp` (`noexcept`, `std::optional<std::int64_t>`, the `roundHalfAwayFromZero`
  shape) with full docblocks. In `rounding.cpp` both return `std::nullopt`, marked as stubs.
- **CLI layout.** 35 fixtures and 35 registrations, appended to `tests/cli/cli_cases.cmake` in one
  commented block, each line at most 100 columns. No new `run_case.cmake` MODE, so
  `generated_mode_regex` is unchanged. The `DBL_MAX` literal in `t4_fc_2_floor_dbl_max.phil` is
  byte-identical to the one in `t4_rnd_f_4_overflow.phil` (309 digits and `.0`). T4-FC-2
  in-range values are pinned exactly through arithmetic on the exit status: `floor(...) -
  9223372036854774783` exits 1, and `floor` or `ceil` of `-9223372036854775808.0` minus
  `-9223372036854775807` exits 255.

### Guidance for the generator (task 17 implementation)
The prototype below passed every test (see "Prototype check"). The generator may restructure,
but the observable behavior must match.
- **Lexer (`lexer.cpp`).** Add `Pair{"floor", TokenKind::KeywordFloor}` and
  `Pair{"ceil", TokenKind::KeywordCeil}` to the keyword table and change its size from 39 to 41.
- **Parser (`parser.cpp`).**
  - `isNumericPseudoFunctionKeyword`: also return true for `KeywordFloor` and `KeywordCeil`.
    This also enables the statement route.
  - `toNumericFunction`: add `KeywordFloor -> Floor` and `KeywordCeil -> Ceil`. Keep the
    existing `default:`, because this is a `TokenKind` switch.
  - `parsePrimary`: add both keywords to the `case` group that calls `parseNumericCall()`.
  - Do not change the existing comment above `isNumericPseudoFunctionKeyword`, which names
    task 17 (preservation rule). The arity switch is already final.
- **Rounding core (`rounding.cpp`).** For each function:
  1. Return no value if the input is not finite.
  2. Compute `r = std::floor(value)` (or `std::ceil`).
  3. Return no value if `!isRoundedIntegerInRange(r)`.
  4. Otherwise return `static_cast<std::int64_t>(r)`.
  Remove the stub comments and `[[maybe_unused]]`. Do not use `<cfenv>`, `std::lround`,
  `std::llround`, `std::rint`, `std::nearbyint`, or `std::lrint`.
- No change is needed in `validator.cpp`, `evaluate.cpp`, `ast.*`, `token.hpp`, any test, or any
  fixture.

### Tests added
- `tests/unit/frontend/lexer/lexer_test.cpp` (header paragraph and 1 case): both words lex as
  their own kinds at 1:1; `ciel`, `Floor`, `CEIL`, `floors`, `ceiling`, `floor_`, `_ceil`, and
  `floor2` are identifiers; the token streams of `return floor(-2.1)` and `ceil(x)`; `ciel(1.5)`
  lexes as an identifier call.
- `tests/unit/frontend/parser/parser_test.cpp` (header paragraph and 5 cases):
  - node shapes of `floor(2.7)`, `ceil(2.1)`, `floor(-2.1)`, and `floor(10 / 3)` (a `Divide`
    argument); arguments of any kind;
  - statements, positions inside `typeof`, `echo`, `let`, `==`, and `+`, nested numeric calls,
    and a module-level initializer;
  - T4-FC-3 arity: `()`, `(1.5, 2)`, `(1.5, 2.5)`, `(1.5, 2, 3)`, and `(x, y)` fail at the
    keyword with the exact message, as a statement, a return value, and a `typeof` argument;
    trailing commas fail at the `)`;
  - T4-FC-3 reserved words: function, parameter, `let`, `const`, and `symbol` names (function and
    module level), and 12 not-followed-by-`(` positions fail at the word; near names, including
    `ciel`, are valid; `ciel(1.5)` is a CallExpr;
  - nesting: 255 alternating `floor(ceil(` lists accepted; level 257 fails at its `(` with
    `nesting exceeds parser limit`.
- `tests/unit/analysis/semantic_analyzer/validator_test.cpp` (header paragraph and 5 cases):
  - the static type `Integer`: `type mismatch` at the keyword for `Float` (both words), `?Float`,
    `String`, `Boolean`, `Symbol`, `null`, `const Float`, `floor(1.5) + 1` to `Float`, and an
    assignment; `!floor(1.5)` is `operand of ! must be Boolean` at the keyword; Integer and
    Object targets, `%`, `*`, `/`, `typeof`, `==`, return, statement, and argument uses validate;
  - DQ-5 b: wrong-class arguments validate;
  - module level: `not allowed in a module-level initializer` at the keyword, also inside `==`,
    `+`, a group, a unary minus, a `Float` constant, and before an argument's own error;
  - names in the argument (undefined name, `main`, used before declaration, bare symbol);
  - `ciel` as a function, parameter, `let`, and `const` name validates; `ciel(1.5)` with no
    function `ciel` is `undefined identifier` at 2:12.
- `tests/unit/runtime/numeric/rounding_test.cpp` (header paragraph and 5 cases): `noexcept` and
  return-type `static_assert`s; T4-FC-1 core values for both functions, with signed zeros, ties,
  values next to 2^52, and the smallest subnormal; T4-FC-2 range values (the doubles next to
  +-2^63, the exact bounds, 1e300, and `DBL_MAX` of either sign); NaN and infinities; the same
  results in all four rounding modes, restored by the existing RAII guard.
- `tests/unit/runtime/evaluator/evaluate_test.cpp` (header paragraph and 8 cases): T4-FC-1 values
  (17 calls, including `floor(10 / 3)` and `floor(-10 / 3)`); T4-FC-2 boundaries and
  `IntegerRange` at 2:12 with the message (8 calls including `DBL_MAX` of either sign); the
  error at the keyword in a nested position after the argument ran; `typeof` writes `Integer`
  and results compare as Integers (`floor(2.0) == 2.0` is false); `ArgumentType` at the argument
  for 9 calls; evaluation order (argument once before the check, propagated errors, statement
  form, `ReturnType` for an Integer returned from a `Float` function); hand-built `Floor` and
  `Ceil` nodes (a new Integer each time, `IntegerRange` at the keyword, `RecordingNode` evaluated
  once, second argument and null environment are `InternalError`); the evaluation-depth guard at
  the keyword.
- CLI (35 fixtures `t4_fc_*`): T4-FC-1 (11 exit-status cases); T4-FC-2 (3 in-range cases and 3
  `IntegerRange` cases at 2:12, exit 70, with the message); T4-FC-3 (3 `ArgumentType` cases at
  the argument; 3 arity cases at 2:12 with the message; 6 reserved-word cases; `ciel` as a
  function name (exit 5) and a `let` name (exit 6); `ciel(1.5)` undefined at 2:12; module level
  at 1:20; `type mismatch` at 2:20; stdout `Integer`).
- No existing test was changed. AC-2 assigns no update to this task.

### Prototype check
- A prototype of the generator guidance above was built in a disposable copy of the tree (Debug,
  ASan+UBSan, clang-tidy off), then deleted. All 539 unit test cases passed (20,259 assertions),
  and the full ctest run passed 1111 of 1111, including every new CLI case. No sanitizer reported
  an error.
- **Process deviation (for the developer).** This stage did not follow
  `.github/agents/AGENTS.md` "Scratch Files and Command Output" and "Python Execution & Linting
  Rules". It put the prototype copy, a two-line CLI probe, and a JUnit report under `/tmp`, not
  `build-scratch/`. It also ran three short Python helpers without the `ruff` or `py_compile`
  pre-check: the prototype patcher and the JUnit summarizer used heredocs, and the third was
  `python3 -c`. Every `/tmp` artifact was deleted, and nothing outside `/tmp` and the repository
  files listed above was written.

### Status at the end of the stub stage
- `cmake --build` in `build`, `build-asan`, and `build-tidy`: exit 0, no compiler warnings, and
  no clang-tidy findings.
- One full `ctest -j "$(nproc)"` per tree, with no test excluded, no added timeout, and no rerun.
  Each run had 1113 tests: 1081 passed and 32 failed. The failing set was the same in all three
  trees. No ASan or UBSan report.
- Failing as expected against the stubs:
  - 31 of the 35 new CLI cases. The four that already pass are `t4_fc_3_ciel_function_name`,
    `t4_fc_3_ciel_let_name`, `t4_fc_3_ciel_undefined`, and `t4_fc_3_module_level`. The last
    passes because `floor(1.5)` is still a call, which gets the same error at the same place.
  - The aggregate `philios_tests` entry: 539 cases, 518 passed and 21 failed. All 21 failures are
    new Task 17 cases. Every pre-existing case passes. The new evaluation-depth guard case passes,
    because the `Floor` and `Ceil` evaluator cases are final.

### Open questions
- None about language behavior. Every value, location, and message these tests check is defined
  by plan 0004 sections 4.7.1, 4.7.3, 4.9, 5.2 to 5.4, and 9.11, by the developer decision on
  arity messages (2026-12-07), or by an existing message that those sections adopt.
## Task 17 - Implementation (2026-12-09)
- **Earlier-run state used.** The workspace already contained the Task 17 lexer, parser, AST, validator, evaluator, unit tests, and CLI fixture updates from the stub stage. The only remaining Task 17 stub body was in `src/runtime/numeric/rounding.cpp`.
- **Implementation completed.** Replaced the Task 17 stubs in `floorToInteger(double)` and `ceilToInteger(double)` with the plan sequence: reject non-finite input, apply `std::floor` or `std::ceil`, apply the exact Integer range guard via `isRoundedIntegerInRange`, then convert with `static_cast<std::int64_t>`.
- **Scope control.** No Task 17 tests were modified, and no non-Task-17 behavior was changed.
- **Gate results (full runs, no skipped tests):**
- `build`: `cmake --build` passed with no warnings; `ctest -j "$(nproc)" --timeout 90` -> 100% passed (1113/1113).
- `build-tidy`: `cmake --build` passed with no warnings or clang-tidy findings; `ctest -j "$(nproc)" --timeout 90` -> 100% passed (1113/1113).
- `build-asan`: `cmake --build` passed with no warnings; first full `ctest -j "$(nproc)" --timeout 90` run timed out at aggregate `philios_tests` (test #1) after 90 s, then one full rerun with `--timeout 180` passed 100% (1113/1113). `t_parse_5_long_line` passed in 41.50 s. No ASan/UBSan report.
- **Task record update.** `plans/0004-implementation-tasks.md` Task 17 `Implementation` set to `Done`.

## Task 18 - Stubs and preliminary tests (2026-12-09)
- **Earlier runs.** None found. Task 18 `Stub and tests` was `Pending`. No `KeywordIntdiv`,
  `NumericFunction::IntDiv`, `floorDivide`, Task 18 test, or `t4_idiv_*` fixture existed, and
  this file had no Task 18 entry.
- **Identity and dependencies.** Plan `0004` at `plans/0004.md`. Task 17 and Tasks 1 to 16 are
  complete (`Stub and tests` Done, `Implementation` Done, `Review` GO).

### Implementation decisions (C++ details; `AGENTS.md` Decision Ownership)
- **Token kind (final).** `TokenKind::KeywordIntdiv` is appended after `KeywordCeil` in
  `token.hpp`, under its own comment group. The name follows the spelling of the word, as
  `KeywordTypeof` does for `typeof`. The lexer keyword table is not changed in this stage, so
  `intdiv` still lexes as an identifier.
- **Enumerator (final).** `NumericFunction::IntDiv` is appended after `Ceil` in `ast.hpp`, with
  a doc comment. The `NumericCall` docblocks gain the `intdiv` arity sentence, the `dividend`
  and `divisor` argument roles, `DivisionByZero` among the errors located at the keyword, and an
  `IntDiv` paragraph on `evaluate`. Existing lines were changed only where a parameter
  description had to name the new role.
- **Error code (final).** `ArithmeticError` gains `IntegerRange`. `floorDivide` returns the
  existing `IntegerResult` (`std::variant<std::int64_t, ArithmeticError>`), so the `intdiv` core
  has the same shape as `integerRemainder`. The plan leaves the error-code type to this stage
  (architecture decisions, section 6 item 3). Adding the enumerator breaks the two existing
  `ArithmeticError` switches in `evaluate.cpp`. Each gets a final `IntegerRange` case that
  throws `InternalError`, because no operator can produce it: `computeIntegerPower` (integer
  `**` wraps) and the `computeArithmetic` error lambda (arithmetic operators wrap). This uses
  the allowed form "a kind that can never reach that switch", not a placeholder.
- **`floorDivide` parameters.** They are named `lhs` and `rhs`, as in every other core
  function, and documented as the dividend and the divisor. The first draft named them
  `dividend` and `divisor`, and clang-tidy `bugprone-easily-swappable-parameters` rejected it.
  The default `IgnoredParameterNames` of that check include `lhs` and `rhs`, so the existing
  convention passes with no suppression.
- **Final `NumericFunction` cases (no-placeholder rule, DR-1 (b)).**
  - `parser.cpp` `parseNumericCall`: the arity switch gains a `minimumArgumentCount` (1 by
    default). `IntDiv` sets both the minimum and the maximum to 2. The count check is now
    `size < minimum || size > maximum`, which keeps the old behavior for every other function.
    `IntDiv` reports `pseudo-call requires exactly two arguments`, as the developer decided on
    2026-12-07. One bullet was added to the docblock.
  - `validator.cpp`: `IntDiv` joins the `Integer` static-type group. The module-level route
    already rejects every `NumericCall`.
  - `evaluate.cpp`:
    - `NumericCall::evaluate` sends `IntDiv` to a new anonymous-namespace helper,
      `evaluateIntegerDivision`, right after the depth guard and the environment check. This
      happens before the shared `Float` check on the first argument, which does not apply to
      `intdiv`.
    - The helper checks that the divisor node is present (`InternalError` if not). It then
      evaluates and checks the dividend, and only after that evaluates and checks the divisor,
      using the second helper `evaluateIntegerArgument` (values read through
      `Integer::value()`). It calls `floorDivide` and maps `DivisionByZero` and `IntegerRange`
      to runtime errors at the keyword with the plan section 5.4 messages. `NonFiniteResult` is
      `InternalError`.
    - Keeping this work in helpers keeps `NumericCall::evaluate`'s frame small (see the stack
      note at the top of `evaluate.cpp`).
    - The `Float`-path switch gets an `IntDiv` case that throws `InternalError`, because that
      path is unreachable for `IntDiv`. The inner `TieRule` switch adds `IntDiv` to its
      unreachable group.
- **Stub.** In `arithmetic.cpp`, `floorDivide` returns `std::int64_t{0}` and is marked as a
  stub, with `[[maybe_unused]]` on its parameters.
- **CLI layout.** 31 fixtures and 31 registrations are appended to `tests/cli/cli_cases.cmake`
  in one commented block, with each line at most 100 columns. No new `run_case.cmake` MODE was
  added, so `generated_mode_regex` is unchanged.
  - Results whose low byte does not identify them are pinned through arithmetic on the exit
    status. For example, `intdiv(INT64_MIN, 1) + INT64_MAX` exits 255.
  - T4-IDIV-2 exits 33 (`a * 10 + b`). A CLI case cannot observe a Boolean, so `a == b` being
    `true` is checked in `evaluate_test.cpp`.
  - The order case `intdiv(f(), g())` relies on the default empty-stdout check of
    `philios_cli_test`.
  - The fixtures were written with `printf` in Bash, not with the create tool. Their bytes match
    the existing fixture style: LF line endings and a final newline.

### Guidance for the generator (task 18 implementation)
A prototype of the guidance below was checked (see "Prototype check"). The generator may
restructure, but the observable behavior must match.
- **Lexer (`lexer.cpp`).** Add `Pair{"intdiv", TokenKind::KeywordIntdiv}` to the keyword table
  and change its size from 41 to 42.
- **Parser (`parser.cpp`).**
  - `isNumericPseudoFunctionKeyword`: also return true for `KeywordIntdiv`. This also enables
    the statement route.
  - `toNumericFunction`: add `KeywordIntdiv -> IntDiv`. Keep the existing `default:`, because
    this is a `TokenKind` switch.
  - `parsePrimary`: add `KeywordIntdiv` to the `case` group that calls `parseNumericCall()`.
  - Do not change the existing comment above `isNumericPseudoFunctionKeyword`, which names
    task 18 (preservation rule). The arity switch is already final.
- **Arithmetic core (`arithmetic.cpp`).** Follow plan section 4.10:
  1. Return `DivisionByZero` if `rhs == 0`.
  2. Return `IntegerRange` if `lhs == INT64_MIN && rhs == -1` (include `<limits>`).
  3. Compute `q = lhs / rhs` and `r = lhs % rhs`.
  4. Return `q - 1` if `r != 0` and `(r < 0) != (rhs < 0)`; otherwise return `q`.

  Remove the stub comment and `[[maybe_unused]]`. Use no floating point.
- No change is needed in `validator.cpp`, `evaluate.cpp`, `ast.*`, `token.hpp`, any test, or any
  fixture.

### Tests added
- `tests/unit/frontend/lexer/lexer_test.cpp` (header paragraph and 1 case): `intdiv` lexes as
  `KeywordIntdiv` at 1:1. Ten near words (`IntDiv`, `INTDIV`, `intDiv`, `int_div`, `intdivide`,
  `intdiv_`, `_intdiv`, `intdiv2`, `intdi`, `ntdiv`) are identifiers. The case also checks the
  token streams of `return intdiv(-7, 2)` (with locations and the `-7` value) and `intdiv(a, b)`.
- `tests/unit/frontend/ast/ast_test.cpp` (header paragraph and 1 case): an `IntDiv` node keeps
  its keyword location, dividend, and divisor; a null dividend is `InternalError`; `IntDiv` is
  distinct from the other six enumerators; an `ExprStmt` holding it is destroyed; and deep
  chains through both arguments are destroyed without recursion.
- `tests/unit/frontend/parser/parser_test.cpp` (header paragraph and 6 cases):
  - Node shapes: `intdiv(10, 3)`, negative literals, and the `INT64_MIN` literal as the
    dividend. Arguments of any kind parse.
  - T4-IDIV-4 / T4-GRP-6: `intdiv(7, 2)` parses as a two-argument `NumericCall` when returned,
    as a statement, and when grouped.
  - Positions inside `typeof`, `echo`, `let`, `==`, and `+`; nested numeric calls; a
    module-level initializer.
  - Arity: `()`, `(1)`, `(x)`, `(10.0)`, `(1, 2, 3)`, `(1, 2, 3, 4)`, and `(f(1, 2))` fail at
    the keyword with the exact message, as a statement, a return value, and a `typeof`
    argument. Trailing commas fail at the `)`.
  - Reserved word: function, parameter, `let`, `const`, and `symbol` names, at function and
    module level, fail at the word. So do 13 positions where the word is not followed by `(`,
    two of them inside another `intdiv`. Near names are valid.
  - Nesting: 255 nested `intdiv(` lists are accepted. Level 257 fails at its `(`, in the
    dividend and in the divisor.
- `tests/unit/analysis/semantic_analyzer/validator_test.cpp` (header paragraph and 4 cases):
  - Static type `Integer`: `type mismatch` at the keyword for `Float` and for `?Float`,
    `String`, `Boolean`, `Symbol`, `null`, `const Float`, `intdiv(...) + 1` to `Float`, and an
    assignment. `!intdiv(1, 2)` is `operand of ! must be Boolean` at the keyword. Integer and
    Object targets, `%`, `*`, `/`, `typeof`, `==` (including against `floor(10 / 3)`), return,
    statement, and argument uses validate.
  - DQ-5 b: wrong-class arguments validate.
  - Module level: `not allowed in a module-level initializer` at the keyword, also inside `==`,
    `+`, a group, a unary minus, a `Float` constant, and before either argument's own error.
  - Names in both arguments: undefined dividend or divisor, the dividend reported first,
    `main`, used before declaration, and a bare symbol.
- `tests/unit/runtime/numeric/arithmetic_test.cpp` (header paragraph and 2 cases): `noexcept`
  and return-type `static_assert`s.
  - T4-IDIV-1: the 11 plan values, 14 boundary pairs, and every pair in -40..40 by -9..9
    (excluding 0) against the floor-division remainder property.
  - T4-IDIV-3: `DivisionByZero` for 6 dividends, and `IntegerRange` for `(INT64_MIN, -1)`.
- `tests/unit/runtime/evaluator/evaluate_test.cpp` (header paragraph and 8 cases):
  - T4-IDIV-1: 16 values, including every plan value, and arguments from a variable and a call.
  - T4-IDIV-2: `a == b` is `true`, results compare as Integers (`intdiv(6, 2) == 3.0` is
    false), and `typeof` writes `Integer`.
  - T4-IDIV-3: `DivisionByZero` at 3:12 with the message for 7 calls (including a zero from a
    variable and from `3 - 3`). `IntegerRange` at the keyword with the message for literal and
    variable operands, and in a nested `typeof` after both arguments ran (stdout `dz`).
  - T4-IDIV-4: `ArgumentType` at the argument for 11 calls, including `intdiv(10.0, 0)` (at the
    dividend) and `intdiv(INT64_MIN, -1.0)` (at the divisor).
  - Order:
    - a failing dividend stops before `g` echoes (empty stdout);
    - the dividend runs before the divisor (`fg`);
    - a failing divisor fails after the dividend ran;
    - a zero divisor is reported after both arguments ran;
    - argument errors propagate;
    - the statement form;
    - `ReturnType` for an Integer returned from a `Float` function.
  - Hand-built `IntDiv` nodes:
    - each evaluation creates a new Integer;
    - `DivisionByZero` and `IntegerRange` at the keyword;
    - `ArgumentType` at each argument;
    - `RecordingNode`s are evaluated once each, dividend first, and the divisor is not
      evaluated after a failing dividend;
    - a missing divisor and a null environment are `InternalError`.
  - The evaluation-depth guard at the keyword, with no argument evaluated.
- CLI (31 fixtures `t4_idiv_*`):
  - T4-IDIV-1: 11 exit-status cases.
  - T4-IDIV-2: 1 case, exit 33.
  - T4-IDIV-3: 2 `DivisionByZero` cases and 1 `IntegerRange` case, at 2:12, exit 70, with the
    message.
  - T4-IDIV-4:
    - 3 `ArgumentType` cases at the argument (2:19, 2:23, 2:23);
    - the dividend-first order case (7:19, empty stdout) and the dividend-before-divisor case
      (stdout `fg`, exit 3);
    - 3 arity cases at 2:12 with the message;
    - 4 reserved-word cases;
    - module level at 1:20;
    - `type mismatch` at 2:20;
    - stdout `Integer`;
    - `intdiv(7, 2)` exits 3 (T4-GRP-6).
- No existing test was changed. AC-2 assigns no update to this task.

### Prototype check
- The generator guidance above was applied to a disposable copy of the tree under
  `build-scratch/` (Debug, ASan+UBSan, clang-tidy on). It built with no warnings and no
  clang-tidy findings. All 561 Catch2 cases passed, including the 22 new ones (5798 assertions
  in the Task 18 subset), and all 31 new CLI cases passed. No sanitizer reported an error. The
  copy was then deleted.

### Status at the end of the stub stage
- `cmake --build` in `build`, `build-asan`, and `build-tidy`: exit 0, no compiler warnings, and
  no clang-tidy findings.
- One full `ctest -j "$(nproc)"` per tree, with no test excluded, no added timeout, and no
  rerun. Each run had 1144 tests: 1113 passed and 31 failed. The failing set was the same in
  all three trees. The `build-asan` run took 141 s and nothing timed out. No ASan or UBSan
  report.
- Failing as expected against the stubs:
  - 30 of the 31 new CLI cases. Only `t4_idiv_4_module_level` already passes, because
    `intdiv(1, 2)` is still a call, which gets the same error at the same place.
  - The aggregate `philios_tests` entry: 561 cases (560 under `build-asan`, where one
    terminal-device case is skipped). 19 failed. All 19 failures are new Task 18 cases, and
    every pre-existing case passes. Three new cases already pass:
    - the AST case, because the node is final;
    - the evaluation-depth guard case, because the evaluator path is final;
    - the validator module-level case, for the same reason as the CLI case above.

### Open questions
- None about language behavior. Every value, location, and message these tests check is defined
  by plan 0004 sections 4.7.1, 4.10, 5.2 to 5.4, and 9.12, by the developer decision on arity
  messages (2026-12-07), or by an existing message that those sections adopt.
## Task 18 — Implementation (2026-12-09)
- Implemented `intdiv` lexer/parser/runtime wiring left by the stub stage:
  - `src/frontend/lexer/lexer.cpp`: added `"intdiv" -> TokenKind::KeywordIntdiv` and updated the keyword table size to 42.
  - `src/frontend/parser/parser.cpp`: added `KeywordIntdiv` to `isNumericPseudoFunctionKeyword`, `toNumericFunction`, and `parsePrimary` so `intdiv(...)` parses as a numeric pseudo-call in expression and statement positions.
  - `src/runtime/numeric/arithmetic.cpp`: replaced the `floorDivide` stub with the plan §4.10 implementation (guard `rhs == 0`, guard `INT64_MIN / -1`, then truncating `/` and `%` with a one-step floor adjustment when remainder and divisor signs differ).
- No Task 18 tests or fixtures were modified.

### Task 18 verification
- `cmake --build` completed once in each tree (`build`, `build-asan`, `build-tidy`) with exit 0 and no warnings; the tidy tree reported no clang-tidy findings.
- One full `ctest -j "$(nproc)"` run completed in each tree with no reruns, no exclusions, and no added timeout:
  - `build`: 1144/1144 passed, 0 failed, 0 skipped, total 37.22 s.
  - `build-asan`: 1144/1144 passed, 0 failed, 0 skipped, total 160.64 s.
  - `build-tidy`: 1144/1144 passed, 0 failed, 0 skipped, total 63.33 s.
- No ASan/UBSan report was emitted during the gate runs.

## Task 18 — Revision 1 (2026-12-09)

- **Finding 1 (High, `src/frontend/ast/ast.hpp:568`), fixed.** When the `IntDiv` paragraph was
  added to the `NumericCall::evaluate` docblock, the existing shared `@throws` line got an extra
  `///    ` prefix in front of it. That line now reads exactly as it did before Task 18:
  `    /// @throws RuntimeError of kind ArgumentType at the first argument's first byte if its value`.
  No other line changed. The `IntDiv` paragraph keeps its own `@throws`, just as the Task 17
  `Floor`/`Ceil` paragraph does, and the shared `@throws` still comes right after it.
- **Gates.** Each tree was rebuilt with no warnings and no clang-tidy findings, then ran one full
  `ctest -j "$(nproc)"`:
  - `build`: 1144/1144 passed.
  - `build-asan`: 1144/1144 passed, with no sanitizer report.
  - `build-tidy`: 1144/1144 passed.
  - `git diff --check` passed.

## Task 19 — Stub stage (2026-12-09)

- This task changes documentation only (`docs/end-users/src/**` reference pages and `AGENTS.md`),
  and the task's "Stub and unit-test work" is "none". So this stage adds no stubs, docblocks, or
  unit tests, and it created or changed no source or test files. The §9.13 checklist is used
  during review.
- Dependencies 1–18 are all complete (Stub and tests Done, Implementation Done, Review GO).
- No build or test run was needed.

## Task 19 — Implementation (2026-12-09)

- Updated `docs/end-users/src/reference/types.md` for `Float`, `?Float`, and `Object`/`?Object` acceptance of `Float`, and removed `Float` from non-declarable type names.
- Updated `docs/end-users/src/reference/source-files.md` for plan 0004 lexical/operator changes: 42 reserved words, float literal rules (including `.` and `-0.0`), arithmetic operator tokens, reserved `--`, expanded negative-literal-token positions (including directly after grouping `(`), and the negative-literal-token vs unary-minus distinction.
- Updated `docs/end-users/src/reference/functions.md` to list all seven numeric pseudo-functions (`round`, `round_banker`, `round_float`, `round_float_banker`, `floor`, `ceil`, `intdiv`) with arities/return types, added `Float`/`?Float` in type lists, updated `typeof` results to include `Float`, and documented that the `echo` literal rule sees through grouping parentheses.
- Replaced `docs/end-users/src/reference/operators.md` with the current arithmetic/operator behavior from plan 0004: precedence table (including unary minus at level 5 with `!`), grouping-parenthesis behavior vs call parentheses, unary-minus rules and examples (`-(2 ** 2)`, `- -x`, `- 4.0`, `-INT64_MIN` wrapping, no negative zero), unary-minus-before-`**` syntax error with remedies, no unary plus, negative-literal-base rule with `(-2) ** 2`, and reserved `--` (`5--1` must be `5 - -1`).
- Updated `docs/end-users/src/reference/errors-and-limits.md` with plan 0004 conditions and runtime kinds (`DivisionByZero`, `NonFiniteResult`, `IntegerRange`), grouping-parenthesis error rows (empty/unbalanced/misplaced), unary-minus declaration error row, unary-minus-before-`**` syntax error row, `--` syntax error row, and nesting-limit wording that now names arithmetic operators, unary minus, grouping parentheses, and expression tree height.
- Updated `AGENTS.md` per plan §7 TF1 rows: added/updated Data Type Blueprint and Open Decisions entries so plan 0004 is cited as authority for settled numeric semantics, updated built-in immutable types and the "Other numeric semantics" bullet, kept the Integer-overflow-wraps contract with plan 0004 exceptions, and applied the exact recursion-row note replacement text:
  - `Expression operators (binary and unary) and grouping parentheses count toward the parser nesting limit and expression tree height (plan 0004 §4.8.7, §4.8.8, §4.8.9)`.
- `AGENTS.md` "Document Precedence" and the existing Core Architectural Constraint 1 language were left unchanged.

### §9.13 checklist walk-through
- `operators.md` now lists the six arithmetic operators, the §4.8.1 precedence table, grouping-parenthesis behavior vs call parentheses, unary minus details (DQ-19..DQ-23), no unary plus, negative-literal-base rule, and reserved `--`.
- `functions.md` now lists all seven numeric pseudo-functions, `typeof` includes `Float`, and `echo`'s literal rule is documented as seeing through grouping parentheses.
- `errors-and-limits.md` now includes the grouping errors and no longer lists `a-1`/`f(1)-1` as syntax errors.
- Nesting-limit text now names grouping parentheses (and the parser-height note additions from plan 0004).
- `AGENTS.md` now matches plan §7 TF1 rows, including the recursion-row note replacement text.

### Task 19 verification
- `cmake --build build -j "$(nproc)"`: pass.
- Full `ctest --test-dir build -j "$(nproc)" --output-on-failure --timeout 90`: 1144/1144 passed, 0 failed, 0 skipped. (`t_parse_5_long_line` was included and passed under the 90-second timeout gate.)
- `ctest --test-dir build -N` showed doc-related tests (`t2_doc_1_*`); per gate note, those were also run in the other trees:
  - `build-asan`: `ctest --test-dir build-asan -R '^t2_doc_' --output-on-failure --timeout 90` → 2/2 passed.
  - `build-tidy`: `ctest --test-dir build-tidy -R '^t2_doc_' --output-on-failure --timeout 90` → 2/2 passed.
- `mdbook` is not installed in this workspace (`command -v mdbook` returned missing), so no local mdBook build command was available to run.

## Task 19 — Revision 1 (2026-12-09)

Addresses `plans/0004-code_review.md` "Task 19 — Round 1" (NO-GO), findings 1–7. Documentation only; no
source or test changes. `AGENTS.md`, `docs/language_rules.md`, and earlier plans were not touched. Messages
and locations were checked against the plan and against `build/philios` output on scratch inputs (since removed).

1. **`operators.md`: restored removed content (§8 TF1; Task 19 preservation).** Restored, in their original
   order and wording, the "Logical NOT `!`", "Equality `==`", "Inequality `!=`", "Evaluation order" (all three
   bullets), and "Precedence in this version" sections, plus the "Assignment (`=`) is not an expression
   operator…" line, using `git show HEAD:docs/end-users/src/reference/operators.md`. The plan 0004 sections
   (grouping parentheses, arithmetic operators, unary minus, reserved `--`) follow after them. Lines changed
   only where the plan changes the stated behavior:
   - Intro operator list now names the arithmetic operators (§8 TF1).
   - Equality: `Integer`, `Float`, `String`, and `Boolean` compare by value (§4.5, DQ-3).
   - "Precedence in this version": the two-item list became the §4.8.1 precedence table (§8 TF1, §9.13
     "the precedence table of §4.8.1"); the heading, "From tighter to looser:" line, and assignment line are kept.
     The duplicate "Precedence and associativity" section and trailing "Evaluation order" stub added by the
     Task 19 implementation were removed, since the original sections now hold that content.
2. **`source-files.md`: restored maximal-munch examples (§8 TF1; Task 19 preservation).** The original
   sentence form is back, with `===` → `==` `=` and `!==` → `!=` `=`, extended for the new tokens
   (`***` → `**` `*`, `---` → `--` `-`; §4.8.1, §4.8.2). The punctuation sentence uses its original wording
   ("The punctuation characters…") with the new tokens added. The removal of "Every other use of `-` is a
   syntax error in this version." stays: it says unary minus and subtraction are unsupported, which TF1
   removes (§4.8.2, §4.8.9).
3. **`errors-and-limits.md`: every §5 row (§5.1–§5.4, §9.13, AC-4).** The "Plan 0004 conditions by class"
   tables (new in Task 19) now list every row of §5.1 (7 rows), §5.2 (17 rows), §5.3 (7 rows), and §5.4
   (6 rows), with the plan's location and message. Where the plan says "existing", the doc names the
   implemented message (for example `pseudo-call requires exactly two arguments`, `echo does not accept this
   literal`, `argument type does not match parameter type`). The misplaced-group row's message was corrected
   from `expected expression operator` (not an implemented message) to the enclosing rule's message (for
   example `expected newline after return`), as §5.2 specifies.
4. **`errors-and-limits.md` plan 0002 syntax bullet (§8 TF1, §5.2).** Replaced the obsolete "A `-` that does
   not begin a valid negative literal…" bullet with the accurate statement-start rule: "A statement that
   starts with `-` (`-1`, `-x`, or `- 1` alone on a line), or `pass -1`." `--1` is covered by the DQ-21 row.
   The rest of the list is unchanged.
5. **`IntegerRange` message (§5.4).** Now `result out of Integer range`, which matches `evaluate.cpp` and the tests.
6. **`functions.md` pseudo-function error table (§8 TF1, §9.13).** Revised the name, arity, and `echo`-literal rows
   to cover all seven numeric pseudo-functions with their actual arities (one; one or two; two) and `echo`'s
   rejection of `Float` literals and grouped literals. Added rows for the module-level initializer
   declaration error and the runtime `ArgumentType`, `IntegerRange`, `NonFiniteResult`, and `DivisionByZero`
   cases (§5.3, §5.4). Also restored the example forms that Task 19 had dropped from two bullets: `echo()`,
   `echo("a", "b")`, `typeof()`, `typeof(1, 2)`, `echo(42)`, `echo(-1)`, `echo(true)`, and `echo(false)`.
7. **`operators.md` arithmetic behavior (§4.8.3–§4.8.5, §8 TF1).** Added the result-class table, mixed
   conversion, operand checks (declaration and runtime messages), and subsections for `+`/`-`/`*` (Integer
   wrapping examples, IEEE results, `NonFiniteResult`, no negative zero), `/` (always `Float`, zero divisor
   checked first, `INT64_MIN / -1`), `%` (Integer only, sign of the dividend, zero divisor, `INT64_MIN % -1`
   is 0), and `**` (Integer wrapping, negative exponent gives `Float`, zero-base `DivisionByZero`,
   `NonFiniteResult`, last-bit accuracy note). Unary minus also gained the exponent use (`2 ** -x`), the
   `integer literal out of range` message for `- 9223372036854775808` (DQ-23), and its operand errors (§4.8.9).

### Verification
- `cmake --build build -j "$(nproc)"`: passed.
- `ctest --test-dir build -j "$(nproc)" --output-on-failure --timeout 90`: 1144/1144 passed.
- `ctest --test-dir build-asan -R '^t2_doc_' --output-on-failure`: 2/2 passed.
- `ctest --test-dir build-tidy -R '^t2_doc_' --output-on-failure`: 2/2 passed.
- `git diff --check -- docs/`: clean.

## Task 19 — Revision 2 (2026-12-09)

Addresses `plans/0004-code_review.md` "Task 19 — Round 2" (NO-GO), finding 1. **Disposition: declined,
with no file change.** No documentation, source, or test file was edited in this revision.

**Finding 1 (restore the original `1. \`!\`` / `2. \`==\` and \`!=\`` precedence list in `operators.md`).**
The in-place replacement of that list is the change the plan names for that section. It is not an
unauthorized deletion:

- The section is "Precedence in this version", and the list sits under "From tighter to looser:". It is the
  page's statement of this version's precedence. Plan §4.8.1 (grammar: `power` > `unary` (`!`, unary `-`)
  > `multiplicative` > `additive` > `equality`) changes this version's precedence. Under that heading, the old
  two-item list says `==`/`!=` is the next level after `!`, and it leaves out `**`, unary `-`, `*` `/` `%`, and
  `+`/binary `-`. That is false for this version.
- Plan §8 TF1 requires `operators.md` to carry the "precedence table". Plan §9.13 requires that
  `operators.md` "lists … the precedence table of §4.8.1". Task 19's acceptance criterion "Existing content
  preserved except the changes TF1 and §7 name" therefore allows the precedence section to be updated to the
  §4.8.1 table. AC-4 (documentation matches implemented behavior) rules out keeping the old list as a
  statement of current precedence.
- This is the same basis the Round 2 reviewer accepted for the in-place edit of the Equality line to add
  `Float` (§4.5).
- No minimal edit both restores the two lines exactly and keeps the page accurate. Under the existing heading,
  the lines restate the false complete ordering. Anywhere else, they need new framing text, a historical
  note, or a second parallel precedence list. The plan names none of these, and they would restructure the
  section.
- This is not an unresolved language decision: §4.8.1 settles the precedence. The heading, the "From tighter
  to looser:" line, and the assignment line are kept unchanged (Revision 1, item 1).

If the reviewer still holds that TF1/§9.13 do not authorize replacing the list, that is a question about how
to read the plan, and the developer should settle it. The plan itself is not changed here.

### Verification
- No files changed apart from the plan artifacts, so no rebuild or test rerun was needed. The Round 2 gate
  results (build passed; Debug suite 1144/1144; `build-asan` and `build-tidy` `^t2_doc_` 2/2 each) still
  apply to the unchanged tree.

## Task 20 — Stub stage (2026-12-09)

- This task runs commands only. Its "Files" scope is "none (commands only)" and its "Stub and unit-test
  work" is "none". So this stage adds no stubs, docblocks, or unit tests, and it created or changed no
  source or test files.
- Dependencies 1–18 are complete (Stub and tests Done, Implementation Done, Review GO). Task 19 has
  Implementation Done and Revision Done, and its Review was NO-GO at the time of this stage while a
  re-review was in progress. This stage has no code, so it does not depend on that review. The
  verification commands must not run until Task 19 reaches GO.
- No build or test run was needed.


## Task 20 — Verification (2026-12-09)

### Command runs
- `cmake --build build -j "$(nproc)"`: passed (warning-free).
- `ctest --test-dir build -j "$(nproc)" --output-on-failure --output-log build-scratch/task20-ctest-build.log`: 1144/1144 passed, 0 failed, 0 skipped.
- `cmake --build build-asan -j "$(nproc)"`: passed (warning-free).
- `ctest --test-dir build-asan -j "$(nproc)" --output-on-failure --output-log build-scratch/task20-ctest-build-asan.log`: 1144/1144 passed, 0 failed, 0 skipped.
- `cmake --build build-tidy --clean-first -j "$(nproc)"`: passed (warning-free; clean rebuild to force full clang-tidy execution).
- `ctest --test-dir build-tidy -j "$(nproc)" --output-on-failure --output-log build-scratch/task20-ctest-build-tidy.log`: 1144/1144 passed, 0 failed, 0 skipped.

### Verification details
- Build flags match `AGENTS.md` in all trees: `-Wall -Wextra -Wpedantic -Wconversion -Wshadow` (confirmed in `compile_commands.json` and `CMakeLists.txt`).
- Sanitizer build (`build-asan`) uses `-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer`.
- `ASAN_OPTIONS` and `UBSAN_OPTIONS` are unset in the run environment; no environment override was applied.
- `.clang-tidy` is `Checks: '-*,cert-*,bugprone-*'` and `WarningsAsErrors: '*'`; clean `build-tidy` rebuild emitted no diagnostics.

### Required ASan/UBSan stress cases (build-asan)
From `build-scratch/task20-ctest-build-asan.log`:
- `t4_op_n_2_plus_100000`: passed.
- `t4_op_n_2_power_100000`: passed.
- `t4_grp_n_2_open`: passed.
- `t4_grp_n_2_pairs`: passed.
- `t4_neg_n_2_100000`: passed.
- `t4_neg_10_unspaced_100000` (T4-NEG-10 100,000 `-` line): passed.

Log scan for sanitizer signatures (`AddressSanitizer`, `LeakSanitizer`, `UndefinedBehaviorSanitizer`, `runtime error:`, `signed integer overflow`, `float-cast-overflow`, `division by zero`, `stack-overflow`) found no matches in the full ASan ctest log.

### AC-1 mapping summary (§5.1–§5.4)
Each §5 row has at least one test ID in §9/traceability:
- **§5.1 Lexical:**
  - no digit after `.` → `T4-FLT-LEX-3`
  - leading zero in Float literal → `T4-FLT-LEX-4` (and `T4-FLT-LEX-2` comma form)
  - identifier follows Float literal → `T4-FLT-LEX-5`
  - Float out of range / non-zero underflow to zero → `T4-FLT-LEX-7`, `T4-FLT-LEX-8`
  - negative zero literal → `T4-FLT-LEX-9` (`T4-NEG-7` coverage too)
  - `.` outside Float literal → `T4-FLT-LEX-6`
  - new negative-literal positions still enforce old negative-zero/leading-zero rules → `T4-OP-LEX-3`, `T4-NEG-7`
- **§5.2 Syntax:** covered by `T4-RND-A-*`, `T4-FC-*`, `T4-IDIV-*`, `T4-FLT-TYPE-4`, `T4-OP-PARSE-2/3/5`, `T4-NEG-8/10/11`, `T4-GRP-5`, `T4-FLT-TYPE-3`, `T4-OP-N-*`, `T4-GRP-N-*`, `T4-NEG-N-*`.
- **§5.3 Declaration:** covered by `T4-FLT-TYPE-2`, `T4-RND-N-1`, `T4-FC-3`, `T4-IDIV-4`, `T4-OP-TYPE-1/2/3/4/5`, `T4-NEG-4`, `T4-NEG-5`.
- **§5.4 Runtime:** covered by `T4-RND-A-5/6`, `T4-OP-TYPE-4`, `T4-RND-I-4`, `T4-FC-2`, `T4-IDIV-3`, `T4-RND-F-5`, `T4-OP-FLT-2`, `T4-OP-POW-5`, `T4-OP-DIV-2`, `T4-OP-MOD-2`, `T4-OP-POW-4`, `T4-IDIV-2`, and existing runtime assignment/return mismatch suites.

### Outcome
- TF2 / AC-3: passed.
- Task 20 `Implementation` set to `Done`.
