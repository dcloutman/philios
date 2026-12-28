# Plan 0005 — Architecture Decisions

- **Plan ID:** `0005`
- **Plan:** `plans/0005.md` (revision 7, Status: Approved, 2026-12-23)
- **Review:** `plans/0005_review.md` (overall verdict Go; primary review round 5, architecture
  review round 3, security review round 3). `.github/scripts/philios-extract-verdicts --gate plan
  0005` passed on 2026-12-25. This stage does not re-decide approval.
- **Grill record:** `plans/0005_grill.md` (D1–D12, session 2026-12-13)
- **Developer answers recorded in the plan:** OQ-1 to OQ-21 (plan §4.1)
- **Task breakdown:** `plans/0005-implementation-tasks.md`
- **Stage:** implementation-architect (this record and the task breakdown only; no stubs, tests,
  or source changes)
- **Date:** 2026-12-25 (first run; no earlier record existed)

This record lists only decisions that the approved plan, its grill record, its recorded developer
answers (OQ-1 to OQ-21), `AGENTS.md`, or `.github/instructions/cpp-style-guide.instructions.md`
already make. It adds no decision. A bare `Dn` is a plan 0005 grill decision, and a bare `OQ-n`
is a plan 0005 developer answer. Decisions from earlier plans are written "plan 0003 DA3" or
"plan 0004 §4.8.7". §9 lists the interface details that the plan leaves to later stages. They
are not decisions.

## 1. Sources of truth (plan header, §2.2, §7)
- Plan 0005 is the source of truth for the behavior it defines. Earlier plans don't limit it.
  Everything not listed in plan §3 (CH1–CH10) keeps its current behavior.
- The conversions `Integer` → `String`, `Float` → `String`, and `Integer` → `Float` and the exact
  mixed `Integer`/`Float` comparison are recorded in this plan (§4.10, §4.17, §6.3), which is
  their source of truth (OQ-20).
- `AGENTS.md`, `docs/language_rules.md`, `plans/0005.md`, `plans/0005_grill.md`,
  `plans/0005_review.md`, and every earlier plan and its records are not edited (OQ-10, OQ-20,
  AC-6).
- Still open, and not implemented by any task: the `UnsignedInteger` bit width, shifts, every
  conversion not listed above, `break`, `continue`, `for`, logical operators, truthiness, and
  signal handling (plan §2.2, §7).

## 2. Plan structure (OQ-12, OQ-21; plan §2.3, §8)
- One plan in three parts, implemented in the order A, B, C, followed by the final tasks TF1 and
  TF2.
  - Part A: suites, block scopes, conditions, `if`/`elseif`/`else`, `while`, `bound`.
  - Part B: the ternary expression.
  - Part C: casts, comparison operators, concatenation, and the functional test.
- Each part ends with a checkpoint (CP-A, CP-B, CP-C). At a checkpoint, the Debug and ASan/UBSan
  builds are warning-free and every unit test and CLI case passes. The result is recorded in
  `plans/0005-implementation_notes.md` under a heading for that checkpoint. The next part does
  not start until the checkpoint passes. No test is skipped or disabled to make a checkpoint
  pass (AC-7).
- Implementation tasks may be reordered or merged only within a part, never across parts.

## 3. Task rules (plan §8)
- **Green at every step.** Every implementation task, on its own and in dependency order, keeps
  the build warning-free under `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`, keeps
  `clang-tidy` (`cert-*`, `bugprone-*`) clean, and keeps the whole suite passing in the Debug and
  ASan/UBSan builds.
- **No placeholder routes.** A task that adds an enumerator or a node class gives every
  exhaustive `switch` on it, and every `evaluate` override, its final handling in the same task.
  No task adds a `default:` label, or a `case` or `evaluate` that throws until a later task
  replaces it. So a new AST node class is delivered with its parser, validator, and evaluator
  handling in one task, as the plan permits ("one task that carries a construct from the AST
  through the parser, validator, and evaluator").
- **Test placement.** Each test, or each case of a split test, is added by the task that
  completes the last behavior it depends on (plan §8, §9.0).
- **Existing tests (AC-2).** Each existing test whose result changes is updated in the task in
  which its new result first holds. The known cases are the reserved-word table in
  `tests/unit/frontend/lexer/lexer_test.cpp` and the plan 0004 `.5`, `1 .5`, and `1.5.2` tests
  (T4-FLT-LEX-6, unit and CLI).

## 4. Source layout (existing layout; plan §4.16, §8)
- No `include/` directory. Headers sit beside their sources under `src/`, and `src/` is the
  include root. Unit tests mirror `src/` under `tests/unit/`. Shared test helpers live in
  `tests/unit/support/`. CLI fixtures live in `tests/cli/cases/` and are registered in
  `tests/cli/cli_cases.cmake`. New CLI fixtures are named `t5_*`.
- `CMakeLists.txt` collects `src/*.cpp` and `tests/unit/*.cpp` with `GLOB_RECURSE …
  CONFIGURE_DEPENDS`, so new `.cpp` files need no list edit.
- The new files the plan names:
  - `src/runtime/numeric/conversion.{hpp,cpp}` and
    `tests/unit/runtime/numeric/conversion_test.cpp` (T11; §4.16).
  - `tests/unit/cli/interrupt_test.cpp` (T12A; T5-WHILE-3), registered like the other unit tests,
    with `CMakeLists.txt` changed only if registration or its 10-second CTest `TIMEOUT` needs it.
  - `tests/cli/cases/t5_*.phil`.
  - A new control-flow reference page under `docs/language-users/**`, with `docs/index.md`
    changed only if a page is added (TF1).
- No dependency is added.

## 5. Component contracts (plan §4.16)
### 5.1 AST (`src/frontend/ast/ast.{hpp,cpp}`)
- New node classes, each with a new `NodeKind` enumerator:
  - `IfStmt`: an ordered, non-empty list of condition and block pairs, and an optional `else`
    block. Located at `if`.
  - `WhileStmt`: a condition and a block. Located at `while`.
  - `BoundStmt`: a block. Located at `bound`.
  - `ConditionalExpr`: a condition, a `then` branch, and an `else` branch. Located at `if`.
  - `CastExpr`: the target `TypeName` and the operand. Located at `(`.
- Nodes stay immutable after parsing (plan 0003 §4.14.1).
- **Iterative destruction (security).** Every new child-owning node has both of these, following
  the existing pattern of `BinaryExpr`, `Block`, and `CallExpr` in `ast.cpp`:
  1. An explicit, user-declared destructor (never implicit and never `= default`) that is
     non-throwing, allocates nothing, declares a local `std::unique_ptr<ASTNode>` worklist head,
     moves every owned child onto it with `pushOntoWorklist`, and calls `destroyWorklist`.
  2. A `detachChildren` override that moves exactly the same children onto the given worklist.
  "Every child" is, for `IfStmt`, the condition and the block of every pair and the optional
  `else` block; for `WhileStmt`, the condition and the block; for `BoundStmt`, the block; for
  `ConditionalExpr`, the condition and both branches; for `CastExpr`, the operand. No new node
  owns a child through any other member.
- New `BinaryOperator` enumerators (or the existing binary-operator representation) for `<`,
  `<=`, `>`, `>=`, and `.`.

### 5.2 Lexer (`src/frontend/lexer/token.hpp`, `lexer.cpp`; plan §4.2)
- `then`, `while`, and `bound` are reserved words, each with its own token kind. `if`, `elseif`,
  and `else` keep `KeywordIf`, `KeywordElseif`, and `KeywordElse`.
- `<`, `<=`, `>`, and `>=` are operator tokens, read longest first.
- A `.` that does not directly follow a digit run is the concatenation token. The plan 0004
  `Float` literal rules are checked first and are unchanged.
- The negative-literal positions are extended with: after `<`, `<=`, `>`, `>=`, `.`, `if`,
  `elseif`, `while`, `then`, and `else`. A `)` that closes a cast type is not such a position.
- The `.`, `<`, and `>` rules look at most one byte ahead through the existing bounds-checked
  accessor (§6.1).

### 5.3 Parser (`src/frontend/parser/parser.{hpp,cpp}`; plan §4.3, §4.14)
- The grammar of plan §4.3: `ifStmt`, `whileStmt`, `boundStmt`, and `suite` (a `Newline` and a
  block, like a function body); `expression := conditional | equality`; the new `comparison`
  level 8 (non-associative) and `.` at level 7; casts in the existing iterative prefix loop.
- `elseif` and `else` are recognized only directly after the `Dedent` that closes an `if` or
  `elseif` suite at the same indentation.
- Each suite's block enters one nesting level at its `Indent`, through the existing
  `parseBlock`. Each ternary enters one level at its `if`, each cast one level at its `(`, and
  each comparison and `.` counts like every binary operator. Every level is released on every
  error path. The plan 0004 §4.8.7 "block level plus expression height ≤ 256" rule applies to
  conditions and to the new nodes.
- `elseif` chains are read in a loop, not by recursion.

### 5.4 Validator (`src/analysis/semantic_analyzer/validator.{hpp,cpp}`; plan §4.4–§4.13)
- A stack of per-block name tables. A name resolves to the innermost visible declaration, then
  to the module level.
- Each suite is checked like a function body (OQ-18): the names declared directly in it are
  checked (duplicates, the plan 0003 DA3 rule, and the OQ-6 enclosing-name rule) before any
  statement in it.
- Conditions follow §4.5 (D3, OQ-5). Ternary static types follow §4.9 (D6, OQ-8). Casts,
  comparisons, and `.` follow §4.10, §4.17, and §4.18.
- Nullable constants are tracked as *unassigned*, *possibly assigned*, or *definitely assigned*
  (OQ-7, §4.11).
- No artifact is written into the AST (plan 0003 AD1).

### 5.5 Evaluator (`src/runtime/evaluator/evaluate.cpp`; plan §4.5–§4.10, §4.16–§4.18)
- Each suite runs in a new `Environment` whose enclosing scope is the current environment,
  held by an owning local for the whole suite. The existing outward lookup, `bindingInfo`,
  `assign`, and iterative `Environment` destructor are reused.
- Statements in a suite produce the plan 0001 D5 completion. A `return` completion leaves every
  enclosing suite and loop. It is never a C++ exception.
- A `while` loop is one C++ loop. Each iteration releases its block scope and its
  evaluation-depth steps before the next one.
- Every condition is checked at runtime (`ConditionType`), as defense in depth (D2).
- Every condition, ternary part, cast operand, and comparison and `.` operand is evaluated
  completely into an owning `std::shared_ptr` local before the next step (CERT EXP50; §6.4).
- Ternaries, casts, comparisons, and `.` each take the evaluation-depth guard.

### 5.6 Numeric helpers (`src/runtime/numeric/`; plan §4.16, §6.3)
- Pure functions with no AST or object-model dependency, in the new
  `src/runtime/numeric/conversion.{hpp,cpp}`: `Integer` to decimal text, `Float` to text (OQ-3),
  and `Integer` to `double`. Formatting uses `std::to_chars` only, never `std::to_string`,
  streams, or a locale.
- The exact mixed `Integer`/`Float` comparison is a pure function in the same numeric module (or
  a sibling numeric file, per plan T11A). It follows the five-step contract of §6.3 and returns
  one three-way result. Every operator and both operand orders are derived from that result.
  The only floating-point-to-integer conversion is inside the half-open guard
  `-9223372036854775808.0 <= t && t < 9223372036854775808.0`.
- The concatenation length is checked with `left.size() > max_size() - right.size()` before any
  allocation. An overflow is reported as an allocation failure (`std::bad_alloc`, which the CLI
  reports as `philios: internal error: out of memory`, exit 70), never as
  `std::length_error` (§4.18, §6.2, T5-CAT-4).

### 5.7 Errors (`src/common/errors.{hpp,cpp}`; plan §5.4)
- `RuntimeErrorKind::ConditionType` (message `condition must be Boolean`) and
  `RuntimeErrorKind::CastType` (message `value cannot be cast to <T>`).
- Comparison and concatenation reuse the existing `OperandType`.

## 6. Security and resource decisions (plan §6)
- No recursive C++ function runs once per `elseif` clause, per loop iteration, or per prefix
  operator (AC-3).
- Destroying any AST, as a whole program, as a direct root, or as a partial tree after a syntax
  error, uses bounded native stack (§4.16, §6.1).
- No new global or `static` mutable state (`AGENTS.md` Philios Language Constraint 1). No signal
  handler, interrupt flag, or change of the `SIGINT` disposition is added. Ctrl-C keeps the
  default OS behavior of plans 0001 and 0002 (§2.2, §4.7, §6.2).
- No loop iteration limit and no run-time limit.
- The ASan/UBSan build must check float-to-integer conversions. GCC's `-fsanitize=undefined`
  doesn't include `float-cast-overflow`. The configured compiler on 2026-12-25 is GCC 13.3
  (`/usr/bin/c++`), so plan task T11A adds `-fsanitize=float-cast-overflow` to the existing
  sanitizer options in `CMakeLists.txt`, unless the task finds the configured compiler already
  includes it.

## 7. Language decisions this plan relies on
These are recorded in the plan. This list is an index only; the plan text governs.

| ID | Decision | Plan section |
|---|---|---|
| D1, D2, D3, D10, OQ-5 | `Boolean`-only conditions, checked by the validator and at runtime; every other static type, including *dynamic*, is a declaration error | §4.5 |
| D4, D6, D7, D8, OQ-8, OQ-11 c, e | Ternary: runtime-only branch compatibility; `Object`, `?Object`, shared nullable, or *dynamic* static type; short-circuit; level 12, right-associative; an ungrouped ternary can't be an operand | §4.3, §4.9 |
| D5 | The note "Branching ternaries are strongly discouraged!!!!!!" appears verbatim in the documentation | §4.9, AC-5 |
| D9, OQ-6, OQ-11 a, OQ-18 | Every suite is a block scope; no shadowing of visible names; suites start on a new line and are never empty; per-suite check order | §4.4 |
| D11, D12, OQ-2, OQ-3, OQ-4 | The three valid casts, same-type no-ops, prefix level 5, conversion formats, the six cast types | §4.3, §4.10 |
| OQ-7 | Three-state nullable-constant tracking | §4.11 |
| OQ-9, OQ-19 | Ternaries, casts, comparisons, and `.` in module-level initializers | §4.13 |
| OQ-11 b | `then`, `while`, and `bound` are reserved words | §4.2 |
| OQ-11 d | The new messages M1–M16 | §5.0 |
| OQ-13, OQ-14, OQ-15 | `<`, `<=`, `>`, `>=` on `Integer` and `Float`; exact mixed comparison; level 8, non-associative | §4.17 |
| OQ-16, OQ-17 | `.` on two `String` values, level 7, left-associative; `.` and negative-literal lexing | §4.2, §4.18 |
| OQ-10, OQ-20 | No task edits `AGENTS.md` | §7 |
| OQ-12, OQ-21 | One plan in three parts with checkpoints | §2.3, §8 |

## 8. Trade-offs the plan approves
- **Runtime-only ternary compatibility (D4) versus static rejection.** The validator never
  compares branches. A mismatched branch is caught by the existing check of the context that uses
  the value. Stricter static rules are deferred (grill record "Deferred").
- **Runtime-only cast validity (D11).** The validator never rejects a cast because of its type
  pair. The cast's static type is `T`, which is sound because the cast either yields `T` or
  raises `CastType`.
- **Defense-in-depth condition check (D2).** The runtime `ConditionType` check is unreachable
  for validated programs and is tested on an unvalidated AST (T5-COND-4).
- **No interrupt flag (plans 0001, 0002).** An infinite loop is stopped only by the default
  `SIGINT` behavior. A later plan that adds the flag would poll it before each `while` condition.
  That is a note for the later plan, not a requirement of this one (§6.2).

## 9. Left to later stages (not decisions)
The plan leaves these to the stub creator, generator, and reviser (`AGENTS.md` Decision
Ownership). Record each choice in `plans/0005-implementation_notes.md`.
- The names of the new token kinds, `BinaryOperator` enumerators, accessors, and helper
  functions. §4.16: "Names that this section doesn't fix are left to the implementation stages."
- Whether the comparison helper and the concatenation length check live in
  `conversion.{hpp,cpp}` or in a sibling numeric file (plan T11A).
- How the evaluator unit tests count live `Environment` objects (T5-NEST-11, T5-WHILE-2), within
  the constraint of §6 (no new global or `static` mutable state in `src/`).
- How the ~75,000-clause CLI fixture of T5-NEST-5 is provided within the 2 MiB source limit.
