# Plan 0004 — Security Review

- **Confirmed plan ID:** `0004`
- **Confirmed plan path:** `plans/0004.md`
- **Task breakdown path:** `plans/0004-implementation-tasks.md`
- **Expected security report path:** `plans/0004-security_review.md`
- **Report path used:** `plans/0004-security_review.md`

## Round 1 (2026-12-09)

### 1. Preflight Verification

Before initiating the comprehensive audit, the task progression status in `plans/0004-implementation-tasks.md` was verified. All 20 implementation tasks have successfully passed their implementation and task-level code reviews:

| Task | Title | Stub & Tests | Implementation | Review |
|:---:|---|:---:|:---:|:---:|
| 1 | Lexer: `Float` literals and rounding reserved words | Done | Done | GO |
| 2 | `Float` as a declared type | Done | Done | GO |
| 3 | `Float` literals from AST through evaluation | Done | Done | GO |
| 4 | Object model: `Float` class, `value()`, and type checks | Done | Done | GO |
| 5 | Rounding core | Done | Done | GO |
| 6 | `round()` and `round_banker()` from AST through evaluation | Done | Done | GO |
| 7 | Object model: `Integer::value()` | Done | Done | GO |
| 8 | `round_float()` and `round_float_banker()` from AST through evaluation | Done | Done | GO |
| 9 | Part 1 completion check | Done | Done | GO |
| 10 | Lexer: operator tokens, `MinusMinus`, negative-literal positions | Done | Done | GO |
| 11 | Grouping parentheses and expression tree-height rule | Done | Done | GO |
| 12 | `+`, `-`, `*`, `/`, `%` from AST through evaluation | Done | Done | GO |
| 13 | Arithmetic core | Done | Done | GO |
| 14 | `**` from AST through evaluation | Done | Done | GO |
| 15 | Unary minus from AST through evaluation | Done | Done | GO |
| 16 | Part 2 completion check | Done | Done | GO |
| 17 | `floor()` and `ceil()` | Done | Done | GO |
| 18 | `intdiv()` | Done | Done | GO |
| 19 | Documentation and `AGENTS.md` | Done | Done | GO |
| 20 | Verification | Done | Done | GO |

All task dependencies are satisfied, allowing the full codebase security audit to proceed.

---

### 2. Audit Scope

The security audit evaluated all newly created and modified C++ source and header files implementing Plan 0004:
- `src/frontend/lexer/float_literal.{hpp,cpp}`
- `src/frontend/lexer/lexer.{hpp,cpp}`
- `src/frontend/lexer/token.{hpp,cpp}`
- `src/frontend/parser/parser.{hpp,cpp}`
- `src/frontend/ast/ast.{hpp,cpp}`
- `src/analysis/semantic_analyzer/validator.{hpp,cpp}`
- `src/runtime/numeric/rounding.{hpp,cpp}`
- `src/runtime/numeric/arithmetic.{hpp,cpp}`
- `src/runtime/object_model/float_object.{hpp,cpp}`
- `src/runtime/object_model/integer.{hpp,cpp}`
- `src/runtime/evaluator/evaluate.cpp`
- `src/runtime/evaluator/execution_context.{hpp,cpp}`
- `src/runtime/evaluator/type_check.{hpp,cpp}`
- `src/common/errors.{hpp,cpp}`

---

### 3. Security Analysis by Domain

#### 3.1 Numeric Undefined Behavior & Edge Cases (SEI CERT INT30-C, INT31-C, INT32-C, FLP34-C)
- **Signed Integer Arithmetic Wrapping (`wrappingAdd`, `wrappingSubtract`, `wrappingMultiply`, `wrappingNegate` in `src/runtime/numeric/arithmetic.cpp`):**
  Signed integer overflow is undefined behavior in C++. The implementation converts `std::int64_t` operands to `std::uint64_t` via `std::bit_cast`, carries out standard unsigned arithmetic (guaranteed modulo 2^64 wrapping), and casts back via `std::bit_cast`. This guarantees two's complement wrapping without invoking C++ signed integer overflow UB.
- **Signed Integer Remainder (`integerRemainder`):**
  In C++, `INT64_MIN % -1` causes signed overflow / hardware trap (`SIGFPE`). In `integerRemainder`, divisor `0` is trapped (`DivisionByZero`) and divisor `-1` is explicitly guarded: `if (rhs == -1) return std::int64_t{0};`. This completely prevents the `INT64_MIN % -1` vulnerability.
- **Floor Division (`floorDivide`):**
  Dividing by 0 returns `ArithmeticError::DivisionByZero`. The edge case `lhs == INT64_MIN && rhs == -1` is explicitly trapped and returns `ArithmeticError::IntegerRange`. Furthermore, the adjusted floored quotient `quotient - 1` was analyzed: because `quotient == INT64_MIN` only when `lhs == INT64_MIN` and `rhs == 1`, where `remainder == 0`, the adjustment `quotient - 1` is never executed for `INT64_MIN`. Signed integer underflow in `quotient - 1` is impossible.
- **Integer Exponentiation (`integerPower`):**
  For `rhs >= 0`, exponentiation by squaring uses `std::uint64_t` bit operations, running in at most 63 iterations with no UB. For `rhs < 0`, base 0 returns `DivisionByZero`; bases 1 and -1 are resolved via exponent parity; other bases clamp `rhs` to `-1100` before calling `std::pow`, eliminating infinite loops, overflow traps, or unhandled NaN.
- **Float-to-Integer Conversions (`floorToInteger`, `ceilToInteger`, `roundHalfAwayFromZero`, `roundHalfToEven` in `src/runtime/numeric/rounding.cpp`):**
  Casting a floating-point value outside the representable range of `int64_t` is undefined behavior (CERT FLP34-C). The implementation validates `isRoundedIntegerInRange`:
  `roundedValue >= -9223372036854775808.0 && roundedValue < 9223372036854775808.0`
  prior to performing `static_cast<std::int64_t>`. Because `-2^63` and `2^63` are exact powers of 2 in IEEE-754 binary64, this range check is exact and precludes float-cast overflow UB.
- **Float Literal Parsing & Non-finite Numbers (`parseDecimalFloat`):**
  Parsing via `std::from_chars(..., std::chars_format::fixed)` consumes the full text and validates `std::isfinite`. Non-zero fractions that underflow to zero are rejected. Negative zero literals are rejected at the lexer level. Any zero produced is normalized to `+0.0` in `Float::create`.
- **Float Arithmetic:**
  All float operations (`floatAdd`, `floatSubtract`, `floatMultiply`, `floatDivide`, `floatPower`) inspect the result with `std::isfinite` and map infinities/NaNs to `ArithmeticError::NonFiniteResult`. `floatDivide` explicitly checks `rhs == 0.0` (matching both `+0.0` and `-0.0` under IEEE-754 semantics) and raises `DivisionByZero`.

#### 3.2 Stack Depth, Tree Height, and Recursion Limits
- **Parser Iterative Structuring:**
  Binary operator chains (`parseAdditive`, `parseMultiplicative`), prefix operator chains (`parseUnary`), and exponentiation chains (`parsePower`, `parseNegatedExponent`) are parsed using iterative loops rather than recursive C++ function frames.
- **Parser Nesting and Tree Height Enforcements:**
  Each operator and grouping token invokes `enterNesting` and `checkExpressionHeight`. The nesting limit (256) is enforced before recursing. On syntactic errors, `catch (...)` handlers unwind `leaveNesting()` to maintain exact counter invariants.
- **Non-Recursive AST Destruction:**
  Deeply nested ASTs can cause stack overflow during recursive object destruction. Plan 0004 implements an intrusive, iterative worklist destruction idiom (`detachChildren` and `destroyWorklist`) across all AST nodes (`FloatLiteral`, `NumericCall`, `UnaryExpr`, `BinaryExpr`). Destruction runs in O(1) stack space.
- **Evaluation Depth Guards:**
  Every AST node evaluation instantiates `EvaluationDepthGuard`, limiting evaluation recursion to `kMaxEvalDepth` (10,000) and throwing `EvaluationDepthExceeded` before host stack exhaustion.
- **Stress Testing Verification:**
  Full ASan/UBSan testing includes 100,000-token stress cases (`t4_op_n_2_plus_100000`, `t4_op_n_2_power_100000`, `t4_grp_n_2_open`, `t4_grp_n_2_pairs`, `t4_neg_n_2_100000`, `t4_neg_10_unspaced_100000`). All pass without stack overflow or sanitizer diagnostics.

#### 3.3 Memory Safety, Object Lifetimes, and Reentrancy
- **Memory Ownership:**
  AST nodes are owned via `std::unique_ptr` and runtime objects via `std::shared_ptr`. No raw owning pointers exist.
- **Evaluation Sequencing & Environment Preservation:**
  In `BinaryExpr::evaluate` and `NumericCall::evaluate`, operands are evaluated strictly left-to-right (CERT EXP50 compliant). In `BinaryExpr::evaluate`, `const std::shared_ptr<Environment> ownedEnvironment = environment;` prevents dangling references if child evaluations manipulate scopes.
- **Fixed-Buffer Rounding:**
  `roundToPrecision` uses stack-allocated `BoundedText` with static capacities (`kSourceBufferSize = 1024`, `kRoundedTextCapacity = 1432`). All character additions perform explicit capacity checks, avoiding heap allocations, buffer overflows, and uninitialized reads.

#### 3.4 Concurrency & Global State
- No global variables or shared mutable singletons were introduced (conforming to Philios Language Constraint 1).
- Signal handling and execution remain single-threaded.

---

### 4. Findings Summary

| ID | Severity | File:Line | Description | Owning Task |
|:---:|:---:|---|---|:---:|
| - | None | - | No vulnerabilities or security regressions identified | - |

No Critical, High, Medium, or Low severity findings were identified.

---

### 5. Verification Gates

All verification commands executed as part of Task 20 verification and reviewer validation were inspected via build logs (`build-scratch/`):

1. **Standard Build (`build`):**
   - Command: `cmake --build build -j "$(nproc)"`
   - Flags: `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`
   - Result: Passed warning-free.
   - CTest: 1144/1144 tests passed, 0 failures.

2. **Sanitizer Build (`build-asan`):**
   - Command: `cmake --build build-asan -j "$(nproc)"`
   - Flags: `-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer`
   - Result: Passed warning-free.
   - CTest: 1144/1144 tests passed, 0 failures. Zero ASan, UBSan, or LeakSanitizer reports.

3. **Clang-Tidy Build (`build-tidy`):**
   - Command: `cmake --build build-tidy --clean-first -j "$(nproc)"`
   - Checks: `cert-*`, `bugprone-*`, `WarningsAsErrors: '*'`
   - Result: Clean rebuild with zero diagnostics.
   - CTest: 1144/1144 tests passed, 0 failures.

---

### 6. Security Gate Decision

**Verdict: GO**

The Plan 0004 implementation adheres strictly to memory safety, CERT C++ secure coding guidelines, and the Philios project architecture. All potential undefined behavior edge cases (signed integer overflow, division by zero, float-cast overflow, negative zero handling, and recursion limits) are comprehensively guarded and verified by test suites.
