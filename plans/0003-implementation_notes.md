# Plan 0003 — Implementation Notes

## Task 1 — Lexer stubs and preliminary tests
- **Earlier runs.** None found. Task 1 `Stub and tests` was `Pending`, `token.hpp` had no plan
  0003 kinds, `lexer_test.cpp` had no T3 cases, and this file did not exist.
- **Stubs (`src/frontend/lexer/token.hpp`).**
  - New punctuation kinds, inserted after `Question`: `Bang`, `Assign`, `EqualEqual`,
    `BangEqual`.
  - New reserved-word kinds, appended in a "Reserved by plan 0003" group after `KeywordTypeof`:
    `KeywordLet`, `KeywordConst`, `KeywordTrue`, `KeywordFalse`, `KeywordSymbol`,
    `TypeBoolean`, `TypeSymbol`.
  - Docs updated: the file brief cites plan 0003 §4.2; the enum brief says 35 reserved words; the
    `Identifier` doc states the §4.2.1 rule and the `invalid identifier` error.
  - Adding enumerators triggers no `-Wswitch` warning. The only `switch` on `TokenKind` is
    `toTypeName` in `parser.cpp`, and it has a `default`.
- **`src/frontend/lexer/lexer.cpp`: no change at the stub stage.** The plan names no new
  function (task record: "no new functions are named by the plan"), and no private helper was
  stubbed. For the generator:
  - extend the keyword table (`std::array<Pair, 28>`) to 35 entries;
  - add the identifier-rule check after the maximal word is read (keywords first; then
    `invalid identifier` at the word's first byte);
  - lex `!`, `!=`, `=`, `==` with maximal munch;
  - add `Assign`, `EqualEqual`, `BangEqual`, and `Bang` to `negativeLiteralContext`.
- **Unit tests added (`tests/unit/frontend/lexer/lexer_test.cpp`).** The new cases are appended
  after "Lexer::tokenize may be called only once". Two helpers are added in a second anonymous
  namespace: `lexicalFailure` (location and message) and `statementKinds`.
  - T3-LEX-1: the 7 names lex as identifiers, also in `let`/`const`/`symbol` name positions.
  - T3-LEX-2: `_`, `__`, `_1count`, `__9a` give `invalid identifier` at the first byte: alone, as
    a function name, a parameter name, a `let` name, and an operand. `1count` keeps
    `digit sequence immediately followed by an identifier`.
  - T3-LEX-3: the 7 words lex as their kinds; the near words lex as identifiers; `?Boolean` and
    `?Symbol` lex as `Question` and then the type word.
  - T3-LEX-4: the 10 listed streams with byte columns. `!` at end of file is checked on
    exact-size storage, plus `=` at end of file (same lookahead boundary).
  - T3-LEX-5: negative literals after `=`, `==`, `!=`, `!` (including INT64_MIN); `x = - 1` is
    `Minus`. Lexical errors at the `-` are checked for `x = -0` and `a == -007`, plus the range
    (`a != -9223372036854775809`) and following-identifier (`!-1abc`) rules in the new contexts.
  - T3-LEX-6: `;` continuation after `=` (with `-1` on the next line), after `==`, and between
    `let x:` and the type.
- **Status before implementation.**
  - Debug and `build-asan` builds: no warnings.
  - `clang-tidy-18 -p build` on `lexer.cpp` and `lexer_test.cpp`: no diagnostics.
  - Unit tests: 111 cases. The 105 existing cases pass. The 6 new T3-LEX cases fail as expected
    (61 assertions), with no sanitizer reports.
  - ctest: 382 of 383 pass. The one failure is the aggregate `philios_tests` entry, which fails
    only because of the 6 new cases.
- **Open item for the developer (not blocking).** The `Lexer::tokenize` doc comment in
  `src/frontend/lexer/lexer.hpp` still lists the expression-start context as "`(`, `,`, or
  `return`". The file header still says "the 28 reserved words". `lexer.hpp` is not in task 1's
  file list, so this stage did not edit it. Once implemented, these comments will be stale.
  Either authorize a comment-only edit in task 1 or leave it to task 11 or a later decision.


## Task 1 — Lexer implementation
- Implemented in `src/frontend/lexer/lexer.cpp` only (stubs and T3 tests were already present):
  - keyword table now includes all 35 reserved words, adding `let`, `const`, `true`, `false`,
    `symbol`, `Boolean`, and `Symbol`;
  - identifier validation for non-keyword maximal words now enforces `_*[A-Za-z][A-Za-z0-9_]*` and
    throws `LexicalError` with `invalid identifier` at the word's first byte;
  - punctuation lexing now recognizes `!`, `=`, `==`, and `!=` with maximal munch;
  - negative-literal context now also includes `Assign`, `EqualEqual`, `BangEqual`, and `Bang`.
- Verification after implementation:
  - `cmake --build build` passes with no warnings;
  - `ctest --test-dir build --output-on-failure` passes (383/383);
  - `cmake --build build-asan` and `ctest --test-dir build-asan --output-on-failure` pass (383/383),
    with no sanitizer failures;
  - `clang-tidy-18 -p build src/frontend/lexer/lexer.cpp tests/unit/frontend/lexer/lexer_test.cpp`
    returns exit code 0 with no user-code diagnostics.

## Task 2 — AST stubs and preliminary tests
- **Earlier run (found in the workspace, kept as is).** Task 2 `Stub and tests` was
  `In progress`. An earlier run had already made these changes, and this run audited each one
  against the Task 2 scope and DR-1 (a):
  - `src/frontend/ast/ast.hpp`:
    - `TypeName::Boolean` and `TypeName::Symbol`.
    - The 7 new `NodeKind` values.
    - `UnaryOperator { Not }` and `BinaryOperator { Equal, NotEqual }`.
    - Declarations of `BooleanLiteral`, `UnaryExpr`, `BinaryExpr`, `LetDecl`, `ConstDecl`,
      `SymbolDecl`, and `AssignStmt`, with docblocks.
    - `ModuleItem`, `Program`, and `asFunctionDecl` exactly as in §4.14.2.
    - The file, `DeclaredType`, `FunctionDecl`, constructor, and `name()` comments now describe
      owned names and module items.
    - `noexcept` is removed from the `Identifier` and `Param` constructors.
    - `Identifier`, `Param`, and `FunctionDecl` still hold `std::string_view name_`, each marked
      with a "becomes an owned std::string" stub comment.
  - `src/frontend/ast/ast.cpp`: bodies for every new node, with `noexcept` worklist destructors
    for `LetDecl`, `ConstDecl`, `AssignStmt`, `UnaryExpr`, and `BinaryExpr`, plus
    `asFunctionDecl`.
  - DR-1 (a) compile-only edits:
    - `validator.cpp`: placeholder `case` labels that throw `InternalError`, and `Program`
      iteration through `asFunctionDecl`.
    - `evaluate.cpp`: 7 `evaluate` bodies that throw `InternalError`.
    - `module.cpp`: iteration through `asFunctionDecl`.
    - `type_check.cpp`: `Boolean`/`Symbol` cases that return "not accepted".
  - `parser_test.cpp`: the AC-2 `asFunctionDecl` adaptation. Only `program[i]->…` and
    `*program[i]` accesses changed; the inputs and assertions did not.
  - No Task 2 unit tests existed, and none of the comment-only files had been updated.
- **Added by this run.**
  - Comment-only edits named by plan T2:
    - `parser.hpp`: the `Parser` ownership comment. The AST keeps no view of the buffer; only
      the tokens do.
    - `module.hpp`: the class comment and the `release()` comment. Only tokens view the buffer,
      during `load()`.
    - `ast_builders.hpp`: the `name` and `callee` parameters are copied and need not outlive
      the node.
    - `source_pipeline.hpp`: `parseSource`'s source must outlive the tokens, not the AST.
  - `ast_builders.cpp` is unchanged. The plan names no builders for the new nodes, and the tests
    construct them directly.
  - The ownership comments in `ast.hpp`, `parser.hpp`, and `module.hpp` describe the target
    contract. They become true when the generator converts the three `name_` members.
- **Unit tests added (`tests/unit/frontend/ast/ast_test.cpp`).** The new tests are appended in a
  second anonymous namespace plus 5 test cases. The only changes to existing lines are 3 new
  `#include` lines and a plan 0003 note in the file comment.
  - Static asserts:
    - The 7 new nodes are nothrow destructible.
    - The `Identifier` and `Param` constructors are not nothrow.
  - `T3-ARCH-9 every named node owns its name text`: one section for each of the 7 named node
    types, using a 47-byte heap name.
    - First the source string is overwritten in place, and the test `REQUIRE`s the original
      `name()`. The buffer stays allocated, so a node that still holds a view fails cleanly with
      no sanitizer error.
    - Only if that passes is a second source string destroyed before `name()` is read. This
      keeps ASan from aborting the binary while the stub views remain.
  - `Plan 0003 asFunctionDecl shares FunctionDecl items and rejects other items`:
    - Shared control block: same address, `use_count` is 2, and `owner_before` is equivalent in
      both directions. The declaration survives `item.reset()` and expires with the last owner.
    - `ConstDecl`, `SymbolDecl`, and other kinds give null and take no ownership.
    - A null item, or `nullptr`, throws `InternalError`.
    - A mixed `Program` keeps its items in order.
  - `Plan 0003 declaration, assignment, and operator nodes keep their parts`: `kind()`,
    locations, and accessors for every new node, including `BinaryExpr`'s location coming from
    its left operand. Null operands or values throw `InternalError`.
  - `T3-NEST-5 a body with 10,000 let declarations and 10,000 assignments is destroyed`: the
    statements are in a `main` body owned by a `FunctionDecl`.
  - `T3-NEST-5 operator expressions are destroyed without recursion per node`:
    - The equality chain and the alternating `!`/`!=` nesting are each built at
      `kMaxParseNesting`.
    - Chains of 200,000 operators nest through the left operand and through the right operand.
    - 200,000 mixed levels are used as initializers of a `let`, an assignment, and a module-level
      `const` held through a `ModuleItem` (the `shared_ptr` destruction path).
- **Verification (this run).**
  - `cmake --build build` and `cmake --build build-asan`: no warnings.
  - `clang-tidy-18 -p build` on the following files: no diagnostics (exit 0).
    - `ast.cpp`, `validator.cpp`, `evaluate.cpp`, `module.cpp`, `type_check.cpp`, `parser.cpp`
    - `ast_test.cpp`, `parser_test.cpp`, `ast_builders.cpp`, `source_pipeline.cpp`
  - Unit tests: 116 cases in both Debug and `build-asan`. 115 pass. The one failure is T3-ARCH-9,
    with 3 failed assertions, one each in the `Identifier`, `Param`, and `FunctionDecl` sections.
    The overwritten source shows through the stub `std::string_view` members. This is the
    expected failure until the generator converts the three `name_` members.
  - No ASan or UBSan reports. LeakSanitizer was enabled.
  - ctest: 382 of 383 pass in `build` and in `build-asan`. The one failure is the aggregate
    `philios_tests` entry, caused only by T3-ARCH-9.
  - All existing tests pass unchanged, apart from the AC-2 `parser_test.cpp` adaptation.
- **For the generator.** Change `name_` of `Identifier`, `Param`, and `FunctionDecl` to
  `std::string` and remove the stub comments. The constructors already copy through
  `name_(name)`. No other Task 2 behavior is outstanding.
- **Open item for the developer (not blocking).** The `Module::load` doc comment in `module.hpp`
  still ends with "so every token and AST view refers to the buffer's final owner". After Task 2,
  AST nodes hold no views, so the words "and AST view" become stale. Plan T2 names only the
  `module.hpp` class and `release()` comments, so this stage left that comment alone. Task 9
  edits `Module::load`'s documentation, so it could fix this if authorized.


## Task 2 — AST implementation
- Continued from the existing Task 2 stubs run: only the remaining owned-name change in
  `src/frontend/ast/ast.hpp` was outstanding.
- Updated `Identifier`, `Param`, and `FunctionDecl` member storage from `std::string_view` to
  owned `std::string`, and removed the three "Plan 0003 task 2 stub" comments.
- Kept constructor signatures and `name()` signatures unchanged (`std::string_view` in, copied
  into owned storage; `std::string_view` out as a view of the owned member).
- Verified Task 2 behavior already present in prior artifacts remains intact: `detachChildren`,
  worklist-based `noexcept` destructors using `destroyWorklist`, `Identifier`/`Param` constructor
  `std::bad_alloc` contract, and `asFunctionDecl` null/shared-ownership semantics.
- Verification after this implementation:
  - `cmake --build build` and `cmake --build build-asan` succeeded with no warnings.
  - `ctest --test-dir build --output-on-failure` and
    `ctest --test-dir build-asan --output-on-failure` both passed (383/383), including the
    previously failing T3-ARCH-9 check through `philios_tests`, with no sanitizer reports.
  - `clang-tidy-18 -p build src/frontend/ast/ast.cpp` completed with exit code 0 and no
    user-code diagnostics.


## Task 3 — Parser stubs and preliminary tests
- **Earlier runs.** None found. Task 3 `Stub and tests` was `Pending`. `parser.cpp` had no
  changes from git `HEAD`. `parser.hpp` had only Task 2's ownership-comment change.
  `parser_test.cpp` had only Task 2's AC-2 `asFunctionDecl` adaptation. This file had no Task 3
  section.
- **Structure chosen (architecture decisions §2.3, §6).** One parse function per precedence
  level, each delegating to the next tighter level:
  `parseExpression` (`expression := equality`) → `parseEquality` → `parseUnary` →
  `parsePrimary`. `parseExpression` keeps its name and call sites. Its current body (the plan 0002
  `primary` alternatives) is meant to move into `parsePrimary`.
- **Stubs (`src/frontend/parser/parser.cpp`, private members of `ParserImpl`).** They are
  appended after `parseCallExpression` and before the data members. Each has a docblock with the
  rules to implement, and each body throws `InternalError("Parser::<name> is a plan 0003 task 3
  stub")`. No existing code calls them yet, so all current behavior is unchanged. The generator
  wires them in.
  - `struct VariableDeclarationParts`: keyword location, name, name location, `DeclaredType`, and
    initializer. It is shared by `let`/`const` in both scopes. The caller builds the node with
    `std::make_unique` in a block, or with `std::make_shared<const ConstDecl>` for a module item
    (§4.14.2).
  - `ModuleItem parseModuleItem()`: dispatches `function`/`const`/`symbol`. `let` is an error at
    `let`; any other token is an error at that token. Initializers start at nesting level 0.
  - `VariableDeclarationParts parseVariableDeclarationParts()`
  - `const Token& parseSymbolDeclarationName()`
  - `std::unique_ptr<ASTNode> parseAssignStatement()`
  - `parseEquality()`: iterative, with one `enterNesting` per operator at the operator token.
    The levels are released when the chain ends, including on the error path.
  - `parseUnary()`: `!` enters one level at the `!`. `!!` gives `repeated ! is not allowed` at
    the second `!`.
  - `parsePrimary()`: adds `true` and `false`. `parsePseudoCall`'s `echo` literal rule extends
    to `BooleanLiteral`.
  - The existing helpers `isBaseTypeToken`, `isNullableBaseTypeToken`, and `toTypeName`, plus
    `parseProgram`, `parseStatement`, and `parsePseudoCall`, still need their Task 3 edits:
    `Boolean`/`Symbol` types, module-item dispatch, `let`/`const`/`symbol`/assignment dispatch,
    and the `echo(true|false)` rule. They are documented in the stub comments and left unchanged
    for the generator.
- **`src/frontend/parser/parser.hpp` (docblock only).** In the `Parser` constructor and
  `parseProgram` docblocks:
  - Replaced the `@return`, which no longer holds after the move to module items, with the
    module-item contract.
  - Appended the plan 0003 §6.1 nesting rules to `@param maxNesting`.
  - Appended the §4.3 types to the type-annotation paragraph.
  - Appended the §5.2 conditions to `@throws`.

  No signature changed.
- **Unit tests (`tests/unit/frontend/parser/parser_test.cpp`).** Existing lines are unchanged,
  apart from a plan 0003 note in the file comment and 6 new `#include` lines (`common/errors.hpp`,
  `frontend/lexer/token.hpp`, `support/require_value.hpp`, `<cstdint>`, `<limits>`, `<vector>`).
  Everything else is appended in a second anonymous namespace (helpers) and 21 test cases.
  - The helpers take expected error locations from the lexer's token stream (the n-th token of a
    kind). `syntaxFailure` catches only `SyntaxError`. Any other exception, including a stub's
    `InternalError`, fails the test case cleanly. Every node access goes through `nodeAs`, which
    `REQUIRE`s non-null and the right `kind()`, so a wrong AST can't crash the binary.
  - Test cases:
    - **T3-ARCH-1:** the four item kinds, `asFunctionDecl` results and shared pointers, the
      `ConstDecl` and `SymbolDecl` parts, and `InternalError` on a null item.
    - **T3-PARSE-1 to T3-PARSE-10:** T3-PARSE-5 also checks `a == b == c`, `true`/`false`
      operands, and `BinaryExpr` location and operator location. T3-PARSE-8 also checks that
      `echo(!true)` is accepted (§4.11.5: only literals are syntax errors).
    - **Function-scope parts:** a test of `LetDecl`, `ConstDecl`, `SymbolDecl`, and
      `AssignStmt` parts and locations.
    - **T3-LEX-1 (parser part):** the valid names and the T3-LEX-3 near words in all 7 name
      positions.
    - **T3-LEX-3 (parser part):** the 7 words in 7 name positions.
    - **T3-LEX-5 (parser part):** `x = - 1` at `-`, plus the accepted negative literals after
      `=`, `==`, `!=`, and `!`.
    - **T3-LEX-6 (parser part).**
    - **T3-SYM-5:** in a function and at module level.
    - **T3-NEST-1:** 255 and 256 operators for `==` and for `!=`, with the depth of the left
      spine checked.
    - **T3-NEST-2:** accepted at 256; rejected at the `(` and at the `!` that open 257.
    - **T3-NEST-3:** 100,000 `!` tokens in a `return` and in a `let`; 100,000-operator chains in
      a body (fails at operator 256) and at module level (fails at operator 257).
    - **T3-NEST-4:** three mixes, each at 256 and 257.
    - **T3-NEST-6:** 256 and 257 operators.
  - T3-NEST-3's "no per-operator recursion" check uses the `build-asan` run, which the plan
    allows. No 256 KiB thread-stack test was added, because the test suite has no thread
    facility today.
- **Verification (this run).**
  - `cmake --build build` and `cmake --build build-asan`: no warnings. Both build with
    `PHILIOS_CLANG_TIDY=ON`.
  - `clang-tidy-18 -p build src/frontend/parser/parser.cpp
    tests/unit/frontend/parser/parser_test.cpp`: exit 0, no user-code diagnostics.
  - Unit tests: 137 cases in both Debug and `build-asan`. 118 pass and 19 fail (110
    assertions). Every failing case is a new Task 3 case. All 116 earlier cases pass unchanged.
  - Three new cases already pass, because the current parser's errors fall at the same tokens:
    T3-PARSE-1, T3-PARSE-3, and T3-PARSE-7.
  - No ASan or UBSan reports, and no crash or abort.
  - ctest: 382 of 383 pass in `build` and in `build-asan`. The one failure is the aggregate
    `philios_tests` entry, which fails only because of the new Task 3 cases.
- **Open items for the developer.**
  1. **`a === b` and `a !== b` as whole statements (§5.2, T3-PARSE-2): the location is
     ambiguous.**
     - §5.2 lists them under "a second `=` … | that `=`", which puts the error at the `=` token
       (column 9).
     - The row "An identifier at statement start followed by a token other than `(` or `=` …
       | that token" puts the error at the `==`/`!=` token (column 7).
     - The tests check these sequences only in expression position (`return a === b`,
       `x = a === b`), where both rules give the `=` token.
     - Please decide the statement-position location. Tests can then be added.
  2. **T3-NEST-4 wording, "200 deep plus 56 `!` or `==` levels".** The tests read this as a
     maximum level of 256 that counts the function body as level 1, so 200 call levels plus 55
     operator levels is accepted and one more is rejected. This matches T3-NEST-1 and T3-NEST-2.
  3. **`!` or a call inside a later right operand of an equality chain (`a == a == !b`): the
     level is not tested.** A counter that holds every chain level until the chain ends (§6.1:
     "Each `==` or `!=` in a chain adds one level") gives a different level from the tree depth.
     The tests avoid this case. If the developer wants it pinned down, the counting rule needs a
     decision.


## Task 4 — Object model stubs and preliminary tests
- **Earlier runs.** None found. Task 4 `Stub and tests` was `Pending`. No `boolean.*` or
  `symbol.*` files existed. `object.hpp`, `execution_context.*`, and `object_test.cpp` had no
  changes from git `HEAD`. This file had no Task 4 section.
- **Choices left to this stage (architecture decisions §6).**
  - **No canonical `true`/`false` instances.** As with `Integer` literals, each evaluation that
    produces a Boolean creates a new `Boolean` object (plan §4.3, "Otherwise each literal
    evaluation creates a new object"). Booleans compare by value (D11), so identity is never
    observable. As a result, **`execution_context.{hpp,cpp}` is unchanged** and has no new
    accessors.
  - **`Boolean` derives from `ImmutableObject`**, like `Integer`, because it is an immutable
    value. **`Symbol` derives from `Object` directly**, like the stateless `NullObject`: it is
    pure identity with no contents. Both are `final`.
  - Public interface, following the `Integer`/`NullObject` pattern:
    - `explicit Boolean(bool) noexcept`, `objectType()`, and `bool value() const noexcept`.
    - `Symbol() noexcept = default` and `objectType()`. `Symbol` has no data members.
- **Stubs.**
  - `src/runtime/object_model/object.hpp`: `ObjectType::Boolean` and `ObjectType::Symbol` are
    appended after `Function`. Nothing else changed.
  - New `src/runtime/object_model/boolean.{hpp,cpp}` and `symbol.{hpp,cpp}`, with docblocks.
    Ownership, identity, "no AST pointer or source view", and "no global/static instance" are
    stated.
  - Stub bodies: the constructor stores the value. `Boolean::objectType()` and
    `Symbol::objectType()` return `ObjectType::Null`, and `Boolean::value()` returns `false`.
    Each is marked "Plan 0003 task 4 stub". These are `noexcept`, so they return wrong values
    instead of throwing.
  - **DR-1 (a) compile-only edit:** `src/runtime/evaluator/type_check.cpp` `scriptTypeName` gets
    `case ObjectType::Boolean:` and `case ObjectType::Symbol:` labels that return `{}`, with a
    "task 5 adds the script type names" comment. This was the only `switch` on `ObjectType`
    in `src/` or `tests/`. `matchesDeclaredType` needed no change.
  - `CMakeLists.txt` was not changed (DR-2). The `GLOB_RECURSE ... CONFIGURE_DEPENDS` picked up
    `boolean.cpp` and `symbol.cpp` on the next build. Both are in `build/compile_commands.json`.
- **Unit tests (`tests/unit/runtime/object_model/object_test.cpp`).**
  - Changes to existing lines: a plan 0003 paragraph in the file comment, and 3 new `#include`
    lines (`boolean.hpp`, `symbol.hpp`, `<memory>`). Everything else is appended after the
    existing test case: a second anonymous namespace of `static_assert`s, plus 4 test cases.
  - Static asserts:
    - `Boolean` derives from `ImmutableObject`. `Symbol` derives from `Object` but not from
      `ImmutableObject`. Both are `final`.
    - `Boolean` is nothrow-constructible from `bool`, is `explicit`, and has no default
      constructor. `Symbol` is nothrow default-constructible.
    - Neither class is copyable or movable (`kNeitherCopyableNorMovable`).
    - `sizeof(Symbol) == sizeof(NullObject)`: a Symbol holds no state, so no name, AST pointer, or
      source view (§4.14.2).
  - Test cases:
    - `Plan 0003 Boolean and Symbol meet the object-model class requirements`: records the
      static asserts in the test report. Passes.
    - `Plan 0003 Boolean and Symbol report their object types`: checks `objectType()` directly
      and through `std::shared_ptr<const Object>`. Also checks that the new tags differ from each
      other and from every existing tag.
    - `Plan 0003 Boolean holds the value it was constructed with`: `true` and `false`, read
      twice. Two `Boolean(true)` objects are distinct instances with equal values.
    - `Plan 0003 distinct Symbol objects are distinct instances`: two symbols have different
      addresses, and an owning copy has the same address. An owning `Object` copy keeps a symbol
      alive after the original is reset, and the symbol expires with its last owner (§6.3).
- **Verification (this run).**
  - `cmake --build build` and `cmake --build build-asan`: no warnings.
  - `clang-tidy-18 -p build` on `boolean.cpp`, `symbol.cpp`, `type_check.cpp`, and
    `object_test.cpp`: exit 0, no diagnostics.
  - Unit tests: 142 cases in both Debug and `build-asan`. 120 pass and 22 fail (121 assertions).
    - The 19 failures are the expected Task 3 parser cases (110 assertions), unchanged from the
      Task 3 stub run.
    - The other 3 failures are the new Task 4 cases that need the stub bodies (11 assertions).
    - All earlier non-Task-3 cases pass unchanged, and so does the new class-requirements case.
  - No ASan, UBSan, or LeakSanitizer reports, and no crash or abort.
  - ctest: 382 of 383 pass in `build` and in `build-asan`. The one failure is the aggregate
    `philios_tests` entry. Every CLI case passes.
- **For the generator.**
  - `Boolean::objectType()` should return `ObjectType::Boolean`.
  - `Boolean::value()` should return `value_`.
  - `Symbol::objectType()` should return `ObjectType::Symbol`.
  - Remove the three stub comments. No other Task 4 behavior is outstanding.
- **Open items for the developer (not blocking).**
  1. The `ImmutableObject` doc comment in `object.hpp` still says "Base of the built-in
     immutable types (`Integer`, `String`)". After this task, `Boolean` also derives from it.
     The plan doesn't name that comment, so this stage left it alone. It could be updated in a
     comment-only edit if authorized (task 4's implementation or task 11).
  2. The `boolean.hpp` and `symbol.hpp` docblocks refer to `valuesEqual` in `type_check.hpp`,
     which task 5 adds. The reference is correct once task 5 is done.


## Task 4 — Object model implementation
- **Scope implemented.** Filled the three Task 4 stubbed bodies only:
  - `Boolean::objectType()` now returns `ObjectType::Boolean`.
  - `Boolean::value()` now returns `value_`.
  - `Symbol::objectType()` now returns `ObjectType::Symbol`.
- **Intentional non-changes.** Left the DR-1(a) placeholder in `scriptTypeName` (`type_check.cpp`) unchanged for Task 5, and made no `ExecutionContext`/`CMakeLists.txt` edits.
- **Verification (this run).**
  - `cmake --build build` and `cmake --build build-asan`: pass, no warnings emitted.
  - `clang-tidy-18 -p build src/runtime/object_model/boolean.cpp src/runtime/object_model/symbol.cpp`: clean.
  - `cd build && ctest --output-on-failure`: 382/383 pass; only `philios_tests` fails.
  - `cd build-asan && ctest --output-on-failure`: 382/383 pass; only `philios_tests` fails.
  - In both `philios_tests` runs, failures are exactly the 19 known Task 3 parser/nesting cases (110 assertions); no Task 4 case fails.
  - Targeted Task 4 cases pass in both builds (`./philios_tests` filter covering all four `Plan 0003` object-model cases): 36 assertions in 4 test cases, all pass.
  - No ASan/UBSan/LSan diagnostics were reported.

## Task 4 — Revision (ImmutableObject comment)

- **Developer decision (2026-11-22, explicit):** the stale `ImmutableObject` doc comment in
  `src/runtime/object_model/object.hpp` is fixed under plan 0003 as a comment-only correction
  that adds `Boolean`. This resolves the item noted in `plans/0003-code_review.md` (Task 4) as
  pending developer direction.
- **Exact change (one line, no other edits):**
  - Before: `/// @brief Base of the built-in immutable types (`Integer`, `String`).`
  - After: `/// @brief Base of the built-in immutable types (`Integer`, `String`, `Boolean`).`
- **Task record:** Task 4 `Revision` set to `Done` in `plans/0003-implementation-tasks.md`;
  change-log entry appended. `Review` stays `GO` pending re-review.
- **Verification:**
  - `cmake --build build` and `cmake --build build-asan`: succeed with no warnings.
  - `clang-tidy-18 -p build --quiet src/runtime/object_model/boolean.cpp`: exit 0, no diagnostics.
  - `cd build && ctest --output-on-failure`: 382/383 pass; only `philios_tests` fails (141 test
    cases: 122 pass, 19 fail; 1334 assertions: 1224 pass, 110 fail).
  - `cd build-asan && ctest --output-on-failure`: 382/383 pass; same `philios_tests` counts.
  - Every failure in both runs is in `tests/unit/frontend/parser/parser_test.cpp` (the 19 known
    Task 3 cases, not yet implemented). No ASan/UBSan/LSan diagnostics.


## Task 3 — Parser implementation (2026-11-22)
- Implemented Task 3 parser logic in `src/frontend/parser/parser.cpp`:
  - module-item parsing now accepts `function`, `const`, and `symbol` in source order; `let` and any other module-level starter now fail at the starter token;
  - declaration and statement parsing now supports function-scope `let`, `const`, `symbol`, and `assign` statements, with identifier-statement disambiguation (`(` call, `=` assignment, otherwise syntax error at the following token);
  - expression parsing now implements `expression -> equality -> unary -> primary`, including `BooleanLiteral`, iterative left-associative `==`/`!=` chains, `!` parsing, and the `repeated ! is not allowed` syntax error at the second `!`;
  - parser type-name handling now accepts `Boolean`, `Symbol`, `?Boolean`, and `?Symbol`;
  - `echo(true)` / `echo(false)` are now syntax errors at the argument token by extending the pseudo-call literal rule to `BooleanLiteral`.
- `src/frontend/parser/parser.hpp` and `tests/unit/frontend/parser/parser_test.cpp` required no implementation edits; existing Task 3 tests were used as-is.
- Verification:
  - `cmake --build build` succeeded with no warnings;
  - `ctest --output-on-failure` in `build/`: **383/383 passed**;
  - `cmake --build build-asan` succeeded with no warnings;
  - `ctest --output-on-failure` in `build-asan/`: **382/383 passed**; only `t_parse_5_long_line` failed due the CLI harness 20s timeout (`Process terminated due to timeout`);
  - `clang-tidy -p build-tidy src/frontend/parser/parser.cpp src/frontend/parser/parser.hpp tests/unit/frontend/parser/parser_test.cpp --checks='cert-*,bugprone-*' --warnings-as-errors='*'` exited 0 with no user-code diagnostics.
- Blocking item for Task 3 completion: ASan/UBSan full-suite gate is still failing on `t_parse_5_long_line` timeout (non-Task-5 failure), so Task 3 remains `Implementation: In progress` pending developer direction on whether this environment-specific timeout is acceptable or requires additional parser/runtime performance work under plan 0003.


## Task 3 — Parser follow-up (2026-11-22)
- Scope-limited cleanup in `src/frontend/parser/parser.cpp`: `parseExpression()` now delegates directly to `parseEquality()` (`return parseEquality();`) so the parser follows the documented chain `expression := equality -> unary -> primary` without a duplicated equality loop or a separate `parsePrimary()` fast-path.
- External timing evidence provided by the orchestrator for `t_parse_5_long_line` was preserved as context and not treated as a Task 3 regression:
  - previous Debug ctest: 383/383 passed;
  - previous ASan full ctest: 382/383 passed, only `t_parse_5_long_line` timed out at the 20 s harness limit;
  - committed-HEAD ASan binary on the same 2 MiB input: 14.2 s and 20.7 s;
  - working-tree ASan binary on the same input: 31.9 s and 19.5 s;
  - peak RSS was the same (~399 MB);
  - gprof CPU profiles were near-identical (2.77 s vs 2.89 s), dominated by lexer token-vector growth.
- Verification run for this follow-up:
  - `cmake --build build`: pass, no warnings;
  - `cmake --build build-asan`: pass, no warnings;
  - `ctest --test-dir build --output-on-failure`: 383/383 passed;
  - parser unit coverage in ASan (`./philios_tests "T3-*"`): all passed (1082 assertions, 30 test cases);
  - `ctest --test-dir build-asan -R t_parse_5_long_line --output-on-failure` (2 runs, max allowed): passed in 4.09 s and 4.81 s;
  - `clang-tidy -p build-tidy src/frontend/parser/parser.cpp --checks='cert-*,bugprone-*' --warnings-as-errors='*'`: exit 0, no user-code diagnostics.
- Task file update: in `plans/0003-implementation-tasks.md`, Task 3 `Implementation` set from `In progress` to `Done` after the checks above.

## Task 3 — Parser — Revision for Round 1 findings 2 and 3 (2026-11-22)
- Scope: only Round 1 Findings 2 and 3 of `plans/0003-code_review.md` (Task 3 — Parser).
- Finding 2 (Low, fixed): replaced stale stub-stage wording with present-tense descriptions.
  - `src/frontend/parser/parser.cpp` (section comment before the plan 0003 parse functions): "Stubs: the bodies below throw / InternalError until the implementation stage." became "The functions below implement the / plan 0003 grammar and §5.2 syntax errors." The rest of the comment block is unchanged.
  - `tests/unit/frontend/parser/parser_test.cpp` (`syntaxFailure` doc comment): "(a LexicalError, or the InternalError of a task 3 stub)" became "(a LexicalError or an InternalError)".
- Finding 3 (Low, fixed): wrapped the `symbolKeyword` declaration in `parseSymbolDeclarationName()` after `=`, with an 8-space continuation indent, matching the existing `rightParen` declaration style.
- Finding 1 (Medium, statement-position `a === b` / `a !== b` error location): **not addressed; pending a developer decision.** Plan §5.2 has conflicting rows (the identifier-statement rule puts the error at the first `==`/`!=` token, but the second-`=` row lists `a === b` and `a !== b` with the error at the second `=`). No parser behavior or tests were changed for it.
- Observation (not changed, out of scope): `src/frontend/parser/parser.cpp:160` (`parseDeclaredType("expected parameter type")));`) is 104 columns. This line was already too long at `HEAD`, and no finding covers it.
- Verification:
  - `cmake --build build`: pass, no warnings;
  - `build/philios_tests` filtered to all 31 test cases in `parser_test.cpp`: all passed (963 assertions); `build/philios_tests "T3-*"`: all passed (1082 assertions in 30 test cases);
  - `ctest --test-dir build --output-on-failure`: 383/383 passed;
  - `clang-tidy -p build-tidy src/frontend/parser/parser.cpp tests/unit/frontend/parser/parser_test.cpp --checks='cert-*,bugprone-*' --warnings-as-errors='*'`: exit 0, no user-code diagnostics;
  - `git diff --check` on both files: clean.
- Task file update: Task 3 `Revision` set from `Not required` to `Pending`. It stays `Pending` until Finding 1 is resolved. No other field was changed.

## Developer decision — Task 3 Round 1 finding 1 (recorded 2026-11-24)
- **Decision (developer, 2026-11-22):** statement-position `a === b` and `a !== b` are syntax errors at the second `=` (the `=` after `==`/`!=`). The "second `=`" row of plan §5.2 takes precedence over the "identifier at statement start followed by a token other than `(` or `=`" row for these forms, consistent with T3-PARSE-2.
- **Date correction:** the heading of the previous Task 3 revision entry was dated 2026-11-24 in error; corrected to 2026-11-22 on the developer's instruction.

## Task 3 — Parser — Revision for Round 1 finding 1 (2026-11-24)
- Scope: only Round 1 Finding 1 of `plans/0003-code_review.md` (Task 3 — Parser), applying the developer decision of 2026-11-22 recorded above.
- `src/frontend/parser/parser.cpp` (`parseStatement`, identifier-at-statement-start branch): added a check before the generic `invalid statement` throw. When the identifier is followed by `==` or `!=` and the next token is `=`, it throws `SyntaxError` at that `=` with `invalid expression`. The parser has no dedicated second-`=` message. `invalid expression` is the message the same token sequence already gets at that `=` in expression position (`return a === b`), so the message for these forms is the same in both positions. All other forms are unchanged: `a == b` and `a != b` without a following `=` still fail at the operator with `invalid statement`, and expression-position parsing was not modified.
- `tests/unit/frontend/parser/parser_test.cpp`: removed the two-line comment at the top of the T3-PARSE-2 test case that excluded statement position. Added a new test case right after it, "T3-PARSE-2 statement a === b and a !== b are errors at the second =". In `main`, it checks that `a === b` and `a !== b` fail at {2, 9}, and that `a == b` and `a != b` fail at {2, 7}. No existing assertion was changed.
- Verification:
  - `cmake --build build` and `cmake --build build-asan`: pass, no warnings;
  - `build/philios_tests "T3-PARSE-2*"`: all passed (15 assertions in 2 test cases);
  - `ctest --test-dir build`: 383/383 passed;
  - `ctest --test-dir build-asan`: 383/383 passed, including `t_parse_5_long_line` (no timeout);
  - `clang-tidy -p build-tidy src/frontend/parser/parser.cpp tests/unit/frontend/parser/parser_test.cpp --checks='cert-*,bugprone-*' --warnings-as-errors='*'`: exit 0, no user-code diagnostics;
  - `git diff --check` on both files: clean.
- Task file update: Task 3 `Revision` set from `Pending` to `Done`. Findings 2 and 3 were fixed in the 2026-11-22 revision. No other field was changed.

## Task 5 — Type checks and equality stubs and preliminary tests (2026-11-24)
- **Status:** done. Task 5 `Stub and tests` was set from `In progress` to `Done`. No other field
  was changed.
- **Earlier runs.** Two earlier attempts left `Stub and tests` at `In progress` with no Task 5
  stub work: `type_check.hpp` and `type_check_test.cpp` matched git `HEAD`; `type_check.cpp`
  held only the DR-1 placeholders from Tasks 2 and 4, which this run leaves for the generator.
- **Stubs.**
  - `type_check.hpp`: added `[[nodiscard]] bool valuesEqual(const Object& left,
    const Object& right) noexcept;`. Its docblock covers §4.11.2/§4.11.3 (D11, D21) and §6.2/§6.3.
  - `type_check.cpp`: the stub body returns `false` and is marked "Plan 0003 task 5 stub".
  - **Suppression.** The in-build clang-tidy reported `bugprone-easily-swappable-parameters` on
    the plan-mandated signature. Equality is symmetric, so swapping the operands cannot change
    the result. The definition therefore carries a commented
    `// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)`, the first NOLINT in `src/`.
    The generator should keep it.
- **Preliminary tests** (12 new `TEST_CASE`s appended to `type_check_test.cpp`; the existing 3
  are unchanged; the new includes are `boolean.hpp`, `symbol.hpp`, `<cstdint>`, `<limits>`):
  - T3-TYPE-1/T3-TYPE-2: a 6×6 acceptance table (`Boolean`, `?Boolean`, `Symbol`, `?Symbol`,
    `Object`, `?Object` × Integer, String, Function, NullObject, Boolean, Symbol) and a check that
    the plan 0002 rows reject Boolean and Symbol except `Object`/`?Object`. Also tests
    `scriptTypeName` for `Boolean`/`Symbol`.
  - T3-EQ-1: value cases for distinct objects, including `INT64_MIN == INT64_MIN` and
    `INT64_MAX` vs `-1`. T3-EQ-2: the five plan pairs in both orders, plus all 30 ordered
    mixed-class pairs. T3-EQ-3: `Function` identity and D21/same-bytes strings. T3-SYM-6: `Symbol`
    identity. T3-EQ-4: four chains, each composed through a `Boolean` holding the intermediate
    result. Also a `noexcept` static check.
- **Expected failures against the stubs:** 8 of the 12 new cases (26 assertions). They are:
  - T3-TYPE-1 T3-TYPE-2 acceptance table and T3-TYPE-2 `scriptTypeName`, from the DR-1
    placeholders;
  - both T3-EQ-1 cases, both T3-EQ-3 cases, T3-SYM-6, and the four T3-EQ-4 sections, from the
    `false` stub.

  The 4 new cases that pass now are the two T3-EQ-2 cases, the plan 0002 rows rejection, and
  `noexcept`.
- Verification:
  - `cmake --build build`: pass, no warnings;
  - `ctest --test-dir build`: 382/383 passed; only `philios_tests` fails, and only on the
    expected Task 5 cases;
  - `philios_tests` excluding the new cases: all passed (2006 assertions in 143 test cases);
  - `clang-tidy -p build-tidy` on the three files with `--checks='cert-*,bugprone-*'
    --warnings-as-errors='*'`: exit 0;
  - `git diff --check`: clean, and no line exceeds 100 columns.


## Task 5 — Type checks and equality (2026-11-24, blocked)
- Verified identity and task gating: plan stem `0003` is consistent across `plans/0003.md`,
  `plans/0003-architecture_decisions.md`, and `plans/0003-implementation-tasks.md`;
  Task 5 exists; Task 5 dependencies (Tasks 2 and 4) are complete; Task 5 `Stub and tests` is
  `Done`.
- Blocking issue: Task 5 requires exact `std::int64_t` Integer equality (plan §6.2), but within
  the approved Task 5 file scope (`type_check.hpp/.cpp`, tests only for inconsistency) the
  `Integer` object model exposes no accessor for its stored value. `Integer` currently exposes
  only `exitStatus()`, which is modulo 256 and cannot implement exact equality (for example,
  `INT64_MIN` and `0` both map to `0`).
- Per the preservation/scope rule, implementation was paused before code changes in evaluator
  files, pending developer direction on whether to authorize the minimal interface addition
  (for example `Integer::value() const noexcept`) in `src/runtime/object_model/integer.hpp/.cpp`.

## Developer decision — Task 5 Integer equality (recorded 2026-11-24)
- **Decision (developer, 2026-11-22): option (b).** Add `[[nodiscard]] bool Integer::equals(const Integer&) const noexcept` in `src/runtime/object_model/integer.hpp`/`.cpp`. Integer storage stays private; no value accessor is added. `valuesEqual` uses `Integer::equals` for exact `std::int64_t` comparison (§6.2). Task 5 may edit those two files and add a focused test to `tests/unit/runtime/object_model/object_test.cpp`, including boundary values such as `INT64_MIN` vs `0` (same exit status, unequal).

## Task 5 — Type checks and equality (2026-11-24, implementation)
- Implemented the three Task 5 replacements in `src/runtime/evaluator/type_check.cpp`:
  - `matchesDeclaredType` now accepts `Boolean`/`Symbol` runtime values for `Boolean`/`Symbol`
    declared types; `Object` remains any non-null runtime value and `?T` still admits null.
  - `scriptTypeName` now returns `"Boolean"` and `"Symbol"`.
  - `valuesEqual` now implements D11 by runtime class: different classes are `false`; `Integer`
    calls `Integer::equals`; `String` checks length then bytes (`contentEquals`); `Boolean` compares
    `value()`; `Null` is always equal; `Function`/`Symbol` (and any remaining reference-like class
    tags) compare by object identity (`&left == &right`).
- Implemented the developer-decided Integer hook (option b) without exposing storage:
  `[[nodiscard]] bool Integer::equals(const Integer& other) const noexcept` was added to
  `src/runtime/object_model/integer.hpp/.cpp` and used by `valuesEqual`.
- Added the focused regression in `tests/unit/runtime/object_model/object_test.cpp` for
  `Integer::equals`: equal/unequal simple values, `INT64_MIN == INT64_MIN`,
  `INT64_MAX == INT64_MAX`, `INT64_MIN != 0`, and `INT64_MAX != -1`.
- Kept the existing
  `// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)` suppression on `valuesEqual` with its
  adjacent reason comment (equality is symmetric).
- Verification (Task 5 completion run):
  - `cmake --build build` and `cmake --build build-asan`: pass, warning-free.
  - `ctest --test-dir build --output-on-failure`: 383/383 passed.
  - `ctest --test-dir build-asan --output-on-failure`: 383/383 passed.
  - `clang-tidy -p build-tidy --checks="cert-*,bugprone-*" --warnings-as-errors="*"` on all
    Task 5 changed files: exit 0, no user-code diagnostics.

## Task 5 — Type checks and equality (2026-11-24, revision for code review Round 1)
- Finding 1 (Low, `type_check.hpp:15-30`): added the `Boolean` and `Symbol` rows to the
  `matchesDeclaredType` acceptance table (plan §4.3 order, existing table format), and replaced the
  stale "ObjectType is unchanged" sentence with "Boolean and Symbol have their own ObjectType tags
  (plan 0003 §4.3)." No other documentation lines changed.
- Finding 2 (Low, `type_check.hpp:39`, `type_check.cpp:87`): wrapped only those two lines within
  100 columns. The `.cpp` wrap keeps the operator at the end of the line, matching existing code.
- No behavior change.
- Verification:
  - `cmake --build build` and `cmake --build build-asan`: pass, warning-free.
  - `ctest --test-dir build --output-on-failure`: 383/383 passed.
  - `ctest --test-dir build-asan --output-on-failure`: 383/383 passed (no flake rerun needed).
  - `clang-tidy -p build-tidy --checks="cert-*,bugprone-*" --warnings-as-errors="*"` on
    `type_check.hpp` and `type_check.cpp`: exit 0, no user-code diagnostics.
  - `git diff --check` scoped to `src/` and `tests/`: clean. The unscoped run reports only
    trailing whitespace in `plans/0005.md`. That is outside the plan 0003 scope and was not
    touched.

## Task 6 — Validator: scopes and names stubs and preliminary tests (2026-11-24)
- **Stubs:** none. Task 6 adds no public interface (internal helpers only). `validator.hpp` is
  unchanged, and `validateProgram` keeps its signature and `void` return (AD1).
  `validator.cpp` still holds only the Task 2 DR-1 placeholders; the generator replaces them.
- **Tests** (`tests/unit/analysis/semantic_analyzer/validator_test.cpp`, through
  `source_pipeline`): a new file-local helper, `checkDeclarationError`, asserts the class
  (`ErrorClass::Declaration`), the line and column, and the exact §5.3 message. Valid cases use
  `CHECK_NOTHROW(parseAndValidate(...))`. Any non-`DeclarationError` exception, such as an
  `InternalError` placeholder, propagates and fails only that test case. Most of the work was
  done in an earlier run that was interrupted. This run checked every case against plan §4.5,
  §4.5.1, §4.6–§4.9, §5.3, §9, and DR-4, and found no contradictions. It added only T3-MOD-2.
- **Coverage map:**
  - T3-DECL-2: `let label: T` for all 7 non-nullable types, plus `const c: Integer`, at the
    keyword; each case also runs in an uncalled function.
  - T3-DECL-3: all 6 function-scope pairs and all 6 module-level pairs (both orders), at the
    second name.
  - T3-DECL-4: three cases, including the variable's own initializer.
  - T3-DECL-5: `let`, `const`, and `symbol` named `main`, and `main = 1`.
  - T3-SCOPE-1: the existing fixture source at 3:12, and `f(f: Integer)`.
  - T3-SCOPE-2: 3 module-level kinds × 4 function-scope kinds × (called, uncalled) = 24
    sections.
  - T3-SCOPE-3: `let`, parameter, and `symbol` names, each before a later module declaration.
  - T3-SCOPE-4: the name error at `let x` (4:9), not a type error; `echo(z)` → `used before
    declaration`.
  - T3-SCOPE-5: `main`, then duplicate, then module-level check order.
  - T3-SCOPE-6: D19 within each scope.
  - T3-SCOPE-7 (validation part): two valid programs.
  - T3-MOD-2 (Task 6 validation part, added in this run): a function declared before
    `const k` uses `k`; the program validates.
  - T3-MOD-3: a later name and the declaration's own name.
  - T3-MOD-4: all five constructs, at their first byte.
  - T3-MOD-5: `n = "a"` and `k = 2`, in called and uncalled functions.
  - T3-CONST-1.
  - T3-CONST-2: one write validates; the second write fails at 6:5.
  - T3-CONST-4.
  - T3-CONST-11: the declaration validates; `z = null` fails with `cannot assign to constant` at
    the target. `z` is non-nullable, so the §5.3 `constant value must not be null` row, which is
    for nullable constants, does not apply.
  - T3-ASSIGN-5: undefined name, module function, module symbol, and `main`.
  - T3-SYM-5 (target part): `sym = 1` and `sym = sym`.
  - T3-CONST-5's second case (DR-4) belongs to Task 7 and is not tested here.
- **Build and test results (Debug, `build/`):**
  - `cmake --build build`: pass. `validator_test.cpp` compiles warning-free.
  - `philios_tests -# "[#validator_test]"`: 28 test cases.
    - 7 pass: all 7 existing cases (T-DECL-3, -4, -6, -7; T2-TYPE-5, -8, -9), unchanged (AC-2).
    - 21 fail: all 21 new Task 6 cases, as expected before implementation. There are 97
      failed assertions:
      - 48 throw the Task 2 placeholder `InternalError` "placeholder module item kind".
      - 43 throw the Task 2 placeholder `InternalError` "placeholder statement node kind".
      - 6 report the wrong message. The old D15 message `parameter name must not match a module
        function` appears where `name must not match a module-level declaration` is expected.
        `undefined identifier` appears where `used before declaration` is expected.
    - No failure comes from a malformed test source (no `SyntaxError`).
  - All other unit tests: 149 test cases, 2141 assertions, all pass.
  - `ctest` (Debug): all 382 CLI cases pass. The only failing ctest entry is the `philios_tests`
    unit binary, because of the expected Task 6 failures above.


## Task 6 — Validator: scopes and names implementation (2026-11-24)
- Replaced Task 2 DR-1 placeholder `InternalError` branches in `validator.cpp` for module items and
  statements with full Task 6 behavior.
- Added a module-level first pass that collects function/const/symbol names, reports
  `duplicate declaration` at the second declaration, and enforces `missing main function`.
- Added function-scope prechecks (parameters, then body `let`/`const`/`symbol` in source order)
  with the required rule order: `main` name rule, same-scope duplicate rule, then the
  module-level conflict rule (`name must not match a module-level declaration`).
- Implemented function-scope visibility tracking so names become visible only after their
  declaration statement; earlier reads/assignments and self-initializer reads report
  `used before declaration`.
- Implemented assignment-target validation rules for parameters/variables/constants/symbols and
  module-level names, including write-once tracking for function-scope nullable constants and
  `cannot assign to this name`/`cannot assign to constant` split.
- Implemented module-level initializer validation for allowed constructs and name-resolution rules:
  earlier const/symbol names are allowed, later/own const/symbol names are `used before
  declaration`, and calls/pseudo-calls/function names as values are
  `not allowed in a module-level initializer`.
- Boolean/Unary/Binary expressions are traversed for name-resolution and module-initializer
  restrictions only; Task 7 static type rules are not implemented here.
- Verification for this task run:
  - `cmake --build build`
  - `/home/dcloutman/projects/philios/build/philios_tests`
  - `ctest --test-dir build --output-on-failure`
  - `cmake --build build-asan`
  - `ctest --test-dir build-asan --output-on-failure`
  - `clang-tidy-18 -p build-tidy src/analysis/semantic_analyzer/validator.cpp tests/unit/analysis/semantic_analyzer/validator_test.cpp`

## Task 6 — Revision for Round 1 findings (2026-11-24)
- **Finding 1 (Medium) — accepted.** Plan §4.5 (last bullet) says a `const` or `symbol` named
  `main` is a declaration error at the name with `main may be used only as its declaration
  name`, with no scope qualification, and §5.3 lists the `main` message for `const` and `symbol`
  names. `collectModuleNames()` now raises that error at the name of a module-level `ConstDecl`
  or `SymbolDecl` named `main`, before the duplicate check, so it wins over both
  `missing main function` (1:1) and `duplicate declaration`. New test case
  `T3-DECL-5 a module-level const or symbol named main fails at the name` covers `const main`
  and `symbol main` with no `main` function, before `function main`, and after it; each
  section asserts class, exact name location, and message (24 assertions).
- **Finding 2 (Low) — accepted.** Wrapped the two new over-100-column lines in `validator.cpp`
  (assignment-target condition; `LocalConstantState` initializer). The remaining 101-column line
  at `validator_test.cpp:53` predates Task 6 and is unchanged.
- **Finding 3 (Low) — accepted.** The `declarationFailure` helper comment now describes an
  unexpected `InternalError` from the validator instead of an unimplemented path.
- Verification: `cmake --build build` (warning-free); `ctest --test-dir build` 383/383;
  `cmake --build build-asan` (warning-free); `ctest --test-dir build-asan` 383/383;
  `clang-tidy-18 -p build-tidy --checks='-*,cert-*,bugprone-*' --warnings-as-errors='*'` and the
  project-config run on both changed files: exit 0, no user-code diagnostics;
  `git diff --check` on both files clean.

## Task 7 — Validator: static types stubs and preliminary tests (2026-11-24)
- **Stubs:** none. Task 7 adds no public interface. `validator.hpp` and `validator.cpp` are
  unchanged; the generator adds the static-type helpers and updates the `validateProgram`
  documentation comment (§4.14.1).
- **Earlier runs:** none found. `validator_test.cpp` had no Task 7 cases, and `Stub and tests`
  was `Pending`.
- **Test file changes** (`tests/unit/analysis/semantic_analyzer/validator_test.cpp`), all
  additions; no existing test was changed:
  - a header-comment paragraph and the includes `<cstddef>` and `<type_traits>`;
  - a second file-local block with the five §5.3 static-type messages and a `StaticCase`
    table row;
  - 14 new `TEST_CASE`s appended after T3-SYM-5. They reuse `parseAndValidate`,
    `checkDeclarationError`, and `kTrailingMain`. Each error case asserts the class, the line
    and column, and the §5.3 message.
- **Coverage map:**
  - T3-ARCH-7: `static_assert` that `decltype(&validateProgram)` is `void (*)(const Program&)`.
  - T3-DECL-6: all six initializers → `type mismatch` at the initializer.
  - T3-DECL-7: four accepted subtypes validate.
  - T3-DECL-9: six cases → `nullable value for non-nullable target`, each in a called and an
    uncalled function. `let j: ?Integer = q()` and `let o: ?Object = n` validate. The dynamic
    `let i: Integer = g()` through a `Function` parameter validates.
  - T3-CONST-5:
    - The first case is at `null` (3:9) with `constant value must not be null`.
    - The second case follows DR-4 "target": at `n` (4:5) with `cannot assign to constant`.
      The task text's "class only" wording predates the DR-4 resolution.
  - T3-CONST-6: `n = r()`, `n = e()`, `n = echo("x")`, and `const m: ?String = r()` →
    `constant value must not be null` at the right-hand side. `n = p` with `p: Object` validates.
  - T3-ASSIGN-3: both cases → `type mismatch` at the right-hand side.
  - T3-ASSIGN-7 (static parts): the `p = "b"` program and `p = null` on `?String` validate.
    `p = 1` and `p = null` on `String` → `type mismatch`. `p = o` with `o: Object` validates.
  - T3-SYM-3: `Object` and `?Object` targets → `symbol not allowed here` at the name. The
    `Symbol`-variable widening program validates.
  - T3-SYM-4: `echo(sym)`, `typeof(sym)`, `f(sym)`, `sym()`, `let i: Integer = sym`, and
    `return sym` in a `Symbol` function → `symbol not allowed here`. `!sym` →
    `operand of ! must be Boolean` (see the interpretation below).
  - T3-OP-2: all nine operands → `operand of ! must be Boolean` at the operand (7:23), each in a
    called and an uncalled function. The `?Object` parameter is named `o`, because `p` is the
    `?Boolean` parameter.
  - T3-LEX-5: `let b: Boolean = !-1` → `operand of ! must be Boolean` at `-1`.
  - T3-EQ-2: the five pairs with `==` and `!=` (ten sections) validate.
  - T3-MOD-9: `type mismatch` at 1:20, `symbol not allowed here` at 2:19, and
    `operand of ! must be Boolean` at 1:21.
- **Interpretation (developer may override):**
  - For `!sym`, two §5.3 rows match:
    - the `!` row, which lists "is a bare symbol";
    - the general bare-symbol row.
  - The tests use the more specific `!` row, so the message is `operand of ! must be Boolean`.
    T3-OP-2 also lists `!sym` with the other `!` operand errors.
  - The location (the `sym` name) is the same under either row.
- **Build and test results (Debug, `build/`):**
  - `cmake --build build`: pass. `validator_test.cpp` compiles warning-free.
  - `philios_tests -# "[#validator_test]"`: 43 test cases, 489 assertions.
    - 32 cases pass:
      - all 29 existing cases (plans 0001 and 0002, and Task 6), unchanged;
      - T3-ARCH-7, T3-DECL-7, and T3-EQ-2;
      - the valid sections of the failing cases, and the DR-4 second case of T3-CONST-5,
        which the Task 6 code already enforces.
    - 11 cases fail, as expected before implementation: T3-DECL-6, T3-DECL-9, T3-CONST-5,
      T3-CONST-6, T3-ASSIGN-3, T3-ASSIGN-7, T3-SYM-3, T3-SYM-4, T3-OP-2, T3-LEX-5, and T3-MOD-9.
      - They have 58 failed assertions: DECL-6 6, DECL-9 12, CONST-5 1, CONST-6 4,
        ASSIGN-3 2, ASSIGN-7 2, SYM-3 2, SYM-4 7, OP-2 18, LEX-5 1, MOD-9 3.
      - Every failure is `expected a value`: validation accepted the source because the static
        checks are not implemented yet.
      - No failure is a `SyntaxError`, another declaration message, or an `InternalError`.
  - All other unit tests: 149 test cases, 2141 assertions, all pass.
  - `ctest --test-dir build`: 382/383. The only failing entry is the `philios_tests` binary,
    because of the expected Task 7 failures above.
  - `clang-tidy-18 -p build-tidy --checks='-*,cert-*,bugprone-*' --warnings-as-errors='*'` on
    the test file: exit 0, with no diagnostics in user code.
  - `git diff --check`: clean. No new line exceeds 100 columns. The only 101-column line is the
    existing line, now at line 59.


## Task 7 — Validator: static types implementation (2026-11-24)
- Implemented Task 7 static-type validation in `validator.cpp` with no new public interface:
  module/function identifier resolution now returns static type information (`Declared`, `Dynamic`,
  or bare `Symbol` name), and local/module declared-type tables are tracked for constants,
  parameters, and variables.
- Added §4.10 rule checks for `let`/`const` initializers, assignment right-hand sides, module-level
  const initializers, and `!` operands. Messages and locations match §5.3:
  `type mismatch`, `nullable value for non-nullable target`,
  `constant value must not be null`, and `operand of ! must be Boolean`.
- Implemented bare-symbol placement rules (§4.9, D17, D18): bare symbol names are allowed only as
  equality operands and as the whole RHS when the target type is `Symbol`/`?Symbol`; other
  contexts report `symbol not allowed here`. For `!sym`, the validator reports
  `operand of ! must be Boolean` at `sym` per the recorded Task 7 interpretation.
- Preserved DA7 runtime-only sites: no new static checks were added for call-argument types,
  return-value types, `echo` argument types, `typeof` argument types, or non-function callees,
  beyond bare-symbol placement and `!` operand validation.
- Updated `validator.hpp` `validateProgram` doc comment for AD1: static types are internal only,
  validator returns `void`, produces no artifact, and writes nothing into the AST.
- Verification completed for this implementation:
  - `cmake --build build`
  - `ctest --test-dir build --output-on-failure` (383/383)
  - `cmake --build build-asan`
  - `ctest --test-dir build-asan --output-on-failure` (383/383)
  - `clang-tidy-18 -p build-tidy --checks='-*,cert-*,bugprone-*' --warnings-as-errors='*'`
    `src/analysis/semantic_analyzer/validator.cpp`
    `tests/unit/analysis/semantic_analyzer/validator_test.cpp`
  - `git diff --check`

## Task 7 — Revision for Round 1 finding (2026-11-24)

- **Finding (Low):** `src/analysis/semantic_analyzer/validator.cpp` lines 455 and 477 used
  34-space continuation indentation for the `FunctionContext& context, bool allowBareSymbol`
  parameter line of the `validateExpressionInFunction` forward declaration and definition.
- **Validity:** Confirmed. The style guide requires 4-space indentation, and `git diff HEAD`
  shows both lines were added by Task 7 (not pre-existing).
- **Fix:** Re-indented only those two continuation lines to align with the opening parenthesis
  (40 spaces), matching the parameter-alignment style already used in the same file
  (`collectFunctionScopeNames`, `resolveIdentifierInFunction`, `validateAssignTarget`). Both
  lines are 88 columns. No other content changed.
- **Gates (all passed):**
  - `cmake --build build` — warning-free; `ctest --test-dir build` — 383/383 passed.
  - `cmake --build build-asan`; `ctest --test-dir build-asan` — 383/383 passed.
  - `clang-tidy -p build-tidy --checks='-*,cert-*,bugprone-*' --warnings-as-errors='*'`
    `src/analysis/semantic_analyzer/validator.cpp` — clean.
  - `git diff --check` — clean; no lines over 100 columns in `validator.cpp`.

## Task 8 — Environment stubs and preliminary tests (2026-11-26)
- **Earlier runs:** one earlier run set `Stub and tests` to `In progress` and stopped before any
  edit. `git diff HEAD --stat` was empty at the start of this run (HEAD 857b0f9), so the stage
  started from scratch.
- **DR-1 "a" edit (real values, not stubs):** `src/common/errors.hpp` gains `AssignmentType`,
  `OperandType`, `ConstantReassignment`, and `ConstantNullWrite` (plan §5.4), appended after
  `OutputWrite` with one-line comments. No existing enumerator changed. `errors.cpp` needs no
  change: nothing in `src/` or `tests/` switches over `RuntimeErrorKind`. Task 9 owns their
  `errors_test.cpp` tests and evaluator use. This supersedes the Task 8 acceptance-criteria
  wording "ConstantReassignment is added by task 9".
- **Stubs** (`src/runtime/environment/environment.hpp`/`.cpp`; additions only):
  - `BindingKind` (`Function`, `Parameter`, `Variable`, `Constant`, `Symbol`) and `BindingInfo`
    (`kind`, `std::optional<DeclaredType> declaredType`), as plan §4.14.3, with a doc comment per
    enumerator and field.
  - The four-argument `define`, `[[nodiscard]] bindingInfo(name) const`, and
    `assign(name, value, SourceLocation targetLocation)`, with full docblocks. Each stub body
    throws `InternalError("... not implemented")`.
  - The two-argument `define` keeps its signature and body. One `@post` line was added: it
    records `BindingKind::Function` with no declared type.
  - The class comment gains one new "Binding record" paragraph. No existing comment line changed.
  - Includes: `environment.hpp` now includes `common/errors.hpp` (`SourceLocation`) and
    `frontend/ast/ast.hpp` (`DeclaredType`, `TypeName`). This follows plan 0001 §7.1 / AD: only
    `src/frontend/` must not include `src/runtime/`, and `ast.hpp` only forward-declares
    `Environment`, so there is no cycle. `type_check.hpp` and `call.hpp` already include
    `ast.hpp` from `src/runtime/`.
- **Left to the generator:**
  - The binding-table storage. `bindings_` is still `std::map<std::string, std::shared_ptr<Object>,
    std::less<>>`. The generator replaces it with a record that holds the value, the
    `BindingKind`, and the `std::optional<DeclaredType>` by value, with no AST pointer. It then
    updates `define`, `lookup`, and `releaseBindings` to match, keeping their behavior.
  - `assign` (§4.8 step 4) with the strong guarantee: find the binding as `bindingInfo` would;
    `Function`/`Symbol`/unbound → `InternalError`; a `Constant` whose current value is not
    `ObjectType::Null` → `RuntimeError(ConstantReassignment, targetLocation, ...)` and nothing
    stored; otherwise replace the value. `assign` does not repeat the declared-type check (that
    is §4.8 step 3, in `AssignStmt::evaluate`, Task 9).
  - `call.cpp`: `callFunction` must bind each parameter with
    `define(name, argument, BindingKind::Parameter, parameter->type())` (DA2). `call.cpp` is
    unchanged in this stage.
- **Interpretation (developer may override):** `assign` with a null `value` is documented as an
  `InternalError` (the same precondition as `define`; every value is a non-null
  `std::shared_ptr<Object>`). The plan does not state this case.
- **Test file changes** (`tests/unit/runtime/environment/environment_test.cpp`), all additions;
  no existing test was changed:
  - a header-comment paragraph; new includes; `static_assert`s on the `bindingInfo` and `assign`
    signatures and the `BindingInfo::declaredType` type;
  - file-local helpers `checkBindingInfo` and `runtimeErrorFromAssign`, and a test-only
    `BindingProbe` statement node (records `bindingInfo` for given names in the environment it
    is evaluated in);
  - 9 new `TEST_CASE`s:
    1. two-argument `define` → `Function`, no declared type;
    2. four-argument `define` → each kind with its `DeclaredType` (Parameter non-null and
       `?String` bound to null, Variable `?Integer`, Constant `Integer`, Constant `?Object` bound
       to null, Symbol `DeclaredType{Symbol, false}`);
    3. `bindingInfo` through enclosing scopes (inner sees outer `Function` and `Constant`; outer
       does not see inner; unbound → no value);
    4. four-argument `define` preconditions: null value and duplicates (4-arg after 4-arg,
       2-arg after 4-arg, 4-arg after 2-arg) → `InternalError`, the first binding kept;
    5. `assign` success for Variable (once and twice), Parameter, a Constant holding null, and a
       Variable in an enclosing scope; the binding info is unchanged;
    6. `assign` to Function, Symbol, an unbound name, and an unbound name in a chain →
       `InternalError`, the value unchanged;
    7. `assign` with a null value → `InternalError`, the value unchanged;
    8. T3-CONST-9 (environment part): a `?Integer` constant bound to null; step-1 check
       (`bindingInfo` is `Constant`, `lookup` is `Null`); a direct `assign` stands in for the
       reentrant write; a second `assign` → `RuntimeError` `ConstantReassignment`, class
       `Runtime`, at the target location (3:5), value unchanged. A second section: a non-nullable
       constant → `ConstantReassignment`;
    9. DA2: a hand-built `FunctionDecl` (`a: Integer`, `s: ?String`, `o: Object`, return `null`)
       whose body is a `BindingProbe`, called directly through `callFunction`. Each parameter
       reports `Parameter` with its declared type. A module binding reports `Function` through
       the enclosing scope. An unbound name has no info, and the module environment does not see
       `a`. This covers DA2 at the environment layer without new test files.
- **Build and test results (Debug, `build/`):**
  - `cmake --build build`: warning-free.
  - `philios_tests -# "[#environment_test]"`: 13 test cases. The 4 existing cases pass,
    unchanged. All 9 new cases fail, as expected against stubs (21 failed assertions). Every
    failure is the stub `InternalError` "not implemented" from `define` (binding record) or
    `bindingInfo`. Test 9 fails because the probe's `bindingInfo` call throws through
    `callFunction`; after the stub is implemented it also needs the `call.cpp` change.
  - Sections that pass against the stubs, because the stub's `InternalError` matches the
    expected one: in test 6 the `Function`, unbound, and unbound-in-a-chain sections; in test 4
    the `CHECK_THROWS_AS` of the null-value section (the case still fails at its later
    `bindingInfo` check). The implementation must keep them passing for the real reason.
  - Full suite: 201 test cases, 192 pass, 9 fail (only the 9 above). `ctest --test-dir build`:
    382/383; the only failing entry is the `philios_tests` binary, because of those 9 cases.
  - ASan/UBSan (`build-asan/`): builds; same 9 failures; no sanitizer report.
  - `clang-tidy-18 -p build-tidy --checks='-*,cert-*,bugprone-*' --warnings-as-errors='*'` on
    `environment.cpp`, `errors.cpp`, and `environment_test.cpp`: exit 0, no diagnostics.
  - `git diff HEAD --check`: clean. No new line exceeds 100 columns. The diff has only
    insertions (4 source and test files, 452 lines).


## Task 8 — Environment implementation (2026-11-26)
- Continued from existing Task 8 stub artifacts (`src/common/errors.hpp`,
  `environment.hpp/.cpp`, `environment_test.cpp`) and validated the stub-stage assumptions before
  coding.
- `src/runtime/environment/environment.hpp` / `.cpp`:
  - the table now stores a per-name `BindingRecord` with value, `BindingKind`, and
    `std::optional<DeclaredType>` by value;
  - two-argument `define` now records `BindingKind::Function` with no declared type;
  - implemented four-argument `define(name, value, kind, declaredType)` with the same null-value
    and duplicate-name preconditions as two-argument `define`;
  - implemented iterative `bindingInfo(name) const` lookup across enclosing scopes;
  - implemented `assign(name, value, targetLocation)` for §4.8 step 4: unbound/function/symbol
    target -> `InternalError`; constant with non-null current value ->
    `RuntimeError(ConstantReassignment, targetLocation, "cannot assign to constant")` with no
    store; otherwise stores replacement value; null input value -> `InternalError`.
- `src/runtime/evaluator/call.cpp`: `callFunction` now binds parameters with the four-argument
  `define(..., BindingKind::Parameter, parameter->type())` as required by DA2.
- No Task 8 test content changes were needed; all 9 preliminary Task 8 tests now pass for the real
  implementation behavior.
- Gate results:
  - `cmake --build build`: passed, warning-free.
  - `ctest --test-dir build --output-on-failure`: 383/383 passed.
  - `cmake --build build-asan`: passed, warning-free.
  - `ctest --test-dir build-asan --output-on-failure`: 383/383 passed, no sanitizer report.
  - `clang-tidy-18 -p build-tidy --checks=-*,cert-*,bugprone-* --warnings-as-errors=*`
    `src/runtime/environment/environment.cpp` `src/runtime/evaluator/call.cpp`
    `tests/unit/runtime/environment/environment_test.cpp`: clean.
  - `cmake --build build-tidy`: passed.
  - `git --no-pager diff HEAD --check`: clean.

## Task 8 — Revision for Round 1 finding (2026-11-26)
- Finding 1 (Low, `tests/unit/runtime/environment/environment_test.cpp:20-23`, include
  grouping): valid. It concerns only lines added by Task 8 and is within Task 8 scope. Moved the
  two newly added includes `support/ast_builders.hpp` and `support/capturing_output.hpp` below
  the existing blank line, immediately before the pre-existing
  `#include "support/require_value.hpp"`, in alphabetical order. The pre-existing
  `require_value.hpp` line and the existing blank lines are unchanged (confirmed by
  `git diff HEAD`, which shows them as context lines). No other code or test changes were made.
  All developer decisions (DR-1 "a", DR-2, DR-3, DR-4 "target", the ImmutableObject comment
  revision, Task 3 "second `=`", and Task 5 option (b) `Integer::equals`) are unaffected.
- Gates:
  - `cmake --build build`: passed, warning-free; `ctest --test-dir build --output-on-failure`:
    383/383 passed.
  - `cmake --build build-asan`: passed; `ctest --test-dir build-asan --output-on-failure`:
    383/383 passed.
  - `clang-tidy-18 -p build-tidy --checks='-*,cert-*,bugprone-*' --warnings-as-errors='*'`
    `tests/unit/runtime/environment/environment_test.cpp`: clean (exit 0).
  - `git --no-pager diff HEAD --check`: clean.

## Task 9 — Errors and evaluator stubs and preliminary tests (2026-11-26)
- **Earlier runs:** none. Task 9 `Stub and tests` was `Pending`. None of the Task 9 files differed
  from HEAD 857b0f9 except `src/common/errors.hpp`, which holds Task 8's DR-1 "a" addition of the
  four `RuntimeErrorKind` values. Task 8's other changes (environment, `call.cpp`, tests) are
  uncommitted in the same working tree. They were left untouched.
- **Stubs:**
  - **`errors.hpp`/`errors.cpp`:** no change. The four kinds already exist (Task 8, DR-1 "a"),
    and nothing switches over `RuntimeErrorKind`.
  - **`evaluate.cpp`:** no change. The 7 Task 2 placeholder `evaluate` bodies (DR-1 "a") are the
    stubs. Their docblocks in `ast.hpp` (Task 2) already state the §4.14.1 checks and §4.14.3
    steps.
  - **`module.cpp`:** no change. The placeholder `InternalError` for non-function items is the
    stub for the initializer step.
  - **`module.hpp`, docs only (plan T9):** two edits, both additions:
    - The class comment gains a sentence: module-level constants and symbols are bound, and
      their initializers have run, before a Module is returned.
    - `load()` gains the §4.14.2 initializer step and a second `@throws` for `RuntimeError`,
      the new `InternalError` cases, and the teardown on failure.
- **Tests:** appended only. The only changes to existing lines are new `#include`s and one
  plan 0003 paragraph in each file comment. Each runtime-error test asserts the kind, the class
  (`Runtime`), and the location. No runtime message text is asserted, because plan §5.4 gives
  none.
  - **`errors_test.cpp`** (2 cases): the 4 kinds are distinct from each other and from the 9
    existing kinds; each is a located runtime error with the `main.phil:L:C: runtime error: `
    prefix; a copy keeps the kind.
  - **`evaluate_test.cpp`** (46 cases):
    - **Hand-built ASTs, not validated (T3-ARCH-6):**
      - `let i: Integer = "a"` → `AssignmentType` at `"a"`, and `i` is not bound.
      - `!1` → `OperandType` at `1`.
      - `const c: ?String = g()`, where `g` is a `Function` parameter binding that returns
        `null` → `ConstantNullWrite` at `g`.
      - `x = "a"` to an `Integer` `let` → `AssignmentType`; `x` keeps the old object.
    - **Other §4.14.1 and §4.14.3 rows:**
      - `ConstDecl`: a type mismatch; a nullable constant with no initializer or with a `null`
        literal (bound to `context.nullObject()`, `Constant`, its type); an accepted value.
      - `LetDecl`: bound as `Variable`, with or without an initializer.
      - `SymbolDecl` (DA4): a new `Symbol` per evaluation, bound as `Symbol` with
        `DeclaredType{Symbol, false}`.
      - `BooleanLiteral`, `!`, `==`, and `!=` values.
      - D5 order, using the existing `RecordingNode`: left then right; a failing left operand
        stops the right one; a chain runs `a`, `b`, `c`.
      - The evaluation-depth guard on all 7 nodes: no child runs and no name is bound.
      - `AssignStmt` steps: replaces a `Variable` and a `Parameter`. Step 1 raises
        `ConstantReassignment` at the target before the right-hand side runs. Step 3 raises
        `ConstantNullWrite` or `AssignmentType`. A `Function` target, a `Symbol` target, or an
        unbound target is an `InternalError`.
    - **T3-CONST-9, first part:** hand-built `const n: ?String`, `n = "a"`, `n = echo("R")` →
      `ConstantReassignment` at the second `n`. Nothing is written, and `n` stays `"a"`.
    - **T3-ASSIGN-4:** hand-built, and through a validated program (`AssignmentType` at 3:9).
      The old value is kept.
    - **Boolean results, through validated programs:**
      - T3-EQ-1 to T3-EQ-4: every listed pair and chain.
      - T3-SYM-1, -2, -6, -7, -8.
      - T3-OP-1.
      - T3-MOD-1 and T3-MOD-7. T3-MOD-7 also checks that `getM()` returns the same instance
        twice.
      - T3-DECL-7 and T3-DECL-9 (the run part).
      - T3-TYPE-1.
    - **Runtime errors, through validated programs:**
      - T3-DECL-8: 2:22, and 11:22 through a `Function` parameter.
      - T3-DECL-9, the dynamic `null`: 10:22.
      - T3-CONST-7: 3:9. The T3-CONST-6 run part returns `"s"`.
      - T3-CONST-8: `ConstantNullWrite` at 5:9.
      - T3-OP-3: 2:13, and 10:13 through `h()`.
      - T3-ASSIGN-6: `R` is written, then `AssignmentType` at 6:9.
      - T3-ASSIGN-7: `f` returns `"b"`, the caller's `s` stays `"a"`, `p = null` runs, and
        `AssignmentType` at 16:9.
      - T3-EQ-5 (unit part): `LR`; and `ArgumentType` at 2:17 with no output.
      - T3-TYPE-1: a `Boolean` argument to an `Integer` parameter → `ArgumentType` at 27:14.
      - T3-TYPE-3: `echo(b)` → `ArgumentType` at 2:10. `main` returning a `Boolean` through
        `Object`, run with `runMain`, → `ReturnType` at 3:5.
    - **Run and output checks:**
      - Output: T3-DECL-1 `null`; T3-CONST-2 `null`,`a`; T3-CONST-3 `a`; T3-ASSIGN-1 `c`;
        T3-ASSIGN-2 `b`.
      - T3-CONST-10: two calls of `once` each return `"v"`.
      - T3-CONST-11: returns `null`.
      - `typeof` results: T3-SYM-3, T3-EQ-6 and T3-OP-1, T3-TYPE-2, T3-MOD-2 and T3-MOD-8.
      - T3-SCOPE-7: returns 1, 2, and 10.
      - T3-NEST-5: 10,000 `let`s and 10,000 assignments validate, and `t()` returns 10000.
  - **`module_test.cpp`** (5 cases):
    - T3-ARCH-2: `parseSource`; `owner_before` in both directions; after `module.reset()` the
      declaration is not expired and `name()` is `f`; it expires when the `Function` is dropped.
    - T3-ARCH-3: weak observers of the environment, `ping`, its `FunctionDecl`, symbol `s`
      (equal to `t`), and constant `a` all expire after `reset()`. They also expire after
      `release()`, and a second `release()` is safe.
    - T3-ARCH-4 and T3-MOD-6: `!o` → `OperandType` at 2:21; `const i: Integer = o` →
      `AssignmentType` at 2:20; no output.
    - T3-ARCH-5 and T3-MOD-8: `limit`, `flag`, `unset`, `tag`, and `main`, read through
      `Identifier::evaluate` and `bindingInfo`; no output.
    - T3-ARCH-8: steps 1 to 6 with the plan's exact source, after `reset()` and after
      `release()`.
- **Interpretations (the developer may override):**
  1. **"Via `source_pipeline`."** The support files offer only `lexSource` and `parseSource`;
     neither runs a program. Programs are therefore run through `Module::load` (lex, parse,
     validate, initialize), as the existing evaluator tests do. `parseSource` is used for
     T3-ARCH-2's `Program` check. No support file was changed.
  2. **T3-ARCH-8 call site.** It is built the way `runMain` builds one (an `Identifier` at the
     declaration's location) plus one `IntegerLiteral` argument node. `callFunction` throws
     `InternalError` if the call site's argument count does not match the arguments.
  3. **Unbound names after a failure.**
     - A failed `LetDecl` check leaves the name unbound (§4.6: "check its value, then bind").
     - A depth-guard failure binds nothing.
     - The depth error is reported at the node's `location()`, as for existing nodes.
  4. **T3-DECL-7.** The plan's `let o: ?Object = true` is renamed `n`, because a second `o` in
     the same scope is a D19 duplicate.
- **Left to Task 10 (CLI only):** exit statuses 70 and 65, and stdout at the process level
  (T3-MOD-6 empty stdout, T3-EQ-5, T3-ASSIGN-6). Every runtime part listed for Task 9 has a unit
  test above.
- **Expected failures against the stubs (Debug and `build-asan`):**
  - All 46 new `evaluate_test` cases and 4 of the 5 new `module_test` cases (T3-ARCH-3, -4, -5,
    -8) fail: 126 failed assertions.
  - Every failure is a Task 2 placeholder `InternalError`. Counts by message (the 46 + 4 cases):
    - `LetDecl` 21, `BinaryExpr` 26, `ConstDecl` 15, `AssignStmt` 11, `UnaryExpr` 7,
      `BooleanLiteral` 5, `SymbolDecl` 2;
    - `Module::load ... placeholder module item kind` 22.
  - No failure is a `SyntaxError` or a `DeclarationError`, so every test source validates.
  - These pass now: T3-ARCH-2 (functions only) and both `errors_test` cases (Task 8 added the
    kinds).
- **Verification:**
  - `cmake --build build` and `cmake --build build-asan`: warning-free.
  - `philios_tests`: 254 cases, 204 pass, 50 fail (only the 50 above). All existing cases pass
    unchanged: the other 183 cases, and the 20 existing `evaluate_test`/`module_test` cases.
  - `ctest --test-dir build`: 382/383. The only failure is the `philios_tests` entry.
  - `build-asan`: the 3 test files have the same 50 failures and no sanitizer report.
  - `clang-tidy-18 -p build-tidy --checks='-*,cert-*,bugprone-*' --warnings-as-errors='*'` on
    the three test files: exit 0. One `bugprone-easily-swappable-parameters` finding in a
    helper was fixed by restructuring it (`LoadedProgram`), with no NOLINT.
  - `git --no-pager diff HEAD --check`: clean. No new line is over 100 columns.
- **Open items for the developer (not blocking):**
  1. The `load()` docblock in `module.hpp` still says "every token and AST view" (Task 2 note).
     Plan T9 asks only to document `RuntimeError` and update the class comment, so the line was
     left as is. The new text was added after it.
  2. The `Module::environment()` comment says the environment "binds every declared function by
     name". It now also binds module-level constants and symbols. Plan T9 does not name this
     comment, so it was not changed.


## Task 9 — Errors and evaluator implementation (2026-11-26)
- Confirmed stub-stage baseline before editing: `evaluate.cpp` still had the seven Task 2
  placeholder `InternalError` bodies, and `module.cpp` still rejected non-function module items
  with the placeholder `InternalError`.
- `src/common/errors.hpp` / `.cpp`: no implementation edits were needed. The four RuntimeErrorKind
  values required by plan §5.4 were already present from Task 8 DR-1 "a", and no switch in
  `errors.cpp` required new cases.
- `src/runtime/evaluator/evaluate.cpp` now implements the Task 9 node evaluators with the existing
  evaluation-depth guard pattern and explicit sequencing into named locals:
  - `BooleanLiteral`: returns a `Boolean` object.
  - `UnaryExpr`: evaluates operand first, enforces `ObjectType::Boolean`, then negates.
  - `BinaryExpr`: evaluates left then right (D5), uses `valuesEqual`, and returns a `Boolean`.
  - `LetDecl`: evaluates initializer when present, unconditionally checks
    `matchesDeclaredType(value, type())`, then binds as `BindingKind::Variable`.
  - `ConstDecl`: nullable-without-initializer and nullable-with-`NullLiteral` bind
    `context.nullObject()` without evaluating; all other initializers evaluate then run
    `ConstantNullWrite` and `AssignmentType` checks in order before binding as
    `BindingKind::Constant`.
  - `SymbolDecl`: binds a new `Symbol` on each execution (`BindingKind::Symbol`,
    `DeclaredType{TypeName::Symbol, false}`), satisfying DA4.
  - `AssignStmt`: follows §4.14.3 steps 1–4. Step 1 checks target binding kind and constant state
    before RHS evaluation (raising `ConstantReassignment` at the target). Step 3 applies
    `ConstantNullWrite` and `AssignmentType` at the RHS location. Step 4 calls
    `Environment::assign`, which keeps the store-time constant re-check from Task 8.
- `src/runtime/evaluator/module.cpp` now implements §4.14.2 load sequencing in two passes over
  module items:
  1) register all `FunctionDecl` items first;
  2) evaluate `ConstDecl` and `SymbolDecl` items once in source order.
  Null or invalid-kind items throw `InternalError`. Initializer completions must be `Normal` with
  non-null values; otherwise `InternalError`.
- `module.hpp`, tests, and CLI code were left unchanged in this implementation stage; Task 9 stub
  documentation additions in `module.hpp` remain intact.
- Verification gates:
  - `cmake --build build`: passed, warning-free.
  - `ctest --test-dir build --output-on-failure`: 383/383 passed.
  - `cmake --build build-asan`: passed, warning-free.
  - `ctest --test-dir build-asan --output-on-failure`: 383/383 passed, no sanitizer report.
  - `cmake --build build-tidy`: passed.
  - `clang-tidy-18 -p build-tidy --checks='-*,cert-*,bugprone-*' --warnings-as-errors='*'`
    on `src/runtime/evaluator/evaluate.cpp`, `src/runtime/evaluator/module.cpp`,
    `tests/unit/runtime/evaluator/evaluate_test.cpp`,
    `tests/unit/runtime/evaluator/module_test.cpp`, and `tests/unit/common/errors_test.cpp`:
    clean (no user-code diagnostics).
  - `git --no-pager diff HEAD --check`: clean.
  - Added-line width check for Task 9 edits: no new line exceeds 100 columns.

## Task 9 — Revision for Round 1 finding (2026-11-26)

- **Confirmed plan ID:** `0003`; **plan path:** `plans/0003.md`; **task:** `9`.
- **Finding addressed:** Round 1, High: the new evaluators reused the
  `const std::shared_ptr<Environment>&` parameter after child evaluation (plan §6.3). The
  finding is valid and within Task 9's scope. No plan change or developer decision was needed.
- **Fix (`src/runtime/evaluator/evaluate.cpp`, new Task 9 evaluators only):** after the null
  check, `BinaryExpr`, `LetDecl`, `ConstDecl`, and `AssignStmt` take
  `const std::shared_ptr<Environment> ownedEnvironment = environment;`. Each uses it for every
  later child evaluation and environment operation. `AssignStmt` holds it from step 1
  (`bindingInfo`/`lookup`) through step 4 (`assign`), as plan §6.3 requires. This follows the
  existing owning-local pattern in `call.cpp` (`closureEnvironment`, `callEnvironment`) and
  `interpreter.cpp`. A one-line comment cites §6.3 at each site. Two existing statements were
  re-wrapped only because their renamed argument pushed them past the 100-column limit.
- **Not changed, with reasons:** `UnaryExpr` uses `environment` only to evaluate its single
  operand and never afterward. `SymbolDecl` and `BooleanLiteral` evaluate no child, and
  `std::make_shared<Symbol>()` runs no script or callback. None of these three can observe a
  reset handle, so the finding's "affected" condition doesn't apply to them. The pre-Task-9
  evaluators (`CallExpr`, `Block`, and others) were not touched, as the selected scope directs.
- **Tests added (appended to `tests/unit/runtime/evaluator/evaluate_test.cpp`):** a test-only
  `HandleResettingNode` resets the caller-owned `std::shared_ptr<Environment>` that the parent
  evaluator received by reference, then returns a fixed value.
  - "Plan 0003 §6.3 BinaryExpr keeps its environment when the left operand resets it": the left
    operand resets the only owner; the right operand `x` still resolves. The result is `true` and
    the environment is freed afterward.
  - "Plan 0003 §6.3 LetDecl and ConstDecl bind after the initializer resets the handle": each
    declaration is tested with a second owner (binding and kind observed) and with the handle as
    the only owner (safe completion; environment freed afterward).
  - "Plan 0003 §6.3 AssignStmt stores after the right-hand side resets the handle": a `Variable`
    target and an unassigned nullable `Constant` target, each with a second owner (stored value
    observed), plus a `Variable` target with the handle as the only owner.
  - Before the fix, all three test cases failed (SIGSEGV or `InternalError`). After the fix, they
    pass: 29 assertions in 3 test cases, under both Debug and ASan/UBSan.
- **Verification gates:**
  - `cmake --build build`: passed, warning-free.
  - `ctest --test-dir build --output-on-failure`: 383/383 passed. The single `philios_tests`
    ctest entry runs every Catch2 case, including the new ones.
  - `cmake --build build-asan`: passed, warning-free.
  - `ctest --test-dir build-asan --output-on-failure`: 383/383 passed, no sanitizer report.
  - `cmake --build build-tidy`: passed.
  - `clang-tidy-18 -p build-tidy --checks='-*,cert-*,bugprone-*' --warnings-as-errors='*'` on
    `src/runtime/evaluator/evaluate.cpp` and `tests/unit/runtime/evaluator/evaluate_test.cpp`:
    clean. `module.cpp` wasn't touched.
  - `git --no-pager diff HEAD --check`: clean.
  - Added-line width check (`src`, `tests`): no added line exceeds 100 columns.
- **Deferred items:** none.

## Task 9 — Round 2 review recording (2026-11-26)

- The implementation-reviewer's Round 2 review returned GO with no findings. Its tool environment had no file-edit tool, so the implementation-loop orchestrator had the reviser record the reviewer's entry verbatim in `plans/0003-code_review.md` and set Task 9 `Review: GO`. No code changed.

## Task 10 — CLI cases fixtures and registrations (2026-11-26)

- **Confirmed plan ID:** `0003`; **plan path:** `plans/0003.md`; **task:** `10`. Tasks 1–9 are
  complete (Stub and tests `Done`, Implementation `Done`, Review `GO`). No earlier Task 10 run
  was found: no `t3_*` fixture or registration existed.
- **Files:**
  - 277 new fixtures `tests/cli/cases/t3_*.phil` (LF line ends, final line break, no tabs or
    trailing spaces).
  - `tests/cli/cli_cases.cmake`: 279 new registrations, appended after the last existing entry
    (`t_sec_4_evaluation_depth`) under a new plan 0003 banner. `git diff` shows only added lines
    (669 insertions, 0 deletions). No existing registration or fixture changed.
  - Two registrations reuse existing fixtures unchanged, adding the plan's message text:
    `t3_scope_1_parameter_named_like_function` (`decl_2_parameter_named_like_function.phil`,
    3:12) and `t3_scope_5_parameter_named_main` (`decl_2_parameter_named_main.phil`, 1:12).
    `t_decl_2_parameter_named_like_function` and `t_decl_2_parameter_named_main` still pass
    unchanged (AC-2, §3 C12).
  - No C++ stubs; no file under `src/` changed.
- **Format.** Same helpers and conventions as the existing cases: `philios_cli_test` (stdout must
  be empty) and `philios_cli_stdout_test ... STDOUT_HEX` (exact stdout). Each declaration-error
  case runs before execution, so the empty-stdout check also covers "the program writes nothing";
  the scope, module, and some other fixtures put `echo("M")` in `main` to make that check
  meaningful. Lexical, syntax, and declaration errors expect 65; runtime errors expect 70.
  `MESSAGE` is asserted only where the plan gives the text in code.
- **Results (all pass; no implementation discrepancy found):**
  - `cmake --build build` (reconfigured; warning-free), `ctest --test-dir build -R '^t3_'`:
    279/279 passed.
  - `ctest --test-dir build --output-on-failure`: 662/662 passed (383 before + 279 new).
  - `cmake --build build-asan` (warning-free), `ctest --test-dir build-asan --output-on-failure`:
    662/662 passed, no sanitizer report.
  - `git --no-pager diff HEAD --check`: clean.
  - Driver self-check: running `run_case.cmake` by hand on
    `t3_const_5_null_after_assignment.phil` with a wrong column (4:9) fails, and with the
    registered 4:5 passes, so the location checks are live. The scratch `WORK_DIR` was removed.
- **Interpretations (recorded; the developer may override):**
  1. **Nesting inputs are committed fixtures.** `run_case.cmake` has no mode for operator
     chains, and it is outside Task 10's file list, so the T3-NEST inputs are fixtures, not
     generated inputs. Chains use the compact form `1==1==…` (and `a==a`) to keep lines short.
     Every long line was checked against a generated reference string.
  2. **Line-end locations.** A missing part at the end of a line (T3-PARSE-3 `a` alone,
     T3-PARSE-4 `let x: Integer =`, `const x: Integer =`, `symbol`, `return a ==`, `return !`)
     is reported at the line-break byte (column = line length + 1), matching the parser unit
     tests (`TokenKind::Newline`).
  3. **`!sym` message.** §5.3 lists both `operand of ! must be Boolean` and `symbol not allowed
     here` for a bare symbol as a `!` operand. `t3_sym_4_bang_operand` checks class, location
     (3:23), and status only. The implementation reports `operand of ! must be Boolean`.
  4. **T3-CONST-11 second part.** The plan says only "is a declaration error". The case uses the
     §5.3 row for a non-nullable constant: target `z` (3:5), `cannot assign to constant`.
  5. **T3-CONST-5 second case** follows DR-4 "target": 4:5, `cannot assign to constant`.
  6. **`main` message.** §4.5 gives `main may be used only as its declaration name`; it is
     asserted for T3-DECL-5 (including the `main = 1` target, which also covers T3-ASSIGN-5's
     `main` part) and T3-SCOPE-5.
  7. **Shared fixtures for overlapping IDs.** T3-SCOPE-4's second part is
     `t3_decl_4_echo_before_let`; T3-SCOPE-5's parameter/`let` part is `t3_decl_3_parameter_let`;
     T3-SCOPE-6 is `t3_decl_3_*`; T3-SYM-5's function-scope `symbol x = 1` is
     `t3_parse_4_symbol_with_initializer`; T3-OP-2's `!-1` is `t3_lex_5_bang_minus_1`, and its
     `!sym` is `t3_sym_4_bang_operand`. T3-PARSE-1's module-level `return 1` keeps the existing
     `t_parse_2_module_level_return`.
  8. **T3-DECL-7** uses `n` for the `?Object` target, as in the Task 9 note (a second `o` would
     be a D19 duplicate).
  9. **T3-PARSE-5** is an AST-shape unit test; `t3_parse_5_operator_shapes_run` only checks that
     the four shapes validate and run (`typeof` writes `Boolean` four times).
- **Test ID → CLI case(s).**

  | Test ID | CLI case(s) (`t3_` prefix omitted) |
  |---|---|
  | T3-LEX-1 | `lex_1_{function,parameter,let,const,symbol}_names` |
  | T3-LEX-2 | `lex_2_{underscore,double_underscore,underscore_1count,double_underscore_9a}_as_{function_name,parameter_name,let_name,operand}` (16) |
  | T3-LEX-3 | `lex_3_{let,const,true,false,symbol,Boolean,Symbol}_as_{function,parameter,let,const,symbol}_name` (35); `lex_3_near_words_as_{function,parameter,let,const,symbol}_names` |
  | T3-LEX-4 | unit only (`lexer_test.cpp`) |
  | T3-LEX-5 | `lex_5_negative_literals_accepted`, `lex_5_bang_minus_1`, `lex_5_assign_minus_space_1`, `lex_5_assign_minus_0`, `lex_5_equal_minus_007` |
  | T3-LEX-6 | `lex_6_continuations_accepted` |
  | T3-PARSE-1 | `parse_1_let_at_module_level`, `parse_1_let_after_function`; existing `t_parse_2_module_level_return` |
  | T3-PARSE-2 | `parse_2_assign_in_echo_argument`, `parse_2_assign_in_call_argument`, `parse_2_assign_in_return`, `parse_2_chained_assignment`, `parse_2_assign_in_initializer`, `parse_2_double_assign`, `parse_2_triple_equal_statement`, `parse_2_bang_equal_equal_statement` |
  | T3-PARSE-3 | `parse_3_{equality,inequality,bang,name,true,literal}_statement` |
  | T3-PARSE-4 | `parse_4_let_missing_{colon,name,type,initializer}`, `parse_4_const_missing_initializer`, `parse_4_symbol_missing_name`, `parse_4_symbol_with_{initializer,type}`, `parse_4_equality_missing_operand`, `parse_4_bang_missing_operand`, `parse_4_bang_before_right_paren` |
  | T3-PARSE-5 | `parse_5_operator_shapes_run` (shapes: `parser_test.cpp`) |
  | T3-PARSE-6 | `parse_6_boolean_symbol_types_run`, `parse_6_question_space_boolean`, `parse_6_question_null`, `parse_6_float_type` |
  | T3-PARSE-7 | `parse_7_assign_to_call`, `parse_7_assign_to_literal` |
  | T3-PARSE-8 | `parse_8_echo_true`, `parse_8_echo_false`, `parse_8_typeof_true_accepted` |
  | T3-PARSE-9 | `parse_9_mixed_module_items` |
  | T3-PARSE-10 | `parse_10_return_bang_bang`, `parse_10_return_bang_space_bang`, `parse_10_let_bang_bang`, `parse_10_argument_bang_bang`, `parse_10_equality_bang_bang` |
  | T3-NEST-1 | `nest_1_chain_255_accepted`, `nest_1_chain_256_rejected` (2:778) |
  | T3-NEST-2 | `nest_2_bang_calls_256_accepted`, `nest_2_paren_opens_257_rejected`, `nest_2_bang_opens_257_rejected` (4:395) |
  | T3-NEST-3, T3-NEST-5 | unit only (`parser_test.cpp`; `ast_test.cpp`, `evaluate_test.cpp`) |
  | T3-NEST-4 | `nest_4_calls_and_chain_256_accepted`, `nest_4_calls_and_chain_257_rejected` (4:578) |
  | T3-NEST-6 | `nest_6_module_chain_256_accepted`, `nest_6_module_chain_257_rejected` (1:789) |
  | T3-DECL-1 | `decl_1_let_forms_run` |
  | T3-DECL-2 | `decl_2_let_{string,integer,function,object,boolean,symbol,null}_without_initializer`, `decl_2_const_integer_without_initializer`, `decl_2_uncalled_function` |
  | T3-DECL-3 | `decl_3_{let_let,let_const,const_symbol,symbol_let,parameter_let,parameter_symbol}`, `decl_3_module_{function_const,const_function,const_symbol,symbol_const,symbol_function,function_symbol}` |
  | T3-DECL-4 | `decl_4_echo_before_let`, `decl_4_assign_before_let`, `decl_4_own_initializer` |
  | T3-DECL-5 | `decl_5_{let,const,symbol,assign}_main`; existing `t_decl_2_parameter_named_main` |
  | T3-DECL-6 | `decl_6_integer_from_{string,null,true}`, `decl_6_boolean_from_integer`, `decl_6_object_from_null`, `decl_6_string_from_integer_call` |
  | T3-DECL-7 | `decl_7_accepted_subtypes` |
  | T3-DECL-8 | `decl_8_object_holding_{integer,string}`, `decl_8_dynamic_call_returns_string` |
  | T3-DECL-9 | `decl_9_let_from_nullable_call`, `decl_9_const_from_nullable_call`, `decl_9_object_from_nullable_{object_call,parameter}`, `decl_9_assign_from_nullable_call`, `decl_9_assign_parameter_from_nullable_call`, `decl_9_uncalled_function`, `decl_9_nullable_targets_run`, `decl_9_dynamic_call_returns_null` |
  | T3-CONST-1 | `const_1_reassign_non_nullable` |
  | T3-CONST-2 | `const_2_nullable_written_once`, `const_2_nullable_written_twice` |
  | T3-CONST-3 | `const_3_null_initializer_then_write` |
  | T3-CONST-4 | `const_4_initialized_nullable_reassigned` |
  | T3-CONST-5 | `const_5_null_to_unassigned`, `const_5_null_after_assignment` (DR-4) |
  | T3-CONST-6 | `const_6_write_{nullable_call,null_call,echo}`, `const_6_initializer_nullable_call`, `const_6_write_object_holding_string` |
  | T3-CONST-7 | `const_7_write_object_holding_integer` |
  | T3-CONST-8 | `const_8_dynamic_call_returns_null` |
  | T3-CONST-9 | unit only (`evaluate_test.cpp`, `environment_test.cpp`) |
  | T3-CONST-10 | `const_10_fresh_constant_per_call` |
  | T3-CONST-11 | `const_11_null_constant_run`, `const_11_null_constant_reassigned` |
  | T3-ASSIGN-1, -2 | `assign_1_reassign_let`, `assign_2_reassign_nullable_let` |
  | T3-ASSIGN-3 | `assign_3_string_to_integer`, `assign_3_integer_to_boolean` |
  | T3-ASSIGN-4 | unit only (`evaluate_test.cpp`) |
  | T3-ASSIGN-5 | `assign_5_undefined_target`, `assign_5_function_target`, `assign_5_module_symbol_target`, `decl_5_assign_main` |
  | T3-ASSIGN-6 | `assign_6_right_side_before_check` (stdout `R`, exit 70) |
  | T3-ASSIGN-7 | `assign_7_parameters_run`, `assign_7_{integer,null}_to_string_parameter`, `assign_7_object_holding_integer_to_parameter` |
  | T3-SYM-1 | `sym_1_symbol_variable` (equality: unit) |
  | T3-SYM-2 | `sym_2_nullable_symbol_targets` |
  | T3-SYM-3 | `sym_3_bare_symbol_to_object`, `sym_3_bare_symbol_to_nullable_object`, `sym_3_symbol_variable_to_object` |
  | T3-SYM-4 | `sym_4_{echo_argument,typeof_argument,return_value,call_argument,bang_operand,callee,integer_initializer}` |
  | T3-SYM-5 | `sym_5_assign_integer_to_symbol`, `sym_5_assign_symbol_to_itself`, `sym_5_module_symbol_with_initializer`, `parse_4_symbol_with_initializer` |
  | T3-SYM-6, -7, -8 | unit only (`evaluate_test.cpp`, `type_check_test.cpp`) |
  | T3-OP-1 | unit only (`evaluate_test.cpp`) |
  | T3-OP-2 | `op_2_bang_{integer,string,null,nullable_boolean_call,nullable_boolean_parameter,nullable_object_parameter,integer_call}`, `op_2_uncalled_function`, `lex_5_bang_minus_1`, `sym_4_bang_operand` |
  | T3-OP-3 | `op_3_object_holding_{true,integer}`, `op_3_dynamic_call_returns_string` |
  | T3-EQ-1 to -4 | unit only (`evaluate_test.cpp`, `type_check_test.cpp`, `validator_test.cpp`) |
  | T3-EQ-5 | `eq_5_left_before_right` (stdout `LR`), `eq_5_left_error_skips_right` (empty stdout, exit 70) |
  | T3-EQ-6 | `eq_6_typeof_comparisons` |
  | T3-TYPE-1 | `type_1_boolean_symbol_parameters_and_returns`, `type_1_boolean_to_integer_parameter` |
  | T3-TYPE-2 | `type_2_object_parameters` |
  | T3-TYPE-3 | `type_3_echo_boolean`, `type_3_main_returns_boolean` |
  | T3-SCOPE-1 | `scope_1_parameter_named_like_function` (existing fixture), `scope_1_parameter_named_own_function`; existing `t_decl_2_parameter_named_like_function` |
  | T3-SCOPE-2 | `scope_2_{parameter,let,const,symbol}_{g,k,s}` and the same 12 with `_uncalled` (24) |
  | T3-SCOPE-3 | `scope_3_let_before_module_const`, `scope_3_parameter_before_module_symbol`, `scope_3_symbol_before_module_function` |
  | T3-SCOPE-4 | `scope_4_name_error_before_type_error`, `decl_4_echo_before_let` |
  | T3-SCOPE-5 | `scope_5_parameter_named_main` (existing fixture), `scope_5_duplicate_parameters_named_like_function`, `decl_3_parameter_let` |
  | T3-SCOPE-6 | `decl_3_parameter_let`, `decl_3_module_const_function` (and the other `decl_3_*`) |
  | T3-SCOPE-7 | unit only (`evaluate_test.cpp`, `validator_test.cpp`) |
  | T3-MOD-1, -7 | unit only (`evaluate_test.cpp`) |
  | T3-MOD-2 | `mod_2_function_before_constant` |
  | T3-MOD-3 | `mod_3_later_constant`, `mod_3_own_name` |
  | T3-MOD-4 | `mod_4_{call,echo,typeof,function_value,call_in_equality}` |
  | T3-MOD-5 | `mod_5_nullable_constant_{uncalled,called}`, `mod_5_integer_constant_uncalled` |
  | T3-MOD-6 | `mod_6_operand_type_before_main`, `mod_6_assignment_type_before_main` (empty stdout, exit 70) |
  | T3-MOD-8 | `mod_8_unassigned_module_constant` |
  | T3-MOD-9 | `mod_9_type_mismatch`, `mod_9_bare_symbol_to_object`, `mod_9_bang_integer` |
  | T3-ARCH-1 to -9 | unit only (`parser_test.cpp`, `module_test.cpp`, `evaluate_test.cpp`, `validator_test.cpp`, `ast_test.cpp`) |

- **AC-1: every §5 condition has a test.**

  | §5 condition | Test(s) |
  |---|---|
  | 5.1 invalid identifier | `lex_2_*` |
  | 5.1 negative literal breaking a plan 0002 rule | `lex_5_assign_minus_0`, `lex_5_equal_minus_007` |
  | 5.2 new reserved word as a name | `lex_3_*_as_*_name` |
  | 5.2 `let` at module level | `parse_1_*` |
  | 5.2 other module-level token | existing `t_parse_2_module_level_return`, `t_parse_2_module_level_pass`, `t_parse_2_module_level_call` |
  | 5.2 `let`/`const` missing name, `:`, type, or initializer | `parse_4_let_missing_*`, `parse_4_const_missing_initializer` |
  | 5.2 bad `symbol` form | `parse_4_symbol_*`, `sym_5_module_symbol_with_initializer` |
  | 5.2 `=` in an expression or a second `=` | `parse_2_*` |
  | 5.2 identifier at statement start not followed by `(` or `=` | `parse_3_{equality,inequality,name}_statement`, `parse_7_assign_to_call` |
  | 5.2 statement starting with `!`, `true`/`false`, or a literal | `parse_3_{bang,true,literal}_statement`, `parse_7_assign_to_literal` |
  | 5.2 missing operand of `!`, `==`, `!=` | `parse_4_equality_missing_operand`, `parse_4_bang_missing_operand`, `parse_4_bang_before_right_paren` |
  | 5.2 repeated `!` | `parse_10_*` |
  | 5.2 nesting over the limit | `nest_1_chain_256_rejected`, `nest_2_*_257_rejected`, `nest_4_calls_and_chain_257_rejected`, `nest_6_module_chain_257_rejected` |
  | 5.2 `? Boolean`, `?null`, non-declarable type word | `parse_6_question_space_boolean`, `parse_6_question_null`, `parse_6_float_type` |
  | 5.2 `echo(true)`, `echo(false)` | `parse_8_echo_true`, `parse_8_echo_false` |
  | 5.3 initializer required | `decl_2_*` |
  | 5.3 duplicate declaration | `decl_3_*` |
  | 5.3 name must not match a module-level declaration | `scope_1_*`, `scope_2_*`, `scope_3_*`, `scope_4_name_error_before_type_error`, `scope_5_duplicate_parameters_named_like_function` |
  | 5.3 used before declaration | `decl_4_*`, `mod_3_*` |
  | 5.3 not allowed in a module-level initializer | `mod_4_*` |
  | 5.3 undefined identifier | `assign_5_undefined_target` (and existing `t_decl_7_*`) |
  | 5.3 `main` misuse | `decl_5_*`, `scope_5_parameter_named_main` |
  | 5.3 cannot assign to this name | `assign_5_function_target`, `assign_5_module_symbol_target`, `sym_5_assign_*` |
  | 5.3 cannot assign to constant | `const_1_*`, `const_2_nullable_written_twice`, `const_4_*`, `const_5_null_after_assignment`, `const_11_null_constant_reassigned`, `mod_5_*` |
  | 5.3 type mismatch | `decl_6_*`, `assign_3_*`, `assign_7_{integer,null}_to_string_parameter`, `mod_9_type_mismatch` |
  | 5.3 nullable value for non-nullable target | `decl_9_*` (except the run and dynamic cases) |
  | 5.3 constant value must not be null | `const_5_null_to_unassigned`, `const_6_write_{nullable_call,null_call,echo}`, `const_6_initializer_nullable_call` |
  | 5.3 operand of ! must be Boolean | `op_2_*`, `lex_5_bang_minus_1`, `mod_9_bang_integer`, `sym_4_bang_operand` (location only) |
  | 5.3 symbol not allowed here | `sym_3_bare_symbol_to_*`, `sym_4_*` (except `bang_operand`), `mod_9_bare_symbol_to_object` |
  | 5.4 AssignmentType | `decl_8_object_holding_string`, `decl_8_dynamic_call_returns_string`, `decl_9_dynamic_call_returns_null`, `const_7_*`, `assign_6_*`, `assign_7_object_holding_integer_to_parameter`, `mod_6_assignment_type_before_main` |
  | 5.4 OperandType | `op_3_object_holding_integer`, `op_3_dynamic_call_returns_string`, `mod_6_operand_type_before_main` |
  | 5.4 ConstantReassignment | unit only: T3-CONST-9 (`evaluate_test.cpp`, `environment_test.cpp`). A validated program cannot reach it (§4.7 "Detection"), so there is no CLI case. |
  | 5.4 ConstantNullWrite | `const_8_dynamic_call_returns_null` |
  | 5.4 runtime error during module initialization, `main` not called | `mod_6_*` |
  | 5.4 existing argument-type and return-type errors with new values | `type_1_boolean_to_integer_parameter`, `type_3_*`, `eq_5_left_error_skips_right` |

- **Discrepancies with the plan:** none. Every new case passed against the existing
  implementation on its first run, with the locations computed from the plan before running.
- **Open questions:** none blocking. Interpretation 3 (`!sym` message) may deserve a plan note;
  the implementation's choice (`operand of ! must be Boolean`) is consistent with §4.10 rule 5's
  `!` operand context but §4.10 rule 1 would give `symbol not allowed here`.

## Developer decisions after Task 10 stubs (recorded 2026-11-27)
- **Task 9 Round 2 recording workaround rejected (developer, 2026-11-26).** The section "Task 9 —
  Round 2 review recording (2026-11-26)" above describes a workaround the developer does not
  accept: the implementation-reviser recorded the implementation-reviewer's Round 2 verdict. Task 9
  `Review` is reset to Pending in `plans/0003-implementation-tasks.md`. A fresh Task 9 review by the
  implementation-reviewer, recording its own entry and setting its own `Review` field, is required.
  The earlier Round 1 and Round 2 entries in `plans/0003-code_review.md` stay as history. The Task 9
  code is kept unless the new review finds problems.
- **Implementer interpretations to be flagged by the final review** (confirmed by the developer,
  2026-11-26, but recorded here as implementer interpretations, not plan text):
  1. **`!sym` message.** Plan §5.3 allows either `operand of ! must be Boolean` or `symbol not
     allowed here` for `!` applied to a symbol. The implementation reports `operand of ! must be
     Boolean`; the developer keeps it. The CLI case asserts only class, location (3:23), and exit
     status.
  2. **T3-CONST-11 second case.** The plan gives no location for `z = null` on `const z: null`.
     The case expects the target `z` with `cannot assign to constant` (the §5.3 rule for a
     non-nullable constant); the developer keeps it.
- **`module.hpp` comments.** The `load()` "every token and AST view" line and the
  `Module::environment()` comment stay unchanged (developer, 2026-11-26).


## Task 10 — CLI cases implementation (2026-11-27)
- **Confirmed identity:** plan ID `0003`; plan path `plans/0003.md`; task `10` from
  `plans/0003-implementation-tasks.md`. Verified presence and shared stem across
  `plans/0003.md`, `plans/0003_review.md`, `plans/0003-architecture_decisions.md`,
  `plans/0003-implementation-tasks.md`, `plans/0003-implementation_notes.md`,
  `plans/0003-code_review.md`, and `plans/0003_grill.md`.
- **Verification method:**
  - Re-read plan §9.1–§9.11 and §5; re-checked Task 10 scope/objective/AC-1/AC-2.
  - Parsed all `t3_*` registrations in `tests/cli/cli_cases.cmake` (279) and verified fixture
    resolution, status/kind fields, and located line/column byte bounds against fixture text.
  - Confirmed 277 `t3_*.phil` fixtures exist with registrations; two additional registrations
    intentionally reuse `decl_2_parameter_named_like_function.phil` and
    `decl_2_parameter_named_main.phil`.
  - Re-checked AC-2 protections: the existing `t_decl_2_parameter_named_like_function`
    registration remains `STATUS 65 KIND located CLASS declaration LINE 3 COLUMN 12`;
    `t_decl_2_parameter_named_main` and both fixtures are unchanged;
    `git diff HEAD -- tests/cli/cli_cases.cmake` remains additions-only (numstat `669 0`).
  - Coverage check: all CLI-observable IDs listed in Task 10's objective are covered; retained
    expected exceptions are unchanged from the stub mapping (`T3-CONST-9` unit-only;
    `T3-SCOPE-6` covered by shared `t3_decl_3_*` cases). The existing Task 10 stub coverage table
    remains valid and required no correction.
- **Changes made in this implementation stage:**
  - `plans/0003-implementation-tasks.md`: set Task 10 `Implementation` to `Done`.
  - `plans/0003-implementation_notes.md`: appended this section.
  - No fixture or CLI registration content changes were required.
- **Gate results:**
  - `cmake -S . -B build`: passed.
  - `cmake --build build`: passed, warning-free.
  - `ctest --test-dir build --output-on-failure`: **662/662 passed**.
  - `ctest --test-dir build -R '^t3_' --output-on-failure`: **279/279 passed**.
  - `cmake --build build-asan`: passed, warning-free.
  - `ctest --test-dir build-asan --output-on-failure`: **662/662 passed** (no sanitizer report).
  - `cmake --build build-tidy`: passed (Task 10 changed no C++ files).
  - `git --no-pager diff HEAD --check`: clean.
- **Discrepancies:** none.
- **Open questions:** none.
- **Implementer-interpretation references for final review:**
  - `!sym` message kept as `operand of ! must be Boolean` (location/status asserted in CLI case).
  - T3-CONST-11 second case kept at target `z` with `cannot assign to constant`.
  - `module.hpp` comments stay unchanged (the `load()` "every token and AST view" line and
    `Module::environment()` comment).

## Task 11 — Documentation and AGENTS.md stubs (2026-11-28)
- **Identity confirmed:** plan-id `0003`; plan `plans/0003.md`; review `plans/0003_review.md`
  (overall Go); tasks `plans/0003-implementation-tasks.md`; architecture decisions
  `plans/0003-architecture_decisions.md`. Dependencies 1–10 are complete (`Stub and tests` Done,
  `Implementation` Done, `Review` GO).
- **Stubs and unit tests:** none, by design (Task 11 breakdown: "No stubs or unit tests. The
  review checklist T3-DOC-1 and T3-DOC-2 is the test."). No doc, code, test, or placeholder files
  were created.
- **DR-3 context (developer, 2026-11-21):** "Add them as new lines at the end of the Language
  Reference list. Leave the existing placeholders alone." Task 11 may also update
  `docs/sitemap.xml` for the two new pages.
- **Review checklist (plan §9.13):**
  - [ ] T3-DOC-1: the end-user pages list 35 reserved words, the new name rule, punctuation,
    negative literal contexts, declarable types, and statements, and every §5 condition.
  - [ ] T3-DOC-2: `AGENTS.md` has the §7 updates, and its Open Decisions row for evaluation order
    reads "Resolved by plan 0003 (D5)".
- **§7 AGENTS.md rows marked T11 (the T3-DOC-2 checklist):**
  - [ ] Open Decisions: "Evaluation order of operands and assignment targets" — **Settled by
    D5:** operands strictly left to right, and the right operand isn't evaluated if the left
    fails. Assignment checks the target, evaluates the right-hand side, then stores.
  - [ ] Document Precedence — **Changed by D1 and D2:** an approved plan is the source of truth
    for the behavior it defines, and earlier plans do not limit later ones. The code in `src/`
    and the documentation linked from `docs/index.md` describe the current state.
    `docs/language_rules.md` is out of date.
  - [ ] Data Type Blueprint — Adds `Boolean` (immutable, compared by value) and `Symbol`
    (compared by identity), both extending `Object`. Records D11 equality.
  - [ ] Recursion depth limits — Values unchanged. Expression operators count toward the
    existing parser nesting limit (§6.1, DA7). (T11 notes it.)
  - Rows marked "none" (Core Architectural Constraint 1; remaining numeric semantics and
    iteration order) are not changed.
- **Also check:** AC-4; no existing line deleted, reordered, regrouped, or reformatted beyond the
  named updates; existing documentation placeholders untouched.
- **Open questions:** none.


## Task 11 — Documentation and AGENTS.md implementation (2026-11-28)
- **Confirmed identity:** plan-id `0003`; plan path `plans/0003.md`; task `11` in
  `plans/0003-implementation-tasks.md`; matching stem verified across
  `plans/0003_review.md`, `plans/0003-architecture_decisions.md`,
  `plans/0003-code_review.md`, `plans/0003_grill.md`, and this notes file.
- **Task dependency/stub gate:** dependencies 1–10 are complete (`Stub and tests: Done`,
  `Implementation: Done`, `Review: GO`), and Task 11 `Stub and tests` is `Done`.

- **Files changed (Task 11 scope):**
  - `docs/end-users/src/reference/source-files.md`: updated identifier rule, reserved-word count/list
    (35), punctuation (`!`, `=`, `==`, `!=`, maximal munch), and negative literal contexts.
  - `docs/end-users/src/reference/types.md`: added `Boolean` and `Symbol`, updated `Object`, and
    declarable nullable forms (`?Boolean`, `?Symbol`).
  - `docs/end-users/src/reference/functions.md`: updated program description, statement table,
    assignable-parameter note, and `typeof` results (`Boolean`, `Symbol`).
  - `docs/end-users/src/reference/errors-and-limits.md`: updated phases, §5 condition coverage,
    module-initialization runtime behavior, and nesting-limit wording.
  - `docs/end-users/src/reference/variables-and-constants.md` (new): documented `let`, `const`,
    `symbol`, assignment, module-level initialization order, scope, and name-resolution/no-reuse rule.
  - `docs/end-users/src/reference/operators.md` (new): documented `!`, `==`, `!=`, evaluation order,
    precedence, and `!!` prohibition.
  - `docs/end-users/src/index.md`: added two new Language Reference links at the end of the list
    per DR-3 resolution.
  - `docs/sitemap.xml`: added two new URL entries for the new reference pages (DR-3 resolved).
  - `AGENTS.md`: updated only the §7/T11-targeted rows (Document Precedence, Open Decisions
    evaluation-order row, Data Type Blueprint additions for Boolean/Symbol + D11, recursion-limit note).

- **T3-DOC-1 / T3-DOC-2 / AC-4 checklist:**
  - [x] **T3-DOC-1** end-user reference pages updated:
    - reserved words are 35 and match lexer keyword table (`src/frontend/lexer/lexer.cpp`,
      `kKeywords` array size 35);
    - name rule and `invalid identifier` added;
    - punctuation and maximal munch for `!`, `=`, `==`, `!=` documented;
    - negative literal contexts include `=`, `==`, `!=`, `!`;
    - types include `Boolean`, `Symbol`, `Object`, and declarable nullable forms;
    - statements include `let`/`const`/`symbol`/assignment; parameter reassignment documented;
    - `typeof` documents `Boolean` and `Symbol` results;
    - errors page includes §5.1–§5.4 conditions with exit statuses and plan/implementation message text
      where specified, plus module initialization and nesting updates.
  - [x] **T3-DOC-2** `AGENTS.md` updated per plan §7:
    - Document Precedence text now reflects D1/D2 and marks `docs/language_rules.md` out of date;
    - Open Decisions evaluation-order row now reads resolved by plan 0003 (D5) with the D5 rule;
    - Data Type Blueprint includes `Boolean` (value equality) and `Symbol` (identity equality), D11;
    - Recursion-limit row notes expression operators count toward parser nesting.
  - [x] **AC-4** docs and `AGENTS.md` align with plan §7 and §8 T11 scope.

- **Message and condition verification notes (self-check):**
  - Verified documented message strings against `src/analysis/semantic_analyzer/validator.cpp`,
    `src/frontend/parser/parser.cpp`, `src/runtime/evaluator/evaluate.cpp`,
    `src/runtime/environment/environment.cpp`, and `tests/cli/cli_cases.cmake` via `rg`.
  - Verified reserved-word list count/set matches lexer keyword table (35/35).
  - Recorded interpretations reflected as requested: `!sym` declaration message
    `operand of ! must be Boolean`; DR-4 target location for `cannot assign to constant`; statement
    `a === b` / `a !== b` second-`=` location.

- **Existing-line changes and plan authority (all in Task 11 scope):**
  - `AGENTS.md` Document Precedence wording: plan §7 row “Document Precedence” (D1, D2).
  - `AGENTS.md` Open Decisions evaluation-order row: plan §7 row “Open Decisions … Settled by D5”.
  - `AGENTS.md` Data Type Blueprint additions: plan §7 row “Data Type Blueprint … D11 equality”.
  - `AGENTS.md` recursion-limit row note: plan §7 row “Recursion depth limits … operators count”.
  - `source-files.md`, `types.md`, `functions.md`, `errors-and-limits.md`: plan §8 T11 content list
    and plan §§4–6.1/§5 details.
  - `index.md` two new lines only: DR-3 resolution (developer, 2026-11-21).
  - `sitemap.xml` two new entries: DR-3 resolution noted in Task 11 invocation.

- **Gate results:**
  - `cmake --build build`: passed.
  - `ctest --test-dir build --output-on-failure`: passed (662/662).
  - `git --no-pager diff HEAD --check`: clean.
  - `git --no-pager diff --stat HEAD -- AGENTS.md docs/`: scope shows only Task 11 doc/AGENTS files
    and intended additions.

- **Open questions:** none.

## Task 11 — Revision for Round 1 findings (2026-11-28)

- **Confirmed plan ID:** `0003`; **plan path:** `plans/0003.md`; **task:** 11 (Documentation and
  AGENTS.md). All three findings come from `plans/0003-code_review.md`, "Task 11 — Documentation
  and AGENTS.md — Round 1", and are attributed to Task 11.
- **Finding 1 (High, restore Plan 0002 section):** restored `## Plan 0002 conditions by class`
  in `docs/end-users/src/reference/errors-and-limits.md:46-75` exactly as in
  `git show HEAD:docs/end-users/src/reference/errors-and-limits.md`, including its four
  subheadings, all bullets, blank lines, and closing paragraph. HEAD was the authority; the
  reviewer's quoted block omitted the subheadings and blank lines. The Plan 0003 tables and the
  module-initialization sentence are now a new `## Plan 0003 conditions by class` section at
  lines 77-134, directly before `## Limits`. The pseudo-call nesting sentence (line 146) is again
  the unchanged original line. "Expression operators now also count toward that same parser
  limit." is now an added line of its own (line 147).
- **Finding 2 (High, AGENTS.md):** restored the Data Type Blueprint remaining-numeric-semantics
  line (`AGENTS.md:35`) exactly as in HEAD. No other AGENTS.md change was made in this revision.
  The pre-existing trailing space on the POSIX line and the missing final newline in AGENTS.md
  match HEAD and were left as they were.
- **Finding 3 (Medium, `f() = 1`):** added a new syntax row at
  `errors-and-limits.md:98`: "A statement-start identifier that forms a call and is then
  followed by `=` (`f() = 1`)", with location "that `=`". The row is inside the
  `### Syntax (`65`)` table of the Plan 0003 section, which gives class syntax and exit 65. It
  follows plan §5.2 and matches CLI case `t3_parse_7_assign_to_call` (STATUS 65, CLASS syntax,
  LINE 4 COLUMN 9, the `=` in `    f() = 1`). No existing row was replaced.
- **Remaining `-` lines in `git --no-pager diff HEAD -- AGENTS.md docs/`:**
  - `AGENTS.md`: the Document Precedence semantics line (§7, D1/D2), the evaluation-order Open
    Decisions row (§7, "Resolved by plan 0003 (D5)"), and the recursion-limit row (§7,
    operators count toward parser nesting).
  - `errors-and-limits.md`: phase lines 4-5 (T11 "phases"), the `runtime` class row (module
    initialization), and the nesting limit row (T11 "nesting").
  - `functions.md`, `source-files.md`, and `types.md`: unchanged by this revision. The reviewer
    judged them minimal named T11 updates in Round 1.
  - `index.md` and `sitemap.xml`: these have no `-` content lines. The changes are additions
    only (DR-3).
- **Gate results:**
  - `cmake --build build`: passed.
  - `ctest --test-dir build --output-on-failure`: 662/662 passed.
  - `git --no-pager diff HEAD --check`: clean.
  - Edited files use LF line endings. `errors-and-limits.md` ends with a newline, and no added
    line has trailing spaces.
- **Tools used:** `view`, `grep`, `edit`, `bash` (read-only git, build, test). No Perl, Node.js,
  Ruby, PHP, or Python was used.
- **Open questions:** none.

## Task 11 — Revision for orchestrator preservation audit (2026-11-28)
- **Identity:** plan-id `0003`; plan `plans/0003.md`; task breakdown
  `plans/0003-implementation-tasks.md`, Task 11 (Documentation and AGENTS.md).
- **Audit item:** the orchestrator's whole-change preservation audit (workflow step 7) found that
  the Task 11 rewrite of the `AGENTS.md` Open Decisions row "Evaluation order of operands and
  assignment targets" removed two still-valid statements that the plan does not authorize
  deleting: "Call arguments: resolved by plan 0001 (D6), strictly left to right." and "The C++
  evaluator must sequence evaluation explicitly regardless of the choice (style guide, CERT
  EXP50)". Plan §7 and T3-DOC-2 authorize only the "Resolved by plan 0003 (D5)" update.
- **Change:** in that one row's third cell, kept the current resolved text and appended the two
  original sentences verbatim from `git show HEAD:AGENTS.md`, keeping the original trailing ` |`.
  The cell now reads: "Resolved by plan 0003 (D5): operands evaluate strictly left to right, and
  the right operand is not evaluated if the left fails. Assignment checks the target, evaluates
  the right-hand side, then stores. Call arguments: resolved by plan 0001 (D6), strictly left to
  right. The C++ evaluator must sequence evaluation explicitly regardless of the choice (style
  guide, CERT EXP50)". No other line in `AGENTS.md` changed. The pre-existing trailing space on
  the POSIX line and the missing final newline remain as in HEAD.
- **Gate results:**
  - `git --no-pager diff HEAD -- AGENTS.md`: 4 insertions and 3 deletions. These are the
    Document Precedence semantics line, the evaluation-order row, and the recursion-limit row
    (all named in §7), plus the added `Boolean`/`Symbol` Data Type Blueprint line.
  - `git --no-pager diff HEAD --check`: clean.
  - `cmake --build build`: passed.
  - `ctest --test-dir build --output-on-failure`: 662/662 passed.
- **Tools used:** `view`, `edit`, `bash` (read-only git, build, test). No Perl, Node.js, Ruby,
  PHP, or Python was used.
- **Revision field:** left `Done`. `Review` was not changed, and `plans/0003-code_review.md` was
  not edited. The reviewer will re-review.
- **Open questions:** none.

## Task 12 — Verification stubs (2026-11-28)

- **Identity confirmed:** plan-id `0003`; plan `plans/0003.md`; review `plans/0003_review.md`
  (overall Go); task breakdown `plans/0003-implementation-tasks.md` (Task 12: Verification);
  architecture decisions `plans/0003-architecture_decisions.md`; code review log
  `plans/0003-code_review.md`. HEAD is 857b0f9; Tasks 8-11 are uncommitted.
- **Dependencies:** Tasks 1-11 all show `Stub and tests: Done`, `Implementation: Done`, and
  `Review: GO`.
- **Stubs and tests:** none, by design. Task 12 says "Stub and unit-test work: None" and "No
  file changes (commands only)". No code, test, or other file was created.
- **Verification checklist for the implementation generator (plan §8 T12, §6, AC-3):**
  1. Warning-free build with `-Wall -Wextra -Wpedantic -Wconversion -Wshadow` (set on
     `philios_core` and `philios` in `CMakeLists.txt`).
  2. Full suite in `build/` (Debug, `PHILIOS_SANITIZE=OFF`).
  3. Full suite in `build-asan/` (ASan+UBSan, `PHILIOS_SANITIZE=ON`). This must include
     T3-ARCH-2, T3-ARCH-4, T3-ARCH-8, T3-ARCH-9, and T3-NEST-3, with no heap-use-after-free,
     no leak, and no UBSan report.
  4. `clang-tidy` (`cert-*`, `bugprone-*`, warnings as errors, from `.clang-tidy`) clean on
     every project target. clang-tidy runs during the build through `CXX_CLANG_TIDY`
     (`PHILIOS_CLANG_TIDY=ON`), so `build-tidy/` must be rebuilt with `--clean-first` to cover
     every translation unit.
  5. Record the commands and results in this file (AC-3).
- **Tools used:** `bash` (read-only inspection and `date +%F`), `edit`. No Perl, Node.js, Ruby,
  PHP, or Python was used.
- **Open questions:** none.

## Task 12 — Verification results (2026-11-29)

- **Context:** The implementation-loop stalled three times on terminal approvals that never surfaced. The developer cancelled it. These verification commands were run directly from the parent session. No source, test, or documentation file was changed. The working tree was HEAD 857b0f9 plus the uncommitted Task 8-11 changes.
- **Debug build (warning-free gate):** `cmake --build build --clean-first -j14` exited 0. The log had 0 lines matching `warning` or `error:`. The flags `-Wall -Wextra -Wpedantic -Wconversion -Wshadow` are set in `CMakeLists.txt`.
- **clang-tidy gate:** `cmake --build build-tidy --clean-first -j14` exited 0, with `PHILIOS_CLANG_TIDY=ON` (`CXX_CLANG_TIDY`, `cert-*`, `bugprone-*`, warnings as errors from `.clang-tidy`). The clean rebuild covered every translation unit. The log had 0 lines matching `warning` or `error:`.
- **ASan/UBSan build:** `cmake --build build-asan --clean-first -j14` exited 0, with `PHILIOS_SANITIZE=ON`. The log had 0 lines matching `warning` or `error:`.
- **Debug suite:** `ctest -j14 --output-on-failure` in `build/` passed 662 of 662 tests.
- **ASan/UBSan suite:** `ctest -j14 --output-on-failure` in `build-asan/` ran with `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1` and `UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1`. It passed 662 of 662 tests. The log had 0 matches for `AddressSanitizer`, `LeakSanitizer`, `runtime error:`, or `heap-use-after-free`.
- **Named sanitizer tests (plan §6, §8 T12):** each was run on its own with `build-asan/philios_tests "*<id>*"` and the same options.
  - T3-ARCH-2 passed 13 assertions.
  - T3-ARCH-4 passed 8 assertions.
  - T3-ARCH-8 passed 30 assertions.
  - T3-ARCH-9 passed 14 assertions.
  - T3-NEST-3 passed 6 assertions.
  - None of these runs produced a sanitizer report.
- **AC-3:** met.
- **Tools used:** `bash` (cmake, ctest, grep, the test binary) and a here-document append to this file. No Perl, Node.js, Ruby, PHP, or Python was used.
- **Open questions:** none.

## Missing `let` or `const` message (2026-12-31)

- **Context:** the developer confirmed that `let` and `const` remain mandatory, and asked for a clearer error when a declaration omits the keyword.
- **Decision:** a statement such as `x: Integer = 1` now reports `expected let or const before declaration` instead of `invalid statement`. The location is unchanged. It stays at the `:`, as section 5.2 requires for an identifier at statement start followed by a token other than `(` or `=`.
- **Exception:** a `:` that ends the line keeps the message `invalid statement`. That form is more likely a misspelled suite header, such as `esle:`.
- **Files:** `parseStatement` in `src/frontend/parser/parser.cpp`, its contract in `parser.hpp`, a T3-PARSE-4 test case in `parser_test.cpp`, and the syntax table in `docs/language-users/reference/errors-and-limits.md`.
