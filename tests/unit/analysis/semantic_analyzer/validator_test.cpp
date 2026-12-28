// Unit tests for src/analysis/semantic_analyzer/validator.hpp (plan 0001 §3.5; task 7).
//
// Per §8, the error cases of T-DECL-3, -4, -6, -7 (and T-DECL-1, -2, -5) are CLI golden tests;
// this file checks that the accepted cases validate.
//
// Plan 0002 (§3.4, D23, D29; task 3): the accepted cases of T2-TYPE-5 and T2-TYPE-9 and the new
// declarable types in non-`main` functions. Their error cases are CLI golden tests.
//
// Plan 0003 (§4.5, §4.5.1, §4.6–§4.9, §5.3; task 6): scopes and names. Each error case checks the
// class (`declaration`), the line and column, and the §5.3 message; each valid case checks that
// validation succeeds.
//
// Plan 0003 (§4.7 rule 5, §4.9, §4.10, §4.11.1, §4.11.5, §4.14.1, §5.3; task 7): static types.
// Error cases check the class, the line and column, and the §5.3 message; T3-ARCH-7 is a
// compile-time check of the `validateProgram` signature (AD1).
//
// Plan 0004 task 2 (sections 4.3, 5.3; CH1): `Float` and `?Float` in the plan 0003 section 4.10
// static checks.
// Error cases check the class, the line and column, and the section 5.3 message.
//
// Plan 0004 task 3 (sections 4.3, 5.3; P1-T7): the static type of a `Float` literal is `Float`
// in function bodies and in module-level initializers (`type mismatch` and `operand of ! must
// be Boolean` at the literal).
//
// Plan 0004 task 6 (sections 4.7.1, 5.3; P1-T7): `round` and `round_banker` have the static type
// `Integer` (T4-RND-I-4), their arguments are name-checked but type-checked only at runtime
// (T4-RND-A-6, DQ-5 b), and they are not allowed in a module-level initializer (T4-RND-A-5).
//
// Plan 0004 task 8 (sections 4.7.1, 4.7.4, 5.3; P1-T7): `round_float` and `round_float_banker`
// have the static type `Float` (T4-RND-F-5), both arguments are name-checked but type-checked
// only at runtime, and they are not allowed in a module-level initializer.
//
// Plan 0004 task 11 (sections 4.8.8, 5.3; DQ-15; T4-GRP-3): groups are transparent to the
// static checks, and `(round(1.5))` in a module-level initializer is still rejected at `round`.
//
// Plan 0004 task 12 (sections 4.8.3, 4.8.6, 4.8.7, 5.3; P2-T5 parts): operand checks of `+`,
// `-`, `*`, `/`, and `%` (T4-OP-TYPE-1, the arithmetic part of T4-GRP-4), the runtime-checked
// operands and result static types including the internal *Integer or Float* type (T4-OP-TYPE-3
// without `**`), arithmetic in module-level initializers (T4-OP-CTX-1), and the recursion bound
// for the deepest accepted inputs of T4-OP-N-4 and T4-GRP-N-3.
//
// Plan 0004 task 14 (sections 4.8.1, 4.8.3, 4.8.6, 4.8.7, 5.3; P2-T5 parts): operand checks of
// `**` (the `**` parts of T4-OP-TYPE-1 and T4-GRP-4, including `2 ** (!b)` at the `!`), `!a ** b`
// as an operand of `!`, the `**` result static types of T4-OP-TYPE-3, `**` in module-level
// initializers, and the recursion bound for the deepest accepted `**` chains.
//
// Plan 0004 task 15 (sections 4.8.3, 4.8.6, 4.8.7, 4.8.9, 5.3; P2-T5 parts): the unary-minus
// operand check with its section 5.3 message (T4-NEG-4), `!-x` as `operand of ! must be Boolean`
// at the `-`, the result static types and runtime-checked operands of T4-NEG-5, unary minus in
// module-level initializers (T4-NEG-6), and the recursion bound for the deepest accepted
// unary-minus inputs (T4-NEG-N-1, T4-NEG-N-3).
//
// Plan 0004 task 17 (sections 4.7.1, 4.9, 5.3; P3-T1): `floor` and `ceil` have the static type
// `Integer` (`type mismatch` for `let f: Float = floor(1.5)`), their arguments are name-checked
// but type-checked only at runtime, they are not allowed in a module-level initializer, and
// `ciel` is an ordinary name (the static parts of T4-FC-3).
//
// Plan 0004 task 18 (sections 4.7.1, 4.10, 5.3; P4-T1): `intdiv` has the static type `Integer`
// (`type mismatch` for `let f: Float = intdiv(1, 2)`), its arguments are name-checked but
// type-checked only at runtime, and it is not allowed in a module-level initializer (the static
// parts of T4-IDIV-4).
//
// Plan 0005 task 3 (sections 4.4, 4.8, 4.11, 4.12, 5.3): block scopes of `bound` suites.
// T5-SCOPE-3 (visibility in nested suites), the static part of T5-BOUND-1 (`undefined identifier`
// after the suite, including the draft's example of T5-SCOPE-1), T5-SCOPE-4, -5, and -6
// (parameter, function-scope `let`, enclosing block, sibling suites, re-declaration after an
// ended suite), the OQ-18 check order on a `bound` suite, the static part of T5-SCOPE-7, the
// `bound` part of T5-CONST-1, and a statement after `return` in a `bound` suite.
//
// Plan 0005 task 4 (sections 4.4, 4.5, 4.6, 4.11, 4.12, 5.3, 6.1): `if`, `elseif`, and `else`.
// T5-COND-1 (valid conditions), T5-COND-2 and T5-COND-3 (`if` and `elseif` conditions whose
// static type is not `Boolean` are `condition must be Boolean` at the condition's first byte; a
// bare symbol is `symbol not allowed here`), T5-SCOPE-2 (`if`, `elseif`, `else`), T5-SCOPE-10,
// T5-NEST-5 (validate 100,000 `elseif` clauses), the `if` parts of T5-CONST-1 (unassigned,
// possibly assigned, and definitely assigned nullable constants), and T5-IF-3.
//
// Plan 0005 task 5 (sections 4.4, 4.5, 4.7, 4.11, 4.12, 5.3): `while`. The `while` parts of
// T5-COND-1, T5-COND-2 (`while 1:`), T5-COND-3 (`while check():`), and T5-SCOPE-2; the static
// part of T5-SCOPE-8; the `while` part of T5-CONST-1 (the section 4.11 loop rule); and a
// statement after `return` in a `while` suite.
//
// Plan 0005 task 7 (sections 4.5, 4.9, 4.13, 5.3): the ternary. T5-TERN-3 (same-type and `Object`
// static types), T5-TERN-5 (`?Object`, a shared `?T`, `null`, and *dynamic* static types; the
// dynamic ternary as a condition; a bare symbol branch), the ternary cases of T5-COND-1,
// T5-COND-2, and T5-COND-3, T5-NEST-2 (validate 255 nested ternaries), and module-level
// ternaries (the `N` constant of T5-MOD-1, and the existing module-level rules inside a
// ternary).
//
// Plan 0005 task 12 (sections 4.10, 4.13, 5.3): casts. T5-CAST-6 (the static type of a cast is
// its cast type, no rejection because of the type pair, the operand checked like any
// expression, and a bare symbol operand), T5-CAST-7 (`(String) i + 1` is
// `operand of + must be Integer or Float` at the `(`), a cast as a condition, and module-level
// casts (the `LABEL` constant of T5-MOD-1, and the existing module-level rules inside a cast).
//
// Plan 0005 task 13 (sections 4.13, 4.17, 5.0, 5.3): comparisons. T5-CMP-3 declaration cases
// (M15 at an operand that can never be an `Integer` or `Float`, is nullable, or is a bare symbol,
// with each operator's spelling), `Object` and dynamic operands left to runtime, T5-CMP-5 (the
// static type of a comparison is `Boolean`, and `while i < 5:` is a valid condition), and
// module-level comparisons whose operands are module constants (with the existing module-level
// rules inside a comparison).
//
// Plan 0005 task 14 (sections 4.13, 4.18, 5.0, 5.3): concatenation. T5-CAT-2 declaration cases
// (M16 at an operand that can never be a `String` or is nullable; a bare symbol operand), `Object`
// and dynamic operands left to runtime, T5-CAT-3 (the static type of `.` is `String`), and the
// T5-MOD-2 declaration cases (`.` in a module-level initializer).

#include "analysis/semantic_analyzer/validator.hpp"
#include "common/errors.hpp"
#include "frontend/ast/ast.hpp"
#include "support/require_value.hpp"
#include "support/source_pipeline.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace philios::test {
namespace {

void parseAndValidate(std::string_view source) {
    const Program program = parseSource(source);
    validateProgram(program);
}

} // namespace

TEST_CASE("T-DECL-3 main annotated Integer or with no annotation is accepted") {
    CHECK_NOTHROW(parseAndValidate("function main(): Integer:\n    return 0\n"));
    CHECK_NOTHROW(parseAndValidate("function main():\n    return 0\n"));
}

TEST_CASE("T-DECL-4 a called null function with a bare return is accepted") {
    CHECK_NOTHROW(parseAndValidate("function n(): null:\n    return\n"
                                   "function main():\n    n()\n"));
}

TEST_CASE("T-DECL-6 a blank and a comment-only line after return are accepted") {
    CHECK_NOTHROW(parseAndValidate("function one(): Integer:\n    return 1\n\n    // done\n"
                                   "function main():\n    return one()\n"));
}

TEST_CASE("T-DECL-7 parameters and forward references to functions are accepted") {
    CHECK_NOTHROW(parseAndValidate("function main():\n    return helper(7)\n"
                                   "function helper(x: Integer): Integer:\n    return apply(id, x)\n"
                                   "function apply(f: Function, x: Integer): Integer:\n"
                                   "    return f(x)\n"
                                   "function id(x: Integer): Integer:\n    return x\n"));
}

TEST_CASE("T2-TYPE-5 a never-called ?Integer function whose body is a bare return is accepted") {
    CHECK_NOTHROW(parseAndValidate("function f(): ?Integer:\n    return\n"
                                   "function main():\n    return 0\n"));
}

TEST_CASE("T2-TYPE-9 a bare return is accepted in every ?T function (D29)") {
    CHECK_NOTHROW(parseAndValidate("function a(): ?Integer:\n    return\n"
                                   "function b(): ?String:\n    pass\n    return\n"
                                   "function c(): ?Function:\n    return\n"
                                   "function d(): ?Object:\n    return\n"
                                   "function main():\n    b()\n"));
}

TEST_CASE("T2-TYPE-8 the new declarable types are accepted on non-main functions") {
    CHECK_NOTHROW(parseAndValidate(
        "function f(a: Object, b: ?Integer, c: ?String, d: ?Function, e: ?Object): Object:\n"
        "    return a\n"
        "function g(x: ?Object): ?Object:\n    return x\n"
        "function main():\n    return 0\n"));
}

namespace {

// Plan 0003 §5.3 declaration messages.
constexpr std::string_view kInitializerRequired = "initializer required";
constexpr std::string_view kDuplicateDeclaration = "duplicate declaration";
constexpr std::string_view kModuleLevelName = "name must not match a module-level declaration";
constexpr std::string_view kUsedBeforeDeclaration = "used before declaration";
constexpr std::string_view kNotAllowedInModuleInitializer =
    "not allowed in a module-level initializer";
constexpr std::string_view kUndefinedIdentifier = "undefined identifier";
constexpr std::string_view kMainName = "main may be used only as its declaration name";
constexpr std::string_view kCannotAssignName = "cannot assign to this name";
constexpr std::string_view kCannotAssignConstant = "cannot assign to constant";

/// A DeclarationError's class, location, and message (plan 0003 §5.3).
struct DeclarationFailure {
    ErrorClass errorClass{ErrorClass::Declaration};
    SourceLocation location{};
    std::string message{};
};

/// The DeclarationError raised by validating @p source, or no value if validation succeeds.
/// Parsing must succeed. Any other exception (a SyntaxError from a malformed test source, or an
/// unexpected InternalError from the validator) propagates and fails the
/// test case without aborting the test binary.
[[nodiscard]] std::optional<DeclarationFailure> declarationFailure(std::string_view source) {
    const Program program = parseSource(source);
    try {
        validateProgram(program);
    } catch (const DeclarationError& error) {
        return DeclarationFailure{error.errorClass(), error.location(), error.what()};
    }
    return std::nullopt;
}

/// Requires that validating @p source fails with a declaration error at @p location with
/// @p message.
void checkDeclarationError(std::string_view source, SourceLocation location,
                           std::string_view message) {
    INFO("source:\n" << source);
    const DeclarationFailure failure = requireValue(declarationFailure(source));
    CHECK(failure.errorClass == ErrorClass::Declaration);
    CHECK(failure.location.line == location.line);
    CHECK(failure.location.column == location.column);
    CHECK(failure.message == message);
}

/// A trailing `main` that does nothing (one line plus its body).
constexpr std::string_view kTrailingMain = "function main():\n    return 0\n";

} // namespace

TEST_CASE("T3-DECL-2 a non-nullable let or const without an initializer fails at the keyword") {
    constexpr std::array<std::string_view, 7> types{"String", "Integer", "Function", "Object",
                                                    "Boolean", "Symbol", "null"};
    for (const std::string_view type : types) {
        DYNAMIC_SECTION("let label: " << type << " in main") {
            checkDeclarationError("function main():\n    let label: " + std::string(type) + "\n",
                                  SourceLocation{2, 5}, kInitializerRequired);
        }
        DYNAMIC_SECTION("let label: " << type << " in an uncalled function") {
            checkDeclarationError("function u(): null:\n    let label: " + std::string(type) +
                                      "\n" + std::string(kTrailingMain),
                                  SourceLocation{2, 5}, kInitializerRequired);
        }
    }
    SECTION("const c: Integer in main") {
        checkDeclarationError("function main():\n    const c: Integer\n", SourceLocation{2, 5},
                              kInitializerRequired);
    }
    SECTION("const c: Integer in an uncalled function") {
        checkDeclarationError("function u(): null:\n    const c: Integer\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 5}, kInitializerRequired);
    }
}

TEST_CASE("T3-DECL-3 a same-scope duplicate of any kinds fails at the second name (D19)") {
    SECTION("let/let") {
        checkDeclarationError("function main():\n    let a: Integer = 1\n    let a: Integer = 2\n",
                              SourceLocation{3, 9}, kDuplicateDeclaration);
    }
    SECTION("let/const") {
        checkDeclarationError(
            "function main():\n    let a: Integer = 1\n    const a: Integer = 2\n",
            SourceLocation{3, 11}, kDuplicateDeclaration);
    }
    SECTION("const/symbol") {
        checkDeclarationError("function main():\n    const a: Integer = 1\n    symbol a\n",
                              SourceLocation{3, 12}, kDuplicateDeclaration);
    }
    SECTION("symbol/let") {
        checkDeclarationError("function main():\n    symbol a\n    let a: Integer = 1\n",
                              SourceLocation{3, 9}, kDuplicateDeclaration);
    }
    SECTION("parameter/let") {
        checkDeclarationError("function f(a: Integer): null:\n    let a: Integer = 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 9}, kDuplicateDeclaration);
    }
    SECTION("parameter/symbol") {
        checkDeclarationError("function f(a: Integer): null:\n    symbol a\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 12}, kDuplicateDeclaration);
    }
    SECTION("module function/const") {
        checkDeclarationError("function a(): null:\n    pass\nconst a: Integer = 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 7}, kDuplicateDeclaration);
    }
    SECTION("module const/function") {
        checkDeclarationError("const a: Integer = 1\nfunction a(): null:\n    pass\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 10}, kDuplicateDeclaration);
    }
    SECTION("module const/symbol") {
        checkDeclarationError("const a: Integer = 1\nsymbol a\n" + std::string(kTrailingMain),
                              SourceLocation{2, 8}, kDuplicateDeclaration);
    }
    SECTION("module symbol/const") {
        checkDeclarationError("symbol a\nconst a: Integer = 1\n" + std::string(kTrailingMain),
                              SourceLocation{2, 7}, kDuplicateDeclaration);
    }
    SECTION("module symbol/function") {
        checkDeclarationError("symbol a\nfunction a(): null:\n    pass\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 10}, kDuplicateDeclaration);
    }
    SECTION("module function/symbol") {
        checkDeclarationError("function a(): null:\n    pass\nsymbol a\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 8}, kDuplicateDeclaration);
    }
}

TEST_CASE("T3-DECL-4 a use or assignment before the declaration fails at the use") {
    SECTION("echo(x) before let x") {
        checkDeclarationError("function main():\n    echo(x)\n    let x: String = \"a\"\n",
                              SourceLocation{2, 10}, kUsedBeforeDeclaration);
    }
    SECTION("x = \"a\" before let x: ?String") {
        checkDeclarationError("function main():\n    x = \"a\"\n    let x: ?String\n",
                              SourceLocation{2, 5}, kUsedBeforeDeclaration);
    }
    SECTION("own initializer") {
        checkDeclarationError("function main():\n    let x: Integer = x\n", SourceLocation{2, 22},
                              kUsedBeforeDeclaration);
    }
}

TEST_CASE("T3-DECL-5 main as a let, const, or symbol name or as an assignment target fails") {
    SECTION("let main") {
        checkDeclarationError("function main():\n    let main: Integer = 1\n", SourceLocation{2, 9},
                              kMainName);
    }
    SECTION("const main") {
        checkDeclarationError("function main():\n    const main: ?Integer\n",
                              SourceLocation{2, 11}, kMainName);
    }
    SECTION("symbol main") {
        checkDeclarationError("function main():\n    symbol main\n", SourceLocation{2, 12},
                              kMainName);
    }
    SECTION("main = 1") {
        checkDeclarationError("function main():\n    main = 1\n", SourceLocation{2, 5}, kMainName);
    }
}

TEST_CASE("T3-DECL-5 a module-level const or symbol named main fails at the name") {
    SECTION("const main without a main function") {
        checkDeclarationError("const main: Integer = 1\n", SourceLocation{1, 7}, kMainName);
    }
    SECTION("const main before the main function") {
        checkDeclarationError("const main: ?Integer\n" + std::string(kTrailingMain),
                              SourceLocation{1, 7}, kMainName);
    }
    SECTION("const main after the main function") {
        checkDeclarationError(std::string(kTrailingMain) + "const main: Integer = 1\n",
                              SourceLocation{3, 7}, kMainName);
    }
    SECTION("symbol main without a main function") {
        checkDeclarationError("symbol main\n", SourceLocation{1, 8}, kMainName);
    }
    SECTION("symbol main before the main function") {
        checkDeclarationError("symbol main\n" + std::string(kTrailingMain), SourceLocation{1, 8},
                              kMainName);
    }
    SECTION("symbol main after the main function") {
        checkDeclarationError(std::string(kTrailingMain) + "symbol main\n", SourceLocation{3, 8},
                              kMainName);
    }
}

TEST_CASE("T3-SCOPE-1 a parameter named like a module function fails at the parameter") {
    SECTION("existing fixture decl_2_parameter_named_like_function") {
        checkDeclarationError("function g(): null:\n    pass\nfunction f(g: Integer): null:\n"
                              "    pass\nfunction main():\n    pass\n",
                              SourceLocation{3, 12}, kModuleLevelName);
    }
    SECTION("the function's own name") {
        checkDeclarationError("function f(f: Integer): Integer:\n    return f\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 12}, kModuleLevelName);
    }
}

TEST_CASE("T3-SCOPE-2 every function-scope kind fails against every module-level kind") {
    const std::string moduleItems =
        "function g(): null:\n    pass\nconst k: Integer = 1\nsymbol s\n"; // lines 1-4
    constexpr std::array<std::string_view, 3> names{"g", "k", "s"};
    for (const std::string_view nameView : names) {
        const std::string name(nameView);
        struct Case {
            std::string label;
            std::string function; // starts on line 5
            std::string call;
            SourceLocation location;
        };
        const std::array<Case, 4> cases{
            Case{"parameter " + name,
                 "function u(" + name + ": Integer): null:\n    pass\n", "u(1)",
                 SourceLocation{5, 12}},
            Case{"let " + name, "function u(): null:\n    let " + name + ": Integer = 1\n", "u()",
                 SourceLocation{6, 9}},
            Case{"const " + name, "function u(): null:\n    const " + name + ": ?String\n", "u()",
                 SourceLocation{6, 11}},
            Case{"symbol " + name, "function u(): null:\n    symbol " + name + "\n", "u()",
                 SourceLocation{6, 12}},
        };
        for (const Case& entry : cases) {
            DYNAMIC_SECTION(entry.label << " in an uncalled function") {
                checkDeclarationError(moduleItems + entry.function + std::string(kTrailingMain),
                                      entry.location, kModuleLevelName);
            }
            DYNAMIC_SECTION(entry.label << " in a called function") {
                checkDeclarationError(moduleItems + entry.function + "function main():\n    " +
                                          entry.call + "\n",
                                      entry.location, kModuleLevelName);
            }
        }
    }
}

TEST_CASE("T3-SCOPE-3 the module-level name rule is independent of declaration order") {
    SECTION("let limit before module const limit") {
        checkDeclarationError("function f(): null:\n    let limit: Integer = 5\n"
                              "const limit: Integer = 10\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 9}, kModuleLevelName);
    }
    SECTION("parameter tag before module symbol tag") {
        checkDeclarationError("function f(tag: Symbol): null:\n    pass\nsymbol tag\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 12}, kModuleLevelName);
    }
    SECTION("symbol h before module function h") {
        checkDeclarationError("function f(): null:\n    symbol h\nfunction h(): null:\n    pass\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 12}, kModuleLevelName);
    }
}

TEST_CASE("T3-SCOPE-4 function-scope names are checked before the body") {
    SECTION("name error at the let x, not a type error at the earlier use") {
        checkDeclarationError("const x: String = \"a\"\nfunction f(): null:\n"
                              "    let y: Integer = x\n    let x: Integer = 2\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{4, 9}, kModuleLevelName);
    }
    SECTION("no module-level z: used before declaration at the first z") {
        checkDeclarationError("function main():\n    echo(z)\n    let z: String = \"a\"\n",
                              SourceLocation{2, 10}, kUsedBeforeDeclaration);
    }
}

TEST_CASE("T3-SCOPE-5 function-scope names are checked main, then duplicate, then module-level") {
    SECTION("parameter named main keeps the existing main error") {
        checkDeclarationError("function f(main: Integer): null:\n    pass\nfunction main():\n"
                              "    pass\n",
                              SourceLocation{1, 12}, kMainName);
    }
    SECTION("two parameters named like a module function fail at the first") {
        checkDeclarationError("function g(): null:\n    pass\n"
                              "function f(g: Integer, g: Integer): null:\n    pass\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 12}, kModuleLevelName);
    }
    SECTION("parameter p and let p fail as a duplicate at the let name") {
        checkDeclarationError("function f(p: Integer): null:\n    let p: Integer = 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 9}, kDuplicateDeclaration);
    }
}

TEST_CASE("T3-SCOPE-6 D19 duplicates still apply within each scope") {
    SECTION("parameter and let in one function") {
        checkDeclarationError("function f(n: Integer): null:\n    let n: Integer = 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 9}, kDuplicateDeclaration);
    }
    SECTION("module const and module function") {
        checkDeclarationError("const n: Integer = 1\nfunction n(): null:\n    pass\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 10}, kDuplicateDeclaration);
    }
}

TEST_CASE("T3-SCOPE-7 different functions may reuse local names; module names stay visible") {
    CHECK_NOTHROW(parseAndValidate("function a(): Integer:\n    let n: Integer = 1\n    return n\n"
                                   "function b(n: Integer): Integer:\n    return n\n"
                                   "function main():\n    return a()\n"));
    CHECK_NOTHROW(parseAndValidate("function l(): Integer:\n    return limit\n"
                                   "const limit: Integer = 10\n"
                                   "function main():\n    return l()\n"));
}

TEST_CASE("T3-MOD-2 a function declared before a module constant may use it (DA1 c)") {
    CHECK_NOTHROW(parseAndValidate("function show(): null:\n    echo(typeof(k))\n"
                                   "const k: Integer = 1\n"
                                   "function main():\n    show()\n"));
}

TEST_CASE("T3-MOD-3 a module-level initializer may not use a later or its own name") {
    SECTION("later constant") {
        checkDeclarationError("const a: Integer = b\nconst b: Integer = 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 20}, kUsedBeforeDeclaration);
    }
    SECTION("own name") {
        checkDeclarationError("const a: Integer = a\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kUsedBeforeDeclaration);
    }
}

TEST_CASE("T3-MOD-4 calls, pseudo-calls, and function names are not allowed in module "
          "initializers") {
    const std::string functions = "function f(): Integer:\n    return 1\n"
                                  "function helper(): Integer:\n    return 1\n" +
                                  std::string(kTrailingMain);
    SECTION("call") {
        checkDeclarationError("const a: Integer = f()\n" + functions, SourceLocation{1, 20},
                              kNotAllowedInModuleInitializer);
    }
    SECTION("echo") {
        checkDeclarationError("const s: null = echo(\"x\")\n" + functions, SourceLocation{1, 17},
                              kNotAllowedInModuleInitializer);
    }
    SECTION("typeof") {
        checkDeclarationError("const t: String = typeof(1)\n" + functions,
                              SourceLocation{1, 19}, kNotAllowedInModuleInitializer);
    }
    SECTION("function name as a value") {
        checkDeclarationError("const h: Function = helper\n" + functions, SourceLocation{1, 21},
                              kNotAllowedInModuleInitializer);
    }
    SECTION("call as an equality operand") {
        checkDeclarationError("const b: Boolean = f() == 1\n" + functions,
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
    }
}

TEST_CASE("T3-MOD-5 a function may not assign to a module-level constant") {
    const std::string moduleItems = "const n: ?String\nconst k: Integer = 1\n"; // lines 1-2
    constexpr std::array<std::string_view, 2> assignments{"n = \"a\"", "k = 2"};
    for (const std::string_view assignment : assignments) {
        const std::string function =
            "function w(): null:\n    " + std::string(assignment) + "\n"; // target at 4:5
        DYNAMIC_SECTION(assignment << " in an uncalled function") {
            checkDeclarationError(moduleItems + function + std::string(kTrailingMain),
                                  SourceLocation{4, 5}, kCannotAssignConstant);
        }
        DYNAMIC_SECTION(assignment << " in a called function") {
            checkDeclarationError(moduleItems + function + "function main():\n    w()\n",
                                  SourceLocation{4, 5}, kCannotAssignConstant);
        }
    }
}

TEST_CASE("T3-CONST-1 assignment to a non-nullable constant fails at the target") {
    checkDeclarationError("function main():\n    const k: Integer = 1\n    k = 2\n",
                          SourceLocation{3, 5}, kCannotAssignConstant);
}

TEST_CASE("T3-CONST-2 a nullable constant accepts one non-null write") {
    const std::string body = "function main():\n    const n: ?String\n    echo(typeof(n))\n"
                             "    n = \"a\"\n    echo(n)\n";
    SECTION("one write validates") {
        CHECK_NOTHROW(parseAndValidate(body));
    }
    SECTION("a second write fails at the second target") {
        checkDeclarationError(body + "    n = \"b\"\n", SourceLocation{6, 5},
                              kCannotAssignConstant);
    }
}

TEST_CASE("T3-CONST-4 a nullable constant with a non-null initializer is already assigned") {
    checkDeclarationError("function main():\n    const n: ?String = \"x\"\n    n = \"y\"\n",
                          SourceLocation{3, 5}, kCannotAssignConstant);
}

TEST_CASE("T3-CONST-11 a null-typed constant validates and cannot be assigned") {
    const std::string body = "function main():\n    const z: null = null\n";
    SECTION("declaration validates") {
        CHECK_NOTHROW(parseAndValidate(body));
    }
    SECTION("a later z = null fails at the target") {
        checkDeclarationError(body + "    z = null\n", SourceLocation{3, 5},
                              kCannotAssignConstant);
    }
}

TEST_CASE("T3-ASSIGN-5 assignment to a non-assignable name fails at the target") {
    SECTION("undefined name") {
        checkDeclarationError("function main():\n    nope = 1\n", SourceLocation{2, 5},
                              kUndefinedIdentifier);
    }
    SECTION("module function name") {
        checkDeclarationError("function helper(): null:\n    pass\nfunction main():\n"
                              "    helper = 1\n",
                              SourceLocation{4, 5}, kCannotAssignName);
    }
    SECTION("module-level symbol") {
        checkDeclarationError("symbol s\nfunction main():\n    s = 1\n", SourceLocation{3, 5},
                              kCannotAssignName);
    }
    SECTION("main") {
        checkDeclarationError("function main():\n    main = 1\n", SourceLocation{2, 5}, kMainName);
    }
}

TEST_CASE("T3-SYM-5 assignment to a symbol fails at the target (D14)") {
    SECTION("sym = 1") {
        checkDeclarationError("function main():\n    symbol sym\n    sym = 1\n",
                              SourceLocation{3, 5}, kCannotAssignName);
    }
    SECTION("sym = sym") {
        checkDeclarationError("function main():\n    symbol sym\n    sym = sym\n",
                              SourceLocation{3, 5}, kCannotAssignName);
    }
}

namespace {

// Plan 0003 §5.3 static-type messages (task 7).
constexpr std::string_view kTypeMismatch = "type mismatch";
constexpr std::string_view kNullableForNonNullable = "nullable value for non-nullable target";
constexpr std::string_view kConstantNotNull = "constant value must not be null";
constexpr std::string_view kNotOperandBoolean = "operand of ! must be Boolean";
constexpr std::string_view kSymbolNotAllowed = "symbol not allowed here";

/// A source line under test, the expected column of its error, and a section name.
struct StaticCase {
    std::string_view name;
    std::string_view line;
    std::size_t column;
};

} // namespace

TEST_CASE("T3-ARCH-7 validateProgram returns nothing and writes no artifact (AD1)") {
    static_assert(std::is_same_v<decltype(&validateProgram), void (*)(const Program&)>);
    SUCCEED();
}

TEST_CASE("T3-DECL-6 a static type disjoint from the declared type fails at the initializer") {
    const std::string prefix = "function f(): Integer:\n    return 1\nfunction main():\n";
    constexpr std::array<StaticCase, 6> cases{{
        {"String to Integer", "    let x: Integer = \"a\"", 22},
        {"null to Integer", "    let x: Integer = null", 22},
        {"Integer to Boolean", "    let b: Boolean = 1", 22},
        {"null to Object", "    let o: Object = null", 21},
        {"Integer call to String", "    let s: String = f()", 21},
        {"Boolean to Integer", "    let i: Integer = true", 22},
    }};
    for (const StaticCase& item : cases) {
        DYNAMIC_SECTION(item.name) {
            checkDeclarationError(prefix + std::string(item.line) + "\n",
                                  SourceLocation{4, item.column}, kTypeMismatch);
        }
    }
}

TEST_CASE("T3-DECL-7 accepted subtypes validate") {
    const std::string prefix = "function helper(): null:\n    pass\nfunction main():\n";
    SECTION("Integer to Object") {
        CHECK_NOTHROW(parseAndValidate(prefix + "    let o: Object = 1\n"));
    }
    SECTION("Boolean to ?Object") {
        CHECK_NOTHROW(parseAndValidate(prefix + "    let o: ?Object = true\n"));
    }
    SECTION("function name to Function") {
        CHECK_NOTHROW(parseAndValidate(prefix + "    let f2: Function = helper\n"));
    }
    SECTION("equality to Boolean") {
        CHECK_NOTHROW(parseAndValidate(prefix + "    let b: Boolean = 1 == 2\n"));
    }
}

TEST_CASE("T3-DECL-9 a nullable value for a non-nullable target fails at the right-hand side") {
    // Lines 1-5; the statement under test starts on line 6.
    const std::string prefix = "function q(): ?Integer:\n    return null\n"
                               "function r(): ?Object:\n    return null\n"
                               "function t(n: ?String, p: Integer): null:\n";
    struct NullableCase {
        std::string_view name;
        std::string_view body;
        SourceLocation location;
    };
    constexpr std::array<NullableCase, 6> cases{{
        {"let Integer from ?Integer call", "    let i: Integer = q()\n", {6, 22}},
        {"const Integer from ?Integer call", "    const k: Integer = q()\n", {6, 24}},
        {"let Object from ?Object call", "    let o: Object = r()\n", {6, 21}},
        {"let Object from ?String parameter", "    let o: Object = n\n", {6, 21}},
        {"assignment to Integer let", "    let x: Integer = 1\n    x = q()\n", {7, 9}},
        {"assignment to Integer parameter", "    p = q()\n", {6, 9}},
    }};
    for (const NullableCase& item : cases) {
        DYNAMIC_SECTION(item.name << " in a called function") {
            checkDeclarationError(prefix + std::string(item.body) +
                                      "function main():\n    t(null, 1)\n",
                                  item.location, kNullableForNonNullable);
        }
        DYNAMIC_SECTION(item.name << " in an uncalled function") {
            checkDeclarationError(prefix + std::string(item.body) + std::string(kTrailingMain),
                                  item.location, kNullableForNonNullable);
        }
    }
    SECTION("nullable targets validate") {
        CHECK_NOTHROW(parseAndValidate(prefix + "    let j: ?Integer = q()\n" +
                                       "    let o: ?Object = n\n" + std::string(kTrailingMain)));
    }
    SECTION("a call through a Function parameter is dynamic and validates") {
        CHECK_NOTHROW(parseAndValidate("function h(g: Function): null:\n"
                                       "    let i: Integer = g()\n" +
                                       std::string(kTrailingMain)));
    }
}

TEST_CASE("T3-CONST-5 null written to a nullable constant fails (D8, DR-4)") {
    SECTION("unassigned constant: at null") {
        checkDeclarationError("function main():\n    const n: ?String\n    n = null\n",
                              SourceLocation{3, 9}, kConstantNotNull);
    }
    SECTION("after an assignment: at the target (DR-4)") {
        checkDeclarationError(
            "function main():\n    const n: ?String\n    n = \"a\"\n    n = null\n",
            SourceLocation{4, 5}, kCannotAssignConstant);
    }
}

TEST_CASE("T3-CONST-6 a statically nullable constant write fails at the right-hand side (D15)") {
    // Lines 1-5; the statement under test starts on line 6.
    const std::string prefix = "function r(): ?String:\n    return null\n"
                               "function e(): null:\n    pass\n"
                               "function t(p: Object): null:\n";
    const std::string declaration = "    const n: ?String\n"; // line 6
    constexpr std::array<StaticCase, 3> writes{{
        {"?String call", "    n = r()", 9},
        {"null call", "    n = e()", 9},
        {"echo", "    n = echo(\"x\")", 9},
    }};
    for (const StaticCase& item : writes) {
        DYNAMIC_SECTION(item.name) {
            checkDeclarationError(prefix + declaration + std::string(item.line) + "\n" +
                                      std::string(kTrailingMain),
                                  SourceLocation{7, item.column}, kConstantNotNull);
        }
    }
    SECTION("initializer from a ?String call") {
        checkDeclarationError(prefix + "    const m: ?String = r()\n" + std::string(kTrailingMain),
                              SourceLocation{6, 24}, kConstantNotNull);
    }
    SECTION("an Object parameter validates") {
        CHECK_NOTHROW(
            parseAndValidate(prefix + declaration + "    n = p\n" + std::string(kTrailingMain)));
    }
}

TEST_CASE("T3-ASSIGN-3 a disjoint assignment fails at the right-hand side") {
    SECTION("String to Integer") {
        checkDeclarationError("function main():\n    let x: Integer = 1\n    x = \"a\"\n",
                              SourceLocation{3, 9}, kTypeMismatch);
    }
    SECTION("Integer to Boolean") {
        checkDeclarationError("function main():\n    let b: Boolean = true\n    b = 1\n",
                              SourceLocation{3, 9}, kTypeMismatch);
    }
}

TEST_CASE("T3-ASSIGN-7 parameters are assignable and statically checked (DA2)") {
    SECTION("assignment to a String parameter validates") {
        CHECK_NOTHROW(parseAndValidate("function f(p: String): String:\n    p = \"b\"\n"
                                       "    return p\n"
                                       "function main():\n    let s: String = \"a\"\n"
                                       "    f(s)\n    echo(s)\n"));
    }
    SECTION("null to a ?String parameter validates") {
        CHECK_NOTHROW(parseAndValidate("function f(p: ?String): null:\n    p = null\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("Integer to a String parameter") {
        checkDeclarationError("function f(p: String): null:\n    p = 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 9}, kTypeMismatch);
    }
    SECTION("null to a String parameter") {
        checkDeclarationError("function f(p: String): null:\n    p = null\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 9}, kTypeMismatch);
    }
    SECTION("an Object value to a String parameter validates") {
        CHECK_NOTHROW(parseAndValidate("function f(p: String, o: Object): null:\n    p = o\n" +
                                       std::string(kTrailingMain)));
    }
}

TEST_CASE("T3-SYM-3 a bare symbol to an Object target fails at the name (D17)") {
    const std::string prefix = "symbol philiosIsRad\nfunction main():\n";
    SECTION("Object") {
        checkDeclarationError(prefix + "    let o: Object = philiosIsRad\n",
                              SourceLocation{3, 21}, kSymbolNotAllowed);
    }
    SECTION("?Object") {
        checkDeclarationError(prefix + "    let o: ?Object = philiosIsRad\n",
                              SourceLocation{3, 22}, kSymbolNotAllowed);
    }
    SECTION("a Symbol variable widens to Object") {
        CHECK_NOTHROW(parseAndValidate(prefix + "    let s: Symbol = philiosIsRad\n"
                                                "    let o: Object = s\n"
                                                "    echo(typeof(o))\n"));
    }
}

TEST_CASE("T3-SYM-4 a bare symbol outside the allowed contexts fails at the name (D18)") {
    // Lines 1-4; the statement under test is on line 5.
    const std::string prefix = "function f(x: Object): null:\n    pass\n"
                               "function main():\n    symbol sym\n";
    constexpr std::array<StaticCase, 5> cases{{
        {"echo argument", "    echo(sym)", 10},
        {"typeof argument", "    typeof(sym)", 12},
        {"call argument", "    f(sym)", 7},
        {"callee", "    sym()", 5},
        {"Integer initializer", "    let i: Integer = sym", 22},
    }};
    for (const StaticCase& item : cases) {
        DYNAMIC_SECTION(item.name) {
            checkDeclarationError(prefix + std::string(item.line) + "\n",
                                  SourceLocation{5, item.column}, kSymbolNotAllowed);
        }
    }
    SECTION("return value in a Symbol function") {
        checkDeclarationError("function g(): Symbol:\n    symbol sym\n    return sym\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 12}, kSymbolNotAllowed);
    }
    SECTION("operand of !") {
        // The §5.3 `!` row names a bare-symbol operand explicitly.
        checkDeclarationError(prefix + "    let b: Boolean = !sym\n", SourceLocation{5, 23},
                              kNotOperandBoolean);
    }
}

TEST_CASE("T3-OP-2 a non-Boolean or nullable ! operand fails at the operand") {
    // Lines 1-6; the statement under test is on line 7.
    const std::string prefix = "function f(): ?Boolean:\n    return null\n"
                               "function g(): Integer:\n    return 1\n"
                               "function t(p: ?Boolean, o: ?Object): null:\n    symbol sym\n";
    constexpr std::array<std::string_view, 9> operands{"1", "\"a\"", "null", "-1", "f()",
                                                       "p", "o", "g()", "sym"};
    for (const std::string_view operand : operands) {
        const std::string source =
            prefix + "    let b: Boolean = !" + std::string(operand) + "\n"; // operand at 7:23
        DYNAMIC_SECTION("!" << operand << " in a called function") {
            checkDeclarationError(source + "function main():\n    t(null, null)\n",
                                  SourceLocation{7, 23}, kNotOperandBoolean);
        }
        DYNAMIC_SECTION("!" << operand << " in an uncalled function") {
            checkDeclarationError(source + std::string(kTrailingMain), SourceLocation{7, 23},
                                  kNotOperandBoolean);
        }
    }
}

TEST_CASE("T3-LEX-5 !-1 is a declaration error at the negative literal") {
    checkDeclarationError("function main():\n    let b: Boolean = !-1\n", SourceLocation{2, 23},
                          kNotOperandBoolean);
}

TEST_CASE("T3-EQ-2 equality of differently typed operands passes validation") {
    constexpr std::array<std::string_view, 5> pairs{
        {"1 OP \"1\"", "null OP 0", "true OP 1", "\"\" OP null", "helper OP 1"}};
    constexpr std::array<std::string_view, 2> operators{"==", "!="};
    for (const std::string_view pair : pairs) {
        for (const std::string_view op : operators) {
            std::string expression(pair);
            expression.replace(expression.find("OP"), 2, op);
            DYNAMIC_SECTION(expression) {
                CHECK_NOTHROW(parseAndValidate("function helper(): null:\n    pass\n"
                                               "function main():\n    let b: Boolean = " +
                                               expression + "\n"));
            }
        }
    }
}

TEST_CASE("T3-MOD-9 static checks apply to module-level initializers") {
    SECTION("type mismatch") {
        checkDeclarationError("const x: Integer = \"a\"\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kTypeMismatch);
    }
    SECTION("bare symbol to Object") {
        checkDeclarationError("symbol s\nconst o: Object = s\n" + std::string(kTrailingMain),
                              SourceLocation{2, 19}, kSymbolNotAllowed);
    }
    SECTION("! operand") {
        checkDeclarationError("const b: Boolean = !1\n" + std::string(kTrailingMain),
                              SourceLocation{1, 21}, kNotOperandBoolean);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 2: `Float` and `?Float` in the plan 0003 section 4.10 static checks (plan 0004
// sections 4.3 and 5.3; CH1; T4-FLT-LEX-2 `let a: Float = 1`, T4-FLT-TYPE-1 and T4-FLT-TYPE-2
// parts without a Float value).
// No Float literal exists until task 3, so Float static types come from declarations.
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-FLT-LEX-2 T4-FLT-TYPE-2 an Integer for a Float target is a type mismatch") {
    SECTION("let a: Float = 1 in main") {
        checkDeclarationError("function main():\n    let a: Float = 1\n", SourceLocation{2, 20},
                              kTypeMismatch);
    }
    SECTION("let f: Float = 1 in an uncalled function") {
        checkDeclarationError("function u(): null:\n    let f: Float = 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 20}, kTypeMismatch);
    }
    SECTION("let f: ?Float = 1") {
        checkDeclarationError("function main():\n    let f: ?Float = 1\n", SourceLocation{2, 21},
                              kTypeMismatch);
    }
    SECTION("const c: Float = 1 in a function") {
        checkDeclarationError("function main():\n    const c: Float = 1\n",
                              SourceLocation{2, 22}, kTypeMismatch);
    }
    SECTION("module-level const c: Float = 1") {
        checkDeclarationError("const c: Float = 1\n" + std::string(kTrailingMain),
                              SourceLocation{1, 18}, kTypeMismatch);
    }
    SECTION("an Integer call result for a Float target") {
        checkDeclarationError("function i(): Integer:\n    return 1\nfunction main():\n"
                              "    let f: Float = i()\n",
                              SourceLocation{4, 20}, kTypeMismatch);
    }
    SECTION("assignment of an Integer to a Float parameter") {
        checkDeclarationError("function f(p: Float): null:\n    p = 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 9}, kTypeMismatch);
    }
}

TEST_CASE("T4-FLT-TYPE-2 Float and other disjoint static types are type mismatches") {
    // A Float parameter has static type Float; no implicit conversion in either direction.
    const std::string prefix = "function f(p: Float, n: ?Float): null:\n";
    constexpr std::array<StaticCase, 6> cases{{
        {"Float to Integer", "    let i: Integer = p", 22},
        {"Float to ?Integer", "    let i: ?Integer = p", 23},
        {"Float to String", "    let s: String = p", 21},
        {"Float to Boolean", "    let b: Boolean = p", 22},
        {"String to Float", "    let x: Float = \"a\"", 20},
        {"Boolean to ?Float", "    let x: ?Float = true", 21},
    }};
    for (const StaticCase& item : cases) {
        DYNAMIC_SECTION(item.name) {
            checkDeclarationError(prefix + std::string(item.line) + "\n" +
                                      std::string(kTrailingMain),
                                  SourceLocation{2, item.column}, kTypeMismatch);
        }
    }
    SECTION("null to Float") {
        checkDeclarationError("function main():\n    let x: Float = null\n",
                              SourceLocation{2, 20}, kTypeMismatch);
    }
    SECTION("?Float to Float is a nullable value for a non-nullable target") {
        checkDeclarationError(prefix + "    let x: Float = n\n" + std::string(kTrailingMain),
                              SourceLocation{2, 20}, kNullableForNonNullable);
    }
    SECTION("! of a Float operand") {
        checkDeclarationError(prefix + "    let b: Boolean = !p\n" + std::string(kTrailingMain),
                              SourceLocation{2, 23}, kNotOperandBoolean);
    }
}

TEST_CASE("T4-FLT-TYPE-1 Float and ?Float declarations without a Float value validate") {
    SECTION("let n: ?Float = null") {
        CHECK_NOTHROW(parseAndValidate("function main():\n    let n: ?Float = null\n"));
    }
    SECTION("let n: ?Float without an initializer") {
        CHECK_NOTHROW(parseAndValidate("function main():\n    let n: ?Float\n"));
    }
    SECTION("a Float parameter and a Float return type") {
        CHECK_NOTHROW(parseAndValidate("function f(x: Float): Float:\n    return x\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("a ?Float parameter and a ?Float return type") {
        CHECK_NOTHROW(parseAndValidate("function f(x: ?Float): ?Float:\n    return x\n"
                                       "function g(): ?Float:\n    return null\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("Float values flow to Float, ?Float, Object, and ?Object targets") {
        CHECK_NOTHROW(parseAndValidate("function f(p: Float): null:\n"
                                       "    let a: Float = p\n"
                                       "    let b: ?Float = p\n"
                                       "    let o: Object = p\n"
                                       "    let q: ?Object = p\n"
                                       "    const c: Float = p\n"
                                       "    p = a\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("a Float call result for a Float target") {
        CHECK_NOTHROW(parseAndValidate("function g(x: Float): Float:\n    return x\n"
                                       "function f(p: Float): null:\n    let a: Float = g(p)\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("let f: Float = o with o: Object is checked at runtime") {
        CHECK_NOTHROW(parseAndValidate("function main():\n    let o: Object = 1\n"
                                       "    let f: Float = o\n"));
    }
    SECTION("module-level const n: ?Float without an initializer") {
        CHECK_NOTHROW(parseAndValidate("const n: ?Float\n" + std::string(kTrailingMain)));
    }
    SECTION("equality of Float operands with other types passes validation") {
        CHECK_NOTHROW(parseAndValidate("function f(p: Float): Boolean:\n    return p == 1\n" +
                                       std::string(kTrailingMain)));
    }
}

TEST_CASE("T4-FLT-TYPE-2 calls and returns with Float types are checked at runtime") {
    // Plan 0003 section 4.10 checks `let`, `const`, and assignment only; arguments and returns
    // are the runtime ArgumentType and ReturnType errors (evaluate_test.cpp and CLI cases).
    SECTION("g(x: Float) called with 1") {
        CHECK_NOTHROW(parseAndValidate("function g(x: Float): null:\n    pass\n"
                                       "function main():\n    g(1)\n"));
    }
    SECTION("a : Float function returning 1") {
        CHECK_NOTHROW(parseAndValidate("function f(): Float:\n    return 1\n"
                                       "function main():\n    f()\n"));
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 3: the static type of a `Float` literal is `Float` (sections 4.3, 5.3; P1-T7;
// T4-FLT-TYPE-1 and T4-FLT-TYPE-2 literal parts, T4-FLT-LEX-1 module-level `const PI`, and
// T4-FLT-LEX-10 `!-1.5`), in function bodies and in module-level initializers.
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-FLT-TYPE-2 a Float literal for a non-Float target is a type mismatch") {
    SECTION("let i: Integer = 1.0") {
        checkDeclarationError("function main():\n    let i: Integer = 1.0\n",
                              SourceLocation{2, 22}, kTypeMismatch);
    }
    constexpr std::array<StaticCase, 7> cases{{
        {"negative literal to Integer", "    let i: Integer = -1.5", 22},
        {"to ?Integer", "    let i: ?Integer = 1.5", 23},
        {"to String", "    let s: String = 1.5", 21},
        {"to Boolean", "    let b: Boolean = 0.0", 22},
        {"to Symbol", "    let s: Symbol = 1.5", 21},
        {"to null", "    let n: null = 1.5", 19},
        {"const to Integer", "    const c: Integer = 1.0", 24},
    }};
    for (const StaticCase& item : cases) {
        DYNAMIC_SECTION(item.name) {
            checkDeclarationError("function u(): null:\n" + std::string(item.line) + "\n" +
                                      std::string(kTrailingMain),
                                  SourceLocation{2, item.column}, kTypeMismatch);
        }
    }
    SECTION("assignment of a Float literal to an Integer variable") {
        checkDeclarationError("function main():\n    let i: Integer = 1\n    i = 2.5\n",
                              SourceLocation{3, 9}, kTypeMismatch);
    }
    SECTION("module-level const c: Integer = 1.0") {
        checkDeclarationError("const c: Integer = 1.0\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kTypeMismatch);
    }
    SECTION("module-level const s: String = -2.5") {
        checkDeclarationError("const s: String = -2.5\n" + std::string(kTrailingMain),
                              SourceLocation{1, 19}, kTypeMismatch);
    }
}

TEST_CASE("T4-FLT-LEX-10 ! of a Float literal is operand of ! must be Boolean at the literal") {
    SECTION("!-1.5 in a function body") {
        checkDeclarationError("function main():\n    let b: Boolean = !-1.5\n",
                              SourceLocation{2, 23}, kNotOperandBoolean);
    }
    SECTION("!1.5 in a function body") {
        checkDeclarationError("function main():\n    let b: Boolean = !1.5\n",
                              SourceLocation{2, 23}, kNotOperandBoolean);
    }
    SECTION("!-1.5 as a returned expression") {
        checkDeclarationError("function t(): Boolean:\n    return !-1.5\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 13}, kNotOperandBoolean);
    }
    SECTION("!-1.5 in a module-level initializer") {
        checkDeclarationError("const b: Boolean = !-1.5\n" + std::string(kTrailingMain),
                              SourceLocation{1, 21}, kNotOperandBoolean);
    }
}

TEST_CASE("T4-FLT-TYPE-1 Float literals validate for Float, ?Float, Object, and ?Object targets") {
    SECTION("let a: Float = 1.0 and let o: Object = 1.5") {
        CHECK_NOTHROW(parseAndValidate("function main():\n    let a: Float = 1.0\n"
                                       "    let o: Object = 1.5\n"));
    }
    SECTION("the draft's legal declarations") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let a: Float = 1.0\n"
                                       "    let b: Float = 1.1\n"
                                       "    let c: Float = -4.0\n"));
    }
    SECTION("?Float, ?Object, const, and assignment") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let n: ?Float = 0.5\n"
                                       "    let q: ?Object = -1.5\n"
                                       "    const c: Float = 0.0\n"
                                       "    const d: ?Float = 2.5\n"
                                       "    let a: Float = 1.0\n"
                                       "    a = -2.5\n"
                                       "    n = 3.5\n"));
    }
    SECTION("a Float literal returned from Float, ?Float, and Object functions") {
        CHECK_NOTHROW(parseAndValidate("function f(): Float:\n    return 1.5\n"
                                       "function g(): ?Float:\n    return -1.5\n"
                                       "function h(): Object:\n    return 0.0\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("a Float literal argument for a Float parameter") {
        CHECK_NOTHROW(parseAndValidate("function g(x: Float): Float:\n    return x\n"
                                       "function main():\n    g(1.5)\n    g(-1.5)\n"));
    }
    SECTION("typeof and equality with Float literals") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let s: String = typeof(1.5)\n"
                                       "    let e: Boolean = 1.5 == 1.5\n"
                                       "    let m: Boolean = 1 == 1.0\n"
                                       "    let n: Boolean = 1.0 != \"1.0\"\n"));
    }
}

TEST_CASE("T4-FLT-LEX-1 module-level Float constants validate") {
    SECTION("const PI: Float = 3.14159") {
        CHECK_NOTHROW(parseAndValidate("const PI: Float = 3.14159\n" + std::string(kTrailingMain)));
    }
    SECTION("Float, ?Float, Object, and ?Object constants and their use") {
        CHECK_NOTHROW(parseAndValidate("const A: Float = -0.5\n"
                                       "const B: ?Float = 1.5\n"
                                       "const C: Object = 2.5\n"
                                       "const D: ?Object = 3.5\n"
                                       "const E: Boolean = A == -0.5\n"
                                       "function f(): Float:\n    return A\n" +
                                       std::string(kTrailingMain)));
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 6: `round` and `round_banker` (sections 4.7.1, 5.3; P1-T7; T4-RND-I-4,
// T4-RND-A-5, T4-RND-A-6). The static type of both is `Integer`; names in the argument are
// resolved with the existing errors, and the argument's type is left to runtime (DQ-5 b); in a
// module-level initializer either is `not allowed in a module-level initializer` at the keyword
// (DQ-5 a).
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-RND-I-4 round and round_banker have the static type Integer") {
    SECTION("let i: Integer = round(1.5) validates") {
        CHECK_NOTHROW(parseAndValidate("function main():\n    let i: Integer = round(1.5)\n"
                                       "    return i\n"));
    }
    SECTION("let s: String = round(1.5) is type mismatch at round") {
        checkDeclarationError("function main():\n    let s: String = round(1.5)\n",
                              SourceLocation{2, 21}, kTypeMismatch);
    }
    SECTION("let f: Float = round_banker(1.5) is type mismatch at round_banker") {
        checkDeclarationError("function main():\n    let f: Float = round_banker(1.5)\n",
                              SourceLocation{2, 20}, kTypeMismatch);
    }
    constexpr std::array<StaticCase, 6> mismatches{{
        {"round to ?Float", "    let f: ?Float = round(1.5)", 21},
        {"round_banker to String", "    let s: String = round_banker(-2.5)", 21},
        {"round to Boolean", "    let b: Boolean = round(1.5)", 22},
        {"round_banker to Symbol", "    let s: Symbol = round_banker(1.5)", 21},
        {"round to null", "    let n: null = round(1.5)", 19},
        {"const round_banker to Float", "    const c: Float = round_banker(1.5)", 22},
    }};
    for (const StaticCase& item : mismatches) {
        DYNAMIC_SECTION(item.name) {
            checkDeclarationError("function u(): null:\n" + std::string(item.line) + "\n" +
                                      std::string(kTrailingMain),
                                  SourceLocation{2, item.column}, kTypeMismatch);
        }
    }
    SECTION("assignment of round(1.5) to a Float variable is type mismatch at round") {
        checkDeclarationError("function main():\n    let f: Float = 1.0\n    f = round(1.5)\n",
                              SourceLocation{3, 9}, kTypeMismatch);
    }
    SECTION("! of a numeric pseudo-call is operand of ! must be Boolean at the keyword") {
        checkDeclarationError("function main():\n    let b: Boolean = !round(1.5)\n",
                              SourceLocation{2, 23}, kNotOperandBoolean);
    }
    SECTION("Integer, ?Integer, Object, and ?Object targets validate") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let a: Integer = round(1.5)\n"
                                       "    let b: ?Integer = round_banker(2.5)\n"
                                       "    let c: Object = round(-0.5)\n"
                                       "    let d: ?Object = round_banker(0.5)\n"
                                       "    const e: Integer = round(3.5)\n"
                                       "    a = round_banker(4.5)\n"
                                       "    let s: String = typeof(round(1.5))\n"
                                       "    let q: Boolean = round(1.5) == 2\n"
                                       "    return round(2.5)\n"));
    }
    SECTION("statements and arguments") {
        CHECK_NOTHROW(parseAndValidate("function g(x: Integer): Integer:\n    return x\n"
                                       "function main():\n"
                                       "    round(1.5)\n"
                                       "    round_banker(2.5)\n"
                                       "    return g(round(1.5))\n"));
    }
}

TEST_CASE("Plan 0004 numeric pseudo-call arguments are checked at runtime (DQ-5 b)") {
    // The argument's static type is never checked against `Float`, so these validate and fail
    // at runtime with ArgumentType (T4-RND-A-1).
    for (const std::string_view call :
         {"round(1)", "round(null)", "round(\"a\")", "round_banker(true)", "round_banker(-7)",
          "round(round(1.5))", "round(o)", "round_banker(n)"}) {
        INFO("call " << call);
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let o: Object = 1.5\n"
                                       "    let n: ?Float = null\n"
                                       "    return " +
                                       std::string(call) + "\n"));
    }
}

TEST_CASE("T4-RND-A-5 a numeric pseudo-call in a module-level initializer is not allowed") {
    SECTION("const X: Integer = round(1.5)") {
        checkDeclarationError("const X: Integer = round(1.5)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
    }
    SECTION("const Y: Integer = round_banker(1.5)") {
        checkDeclarationError("const Y: Integer = round_banker(1.5)\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
    }
    SECTION("inside an equality, a !, and with a mismatching type") {
        checkDeclarationError("const B: Boolean = 1 == round(1.5)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 25}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const B: Boolean = !round_banker(1.5)\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 21}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const S: String = round(1.5)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 19}, kNotAllowedInModuleInitializer);
    }
    SECTION("with an argument that would itself be a declaration error, the keyword wins") {
        checkDeclarationError("const X: Integer = round(nope)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
    }
}

TEST_CASE("T4-RND-A-6 names inside a numeric pseudo-call argument are validated") {
    SECTION("round(undefinedName) is undefined identifier at the name") {
        checkDeclarationError("function main():\n    return round(undefinedName)\n",
                              SourceLocation{2, 18}, kUndefinedIdentifier);
    }
    SECTION("round(main) is the main error at main") {
        checkDeclarationError("function main():\n    return round(main)\n",
                              SourceLocation{2, 18}, kMainName);
    }
    SECTION("round_banker(undefinedName) and round_banker(main), as statements") {
        checkDeclarationError("function main():\n    round_banker(undefinedName)\n",
                              SourceLocation{2, 18}, kUndefinedIdentifier);
        checkDeclarationError("function main():\n    round_banker(main)\n",
                              SourceLocation{2, 18}, kMainName);
    }
    SECTION("a local used before its declaration") {
        checkDeclarationError("function main():\n    round(x)\n    let x: Float = 1.5\n",
                              SourceLocation{2, 11}, kUsedBeforeDeclaration);
    }
    SECTION("a bare symbol is not allowed as the argument") {
        checkDeclarationError("function main():\n    symbol s\n    return round(s)\n",
                              SourceLocation{3, 18}, kSymbolNotAllowed);
    }
    SECTION("a name nested inside a call in the argument") {
        checkDeclarationError("function f(x: Object): Float:\n    return 1.5\n"
                              "function main():\n    return round(f(nope))\n",
                              SourceLocation{4, 20}, kUndefinedIdentifier);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 8: `round_float` and `round_float_banker` (sections 4.7.1, 4.7.4, 5.3; P1-T7;
// the static parts of T4-RND-F-5; T4-RND-A-5 and T4-RND-A-6 applied to these two words). The
// static type of both is `Float`, with or without `precision`; names in both arguments are
// resolved with the existing errors, and argument types are left to runtime (DQ-5 b); in a
// module-level initializer either is `not allowed in a module-level initializer` at the keyword
// (DQ-5 a).
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-RND-F-5 round_float and round_float_banker have the static type Float") {
    SECTION("let f: Float = round_float(1.5) validates") {
        CHECK_NOTHROW(parseAndValidate("function main():\n    let f: Float = round_float(1.5)\n"
                                       "    return 0\n"));
    }
    SECTION("let i: Integer = round_float(1.5) is type mismatch at round_float") {
        checkDeclarationError("function main():\n    let i: Integer = round_float(1.5)\n",
                              SourceLocation{2, 22}, kTypeMismatch);
    }
    constexpr std::array<StaticCase, 8> mismatches{{
        {"round_float with precision to Integer", "    let i: Integer = round_float(1.5, 2)",
         22},
        {"round_float_banker to Integer", "    let i: Integer = round_float_banker(1.5)", 22},
        {"round_float_banker to ?Integer", "    let i: ?Integer = round_float_banker(1.5, 1)",
         23},
        {"round_float to String", "    let s: String = round_float(1.5)", 21},
        {"round_float_banker to Boolean", "    let b: Boolean = round_float_banker(1.5)", 22},
        {"round_float to Symbol", "    let s: Symbol = round_float(1.5, 0)", 21},
        {"round_float to null", "    let n: null = round_float(1.5)", 19},
        {"const round_float_banker to Integer",
         "    const c: Integer = round_float_banker(2.5, -1)", 24},
    }};
    for (const StaticCase& item : mismatches) {
        DYNAMIC_SECTION(item.name) {
            checkDeclarationError("function u(): null:\n" + std::string(item.line) + "\n" +
                                      std::string(kTrailingMain),
                                  SourceLocation{2, item.column}, kTypeMismatch);
        }
    }
    SECTION("assignment of round_float(1.5) to an Integer variable is type mismatch") {
        checkDeclarationError("function main():\n    let i: Integer = 1\n"
                              "    i = round_float(1.5)\n",
                              SourceLocation{3, 9}, kTypeMismatch);
    }
    SECTION("returning round_float_banker(1.5) from an Integer function is left to runtime") {
        // Plan 0003 section 4.10 checks `let`, `const`, and assignment only; a return value is
        // the runtime ReturnType error (evaluate_test.cpp).
        CHECK_NOTHROW(parseAndValidate("function g(): Integer:\n"
                                       "    return round_float_banker(1.5)\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("! of round_float is operand of ! must be Boolean at the keyword") {
        checkDeclarationError("function main():\n    let b: Boolean = !round_float(1.5)\n",
                              SourceLocation{2, 23}, kNotOperandBoolean);
    }
    SECTION("Float, ?Float, Object, and ?Object targets validate") {
        CHECK_NOTHROW(parseAndValidate("function g(): Float:\n"
                                       "    return round_float_banker(2.5, 0)\n"
                                       "function main():\n"
                                       "    let a: Float = round_float(1.5)\n"
                                       "    let b: ?Float = round_float_banker(2.5, 1)\n"
                                       "    let c: Object = round_float(-0.4)\n"
                                       "    let d: ?Object = round_float_banker(0.5)\n"
                                       "    const e: Float = round_float(3.14159, 2)\n"
                                       "    a = round_float_banker(4.5, -1)\n"
                                       "    let s: String = typeof(round_float(1.5, 1))\n"
                                       "    let q: Boolean = round_float(-0.4) == 0.0\n"
                                       "    return round(round_float(2.5))\n"));
    }
    SECTION("statements and arguments") {
        CHECK_NOTHROW(parseAndValidate("function g(x: Float): Float:\n    return x\n"
                                       "function main():\n"
                                       "    round_float(1.5)\n"
                                       "    round_float_banker(2.5, 1)\n"
                                       "    let f: Float = g(round_float(1.5, round(2.5)))\n"
                                       "    return 0\n"));
    }
}

TEST_CASE("Plan 0004 round_float arguments are checked at runtime (DQ-5 b)") {
    // Neither argument's static type is checked, so these validate and fail at runtime with
    // ArgumentType (T4-RND-A-1, T4-RND-A-2).
    for (const std::string_view call :
         {"round_float(1, 2)", "round_float(1.5, 2.0)", "round_float(1.5, null)",
          "round_float_banker(\"a\", true)", "round_float_banker(1.5, \"2\")",
          "round_float(o, o)", "round_float_banker(n, q)", "round_float(1.5, round_float(1.5))",
          "round_float(round(1.5), 1)"}) {
        INFO("call " << call);
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let o: Object = 1.5\n"
                                       "    let n: ?Float = null\n"
                                       "    let q: ?Integer = null\n"
                                       "    let r: Object = " +
                                       std::string(call) + "\n    return 0\n"));
    }
}

TEST_CASE("T4-RND-A-5 round_float and round_float_banker in a module-level initializer") {
    SECTION("const X: Float = round_float(1.5)") {
        checkDeclarationError("const X: Float = round_float(1.5)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 18}, kNotAllowedInModuleInitializer);
    }
    SECTION("const Y: Float = round_float_banker(1.5, 2)") {
        checkDeclarationError("const Y: Float = round_float_banker(1.5, 2)\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 18}, kNotAllowedInModuleInitializer);
    }
    SECTION("inside an equality and with a mismatching type") {
        checkDeclarationError("const B: Boolean = 1.0 == round_float(1.5)\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 27}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const I: Integer = round_float_banker(1.5)\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
    }
    SECTION("with a precision argument that would itself be a declaration error") {
        checkDeclarationError("const X: Float = round_float(1.5, nope)\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 18}, kNotAllowedInModuleInitializer);
    }
}

TEST_CASE("T4-RND-A-6 names inside both round_float arguments are validated") {
    SECTION("an undefined name as value or as precision") {
        checkDeclarationError("function main():\n    return round_float(undefinedName)\n",
                              SourceLocation{2, 24}, kUndefinedIdentifier);
        checkDeclarationError("function main():\n    return round_float(1.5, undefinedName)\n",
                              SourceLocation{2, 29}, kUndefinedIdentifier);
    }
    SECTION("main as value or as precision") {
        checkDeclarationError("function main():\n    round_float_banker(main)\n",
                              SourceLocation{2, 24}, kMainName);
        checkDeclarationError("function main():\n    round_float_banker(1.5, main)\n",
                              SourceLocation{2, 29}, kMainName);
    }
    SECTION("the value is validated before the precision") {
        checkDeclarationError("function main():\n    round_float(first, second)\n",
                              SourceLocation{2, 17}, kUndefinedIdentifier);
    }
    SECTION("a local used before its declaration, as precision") {
        checkDeclarationError("function main():\n    round_float(1.5, p)\n    let p: Integer = 1\n",
                              SourceLocation{2, 22}, kUsedBeforeDeclaration);
    }
    SECTION("a bare symbol is not allowed as either argument") {
        checkDeclarationError("function main():\n    symbol s\n    return round_float(s)\n",
                              SourceLocation{3, 24}, kSymbolNotAllowed);
        checkDeclarationError("function main():\n    symbol s\n    return round_float(1.5, s)\n",
                              SourceLocation{3, 29}, kSymbolNotAllowed);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 11 (sections 4.8.8, 5.3; DQ-15; T4-GRP-3): groups make no AST node, so the
// validator sees the inner expression and reports at its location, as if the parentheses were
// absent. Groups are allowed in a module-level initializer; a pseudo-call inside one is not.
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-GRP-3 const P: Integer = (round(1.5)) is not allowed at round") {
    checkDeclarationError("const P: Integer = (round(1.5))\n" + std::string(kTrailingMain),
                          SourceLocation{1, 21}, kNotAllowedInModuleInitializer);
    checkDeclarationError("const Q: Integer = ((f()))\n" + std::string(kTrailingMain),
                          SourceLocation{1, 22}, kNotAllowedInModuleInitializer);
}

TEST_CASE("Plan 0004 groups are transparent to static checks (DQ-15)") {
    SECTION("module-level initializers with groups validate") {
        CHECK_NOTHROW(parseAndValidate("const C: Integer = ((1))\n"
                                       "const B: Boolean = !(1 == 2)\n"
                                       "const D: Boolean = (C) != (2)\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("let s: String = (1) is type mismatch at the 1") {
        checkDeclarationError("function main():\n    let s: String = (1)\n",
                              SourceLocation{2, 22}, kTypeMismatch);
    }
    SECTION("!(1) is operand of ! must be Boolean at the 1") {
        checkDeclarationError("function t(): Boolean:\n    return !(1)\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 14}, kNotOperandBoolean);
    }
    SECTION("an undefined name inside a group is reported at the name") {
        checkDeclarationError("function main():\n    return ((nope))\n", SourceLocation{2, 14},
                              kUndefinedIdentifier);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 12 (sections 4.8.3, 4.8.6, 4.8.7, 5.3; P2-T5 parts): each operand of `+`, `-`,
// `*`, `/`, and `%` is checked in source order, left operand first. A disjoint, nullable, or
// bare-symbol operand is a declaration error at the operand's first byte with the section 5.3
// message; a dynamic or wider non-nullable operand is left to runtime. Result static types:
// `/` is `Float`, `%` is `Integer`, and `+`, `-`, `*` are `Integer`, `Float`, or the internal
// *Integer or Float* type, which is valid against `Object` and `?Object`, runtime-checked
// against `Integer`, `?Integer`, `Float`, and `?Float`, and a `type mismatch` elsewhere.
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0004 section 5.3 operand messages.
constexpr std::string_view kPlusOperand = "operand of + must be Integer or Float";
constexpr std::string_view kMinusOperand = "operand of - must be Integer or Float";
constexpr std::string_view kStarOperand = "operand of * must be Integer or Float";
constexpr std::string_view kSlashOperand = "operand of / must be Integer or Float";
constexpr std::string_view kPercentOperand = "operand of % must be Integer";

/// An expression under test, the column of its expected error, and the expected message.
struct OperandCase {
    std::string_view expression;
    std::size_t column;
    std::string_view message;
};

/// The height of @p expression (plan 0004 section 4.8.7): 0 for a literal or name, otherwise 1
/// plus the largest height of its children. Computed with an explicit stack, not recursion.
[[nodiscard]] std::size_t expressionHeight(const ASTNode& expression) {
    struct Entry {
        const ASTNode* node;
        std::size_t depth;
    };
    std::vector<Entry> pending{Entry{&expression, 0}};
    std::size_t height = 0;
    while (!pending.empty()) {
        const Entry entry = pending.back();
        pending.pop_back();
        std::vector<const ASTNode*> children;
        switch (entry.node->kind()) {
        case NodeKind::BinaryExpr: {
            const auto& binary = static_cast<const BinaryExpr&>(*entry.node);
            children = {&binary.left(), &binary.right()};
            break;
        }
        case NodeKind::UnaryExpr:
            children = {&static_cast<const UnaryExpr&>(*entry.node).operand()};
            break;
        case NodeKind::CastExpr:
            children = {&static_cast<const CastExpr&>(*entry.node).operand()};
            break;
        case NodeKind::CallExpr:
            for (const auto& argument : static_cast<const CallExpr&>(*entry.node).arguments()) {
                children.push_back(argument.get());
            }
            break;
        case NodeKind::EchoCall:
            children = {&static_cast<const EchoCall&>(*entry.node).argument()};
            break;
        case NodeKind::TypeofCall:
            children = {&static_cast<const TypeofCall&>(*entry.node).argument()};
            break;
        case NodeKind::NumericCall: {
            const auto& call = static_cast<const NumericCall&>(*entry.node);
            children = {&call.firstArgument()};
            if (call.secondArgument() != nullptr) {
                children.push_back(call.secondArgument());
            }
            break;
        }
        default:
            break;
        }
        if (!children.empty()) {
            height = std::max(height, entry.depth + 1);
            for (const ASTNode* child : children) {
                REQUIRE(child != nullptr);
                pending.push_back(Entry{child, entry.depth + 1});
            }
        }
    }
    return height;
}

/// The value of the first `return` statement of the function @p name in @p program.
[[nodiscard]] const ASTNode& returnedExpression(const Program& program, std::string_view name) {
    for (const ModuleItem& item : program) {
        const std::shared_ptr<const FunctionDecl> function = asFunctionDecl(item);
        if (function == nullptr || function->name() != name) {
            continue;
        }
        for (const auto& statement : function->body().statements()) {
            if (statement->kind() == NodeKind::ReturnStmt) {
                const ASTNode* value = static_cast<const ReturnStmt&>(*statement).value();
                REQUIRE(value != nullptr);
                return *value;
            }
        }
    }
    INFO("no return statement in function " << name);
    failMissingValue();
}

/// `f(f(...f(<inner>)...))` with @p depth calls.
[[nodiscard]] std::string nestedCallText(std::size_t depth, std::string_view inner) {
    std::string text;
    for (std::size_t index = 0; index < depth; ++index) {
        text += "f(";
    }
    text += inner;
    text.append(depth, ')');
    return text;
}

/// @p text repeated @p count times.
[[nodiscard]] std::string repeatedText(std::string_view text, std::size_t count) {
    std::string result;
    for (std::size_t index = 0; index < count; ++index) {
        result += text;
    }
    return result;
}

} // namespace

TEST_CASE("T4-OP-TYPE-1 a disjoint, nullable, or bare-symbol operand fails at the operand") {
    // Lines 1-4; the statement under test is on line 5, its expression at column 21.
    const std::string prefix =
        "function f(): null:\n    pass\n"
        "function t(q: ?Integer, n: ?Float, a: Boolean, o: ?Object): Integer:\n"
        "    symbol s\n";
    const auto cases = std::to_array<OperandCase>({
        {"1 + \"a\"", 25, kPlusOperand},
        {"1 + null", 25, kPlusOperand},
        {"true * 2", 21, kStarOperand},
        {"1 - f", 25, kMinusOperand},
        {"1 + s", 25, kPlusOperand},
        {"1 + q", 25, kPlusOperand},
        {"1.5 + n", 27, kPlusOperand},
        {"!a + 1", 21, kPlusOperand},
        {"1 / \"a\"", 25, kSlashOperand},
        {"1 + o", 25, kPlusOperand},
        {"\"a\" + null", 21, kPlusOperand},
        {"1.5 % 2", 21, kPercentOperand},
        {"5 % 2.0", 25, kPercentOperand},
        {"5 % q", 25, kPercentOperand},
        {"1 % true", 25, kPercentOperand},
        {"n % 2", 21, kPercentOperand},
        {"(\"a\") * 2", 22, kStarOperand},
        {"(1 + 2) * \"a\"", 31, kStarOperand},
        {"1 + (2 * \"a\")", 30, kStarOperand},
        {"1 - 2 - s", 29, kMinusOperand},
    });
    for (const OperandCase& operandCase : cases) {
        DYNAMIC_SECTION(operandCase.expression) {
            checkDeclarationError(prefix + "    let r: Object = " +
                                      std::string(operandCase.expression) + "\n    return 0\n" +
                                      std::string(kTrailingMain),
                                  SourceLocation{5, operandCase.column}, operandCase.message);
        }
    }
    SECTION("the same errors in main and in a return value") {
        checkDeclarationError("function main():\n    return 1 + \"a\"\n", SourceLocation{2, 16},
                              kPlusOperand);
        checkDeclarationError("function main():\n    return 5 % 2.0\n", SourceLocation{2, 16},
                              kPercentOperand);
    }
}

TEST_CASE("T4-OP-TYPE-1 dynamic and wider non-nullable operands are left to runtime") {
    CHECK_NOTHROW(parseAndValidate(
        "function t(o: Object, g: Function, i: Integer, x: Float): Integer:\n"
        "    let a: Object = o + 1\n"
        "    let b: Object = 1 * o\n"
        "    let c: Object = g() - 1\n"
        "    let d: Object = (o + 1) % 2\n"
        "    let e: Object = o % o\n"
        "    let h: Object = i + x\n"
        "    let k: Object = x / i - i * x\n"
        "    let m: Object = g() % g()\n"
        "    return 0\n" +
        std::string(kTrailingMain)));
}

TEST_CASE("T4-OP-TYPE-3 arithmetic result static types") {
    // Line 1 is the prefix; the statement under test is on line 2.
    const std::string prefix = "function t(o: Object, p: Float, k: Integer): Integer:\n";
    SECTION("results that validate") {
        CHECK_NOTHROW(parseAndValidate(prefix +
                                       "    let a: Integer = 1 + 2\n"
                                       "    let b: Float = 1 / 1\n"
                                       "    let c: Integer = 7 % 2\n"
                                       "    let d: Float = 1 + 0.5\n"
                                       "    let e: Float = p * 2\n"
                                       "    let f: ?Float = 1 / 2\n"
                                       "    let g: Integer = k - 1 * 2\n"
                                       "    let h: Float = 2 - p\n"
                                       "    let j: Integer = (o + 1) % 2\n"
                                       "    let n: Float = o / 1\n"
                                       "    let m: Float = o + 0.5\n"
                                       "    return a\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("Integer or Float is valid against Object and ?Object") {
        CHECK_NOTHROW(parseAndValidate(prefix +
                                       "    let a: Object = o + 1\n"
                                       "    let b: ?Object = 1 - o\n"
                                       "    let c: Object = o * o\n"
                                       "    return 0\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("Integer or Float is checked at runtime against Integer, ?Integer, Float, ?Float") {
        CHECK_NOTHROW(parseAndValidate(prefix +
                                       "    let a: Integer = o + 1\n"
                                       "    let b: ?Integer = o - 1\n"
                                       "    let c: Float = o * 1\n"
                                       "    let d: ?Float = 1 + o\n"
                                       "    const e: Integer = o + o\n"
                                       "    a = o + 1\n"
                                       "    k = 2 * o\n"
                                       "    let g: Integer = (o + 1) + 1\n"
                                       "    return o + 1\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("a disjoint result is type mismatch at the expression's first byte") {
        const auto cases = std::to_array<StaticCase>({
            {"Integer + Integer to Float", "    let f: Float = 1 + 2", 20},
            {"/ to Integer", "    let i: Integer = 7 / 2", 22},
            {"mixed + to Integer", "    let i: Integer = 1 + 0.5", 22},
            {"Float + Integer to Integer", "    let i: Integer = p + 1", 22},
            {"Float * Integer to Integer", "    let i: Integer = 1.5 * 2", 22},
            {"% to Float", "    let f: Float = 7 % 2", 20},
            {"Integer chain to Float", "    let f: Float = 1 - 2 * 3", 20},
            {"Integer or Float to String", "    let s: String = o + 1", 21},
            {"Integer or Float to Boolean", "    let b: Boolean = o * 2", 22},
            {"Integer or Float to ?String", "    let s: ?String = 1 - o", 22},
            {"a group to String (T4-GRP-4)", "    let s: String = (1 + 2)", 22},
            {"const Integer + Integer to Float", "    const c: Float = 1 + 1", 22},
        });
        for (const StaticCase& item : cases) {
            DYNAMIC_SECTION(item.name) {
                checkDeclarationError(prefix + std::string(item.line) + "\n    return 0\n" +
                                          std::string(kTrailingMain),
                                      SourceLocation{2, item.column}, kTypeMismatch);
            }
        }
    }
    SECTION("an arithmetic operand of ! is operand of ! must be Boolean at its first byte") {
        checkDeclarationError(prefix + "    let b: Boolean = !(o + 1)\n    return 0\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 24}, kNotOperandBoolean);
        checkDeclarationError(prefix + "    let b: Boolean = !(1 + 1)\n    return 0\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 24}, kNotOperandBoolean);
    }
}

TEST_CASE("T4-OP-TYPE-3 T4-OP-CTX-3 arithmetic in returns, arguments, and equality validates") {
    // A return value stays runtime-checked (plan 0003 DA7), so a Float function returning
    // `1 + 1` validates; `echo(1 + 1)` is a runtime argument-type error (T4-OP-TYPE-5).
    CHECK_NOTHROW(parseAndValidate("function one(): Float:\n    return 1 + 1\n"
                                   "function id(x: Integer): Integer:\n    return x\n"
                                   "function main():\n"
                                   "    echo(1 + 1)\n"
                                   "    echo(typeof(1 + 1))\n"
                                   "    let b: Boolean = 1 + 1 == 2\n"
                                   "    let c: Boolean = 1 / 1 != 1\n"
                                   "    let r: Integer = round(7 / 2)\n"
                                   "    return id((1 + 2)) + 40\n"));
}

TEST_CASE("T4-OP-CTX-1 arithmetic is allowed in module-level initializers") {
    SECTION("valid module-level arithmetic, including a runtime division by zero") {
        CHECK_NOTHROW(parseAndValidate("const TAU: Float = 2.0 * 3.14159\n"
                                       "const N: Integer = 2 + 3 * 4\n"
                                       "const X: Integer = 1 % 0\n"
                                       "const A: Integer = 1\n"
                                       "const B: Integer = A * 2 - 1\n"
                                       "const M: Integer = (2 + 3) * 4\n"
                                       "const H: Float = TAU / 2\n"
                                       "const O: Object = A + 0.5\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("const Y: Integer = A + 1 before A is declared is used before declaration") {
        checkDeclarationError("const Y: Integer = A + 1\nconst A: Integer = 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 20}, kUsedBeforeDeclaration);
    }
    SECTION("operand errors at module level") {
        checkDeclarationError("const Z: Integer = 1 + \"a\"\n" + std::string(kTrailingMain),
                              SourceLocation{1, 24}, kPlusOperand);
        checkDeclarationError("symbol s\nconst W: Integer = s % 2\n" + std::string(kTrailingMain),
                              SourceLocation{2, 20}, kPercentOperand);
        checkDeclarationError("const F: Float = 1.5\nconst R: Integer = 3 % F\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 24}, kPercentOperand);
    }
    SECTION("a pseudo-call or call operand is still not allowed at module level") {
        checkDeclarationError("const P: Integer = round(1.5) + 1\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
        checkDeclarationError("function f(): Integer:\n    return 1\n"
                              "const Q: Integer = 1 + f()\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 24}, kNotAllowedInModuleInitializer);
    }
    SECTION("result static types at module level") {
        checkDeclarationError("const F: Float = 1 + 2\n" + std::string(kTrailingMain),
                              SourceLocation{1, 18}, kTypeMismatch);
        checkDeclarationError("const S: String = 1 / 1\n" + std::string(kTrailingMain),
                              SourceLocation{1, 19}, kTypeMismatch);
    }
}

TEST_CASE("Plan 0004 section 4.8.7 the deepest accepted arithmetic inputs bound the validator") {
    // The validator walks one recursion level per AST level, so its recursion is bounded by the
    // height of the deepest accepted expression: at most 256 minus the block level.
    const std::string calleeF = "function f(x: Integer): Integer:\n    return x\n";
    SECTION("T4-OP-N-4: f(f(f(x + 100 x 1) + 100 x 1) + 52 x 1) has height 255") {
        std::string argument = "x";
        for (const std::size_t length : {std::size_t{100}, std::size_t{100}, std::size_t{52}}) {
            argument = "f(" + argument + repeatedText(" + 1", length) + ")";
        }
        const std::string source = calleeF + "function t(x: Integer): Integer:\n    return " +
                                   argument + "\n" + std::string(kTrailingMain);
        const Program program = parseSource(source);
        CHECK_NOTHROW(validateProgram(program));
        CHECK(expressionHeight(returnedExpression(program, "t")) == 255);
    }
    SECTION("T4-GRP-N-3: (200 calls + 54 x 1) and (200 calls) + 54 x 1 have height 254") {
        for (const std::string& expression :
             {"(" + nestedCallText(200, "a") + repeatedText(" + 1", 54) + ")",
              "(" + nestedCallText(200, "a") + ")" + repeatedText(" + 1", 54)}) {
            const std::string source = calleeF + "function t(a: Integer): Integer:\n    return " +
                                       expression + "\n" + std::string(kTrailingMain);
            const Program program = parseSource(source);
            CHECK_NOTHROW(validateProgram(program));
            CHECK(expressionHeight(returnedExpression(program, "t")) == 254);
        }
    }
    SECTION("T4-OP-N-1: a module-level chain of 256 operators has height 256") {
        const std::string source =
            "const C: Integer = 1" + repeatedText(" * 1", 256) + "\n" + std::string(kTrailingMain);
        const Program program = parseSource(source);
        CHECK_NOTHROW(validateProgram(program));
        REQUIRE_FALSE(program.empty());
        REQUIRE(program[0]->kind() == NodeKind::ConstDecl);
        const auto& constant = static_cast<const ConstDecl&>(*program[0]);
        REQUIRE(constant.initializer() != nullptr);
        CHECK(expressionHeight(*constant.initializer()) == 256);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 14 (sections 4.8.1, 4.8.3, 4.8.6, 4.8.7, 5.3; P2-T5 parts): each operand of `**`
// is checked in source order, left operand first, with the message `operand of ** must be
// Integer or Float`. The result's static type is `Float` when either operand is `Float` and
// otherwise the internal *Integer or Float* type, because the class of `Integer ** Integer`
// depends on the exponent's sign at runtime.
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0004 section 5.3 operand message for `**`.
constexpr std::string_view kStarStarOperand = "operand of ** must be Integer or Float";

} // namespace

TEST_CASE("T4-OP-TYPE-1 T4-GRP-4 a disjoint, nullable, or bare-symbol operand of ** fails") {
    // Lines 1-4; the statement under test is on line 5, its expression at column 21.
    const std::string prefix =
        "function f(): null:\n    pass\n"
        "function t(q: ?Integer, n: ?Float, a: Boolean, o: ?Object): Integer:\n"
        "    symbol s\n";
    const auto cases = std::to_array<OperandCase>({
        {"2 ** (!a)", 27, kStarStarOperand},
        {"\"a\" ** 2", 21, kStarStarOperand},
        {"2 ** null", 26, kStarStarOperand},
        {"true ** 2", 21, kStarStarOperand},
        {"2 ** f", 26, kStarStarOperand},
        {"2 ** s", 26, kStarStarOperand},
        {"2 ** q", 26, kStarStarOperand},
        {"n ** 2", 21, kStarStarOperand},
        {"1.5 ** n", 28, kStarStarOperand},
        {"o ** 2", 21, kStarStarOperand},
        {"\"a\" ** true", 21, kStarStarOperand},
        {"2 ** \"a\" ** 2", 26, kStarStarOperand},
        {"2 ** 3 ** null", 31, kStarStarOperand},
        {"(\"a\") ** 2", 22, kStarStarOperand},
        {"1 + 2 ** s", 30, kStarStarOperand},
        {"!a ** 2", 22, kStarStarOperand},
    });
    for (const OperandCase& operandCase : cases) {
        DYNAMIC_SECTION(operandCase.expression) {
            checkDeclarationError(prefix + "    let r: Object = " +
                                      std::string(operandCase.expression) + "\n    return 0\n" +
                                      std::string(kTrailingMain),
                                  SourceLocation{5, operandCase.column}, operandCase.message);
        }
    }
    SECTION("the same error in main and in a return value") {
        checkDeclarationError("function main():\n    return 2 ** \"a\"\n", SourceLocation{2, 17},
                              kStarStarOperand);
    }
    SECTION("!a ** b with numeric a and b is operand of ! must be Boolean at a") {
        checkDeclarationError("function t(i: Integer, j: Integer): Boolean:\n    return !i ** j\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 13}, kNotOperandBoolean);
    }
}

TEST_CASE("T4-OP-TYPE-1 dynamic and wider non-nullable operands of ** are left to runtime") {
    CHECK_NOTHROW(parseAndValidate(
        "function t(o: Object, g: Function, i: Integer, x: Float): Integer:\n"
        "    let a: Object = o ** 2\n"
        "    let b: Object = 2 ** o\n"
        "    let c: Object = g() ** 2\n"
        "    let d: Object = i ** x\n"
        "    let e: Object = (o ** 2) % 2\n"
        "    let h: Object = x ** i ** x\n"
        "    let m: Object = o ** o\n"
        "    return 0\n" +
        std::string(kTrailingMain)));
}

TEST_CASE("T4-OP-TYPE-3 ** result static types") {
    // Line 1 is the prefix; the statement under test is on line 2.
    const std::string prefix = "function t(o: Object, p: Float, k: Integer): Integer:\n";
    SECTION("results that validate, including runtime-checked Integer or Float targets") {
        CHECK_NOTHROW(parseAndValidate(prefix +
                                       "    let a: Integer = 2 ** 3\n"
                                       "    let b: Integer = 2 ** -1\n"
                                       "    let c: Float = 2 ** 3\n"
                                       "    let d: Float = 2.0 ** 3\n"
                                       "    let e: Float = 2 ** 0.5\n"
                                       "    let g: Float = p ** k\n"
                                       "    let h: Object = 2 ** k\n"
                                       "    let m: ?Integer = k ** 2\n"
                                       "    let n: ?Float = 2 ** -1\n"
                                       "    let x: Integer = (2 ** 3) ** 2\n"
                                       "    let y: Object = o ** 2\n"
                                       "    let z: Float = o ** 0.5\n"
                                       "    let w: Integer = 2 ** k % 3\n"
                                       "    let v: ?Object = k ** k\n"
                                       "    const u: Integer = 2 ** k\n"
                                       "    k = 2 ** k\n"
                                       "    return 2 ** 3\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("a disjoint result is type mismatch at the expression's first byte") {
        const auto cases = std::to_array<StaticCase>({
            {"Integer ** Integer to String", "    let s: String = 2 ** 3", 21},
            {"Float ** Integer to Integer", "    let i: Integer = 2.0 ** 3", 22},
            {"Integer ** Float to Integer", "    let i: Integer = 2 ** 0.5", 22},
            {"Float name ** Integer to Integer", "    let i: Integer = p ** 2", 22},
            {"Object ** Float to Integer", "    let i: Integer = o ** 0.5", 22},
            {"Integer or Float to Boolean", "    let b: Boolean = 2 ** 2", 22},
            {"Integer or Float to ?String", "    let s: ?String = k ** 2", 22},
            {"Float ** to ?Integer", "    let i: ?Integer = 2 ** 0.5", 23},
            {"a grouped ** to String (T4-GRP-4)", "    let s: String = (2 ** 3)", 22},
            {"const ** to String", "    const c: String = 2 ** 3", 23},
        });
        for (const StaticCase& item : cases) {
            DYNAMIC_SECTION(item.name) {
                checkDeclarationError(prefix + std::string(item.line) + "\n    return 0\n" +
                                          std::string(kTrailingMain),
                                      SourceLocation{2, item.column}, kTypeMismatch);
            }
        }
    }
    SECTION("a ** operand of ! is operand of ! must be Boolean at its first byte") {
        checkDeclarationError(prefix + "    let b: Boolean = !(2 ** 2)\n    return 0\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 24}, kNotOperandBoolean);
    }
}

TEST_CASE("T4-OP-CTX-1 ** is allowed in module-level initializers") {
    SECTION("valid module-level **, including a runtime division by zero") {
        CHECK_NOTHROW(parseAndValidate("const P: Integer = 2 ** 10\n"
                                       "const F: Float = 2.0 ** 0.5\n"
                                       "const H: Object = P ** -1\n"
                                       "const Q: Integer = (2 ** 3) ** 2\n"
                                       "const Z: Integer = 0 ** -1\n"
                                       "const G: Float = F ** P\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("operand errors, pseudo-call operands, and result types at module level") {
        checkDeclarationError("const E: Integer = 2 ** \"a\"\n" + std::string(kTrailingMain),
                              SourceLocation{1, 25}, kStarStarOperand);
        checkDeclarationError("symbol s\nconst W: Integer = s ** 2\n" + std::string(kTrailingMain),
                              SourceLocation{2, 20}, kStarStarOperand);
        checkDeclarationError("const R: Integer = 2 ** round(1.5)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 25}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const S: String = 2 ** 3\n" + std::string(kTrailingMain),
                              SourceLocation{1, 19}, kTypeMismatch);
        checkDeclarationError("const I: Integer = 2.0 ** 2\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kTypeMismatch);
    }
}

TEST_CASE("Plan 0004 section 4.8.7 the deepest accepted ** chains bound the validator") {
    // The validator walks one recursion level per AST level; a right-nested chain of n `**`
    // has height n.
    SECTION("a chain of 255 ** in a function body has height 255") {
        const std::string source = "function t(): Integer:\n    return 1" +
                                   repeatedText(" ** 1", 255) + "\n" +
                                   std::string(kTrailingMain);
        const Program program = parseSource(source);
        CHECK_NOTHROW(validateProgram(program));
        CHECK(expressionHeight(returnedExpression(program, "t")) == 255);
    }
    SECTION("a module-level chain of 256 ** has height 256") {
        const std::string source =
            "const C: Integer = 1" + repeatedText(" ** 1", 256) + "\n" + std::string(kTrailingMain);
        const Program program = parseSource(source);
        CHECK_NOTHROW(validateProgram(program));
        REQUIRE_FALSE(program.empty());
        REQUIRE(program[0]->kind() == NodeKind::ConstDecl);
        const auto& constant = static_cast<const ConstDecl&>(*program[0]);
        REQUIRE(constant.initializer() != nullptr);
        CHECK(expressionHeight(*constant.initializer()) == 256);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 15 (sections 4.8.3, 4.8.6, 4.8.7, 4.8.9, 5.3; P2-T5 parts): the operand of a
// unary minus is checked against {`Integer`, `Float`}. A disjoint, nullable, or bare-symbol
// operand is a declaration error at the operand's first byte with the message `operand of unary
// - must be Integer or Float`; a dynamic or wider non-nullable operand is left to runtime. The
// result's static type is the operand's class, or the internal *Integer or Float* type for an
// *Integer or Float*, dynamic, or runtime-checked operand. Unary minus is allowed in module-level
// initializers.
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0004 section 5.3 (DQ-22) operand message for unary minus.
constexpr std::string_view kNegateOperand = "operand of unary - must be Integer or Float";

} // namespace

TEST_CASE("T4-NEG-4 a disjoint, nullable, or bare-symbol operand of unary minus fails") {
    // Lines 1-4; the statement under test is on line 5, its expression at column 21.
    const std::string prefix =
        "function f(): null:\n    pass\n"
        "function t(q: ?Integer, n: ?Float, b: Boolean, o: ?Object, x: Integer): Integer:\n"
        "    symbol s\n";
    const auto cases = std::to_array<OperandCase>({
        {"-\"a\"", 22, kNegateOperand},
        {"- \"a\"", 23, kNegateOperand},
        {"-null", 22, kNegateOperand},
        {"-true", 22, kNegateOperand},
        {"-(1 == 1)", 23, kNegateOperand},
        {"-f", 22, kNegateOperand},
        {"-s", 22, kNegateOperand},
        {"-q", 22, kNegateOperand},
        {"-n", 22, kNegateOperand},
        {"-typeof(x)", 22, kNegateOperand},
        {"-!b", 22, kNegateOperand},
        {"-o", 22, kNegateOperand},
        {"-(\"a\")", 23, kNegateOperand},
        {"- -\"a\"", 24, kNegateOperand},
        {"1 + -\"a\"", 26, kNegateOperand},
        {"2 ** -null", 27, kNegateOperand},
        {"!-x", 22, kNotOperandBoolean},
        {"!-(1.5)", 22, kNotOperandBoolean},
    });
    for (const OperandCase& operandCase : cases) {
        DYNAMIC_SECTION(operandCase.expression) {
            checkDeclarationError(prefix + "    let r: Object = " +
                                      std::string(operandCase.expression) + "\n    return 0\n" +
                                      std::string(kTrailingMain),
                                  SourceLocation{5, operandCase.column}, operandCase.message);
        }
    }
    SECTION("the same error in main and in a return value") {
        checkDeclarationError("function main():\n    return -\"a\"\n", SourceLocation{2, 13},
                              kNegateOperand);
    }
}

TEST_CASE("T4-NEG-5 dynamic and wider non-nullable operands of unary minus are left to runtime") {
    CHECK_NOTHROW(parseAndValidate("function t(o: Object, g: Function, x: Integer, p: Float): "
                                   "Integer:\n"
                                   "    let a: Object = -o\n"
                                   "    let c: Object = -g()\n"
                                   "    let d: Object = -(o + 1)\n"
                                   "    let e: Object = -(x ** p)\n"
                                   "    let h: Object = - -o\n"
                                   "    echo(-x)\n"
                                   "    echo(-(1))\n"
                                   "    echo(- 1)\n"
                                   "    echo(typeof(-o))\n"
                                   "    return 0\n" +
                                   std::string(kTrailingMain)));
}

TEST_CASE("T4-NEG-5 unary minus result static types") {
    // Line 1 is the prefix; the statement under test is on line 2.
    const std::string prefix = "function t(o: Object, x: Integer, p: Float): Integer:\n";
    SECTION("results that validate, including runtime-checked targets") {
        CHECK_NOTHROW(parseAndValidate(prefix +
                                       "    let a: Integer = -x\n"
                                       "    let b: Float = -(1.5)\n"
                                       "    let c: Float = -p\n"
                                       "    let d: Integer = -(2 ** 3)\n"
                                       "    let e: Integer = -(2 ** -1)\n"
                                       "    let g: Integer = -o\n"
                                       "    let h: Float = -o\n"
                                       "    let i: ?Integer = -x\n"
                                       "    let j: ?Float = -p\n"
                                       "    let k: Integer = - -x\n"
                                       "    let m: Boolean = -(1) == -1\n"
                                       "    let n: Boolean = -(1.5) == -1.5\n"
                                       "    let u: Boolean = -(1) == -1.0\n"
                                       "    let v: Integer = -(1 + 2) * 3\n"
                                       "    let w: Float = 2 ** -x\n"
                                       "    let y: Object = -(o * 2)\n"
                                       "    const z: Integer = -x\n"
                                       "    x = -x\n"
                                       "    p = -p\n"
                                       "    return -x\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("a disjoint result is type mismatch at the -") {
        const auto cases = std::to_array<StaticCase>({
            {"Integer to Float", "    let f: Float = -x", 20},
            {"Float literal to Integer", "    let i: Integer = -(1.5)", 22},
            {"Float name to Integer", "    let i: Integer = -p", 22},
            {"Integer to String", "    let s: String = -x", 21},
            {"Integer or Float to String", "    let s: String = -o", 21},
            {"Integer or Float to Boolean", "    let b: Boolean = -(2 ** 3)", 22},
            {"Float to ?String", "    let s: ?String = -p", 22},
            {"const Integer to Float", "    const c: Float = -x", 22},
            {"assignment of a Float to an Integer", "    x = -p", 9},
            {"a negated group to String", "    let s: String = (-x)", 22},
        });
        for (const StaticCase& item : cases) {
            DYNAMIC_SECTION(item.name) {
                checkDeclarationError(prefix + std::string(item.line) + "\n    return 0\n" +
                                          std::string(kTrailingMain),
                                      SourceLocation{2, item.column}, kTypeMismatch);
            }
        }
    }
}

TEST_CASE("T4-NEG-6 unary minus is allowed in module-level initializers") {
    SECTION("valid module-level unary minus") {
        CHECK_NOTHROW(parseAndValidate("const N: Integer = 5\n"
                                       "const NEG: Integer = -N\n"
                                       "const M: Integer = -(2 + 3)\n"
                                       "const C: Float = - 4.0\n"
                                       "const F: Float = -C\n"
                                       "const O: Object = -N\n"
                                       "const P: Integer = -(2 ** 3)\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("const B: Integer = -round(1.5) is still not allowed at round") {
        checkDeclarationError("const B: Integer = -round(1.5)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 21}, kNotAllowedInModuleInitializer);
    }
    SECTION("a call operand is still not allowed at module level") {
        checkDeclarationError("function f(): Integer:\n    return 1\n"
                              "const Q: Integer = -f()\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 21}, kNotAllowedInModuleInitializer);
    }
    SECTION("operand errors, use before declaration, and result types at module level") {
        checkDeclarationError("const E: Integer = -\"a\"\n" + std::string(kTrailingMain),
                              SourceLocation{1, 21}, kNegateOperand);
        checkDeclarationError("symbol s\nconst W: Integer = -s\n" + std::string(kTrailingMain),
                              SourceLocation{2, 21}, kNegateOperand);
        checkDeclarationError("const Y: Integer = -A\nconst A: Integer = 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 21}, kUsedBeforeDeclaration);
        checkDeclarationError("const N: Integer = 5\nconst S: String = -N\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 19}, kTypeMismatch);
        checkDeclarationError("const G: Float = -1.5\nconst I: Integer = -G\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 20}, kTypeMismatch);
    }
}

TEST_CASE("Plan 0004 section 4.8.7 the deepest accepted unary-minus inputs bound the validator") {
    // The validator walks one recursion level per AST level; each unary minus adds one level.
    SECTION("T4-NEG-N-3: -(200 calls) + 54 x 1 has height 255") {
        const std::string source = "function f(x: Integer): Integer:\n    return x\n"
                                   "function t(a: Integer): Integer:\n    return -" +
                                   nestedCallText(200, "a") + repeatedText(" + 1", 54) + "\n" +
                                   std::string(kTrailingMain);
        const Program program = parseSource(source);
        CHECK_NOTHROW(validateProgram(program));
        CHECK(expressionHeight(returnedExpression(program, "t")) == 255);
    }
    SECTION("T4-NEG-N-1: 255 unary minus in a function body have height 255") {
        const std::string source = "function t(a: Integer): Integer:\n    return " +
                                   repeatedText("- ", 255) + "a\n" + std::string(kTrailingMain);
        const Program program = parseSource(source);
        CHECK_NOTHROW(validateProgram(program));
        CHECK(expressionHeight(returnedExpression(program, "t")) == 255);
    }
    SECTION("T4-NEG-N-1: 256 unary minus in a module-level initializer have height 256") {
        const std::string source = "const C: Integer = " + repeatedText("- ", 256) + "1\n" +
                                   std::string(kTrailingMain);
        const Program program = parseSource(source);
        CHECK_NOTHROW(validateProgram(program));
        REQUIRE_FALSE(program.empty());
        REQUIRE(program[0]->kind() == NodeKind::ConstDecl);
        const auto& constant = static_cast<const ConstDecl&>(*program[0]);
        REQUIRE(constant.initializer() != nullptr);
        CHECK(expressionHeight(*constant.initializer()) == 256);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 17: `floor` and `ceil` (sections 4.7.1, 4.9, 5.3; P3-T1; the static parts of
// T4-FC-3). The static type of both is `Integer`; names in the argument are resolved with the
// existing errors, and the argument's type is left to runtime (DQ-5 b); in a module-level
// initializer either is `not allowed in a module-level initializer` at the keyword (DQ-12).
// `ciel` is an ordinary name (DQ-6).
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-FC-3 floor and ceil have the static type Integer") {
    SECTION("let i: Integer = floor(1.5) validates") {
        CHECK_NOTHROW(parseAndValidate("function main():\n    let i: Integer = floor(1.5)\n"
                                       "    return i\n"));
    }
    SECTION("let f: Float = floor(1.5) is type mismatch at floor") {
        checkDeclarationError("function main():\n    let f: Float = floor(1.5)\n",
                              SourceLocation{2, 20}, kTypeMismatch);
    }
    SECTION("let f: Float = ceil(1.5) is type mismatch at ceil") {
        checkDeclarationError("function main():\n    let f: Float = ceil(1.5)\n",
                              SourceLocation{2, 20}, kTypeMismatch);
    }
    constexpr std::array<StaticCase, 7> mismatches{{
        {"floor to ?Float", "    let f: ?Float = floor(1.5)", 21},
        {"ceil to String", "    let s: String = ceil(-2.5)", 21},
        {"floor to Boolean", "    let b: Boolean = floor(1.5)", 22},
        {"ceil to Symbol", "    let s: Symbol = ceil(1.5)", 21},
        {"floor to null", "    let n: null = floor(1.5)", 19},
        {"const ceil to Float", "    const c: Float = ceil(1.5)", 22},
        {"floor plus an Integer to Float", "    let f: Float = floor(1.5) + 1", 20},
    }};
    for (const StaticCase& item : mismatches) {
        DYNAMIC_SECTION(item.name) {
            checkDeclarationError("function u(): null:\n" + std::string(item.line) + "\n" +
                                      std::string(kTrailingMain),
                                  SourceLocation{2, item.column}, kTypeMismatch);
        }
    }
    SECTION("assignment of ceil(1.5) to a Float variable is type mismatch at ceil") {
        checkDeclarationError("function main():\n    let f: Float = 1.0\n    f = ceil(1.5)\n",
                              SourceLocation{3, 9}, kTypeMismatch);
    }
    SECTION("! of floor is operand of ! must be Boolean at the keyword") {
        checkDeclarationError("function main():\n    let b: Boolean = !floor(1.5)\n",
                              SourceLocation{2, 23}, kNotOperandBoolean);
    }
    SECTION("Integer, ?Integer, Object, and ?Object targets and Integer uses validate") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let a: Integer = floor(1.5)\n"
                                       "    let b: ?Integer = ceil(2.5)\n"
                                       "    let c: Object = floor(-0.5)\n"
                                       "    let d: ?Object = ceil(0.5)\n"
                                       "    const e: Integer = floor(3.5)\n"
                                       "    a = ceil(4.5)\n"
                                       "    let s: String = typeof(floor(1.5))\n"
                                       "    let q: Boolean = ceil(1.5) == 2\n"
                                       "    let m: Integer = floor(1.5) % 2\n"
                                       "    let p: Integer = -ceil(1.5) * 2\n"
                                       "    let g: Float = floor(10 / 3) / 2\n"
                                       "    return floor(2.5)\n"));
    }
    SECTION("statements and arguments") {
        CHECK_NOTHROW(parseAndValidate("function g(x: Integer): Integer:\n    return x\n"
                                       "function main():\n"
                                       "    floor(1.5)\n"
                                       "    ceil(2.5)\n"
                                       "    return g(ceil(1.5))\n"));
    }
}

TEST_CASE("Plan 0004 floor and ceil arguments are checked at runtime (DQ-5 b)") {
    // The argument's static type is never checked against `Float`, so these validate and fail
    // at runtime with ArgumentType (T4-FC-3).
    for (const std::string_view call :
         {"floor(10)", "floor(null)", "ceil(\"a\")", "floor(true)", "ceil(-7)",
          "floor(ceil(1.5))", "floor(o)", "ceil(n)", "floor(10 % 3)"}) {
        INFO("call " << call);
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let o: Object = 1.5\n"
                                       "    let n: ?Float = null\n"
                                       "    return " +
                                       std::string(call) + "\n"));
    }
}

TEST_CASE("T4-FC-3 floor and ceil in a module-level initializer are not allowed") {
    SECTION("const F: Integer = floor(1.5)") {
        checkDeclarationError("const F: Integer = floor(1.5)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
    }
    SECTION("const C: Integer = ceil(1.5)") {
        checkDeclarationError("const C: Integer = ceil(1.5)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
    }
    SECTION("inside an equality, arithmetic, a group, a unary minus, and with a mismatching type") {
        checkDeclarationError("const B: Boolean = 1 == ceil(1.5)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 25}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const N: Integer = 1 + floor(1.5)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 24}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const G: Integer = (ceil(1.5))\n" + std::string(kTrailingMain),
                              SourceLocation{1, 21}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const M: Integer = -floor(1.5)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 21}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const S: Float = floor(1.5)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 18}, kNotAllowedInModuleInitializer);
    }
    SECTION("with an argument that would itself be a declaration error, the keyword wins") {
        checkDeclarationError("const X: Integer = floor(nope)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
    }
}

TEST_CASE("T4-FC-3 names inside a floor or ceil argument are validated") {
    SECTION("floor(undefinedName) is undefined identifier at the name") {
        checkDeclarationError("function main():\n    return floor(undefinedName)\n",
                              SourceLocation{2, 18}, kUndefinedIdentifier);
    }
    SECTION("ceil(main) is the main error at main") {
        checkDeclarationError("function main():\n    return ceil(main)\n",
                              SourceLocation{2, 17}, kMainName);
    }
    SECTION("a local used before its declaration") {
        checkDeclarationError("function main():\n    floor(x)\n    let x: Float = 1.5\n",
                              SourceLocation{2, 11}, kUsedBeforeDeclaration);
    }
    SECTION("a bare symbol is not allowed as the argument") {
        checkDeclarationError("function main():\n    symbol s\n    return ceil(s)\n",
                              SourceLocation{3, 17}, kSymbolNotAllowed);
    }
}

TEST_CASE("T4-FC-3 ciel is an ordinary name (DQ-6)") {
    SECTION("ciel as a function, parameter, let, and const name validates") {
        CHECK_NOTHROW(parseAndValidate("function ciel(x: Float): Integer:\n"
                                       "    return ceil(x)\n"
                                       "function g(cielValue: Integer): Integer:\n"
                                       "    return cielValue\n"
                                       "function main():\n"
                                       "    return g(ciel(1.5))\n"));
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let ciel: Integer = 5\n"
                                       "    const cielConstant: Integer = ciel\n"
                                       "    return cielConstant\n"));
    }
    SECTION("ciel(1.5) with no function ciel is undefined identifier at ciel") {
        checkDeclarationError("function main():\n    return ciel(1.5)\n", SourceLocation{2, 12},
                              kUndefinedIdentifier);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 18: `intdiv` (sections 4.7.1, 4.10, 5.3; P4-T1; the static parts of
// T4-IDIV-4). Its static type is `Integer`; names in both arguments are resolved with the
// existing errors, and the argument types are left to runtime (DQ-5 b); in a module-level
// initializer it is `not allowed in a module-level initializer` at the keyword (DQ-12).
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-IDIV-4 intdiv has the static type Integer") {
    SECTION("let b: Integer = intdiv(10, 3) validates") {
        CHECK_NOTHROW(parseAndValidate("function main():\n    let b: Integer = intdiv(10, 3)\n"
                                       "    return b\n"));
    }
    SECTION("let f: Float = intdiv(1, 2) is type mismatch at intdiv") {
        checkDeclarationError("function main():\n    let f: Float = intdiv(1, 2)\n",
                              SourceLocation{2, 20}, kTypeMismatch);
    }
    constexpr std::array<StaticCase, 7> mismatches{{
        {"intdiv to ?Float", "    let f: ?Float = intdiv(1, 2)", 21},
        {"intdiv to String", "    let s: String = intdiv(-7, 2)", 21},
        {"intdiv to Boolean", "    let b: Boolean = intdiv(1, 2)", 22},
        {"intdiv to Symbol", "    let s: Symbol = intdiv(1, 2)", 21},
        {"intdiv to null", "    let n: null = intdiv(1, 2)", 19},
        {"const intdiv to Float", "    const c: Float = intdiv(1, 2)", 22},
        {"intdiv plus an Integer to Float", "    let f: Float = intdiv(1, 2) + 1", 20},
    }};
    for (const StaticCase& item : mismatches) {
        DYNAMIC_SECTION(item.name) {
            checkDeclarationError("function u(): null:\n" + std::string(item.line) + "\n" +
                                      std::string(kTrailingMain),
                                  SourceLocation{2, item.column}, kTypeMismatch);
        }
    }
    SECTION("assignment of intdiv(1, 2) to a Float variable is type mismatch at intdiv") {
        checkDeclarationError("function main():\n    let f: Float = 1.0\n    f = intdiv(1, 2)\n",
                              SourceLocation{3, 9}, kTypeMismatch);
    }
    SECTION("! of intdiv is operand of ! must be Boolean at the keyword") {
        checkDeclarationError("function main():\n    let b: Boolean = !intdiv(1, 2)\n",
                              SourceLocation{2, 23}, kNotOperandBoolean);
    }
    SECTION("Integer, ?Integer, Object, and ?Object targets and Integer uses validate") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let a: Integer = intdiv(10, 3)\n"
                                       "    let b: ?Integer = intdiv(-7, 2)\n"
                                       "    let c: Object = intdiv(7, -2)\n"
                                       "    let d: ?Object = intdiv(0, 5)\n"
                                       "    const e: Integer = intdiv(6, -3)\n"
                                       "    a = intdiv(a, 2)\n"
                                       "    let s: String = typeof(intdiv(7, 2))\n"
                                       "    let q: Boolean = intdiv(10, 3) == floor(10 / 3)\n"
                                       "    let m: Integer = intdiv(7, 2) % 2\n"
                                       "    let p: Integer = -intdiv(7, 2) * 2\n"
                                       "    let g: Float = intdiv(7, 2) / 2\n"
                                       "    return intdiv(a, 3)\n"));
    }
    SECTION("statements and arguments") {
        CHECK_NOTHROW(parseAndValidate("function g(x: Integer): Integer:\n    return x\n"
                                       "function main():\n"
                                       "    intdiv(7, 2)\n"
                                       "    return g(intdiv(7, 2))\n"));
    }
}

TEST_CASE("Plan 0004 intdiv arguments are checked at runtime (DQ-5 b)") {
    // The argument static types are never checked against `Integer`, so these validate and fail
    // at runtime with ArgumentType (T4-IDIV-4).
    for (const std::string_view call :
         {"intdiv(10.0, 3)", "intdiv(10, 3.0)", "intdiv(10, null)", "intdiv(\"a\", 1)",
          "intdiv(true, false)", "intdiv(o, n)", "intdiv(round_float(1.5), 2)",
          "intdiv(1 / 2, 1)"}) {
        INFO("call " << call);
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let o: Object = 1.5\n"
                                       "    let n: ?Integer = null\n"
                                       "    return " +
                                       std::string(call) + "\n"));
    }
}

TEST_CASE("T4-IDIV-4 intdiv in a module-level initializer is not allowed") {
    SECTION("const D: Integer = intdiv(1, 2)") {
        checkDeclarationError("const D: Integer = intdiv(1, 2)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
    }
    SECTION("inside an equality, arithmetic, a group, a unary minus, and with a mismatching type") {
        checkDeclarationError("const B: Boolean = 1 == intdiv(1, 2)\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 25}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const N: Integer = 1 + intdiv(1, 2)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 24}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const G: Integer = (intdiv(1, 2))\n" + std::string(kTrailingMain),
                              SourceLocation{1, 21}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const M: Integer = -intdiv(1, 2)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 21}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const S: Float = intdiv(1, 2)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 18}, kNotAllowedInModuleInitializer);
    }
    SECTION("with arguments that would themselves be declaration errors, the keyword wins") {
        checkDeclarationError("const X: Integer = intdiv(nope, 1)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
        checkDeclarationError("const Y: Integer = intdiv(1, nope)\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
    }
}

TEST_CASE("T4-IDIV-4 names inside intdiv arguments are validated") {
    SECTION("an undefined dividend is undefined identifier at the name") {
        checkDeclarationError("function main():\n    return intdiv(undefinedName, 1)\n",
                              SourceLocation{2, 19}, kUndefinedIdentifier);
    }
    SECTION("an undefined divisor is undefined identifier at the name") {
        checkDeclarationError("function main():\n    return intdiv(1, undefinedName)\n",
                              SourceLocation{2, 22}, kUndefinedIdentifier);
    }
    SECTION("the dividend is validated before the divisor") {
        checkDeclarationError("function main():\n    return intdiv(first, second)\n",
                              SourceLocation{2, 19}, kUndefinedIdentifier);
    }
    SECTION("intdiv(main, 1) is the main error at main") {
        checkDeclarationError("function main():\n    return intdiv(main, 1)\n",
                              SourceLocation{2, 19}, kMainName);
    }
    SECTION("a local used before its declaration") {
        checkDeclarationError("function main():\n    intdiv(1, x)\n    let x: Integer = 1\n",
                              SourceLocation{2, 15}, kUsedBeforeDeclaration);
    }
    SECTION("a bare symbol is not allowed as an argument") {
        checkDeclarationError("function main():\n    symbol s\n    return intdiv(s, 1)\n",
                              SourceLocation{3, 19}, kSymbolNotAllowed);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 3: block scopes of `bound` suites (sections 4.4, 4.8, 4.11, 4.12, 5.3).
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0001 rule, applied to every block by plan 0005 section 4.12.
constexpr std::string_view kStatementAfterReturn = "statement after return";

} // namespace

TEST_CASE("T5-SCOPE-3 a name declared in a bound suite is visible in nested suites") {
    SECTION("a let used and assigned in a nested suite") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    bound:\n"
                                       "        let a: Integer = 1\n"
                                       "        bound:\n"
                                       "            let b: Integer = a\n"
                                       "            bound:\n"
                                       "                a = b\n"
                                       "        a = 2\n"));
    }
    SECTION("a const and a symbol used in a nested suite") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    bound:\n"
                                       "        const c: Integer = 1\n"
                                       "        symbol s\n"
                                       "        bound:\n"
                                       "            let o: Symbol = s\n"
                                       "            let i: Integer = c\n"));
    }
    SECTION("function-scope names and parameters are visible in a suite") {
        CHECK_NOTHROW(parseAndValidate("function f(p: Integer): Integer:\n"
                                       "    let x: Integer = p\n"
                                       "    bound:\n"
                                       "        let y: Integer = x\n"
                                       "        return y\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("a name is not visible before its declaration in the suite") {
        checkDeclarationError("function main():\n"
                              "    bound:\n"
                              "        echo(s)\n"
                              "        let s: String = \"a\"\n",
                              SourceLocation{3, 14}, kUsedBeforeDeclaration);
    }
}

TEST_CASE("T5-BOUND-1 a name declared in a bound suite is not visible after it") {
    SECTION("a use in the enclosing block after the suite") {
        checkDeclarationError("function main(): Integer:\n"
                              "    bound:\n"
                              "        let a: Integer = 1\n"
                              "    return a\n",
                              SourceLocation{4, 12}, kUndefinedIdentifier);
    }
    SECTION("an assignment in the enclosing block after the suite") {
        checkDeclarationError("function main():\n"
                              "    bound:\n"
                              "        let a: Integer = 1\n"
                              "    a = 2\n",
                              SourceLocation{4, 5}, kUndefinedIdentifier);
    }
    SECTION("a use in a sibling suite") {
        checkDeclarationError("function main():\n"
                              "    bound:\n"
                              "        let a: Integer = 1\n"
                              "    bound:\n"
                              "        let b: Integer = a\n",
                              SourceLocation{5, 26}, kUndefinedIdentifier);
    }
    SECTION("the draft's example") {
        checkDeclarationError("function main(): Integer:\n"
                              "    bound:\n"
                              "        let output: String = \"Hello World\"\n"
                              "        echo(output) // Should print \"Hello World\"\n"
                              "\n"
                              "    // `bound` block ends and `output` is deleted.\n"
                              "    echo(output) // Should throw an error.\n",
                              SourceLocation{7, 10}, kUndefinedIdentifier);
    }
}

TEST_CASE("T5-SCOPE-4 a duplicate in one bound suite fails at the second name") {
    SECTION("let/let") {
        checkDeclarationError("function main():\n"
                              "    bound:\n"
                              "        let a: Integer = 1\n"
                              "        let a: Integer = 2\n",
                              SourceLocation{4, 13}, kDuplicateDeclaration);
    }
    SECTION("let/const") {
        checkDeclarationError("function main():\n"
                              "    bound:\n"
                              "        let a: Integer = 1\n"
                              "        const a: Integer = 2\n",
                              SourceLocation{4, 15}, kDuplicateDeclaration);
    }
    SECTION("let/symbol") {
        checkDeclarationError("function main():\n"
                              "    bound:\n"
                              "        let a: Integer = 1\n"
                              "        symbol a\n",
                              SourceLocation{4, 16}, kDuplicateDeclaration);
    }
    SECTION("in a nested suite") {
        checkDeclarationError("function main():\n"
                              "    bound:\n"
                              "        bound:\n"
                              "            symbol a\n"
                              "            let a: Integer = 1\n",
                              SourceLocation{5, 17}, kDuplicateDeclaration);
    }
}

TEST_CASE("T5-SCOPE-5 a bound-suite name that matches a module-level name is rejected") {
    SECTION("a module function") {
        checkDeclarationError("function helper(): null:\n    pass\n"
                              "function main():\n"
                              "    bound:\n"
                              "        let helper: Integer = 1\n",
                              SourceLocation{5, 13}, kModuleLevelName);
    }
    SECTION("a module constant declared after the function") {
        checkDeclarationError("function main():\n"
                              "    bound:\n"
                              "        const LIMIT: Integer = 2\n"
                              "const LIMIT: Integer = 1\n",
                              SourceLocation{3, 15}, kModuleLevelName);
    }
    SECTION("a module symbol, in a nested suite") {
        checkDeclarationError("symbol tag\n"
                              "function main():\n"
                              "    bound:\n"
                              "        bound:\n"
                              "            symbol tag\n",
                              SourceLocation{5, 20}, kModuleLevelName);
    }
}

TEST_CASE("T5-SCOPE-6 a bound-suite name may not hide a visible enclosing name (OQ-6)") {
    SECTION("a parameter") {
        checkDeclarationError("function f(p: Integer): null:\n"
                              "    bound:\n"
                              "        let p: Integer = 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 13}, kDuplicateDeclaration);
    }
    SECTION("a function-scope let declared before the suite") {
        checkDeclarationError("function main():\n"
                              "    let x: Integer = 1\n"
                              "    bound:\n"
                              "        let x: String = \"a\"\n",
                              SourceLocation{4, 13}, kDuplicateDeclaration);
    }
    SECTION("a name in an enclosing block") {
        checkDeclarationError("function main():\n"
                              "    bound:\n"
                              "        let x: Integer = 1\n"
                              "        bound:\n"
                              "            symbol x\n",
                              SourceLocation{5, 20}, kDuplicateDeclaration);
    }
    SECTION("a name in a block two levels out") {
        checkDeclarationError("function main():\n"
                              "    bound:\n"
                              "        const x: Integer = 1\n"
                              "        bound:\n"
                              "            bound:\n"
                              "                let x: Integer = 2\n",
                              SourceLocation{6, 21}, kDuplicateDeclaration);
    }
    SECTION("sibling suites may declare the same name") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    bound:\n"
                                       "        let x: Integer = 1\n"
                                       "    bound:\n"
                                       "        let x: String = \"a\"\n"
                                       "    bound:\n"
                                       "        symbol x\n"));
    }
    SECTION("nested siblings may declare the same name") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    bound:\n"
                                       "        bound:\n"
                                       "            let x: Integer = 1\n"
                                       "        bound:\n"
                                       "            let x: Integer = 2\n"));
    }
    SECTION("a name may be declared again after its suite has ended") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    bound:\n"
                                       "        let x: Integer = 1\n"
                                       "    let x: String = \"a\"\n"));
    }
}

TEST_CASE("OQ-18 the names of a bound suite are checked before its statements") {
    const std::string prefix = "function main(): Integer:\n"
                               "    bound:\n"
                               "        let a: Integer = \"x\"\n"
                               "        let b: Integer = 1\n";
    SECTION("the duplicate is reported, not the earlier type mismatch") {
        checkDeclarationError(prefix + "        let b: Integer = 2\n", SourceLocation{5, 13},
                              kDuplicateDeclaration);
    }
    SECTION("without the duplicate, the type mismatch is reported") {
        checkDeclarationError(prefix, SourceLocation{3, 26}, kTypeMismatch);
    }
    SECTION("a nested suite's names are checked when the validator reaches it") {
        checkDeclarationError("function main(): Integer:\n"
                              "    bound:\n"
                              "        let a: Integer = \"x\"\n"
                              "        bound:\n"
                              "            let b: Integer = 1\n"
                              "            let b: Integer = 2\n",
                              SourceLocation{3, 26}, kTypeMismatch);
    }
}

TEST_CASE("T5-SCOPE-7 a bound suite may assign an enclosing let and a parameter") {
    CHECK_NOTHROW(parseAndValidate("function f(p: Integer): Integer:\n"
                                   "    let x: Integer = 1\n"
                                   "    bound:\n"
                                   "        bound:\n"
                                   "            x = 2\n"
                                   "            p = 3\n"
                                   "    return x\n" +
                                   std::string(kTrailingMain)));
    SECTION("the static type of the enclosing target still applies") {
        checkDeclarationError("function main():\n"
                              "    let x: Integer = 1\n"
                              "    bound:\n"
                              "        x = \"a\"\n",
                              SourceLocation{4, 13}, kTypeMismatch);
    }
    SECTION("an enclosing non-nullable constant is still a constant") {
        checkDeclarationError("function main():\n"
                              "    const k: Integer = 1\n"
                              "    bound:\n"
                              "        k = 2\n",
                              SourceLocation{4, 9}, kCannotAssignConstant);
    }
}

TEST_CASE("T5-CONST-1 bound part: writes in a bound suite count like straight-line code") {
    SECTION("written once in the suite and again after it") {
        checkDeclarationError("function main():\n"
                              "    const c: ?Integer\n"
                              "    bound:\n"
                              "        c = 1\n"
                              "    c = 2\n",
                              SourceLocation{5, 5}, kCannotAssignConstant);
    }
    SECTION("written in two sibling suites") {
        checkDeclarationError("function main():\n"
                              "    const c: ?Integer\n"
                              "    bound:\n"
                              "        c = 1\n"
                              "    bound:\n"
                              "        c = 2\n",
                              SourceLocation{6, 9}, kCannotAssignConstant);
    }
    SECTION("written once in a nested suite only") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    const c: ?Integer\n"
                                       "    bound:\n"
                                       "        bound:\n"
                                       "            c = 1\n"));
    }
}

TEST_CASE("Plan 0005 section 4.12 a statement after return in a bound suite is rejected") {
    SECTION("in the suite") {
        checkDeclarationError("function main():\n"
                              "    bound:\n"
                              "        return 0\n"
                              "        pass\n",
                              SourceLocation{4, 9}, kStatementAfterReturn);
    }
    SECTION("in a nested suite") {
        checkDeclarationError("function main():\n"
                              "    bound:\n"
                              "        bound:\n"
                              "            return 0\n"
                              "            let a: Integer = 1\n",
                              SourceLocation{5, 13}, kStatementAfterReturn);
    }
    SECTION("a statement after a suite that returns is not this error") {
        // There is no static return-path analysis: the suite is not itself a `return`.
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    bound:\n"
                                       "        return 0\n"
                                       "    pass\n"));
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 4: `if`, `elseif`, and `else` (sections 4.4, 4.5, 4.6, 4.11, 4.12, 5.3, 6.1).
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0005 section 5.3 M11.
constexpr std::string_view kConditionMustBeBoolean = "condition must be Boolean";

/// `main`'s first eight lines: declarations of every kind of condition operand used below. The
/// statement after it is on line 9.
constexpr std::string_view kConditionOperands = "function main():\n"
                                                "    let n: Integer = 1\n"
                                                "    let q: ?Boolean = true\n"
                                                "    let o: Object = true\n"
                                                "    symbol s\n"
                                                "    let y: Symbol = s\n"
                                                "    let f: Float = 1.5\n"
                                                "    let t: String = \"a\"\n";

/// A condition, as source text, whose static type is not `Boolean`.
struct BadConditionCase {
    std::string_view name;
    std::string_view condition;
};

/// T5-COND-2: conditions after kConditionOperands that are `condition must be Boolean`.
constexpr std::array<BadConditionCase, 11> kBadConditions{{
    {"Integer variable", "n"},
    {"?Boolean variable", "q"},
    {"Object variable holding true", "o"},
    {"null", "null"},
    {"String literal \"true\"", "\"true\""},
    {"Symbol variable", "y"},
    {"Float variable", "f"},
    {"String variable", "t"},
    {"Integer literal", "1"},
    {"Integer arithmetic", "n + 1"},
    {"negated Integer", "-n"},
}};

/// One `elseif b:` clause with a `pass` suite, at the indentation of an `if` in `main`.
constexpr std::string_view kValidatorElseifClause = "    elseif b:\n        pass\n";

} // namespace

TEST_CASE("T5-COND-1 Boolean conditions of if and elseif are valid") {
    SECTION("the section 4.5 examples") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let b: Boolean = true\n"
                                       "    let n: Integer = 1\n"
                                       "    if b:\n"
                                       "        pass\n"
                                       "    if !b:\n"
                                       "        pass\n"
                                       "    elseif n == 1:\n"
                                       "        pass\n"
                                       "    elseif (n == 1):\n"
                                       "        pass\n"
                                       "    elseif b != false:\n"
                                       "        pass\n"
                                       "    else:\n"
                                       "        pass\n"));
    }
    SECTION("literals, constants, parameters, and calls of Boolean functions") {
        CHECK_NOTHROW(parseAndValidate("const FLAG: Boolean = true\n"
                                       "function yes(): Boolean:\n"
                                       "    return true\n"
                                       "function f(p: Boolean): null:\n"
                                       "    if true:\n"
                                       "        pass\n"
                                       "    elseif FLAG:\n"
                                       "        pass\n"
                                       "    elseif p:\n"
                                       "        pass\n"
                                       "    elseif yes():\n"
                                       "        pass\n" +
                                       std::string(kTrailingMain)));
    }
}

TEST_CASE("T5-COND-2 an if or elseif condition that is not Boolean fails at its first byte") {
    for (const BadConditionCase& badCase : kBadConditions) {
        INFO(badCase.name);
        DYNAMIC_SECTION("if " << badCase.name) {
            checkDeclarationError(std::string(kConditionOperands) + "    if " +
                                      std::string(badCase.condition) + ":\n        pass\n",
                                  SourceLocation{9, 8}, kConditionMustBeBoolean);
        }
        DYNAMIC_SECTION("elseif " << badCase.name) {
            checkDeclarationError(std::string(kConditionOperands) +
                                      "    if true:\n        pass\n    elseif " +
                                      std::string(badCase.condition) + ":\n        pass\n",
                                  SourceLocation{11, 12}, kConditionMustBeBoolean);
        }
    }
    SECTION("a bare symbol condition is symbol not allowed here") {
        checkDeclarationError(std::string(kConditionOperands) + "    if s:\n        pass\n",
                              SourceLocation{9, 8}, kSymbolNotAllowed);
        checkDeclarationError(std::string(kConditionOperands) +
                                  "    if true:\n        pass\n    elseif s:\n        pass\n",
                              SourceLocation{11, 12}, kSymbolNotAllowed);
    }
}

TEST_CASE("T5-COND-3 a condition that calls a Function parameter is not Boolean") {
    SECTION("if check():") {
        checkDeclarationError("function f(check: Function): null:\n"
                              "    if check():\n"
                              "        pass\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 8}, kConditionMustBeBoolean);
    }
    SECTION("elseif check():") {
        checkDeclarationError("function f(check: Function): null:\n"
                              "    if true:\n"
                              "        pass\n"
                              "    elseif check():\n"
                              "        pass\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{4, 12}, kConditionMustBeBoolean);
    }
}

TEST_CASE("T5-SCOPE-2 a name declared in an if, elseif, or else suite is not visible after it") {
    SECTION("if suite") {
        checkDeclarationError("function main(): Integer:\n"
                              "    if true:\n"
                              "        let a: Integer = 1\n"
                              "    return a\n",
                              SourceLocation{4, 12}, kUndefinedIdentifier);
    }
    SECTION("elseif suite") {
        checkDeclarationError("function main(): Integer:\n"
                              "    if false:\n"
                              "        pass\n"
                              "    elseif true:\n"
                              "        let a: Integer = 1\n"
                              "    return a\n",
                              SourceLocation{6, 12}, kUndefinedIdentifier);
    }
    SECTION("else suite") {
        checkDeclarationError("function main(): Integer:\n"
                              "    if false:\n"
                              "        pass\n"
                              "    else:\n"
                              "        let a: Integer = 1\n"
                              "    return a\n",
                              SourceLocation{6, 12}, kUndefinedIdentifier);
    }
    SECTION("an elseif condition does not see the if suite's names") {
        checkDeclarationError("function main():\n"
                              "    if true:\n"
                              "        let a: Boolean = true\n"
                              "    elseif a:\n"
                              "        pass\n",
                              SourceLocation{4, 12}, kUndefinedIdentifier);
    }
    SECTION("an else suite does not see the if suite's names") {
        checkDeclarationError("function main():\n"
                              "    if true:\n"
                              "        let a: Integer = 1\n"
                              "    else:\n"
                              "        a = 2\n",
                              SourceLocation{5, 9}, kUndefinedIdentifier);
    }
    SECTION("the if, elseif, and else suites may declare the same name") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    if true:\n"
                                       "        let x: Integer = 1\n"
                                       "    elseif false:\n"
                                       "        let x: String = \"a\"\n"
                                       "    else:\n"
                                       "        symbol x\n"
                                       "    let x: Boolean = true\n"));
    }
    SECTION("a suite name may not hide a function-scope let (OQ-6)") {
        checkDeclarationError("function main():\n"
                              "    let x: Integer = 1\n"
                              "    if true:\n"
                              "        let x: String = \"a\"\n",
                              SourceLocation{4, 13}, kDuplicateDeclaration);
    }
}

TEST_CASE("T5-SCOPE-10 the names of an if suite are checked before its statements") {
    const std::string prefix = "function main(): Integer:\n"
                               "    if true:\n"
                               "        let a: Integer = \"x\"\n"
                               "        let b: Integer = 1\n";
    SECTION("the duplicate is reported, not the earlier type mismatch") {
        checkDeclarationError(prefix + "        let b: Integer = 2\n", SourceLocation{5, 13},
                              kDuplicateDeclaration);
    }
    SECTION("without the duplicate, the type mismatch is reported") {
        checkDeclarationError(prefix, SourceLocation{3, 26}, kTypeMismatch);
    }
}

TEST_CASE("T5-NEST-5 validate: an if with 100,000 elseif clauses") {
    constexpr std::size_t kElseifCount = 100'000;
    const std::string prefix = "function main():\n    let b: Boolean = false\n    if b:\n"
                               "        pass\n";
    SECTION("every condition Boolean, with an else") {
        std::string source = prefix;
        source.reserve(prefix.size() + kElseifCount * kValidatorElseifClause.size() + 32);
        for (std::size_t index = 0; index != kElseifCount; ++index) {
            source += kValidatorElseifClause;
        }
        source += "    else:\n        pass\n";
        CHECK_NOTHROW(parseAndValidate(source));
    }
    SECTION("the last condition is not Boolean") {
        std::string source = prefix;
        source.reserve(prefix.size() + kElseifCount * kValidatorElseifClause.size() + 32);
        for (std::size_t index = 0; index != kElseifCount - 1; ++index) {
            source += kValidatorElseifClause;
        }
        source += "    elseif 1:\n        pass\n";
        // Lines 1-4 are the prefix; each good clause takes two lines.
        checkDeclarationError(source, SourceLocation{4 + 2 * (kElseifCount - 1) + 1, 12},
                              kConditionMustBeBoolean);
    }
}

TEST_CASE("T5-CONST-1 if parts: nullable constants written under if, elseif, and else") {
    SECTION("written in an if suite and again after it: possibly assigned, valid") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    const c: ?Integer\n"
                                       "    if true:\n"
                                       "        c = 1\n"
                                       "    c = 2\n"));
    }
    SECTION("written in an else suite only and again after it: valid") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    const c: ?Integer\n"
                                       "    if true:\n"
                                       "        pass\n"
                                       "    else:\n"
                                       "        c = 1\n"
                                       "    c = 2\n"));
    }
    SECTION("written in an if and an elseif suite with no else, then after: valid") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    const c: ?Integer\n"
                                       "    if true:\n"
                                       "        c = 1\n"
                                       "    elseif false:\n"
                                       "        c = 2\n"
                                       "    c = 3\n"));
    }
    SECTION("written in the if and else suites and again after: definitely assigned") {
        checkDeclarationError("function main():\n"
                              "    const c: ?Integer\n"
                              "    if true:\n"
                              "        c = 1\n"
                              "    else:\n"
                              "        c = 2\n"
                              "    c = 3\n",
                              SourceLocation{7, 5}, kCannotAssignConstant);
    }
    SECTION("written in every suite of if, elseif, and else, then after: definitely assigned") {
        checkDeclarationError("function main():\n"
                              "    const c: ?Integer\n"
                              "    if true:\n"
                              "        c = 1\n"
                              "    elseif false:\n"
                              "        c = 2\n"
                              "    else:\n"
                              "        c = 3\n"
                              "    c = 4\n",
                              SourceLocation{9, 5}, kCannotAssignConstant);
    }
    SECTION("an elseif suite that does not write keeps it possibly assigned") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    const c: ?Integer\n"
                                       "    if true:\n"
                                       "        c = 1\n"
                                       "    elseif false:\n"
                                       "        pass\n"
                                       "    else:\n"
                                       "        c = 3\n"
                                       "    c = 4\n"));
    }
    SECTION("written before the if and again in a suite") {
        checkDeclarationError("function main():\n"
                              "    const c: ?Integer\n"
                              "    c = 1\n"
                              "    if true:\n"
                              "        c = 2\n",
                              SourceLocation{5, 9}, kCannotAssignConstant);
    }
    SECTION("written twice in one suite") {
        checkDeclarationError("function main():\n"
                              "    const c: ?Integer\n"
                              "    if true:\n"
                              "        c = 1\n"
                              "        c = 2\n",
                              SourceLocation{5, 9}, kCannotAssignConstant);
    }
    SECTION("a nested if and else that both write definitely assign it in the outer suite") {
        checkDeclarationError("function main():\n"
                              "    const c: ?Integer\n"
                              "    if true:\n"
                              "        if false:\n"
                              "            c = 1\n"
                              "        else:\n"
                              "            c = 2\n"
                              "    else:\n"
                              "        c = 3\n"
                              "    c = 4\n",
                              SourceLocation{10, 5}, kCannotAssignConstant);
    }
    SECTION("a nested if without else only possibly assigns it") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    const c: ?Integer\n"
                                       "    if true:\n"
                                       "        if false:\n"
                                       "            c = 1\n"
                                       "    else:\n"
                                       "        c = 3\n"
                                       "    c = 4\n"));
    }
    // Regression (Task 4 review round 1): a suite left possibly assigned by a nested `if`
    // without `else` is the only suite that can assign the constant.
    SECTION("the only assigning suite is possibly assigned by a nested if without else") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    const c: ?Integer\n"
                                       "    if true:\n"
                                       "        if false:\n"
                                       "            c = 1\n"
                                       "    c = 2\n"));
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    const c: ?Integer\n"
                                       "    if true:\n"
                                       "        if false:\n"
                                       "            c = 1\n"
                                       "    else:\n"
                                       "        pass\n"
                                       "    c = 2\n"));
        checkDeclarationError("function main():\n"
                              "    const c: ?Integer\n"
                              "    if true:\n"
                              "        if false:\n"
                              "            c = 1\n"
                              "    else:\n"
                              "        pass\n"
                              "    c = 2\n"
                              "    c = 3\n",
                              SourceLocation{9, 5}, kCannotAssignConstant);
    }
    SECTION("every suite only possibly assigns it: still writable after the if") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    const c: ?Integer\n"
                                       "    if true:\n"
                                       "        if false:\n"
                                       "            c = 1\n"
                                       "    else:\n"
                                       "        if true:\n"
                                       "            c = 2\n"
                                       "    c = 3\n"));
    }
}

TEST_CASE("T5-IF-3 a statement after return in an if, elseif, or else suite is rejected") {
    SECTION("if suite") {
        checkDeclarationError("function main():\n"
                              "    if true:\n"
                              "        return 0\n"
                              "        pass\n",
                              SourceLocation{4, 9}, kStatementAfterReturn);
    }
    SECTION("elseif suite") {
        checkDeclarationError("function main():\n"
                              "    if false:\n"
                              "        pass\n"
                              "    elseif true:\n"
                              "        return 0\n"
                              "        echo(\"x\")\n",
                              SourceLocation{6, 9}, kStatementAfterReturn);
    }
    SECTION("else suite") {
        checkDeclarationError("function main():\n"
                              "    if false:\n"
                              "        pass\n"
                              "    else:\n"
                              "        return 0\n"
                              "        let a: Integer = 1\n",
                              SourceLocation{6, 9}, kStatementAfterReturn);
    }
    SECTION("a statement after an if whose suites all return is not this error") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    if true:\n"
                                       "        return 0\n"
                                       "    else:\n"
                                       "        return 1\n"
                                       "    pass\n"));
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 5: `while` (sections 4.4, 4.5, 4.7, 4.11, 5.3).
// ---------------------------------------------------------------------------------------------

TEST_CASE("T5-COND-1 while part: Boolean while conditions are valid") {
    CHECK_NOTHROW(parseAndValidate("const FLAG: Boolean = false\n"
                                   "function yes(): Boolean:\n"
                                   "    return false\n"
                                   "function f(p: Boolean): null:\n"
                                   "    let b: Boolean = false\n"
                                   "    let n: Integer = 1\n"
                                   "    while b != false:\n"
                                   "        pass\n"
                                   "    while b:\n"
                                   "        pass\n"
                                   "    while (n == 2):\n"
                                   "        pass\n"
                                   "    while !true:\n"
                                   "        pass\n"
                                   "    while FLAG:\n"
                                   "        pass\n"
                                   "    while p:\n"
                                   "        pass\n"
                                   "    while yes():\n"
                                   "        pass\n" +
                                   std::string(kTrailingMain)));
}

TEST_CASE("T5-COND-2 while part: a while condition that is not Boolean fails at its first byte") {
    SECTION("while 1:") {
        checkDeclarationError("function main():\n"
                              "    while 1:\n"
                              "        pass\n",
                              SourceLocation{2, 11}, kConditionMustBeBoolean);
    }
    for (const BadConditionCase& badCase : kBadConditions) {
        DYNAMIC_SECTION("while " << badCase.name) {
            checkDeclarationError(std::string(kConditionOperands) + "    while " +
                                      std::string(badCase.condition) + ":\n        pass\n",
                                  SourceLocation{9, 11}, kConditionMustBeBoolean);
        }
    }
    SECTION("a bare symbol condition is symbol not allowed here") {
        checkDeclarationError(std::string(kConditionOperands) + "    while s:\n        pass\n",
                              SourceLocation{9, 11}, kSymbolNotAllowed);
    }
}

TEST_CASE("T5-COND-3 while part: while check(): with a Function parameter is not Boolean") {
    checkDeclarationError("function f(check: Function): null:\n"
                          "    while check():\n"
                          "        pass\n" +
                              std::string(kTrailingMain),
                          SourceLocation{2, 11}, kConditionMustBeBoolean);
}

TEST_CASE("T5-SCOPE-2 while part: a name declared in a while suite is not visible after it") {
    SECTION("used after the loop") {
        checkDeclarationError("function main(): Integer:\n"
                              "    let b: Boolean = false\n"
                              "    while b:\n"
                              "        let a: Integer = 1\n"
                              "    return a\n",
                              SourceLocation{5, 12}, kUndefinedIdentifier);
    }
    SECTION("the condition does not see the body's names") {
        checkDeclarationError("function main():\n"
                              "    while a:\n"
                              "        let a: Boolean = false\n",
                              SourceLocation{2, 11}, kUndefinedIdentifier);
    }
    SECTION("the name may be declared again after the loop") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    while false:\n"
                                       "        let a: Integer = 1\n"
                                       "    let a: String = \"a\"\n"));
    }
    SECTION("a body name may not hide a function-scope let (OQ-6)") {
        checkDeclarationError("function main():\n"
                              "    let x: Integer = 1\n"
                              "    while false:\n"
                              "        let x: String = \"a\"\n",
                              SourceLocation{4, 13}, kDuplicateDeclaration);
    }
}

TEST_CASE("T5-SCOPE-8 validate: a while body declares a let and a symbol once per iteration") {
    CHECK_NOTHROW(parseAndValidate("function main():\n"
                                   "    let i: Integer = 0\n"
                                   "    while i != 3:\n"
                                   "        let t: Integer = i\n"
                                   "        symbol s\n"
                                   "        i = i + 1\n"));
}

TEST_CASE("T5-CONST-1 while part: a write in a while body passes validation") {
    SECTION("written once in the body, which can run more than once") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    const c: ?Integer\n"
                                       "    let i: Integer = 0\n"
                                       "    while i != 2:\n"
                                       "        c = i\n"
                                       "        i = i + 1\n"));
    }
    SECTION("written in the body and again after the loop: possibly assigned, valid") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    const c: ?Integer\n"
                                       "    while false:\n"
                                       "        c = 1\n"
                                       "    c = 2\n"));
    }
    SECTION("written in a nested if in the body: valid") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    const c: ?Integer\n"
                                       "    while false:\n"
                                       "        if true:\n"
                                       "            c = 1\n"));
    }
    SECTION("definitely assigned before the loop and written in the body") {
        checkDeclarationError("function main():\n"
                              "    const c: ?Integer\n"
                              "    c = 1\n"
                              "    while false:\n"
                              "        c = 2\n",
                              SourceLocation{5, 9}, kCannotAssignConstant);
    }
}

TEST_CASE("Plan 0005 section 4.12 a statement after return in a while suite is rejected") {
    checkDeclarationError("function main():\n"
                          "    while true:\n"
                          "        return 0\n"
                          "        pass\n",
                          SourceLocation{4, 9}, kStatementAfterReturn);
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 7: the ternary (sections 4.5, 4.9, 4.13, 5.3).
// ---------------------------------------------------------------------------------------------

namespace {

/// The header of a function whose parameters are used by the ternary cases below: a Boolean
/// `c`, two `?String` values `s` and `t`, and a Function `g`. Its first statement is on line 2.
constexpr std::string_view kTernaryParameters =
    "function f(c: Boolean, s: ?String, t: ?String, g: Function): null:\n";

/// Requires that @p line, the only statement of kTernaryParameters's function, passes
/// validation.
void checkTernaryLineValid(std::string_view line) {
    INFO("line: " << line);
    CHECK_NOTHROW(parseAndValidate(std::string(kTernaryParameters) + "    " + std::string(line) +
                                   "\n" + std::string(kTrailingMain)));
}

/// Requires that @p line, the only statement of kTernaryParameters's function, is the
/// declaration error @p message at line 2, column @p column.
void checkTernaryLineError(std::string_view line, std::size_t column, std::string_view message) {
    checkDeclarationError(std::string(kTernaryParameters) + "    " + std::string(line) + "\n" +
                              std::string(kTrailingMain),
                          SourceLocation{2, column}, message);
}

} // namespace

TEST_CASE("T5-TERN-3 a ternary has its branches' shared static type, otherwise Object") {
    SECTION("if c then 1 else 2 is Integer, so a String target is a type mismatch at the if") {
        // `    let x: String = ` is 20 bytes: the `if` is at column 21.
        checkTernaryLineError("let x: String = if c then 1 else 2", 21, kTypeMismatch);
        checkTernaryLineValid("let x: Integer = if c then 1 else 2");
    }
    SECTION("if c then 1 else \"a\" is Object, so an Integer target passes validation") {
        checkTernaryLineValid("let x: Integer = if c then 1 else \"a\"");
        checkTernaryLineValid("let x: String = if c then 1 else \"a\"");
    }
    SECTION("if c then 1 else 2.0 is Object") {
        checkTernaryLineValid("let x: Integer = if c then 1 else 2.0");
        checkTernaryLineValid("let x: Float = if c then 1 else 2.0");
    }
    SECTION("both branches Integer or Float: the ternary is Integer or Float") {
        checkTernaryLineValid("let x: Integer = if c then 2 ** 3 else 3 ** 2");
        checkTernaryLineError("let x: String = if c then 2 ** 3 else 3 ** 2", 21,
                              kTypeMismatch);
    }
    SECTION("an Integer or Float branch and an Integer branch differ: the ternary is Object") {
        checkTernaryLineValid("let x: String = if c then 2 ** 3 else 1");
    }
    SECTION("a ternary branch that is itself a ternary") {
        checkTernaryLineError("let x: String = if c then 1 else if c then 2 else 3", 21,
                              kTypeMismatch);
        checkTernaryLineValid("let x: Integer = if c then 1 else if c then 2 else \"a\"");
    }
}

TEST_CASE("T5-TERN-5 null, nullable, and dynamic branches (OQ-8)") {
    SECTION("if c then null else 1 is ?Object") {
        checkTernaryLineValid("let x: ?Object = if c then null else 1");
        // `    let x: Object = ` is 20 bytes.
        checkTernaryLineError("let x: Object = if c then null else 1", 21,
                              kNullableForNonNullable);
        // `    let x: Integer = ` is 21 bytes.
        checkTernaryLineError("let x: Integer = if c then null else 1", 22,
                              kNullableForNonNullable);
    }
    SECTION("if c then s else t with s: ?String and t: ?String is ?String") {
        checkTernaryLineValid("let x: ?String = if c then s else t");
        checkTernaryLineError("let x: String = if c then s else t", 21, kNullableForNonNullable);
        checkTernaryLineError("let x: Integer = if c then s else t", 22, kTypeMismatch);
    }
    SECTION("if c then s else 1 is ?Object") {
        checkTernaryLineValid("let x: ?Integer = if c then s else 1");
        checkTernaryLineError("let x: Integer = if c then s else 1", 22,
                              kNullableForNonNullable);
        checkTernaryLineError("let x: String = if c then s else 1", 21, kNullableForNonNullable);
    }
    SECTION("if c then s else \"a\" (?String and String differ) is ?Object") {
        checkTernaryLineError("let x: Integer = if c then s else \"a\"", 22,
                              kNullableForNonNullable);
    }
    SECTION("if c then s else null is ?Object") {
        checkTernaryLineValid("let x: ?Integer = if c then s else null");
        checkTernaryLineError("let x: String = if c then s else null", 21,
                              kNullableForNonNullable);
    }
    SECTION("if c then null else null is null") {
        checkTernaryLineValid("let x: ?Integer = if c then null else null");
        // `    let x: null = ` is 18 bytes.
        checkTernaryLineValid("let x: null = if c then null else null");
        checkTernaryLineError("let x: Integer = if c then null else null", 22, kTypeMismatch);
    }
    SECTION("a branch that calls a Function parameter makes the ternary dynamic") {
        checkTernaryLineValid("let x: Integer = if c then g() else 1");
        checkTernaryLineValid("let x: Integer = if c then 1 else g()");
        // Object would be disjoint from null; dynamic is checked at runtime.
        checkTernaryLineValid("let x: null = if c then g() else 1");
        checkTernaryLineValid("let x: String = if c then g() else 1");
    }
    SECTION("the dynamic ternary as a condition is condition must be Boolean") {
        checkDeclarationError(std::string(kTernaryParameters) +
                                  "    if if c then g() else 1:\n        pass\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 8}, kConditionMustBeBoolean);
        // Groups are transparent (plan 0004 DQ-15): the condition is located at the inner `if`.
        checkDeclarationError(std::string(kTernaryParameters) +
                                  "    if (if c then g() else true):\n        pass\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 9}, kConditionMustBeBoolean);
    }
    SECTION("a bare symbol branch is symbol not allowed here at the name") {
        checkDeclarationError(std::string(kTernaryParameters) +
                                  "    symbol y\n"
                                  "    let x: Object = if c then y else 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 31}, kSymbolNotAllowed);
        checkDeclarationError(std::string(kTernaryParameters) +
                                  "    symbol y\n"
                                  "    let x: Object = if c then 1 else y\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 38}, kSymbolNotAllowed);
    }
}

TEST_CASE("T5-COND-1 ternary part: a Boolean ternary is a valid condition") {
    CHECK_NOTHROW(parseAndValidate("function main():\n"
                                   "    let b: Boolean = true\n"
                                   "    if (if b then true else false):\n"
                                   "        pass\n"
                                   "    while if b then false else false:\n"
                                   "        pass\n"
                                   "    let n: Integer = if b then 1 else 2\n"));
}

TEST_CASE(
    "T5-COND-2 ternary part: a ternary condition that is not Boolean fails at its first byte") {
    SECTION("if (if b then true else 1): is condition must be Boolean at the inner if") {
        // Groups are transparent (plan 0004 DQ-15): the condition is located at the inner `if`.
        checkDeclarationError("function main():\n"
                              "    let b: Boolean = true\n"
                              "    if (if b then true else 1):\n"
                              "        pass\n",
                              SourceLocation{3, 9}, kConditionMustBeBoolean);
    }
    SECTION("the ternary condition n in if n then 1 else 2 fails at the n") {
        // `    return if ` is 14 bytes.
        checkDeclarationError("function main():\n"
                              "    let n: Integer = 1\n"
                              "    return if n then 1 else 2\n",
                              SourceLocation{3, 15}, kConditionMustBeBoolean);
    }
    for (const BadConditionCase& badCase : kBadConditions) {
        DYNAMIC_SECTION("ternary condition " << badCase.name) {
            // `    return if ` is 14 bytes.
            checkDeclarationError(std::string(kConditionOperands) + "    return if " +
                                      std::string(badCase.condition) + " then 1 else 2\n",
                                  SourceLocation{9, 15}, kConditionMustBeBoolean);
        }
    }
    SECTION("a bare symbol ternary condition is symbol not allowed here") {
        checkDeclarationError(std::string(kConditionOperands) +
                                  "    return if s then 1 else 2\n",
                              SourceLocation{9, 15}, kSymbolNotAllowed);
    }
}

TEST_CASE("T5-COND-3 ternary part: a ternary condition that calls a Function parameter") {
    checkDeclarationError("function f(check: Function): Integer:\n"
                          "    return if check() then 1 else 2\n" +
                              std::string(kTrailingMain),
                          SourceLocation{2, 15}, kConditionMustBeBoolean);
}

TEST_CASE("T5-NEST-2 validate: 255 right-nested ternaries in a return in main") {
    CHECK_NOTHROW(parseAndValidate("function main():\n"
                                   "    let c: Boolean = false\n"
                                   "    return " +
                                   repeatedText("if c then 1 else ", 255) + "0\n"));
}

TEST_CASE("T5-MOD-1 module-level ternaries follow the module-level initializer rules") {
    SECTION("const N: Integer = if FLAG then 1 else 2 is valid") {
        CHECK_NOTHROW(parseAndValidate("const FLAG: Boolean = true\n"
                                       "const N: Integer = if FLAG then 1 else 2\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("the static type and the condition rule apply") {
        checkDeclarationError("const FLAG: Boolean = true\n"
                              "const S: String = if FLAG then 1 else 2\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 19}, kTypeMismatch);
        checkDeclarationError("const N: Integer = if 1 then 1 else 2\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 23}, kConditionMustBeBoolean);
    }
    SECTION("a call inside a module-level ternary is not allowed") {
        // `const N: Integer = if FLAG then ` is 32 bytes.
        checkDeclarationError("const FLAG: Boolean = true\n"
                              "const N: Integer = if FLAG then one() else 2\n"
                              "function one(): Integer:\n"
                              "    return 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 33}, kNotAllowedInModuleInitializer);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 12: casts (sections 4.10, 4.13, 5.3).
// ---------------------------------------------------------------------------------------------

namespace {

/// The header of a function whose parameters are used by the cast cases below, one of each
/// class. Its first statement is on line 2.
constexpr std::string_view kCastParameters =
    "function f(n: Integer, x: Float, s: String, b: Boolean, g: Function, t: Symbol, "
    "o: Object): null:\n";

/// Requires that @p lines (each indented and ending with a newline), the body of
/// kCastParameters's function, pass validation.
void checkCastBodyValid(std::string_view lines) {
    INFO("body:\n" << lines);
    CHECK_NOTHROW(parseAndValidate(std::string(kCastParameters) + std::string(lines) +
                                   std::string(kTrailingMain)));
}

/// Requires that @p line, the only statement of kCastParameters's function, passes validation.
void checkCastLineValid(std::string_view line) {
    checkCastBodyValid("    " + std::string(line) + "\n");
}

/// Requires that @p line, the only statement of kCastParameters's function, is the declaration
/// error @p message at line 2, column @p column.
void checkCastLineError(std::string_view line, std::size_t column, std::string_view message) {
    checkDeclarationError(std::string(kCastParameters) + "    " + std::string(line) + "\n" +
                              std::string(kTrailingMain),
                          SourceLocation{2, column}, message);
}

} // namespace

TEST_CASE("T5-CAST-6 a cast's static type is its cast type") {
    SECTION("let s: String = (String) n is valid with no runtime check") {
        checkCastLineValid("let v: String = (String) n");
    }
    SECTION("let i: Integer = (String) n is a type mismatch at the (") {
        // `    let v: Integer = ` is 21 bytes.
        checkCastLineError("let v: Integer = (String) n", 22, kTypeMismatch);
    }
    SECTION("every cast type gives its own static type") {
        checkCastLineValid("let v: Integer = (Integer) o");
        checkCastLineValid("let v: Float = (Float) n");
        checkCastLineValid("let v: String = (String) x");
        checkCastLineValid("let v: Boolean = (Boolean) o");
        checkCastLineValid("let v: Symbol = (Symbol) t");
        checkCastLineValid("let v: Function = (Function) g");
        checkCastLineValid("let v: ?Integer = (Integer) s");
        checkCastLineValid("let v: Object = (String) n");
        // `    let v: Float = ` is 19 bytes.
        checkCastLineError("let v: Float = (Integer) x", 20, kTypeMismatch);
        // `    let v: Boolean = ` is 21 bytes.
        checkCastLineError("let v: Boolean = (Function) g", 22, kTypeMismatch);
    }
    SECTION("the validator does not reject a cast because of its type pair (D11)") {
        checkCastLineValid("let v: Integer = (Integer) \"a\"");
        checkCastLineValid("let v: Integer = (Integer) 1.5");
        checkCastLineValid("let v: Float = (Float) \"1.0\"");
        checkCastLineValid("let v: String = (String) true");
        checkCastLineValid("let v: Boolean = (Boolean) 1");
        checkCastLineValid("let v: String = (String) null");
        checkCastLineValid("let v: Integer = (Integer) g");
        checkCastLineValid("let v: Float = (Float) t");
        checkCastLineValid("let v: Integer = (Integer) (Boolean) (Function) s");
    }
    SECTION("the operand is checked like any other expression") {
        // `    let v: String = (String) ` is 29 bytes.
        checkCastLineError("let v: String = (String) missing", 30, kUndefinedIdentifier);
        checkCastLineError("let v: String = (String) main", 30, kMainName);
        checkCastLineError("let v: String = (String) !n", 31, kNotOperandBoolean);
        checkCastLineError("let v: String = (String) (1 + \"a\")", 35, kPlusOperand);
    }
    SECTION("a bare symbol operand is symbol not allowed here at the name") {
        checkDeclarationError(std::string(kCastParameters) +
                                  "    symbol y\n"
                                  "    let v: Object = (String) y\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 30}, kSymbolNotAllowed);
        checkDeclarationError(std::string(kCastParameters) +
                                  "    symbol y\n"
                                  "    let v: Symbol = (Symbol) y\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 30}, kSymbolNotAllowed);
    }
    SECTION("a variable holding a symbol is a valid operand") {
        checkCastBodyValid("    symbol y\n"
                           "    let w: Symbol = y\n"
                           "    let v: Symbol = (Symbol) w\n");
    }
}

TEST_CASE("T5-CAST-7 a cast binds tighter than the binary operators (OQ-2)") {
    SECTION("(String) i + 1 is operand of + must be Integer or Float at the (") {
        // `    let v: Object = ` is 20 bytes.
        checkCastLineError("let v: Object = (String) n + 1", 21, kPlusOperand);
    }
    SECTION("(String) (i + 1) converts the sum and is a String") {
        checkCastLineValid("let v: String = (String) (n + 1)");
    }
    SECTION("(Float) 2 ** 3 is a Float") {
        checkCastLineValid("let v: Float = (Float) 2 ** 3");
        // `    let v: Integer = ` is 21 bytes.
        checkCastLineError("let v: Integer = (Float) 2 ** 3", 22, kTypeMismatch);
    }
    SECTION("-(Float) n and (Float) -n are Float") {
        checkCastLineValid("let v: Float = -(Float) n");
        checkCastLineValid("let v: Float = (Float) -n");
    }
    SECTION("!(Boolean) o and (Boolean) !b are Boolean") {
        checkCastLineValid("let v: Boolean = !(Boolean) o");
        checkCastLineValid("let v: Boolean = (Boolean) !b");
    }
}

TEST_CASE("T5-CAST-10 validate: (NullObject) accepts any operand (developer decision)") {
    SECTION("an operand of any static type passes validation") {
        checkCastLineValid("let v: ?Integer = (NullObject) 1");
        checkCastLineValid("let v: ?Integer = (NullObject) \"a\"");
        checkCastLineValid("let v: ?Integer = (NullObject) n");
        checkCastLineValid("let v: ?Integer = (NullObject) x");
        checkCastLineValid("let v: ?Integer = (NullObject) s");
        checkCastLineValid("let v: ?Integer = (NullObject) b");
        checkCastLineValid("let v: ?Integer = (NullObject) g");
        checkCastLineValid("let v: ?Integer = (NullObject) t");
        checkCastLineValid("let v: ?Integer = (NullObject) o");
        checkCastLineValid("let v: ?Integer = (NullObject) null");
        checkCastLineValid("let v: ?Integer = (NullObject) (Integer) s");
        checkCastBodyValid("    let w: ?String = null\n"
                           "    let v: ?Integer = (NullObject) w\n");
        checkCastLineValid("let v: Boolean = (NullObject) 1 == null");
    }
    SECTION("the operand is checked like any other expression") {
        // `    let v: ?Integer = (NullObject) ` is 35 bytes.
        checkCastLineError("let v: ?Integer = (NullObject) missing", 36, kUndefinedIdentifier);
        checkCastLineError("let v: ?Integer = (NullObject) main", 36, kMainName);
        checkCastLineError("let v: ?Integer = (NullObject) !n", 37, kNotOperandBoolean);
    }
    SECTION("a bare symbol operand is symbol not allowed here at the name") {
        checkDeclarationError(std::string(kCastParameters) +
                                  "    symbol y\n"
                                  "    let v: ?Integer = (NullObject) y\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 36}, kSymbolNotAllowed);
    }
}

TEST_CASE("T5-CAST-11 validate: the static type of (NullObject) x is null (developer decision)") {
    SECTION("an expected type that accepts null is valid") {
        checkCastLineValid("let v: ?Integer = (NullObject) 1");
        checkCastLineValid("let v: ?Object = (NullObject) 1");
    }
    SECTION("a non-nullable expected type is a type mismatch at the (") {
        // `    let v: Integer = ` is 21 bytes.
        checkCastLineError("let v: Integer = (NullObject) 1", 22, kTypeMismatch);
        // `    let v: Object = ` is 20 bytes.
        checkCastLineError("let v: Object = (NullObject) 1", 21, kTypeMismatch);
    }
    SECTION("as an operand or a condition, it is checked like the null literal") {
        // `    let v: Object = ` is 20 bytes.
        checkCastLineError("let v: Object = (NullObject) n + 1", 21, kPlusOperand);
        checkCastLineError("let v: Object = null + 1", 21, kPlusOperand);
        // `    if ` is 7 bytes: the cast's `(` is at column 8.
        checkDeclarationError(std::string(kCastParameters) +
                                  "    if (NullObject) b:\n        pass\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 8}, kConditionMustBeBoolean);
    }
}

TEST_CASE("Plan 0005 a cast as a condition is checked by its static type") {
    checkCastBodyValid("    if (Boolean) o:\n"
                       "        pass\n"
                       "    while (Boolean) b:\n"
                       "        pass\n");
    // `    if ` is 7 bytes: the cast's `(` is at column 8.
    checkDeclarationError(std::string(kCastParameters) + "    if (Integer) n:\n        pass\n" +
                              std::string(kTrailingMain),
                          SourceLocation{2, 8}, kConditionMustBeBoolean);
}

TEST_CASE("T5-MOD-1 module-level casts follow the module-level initializer rules") {
    SECTION("const LABEL: String = (String) 42 is valid") {
        CHECK_NOTHROW(parseAndValidate("const LABEL: String = (String) 42\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("a pair that fails at runtime passes validation") {
        CHECK_NOTHROW(parseAndValidate("const X: Object = (Integer) \"1\"\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("a cast of a constant declared earlier is valid") {
        CHECK_NOTHROW(parseAndValidate("const N: Integer = 42\n"
                                       "const LABEL: String = (String) N\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("the static type applies") {
        checkDeclarationError("const S: Integer = (String) 42\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kTypeMismatch);
    }
    SECTION("a call inside a module-level cast is not allowed") {
        // `const N: Integer = (Integer) ` is 29 bytes.
        checkDeclarationError("const N: Integer = (Integer) one()\n"
                              "function one(): Integer:\n"
                              "    return 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 30}, kNotAllowedInModuleInitializer);
    }
    SECTION("a bare symbol operand is symbol not allowed here") {
        // `const X: Object = (String) ` is 27 bytes.
        checkDeclarationError("symbol y\n"
                              "const X: Object = (String) y\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{2, 28}, kSymbolNotAllowed);
    }
}

TEST_CASE("Plan 0005 each cast contributes one expression-height level") {
    // Each cast is one AST level above its operand (plan 0005 section 4.16), like unary `-`.
    SECTION("casts mixed with unary operators and a group") {
        const std::string source = "function t(n: Integer, s: String): Object:\n"
                                   "    return (Integer) (Boolean) (Function) s\n"
                                   "function u(n: Integer): Object:\n"
                                   "    return -(Float) -n\n"
                                   "function v(n: Integer): Object:\n"
                                   "    return (String) (n + 1)\n" +
                                   std::string(kTrailingMain);
        const Program program = parseSource(source);
        CHECK_NOTHROW(validateProgram(program));
        CHECK(expressionHeight(returnedExpression(program, "t")) == 3);
        CHECK(expressionHeight(returnedExpression(program, "u")) == 3);
        CHECK(expressionHeight(returnedExpression(program, "v")) == 2);
    }
    SECTION("255 casts in a function body have height 255") {
        const std::string source = "function t(n: Integer): Integer:\n    return " +
                                   repeatedText("(Integer) ", 255) + "n\n" +
                                   std::string(kTrailingMain);
        const Program program = parseSource(source);
        CHECK_NOTHROW(validateProgram(program));
        CHECK(expressionHeight(returnedExpression(program, "t")) == 255);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 13: comparisons (sections 4.13, 4.17, 5.0 M15, 5.3).
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0005 section 5.0 M15, for each comparison operator.
constexpr std::string_view kLessOperand = "operand of < must be Integer or Float";
constexpr std::string_view kLessEqualOperand = "operand of <= must be Integer or Float";
constexpr std::string_view kGreaterOperand = "operand of > must be Integer or Float";
constexpr std::string_view kGreaterEqualOperand = "operand of >= must be Integer or Float";

/// The header of a function whose parameters are used by the comparison cases below. Its first
/// statement is on line 2.
constexpr std::string_view kComparisonParameters =
    "function c(i: Integer, x: Float, o: Object, g: Function, q: ?Integer): null:\n";

/// Requires that @p lines (each indented and ending with a newline), the body of
/// kComparisonParameters's function, pass validation.
void checkComparisonBodyValid(std::string_view lines) {
    INFO("body:\n" << lines);
    CHECK_NOTHROW(parseAndValidate(std::string(kComparisonParameters) + std::string(lines) +
                                   std::string(kTrailingMain)));
}

/// Requires that @p line, the only statement of kComparisonParameters's function, is the
/// declaration error @p message at line 2, column @p column.
void checkComparisonLineError(std::string_view line, std::size_t column,
                              std::string_view message) {
    checkDeclarationError(std::string(kComparisonParameters) + "    " + std::string(line) + "\n" +
                              std::string(kTrailingMain),
                          SourceLocation{2, column}, message);
}

} // namespace

TEST_CASE("T5-CMP-3 a disjoint, nullable, or bare-symbol comparison operand fails at the operand") {
    // Lines 1-4; the statement under test is on line 5, its expression at column 21.
    const std::string prefix =
        "function f(): null:\n    pass\n"
        "function t(q: ?Integer, n: ?Float, a: Boolean, o: ?Object): Integer:\n"
        "    symbol s\n";
    const auto cases = std::to_array<OperandCase>({
        {"\"a\" < 1", 21, kLessOperand},
        {"true < 1", 21, kLessOperand},
        {"null < 1", 21, kLessOperand},
        {"q < 1", 21, kLessOperand},
        {"1 < s", 25, kLessOperand},
        {"s < 1", 21, kLessOperand},
        {"\"a\" <= 1", 21, kLessEqualOperand},
        {"1 <= n", 26, kLessEqualOperand},
        {"1 <= null", 26, kLessEqualOperand},
        {"\"a\" > 1", 21, kGreaterOperand},
        {"a > 1.5", 21, kGreaterOperand},
        {"f > 1", 21, kGreaterOperand},
        {"\"a\" >= 1", 21, kGreaterEqualOperand},
        {"1 >= \"a\"", 26, kGreaterEqualOperand},
        {"o >= 1", 21, kGreaterEqualOperand},
        {"(1 < 2) < 3", 22, kLessOperand},
        {"1 + 2 < \"a\"", 29, kLessOperand},
        {"1 < (2 > \"a\")", 30, kGreaterOperand},
    });
    for (const OperandCase& operandCase : cases) {
        DYNAMIC_SECTION(operandCase.expression) {
            checkDeclarationError(prefix + "    let r: Object = " +
                                      std::string(operandCase.expression) + "\n    return 0\n" +
                                      std::string(kTrailingMain),
                                  SourceLocation{5, operandCase.column}, operandCase.message);
        }
    }
    SECTION("the same error in main and in a return value") {
        checkDeclarationError("function main():\n    return \"a\" < 1\n", SourceLocation{2, 12},
                              kLessOperand);
        checkDeclarationError("function main():\n    return 1 >= true\n", SourceLocation{2, 17},
                              kGreaterEqualOperand);
    }
    SECTION("the same error in a condition") {
        // `    if ` is 7 bytes.
        checkDeclarationError("function main():\n    if \"a\" < 1:\n        pass\n",
                              SourceLocation{2, 8}, kLessOperand);
    }
}

TEST_CASE("T5-CMP-3 Object, dynamic, Integer, and Float operands are left to runtime") {
    checkComparisonBodyValid("    let a: Boolean = o < 1\n"
                             "    let b: Boolean = 1.5 >= o\n"
                             "    let d: Boolean = g() <= 1\n"
                             "    let e: Boolean = o > o\n"
                             "    let h: Boolean = i < x\n"
                             "    let k: Boolean = x >= i\n"
                             "    let m: Boolean = i + 1 <= x * 2\n"
                             "    let n: Boolean = -9223372036854775808 < 9223372036854775807\n");
}

TEST_CASE("T5-CMP-5 the static type of a comparison is Boolean") {
    SECTION("let b: Boolean = 1 < 2 is valid") {
        checkComparisonBodyValid("    let b: Boolean = 1 < 2\n");
    }
    SECTION("a comparison is valid against Boolean, ?Boolean, Object, and ?Object") {
        checkComparisonBodyValid("    let a: Boolean = i <= x\n"
                                 "    let b: ?Boolean = i > 0\n"
                                 "    let d: Object = x >= 1.5\n"
                                 "    let e: ?Object = o < 2\n"
                                 "    let h: Boolean = i < x == true\n");
    }
    SECTION("let s: String = 1 < 2 is a type mismatch at the expression's first byte") {
        // `    let s: String = ` is 20 bytes.
        checkComparisonLineError("let s: String = 1 < 2", 21, kTypeMismatch);
        // `    let v: Integer = ` is 21 bytes.
        checkComparisonLineError("let v: Integer = i >= x", 22, kTypeMismatch);
    }
    SECTION("while i < 5: is a valid condition") {
        checkComparisonBodyValid("    let n: Integer = 0\n"
                                 "    while n < 5:\n"
                                 "        n = n + 1\n");
    }
    SECTION("comparisons are valid conditions of if, elseif, and a ternary") {
        checkComparisonBodyValid("    if i >= 1:\n"
                                 "        pass\n"
                                 "    elseif x <= 1.5:\n"
                                 "        pass\n"
                                 "    let v: Integer = if o > 2 then 1 else 2\n");
    }
    SECTION("a Boolean function may return a comparison") {
        CHECK_NOTHROW(parseAndValidate("function lt(a: Integer, b: Float): Boolean:\n"
                                       "    return a < b\n" +
                                       std::string(kTrailingMain)));
    }
}

TEST_CASE("Plan 0005 module-level comparisons whose operands are module constants") {
    SECTION("const BIG: Boolean = LIMIT > 100 is valid after const LIMIT: Integer = 200") {
        CHECK_NOTHROW(parseAndValidate("const LIMIT: Integer = 200\n"
                                       "const BIG: Boolean = LIMIT > 100\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("every operator, with Integer and Float constants and arithmetic operands") {
        CHECK_NOTHROW(parseAndValidate("const LIMIT: Integer = 200\n"
                                       "const HALF: Float = 0.5\n"
                                       "const A: Boolean = LIMIT < HALF\n"
                                       "const B: Boolean = HALF <= LIMIT\n"
                                       "const C: Boolean = LIMIT + 1 > LIMIT * 2\n"
                                       "const D: Boolean = 1 >= 1.0\n"
                                       "const E: Object = LIMIT < 1\n"
                                       "const F: Boolean = (LIMIT < 1) == false\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("const S: String = 1 < 2 is a type mismatch at the expression's first byte") {
        checkDeclarationError("const S: String = 1 < 2\n" + std::string(kTrailingMain),
                              SourceLocation{1, 19}, kTypeMismatch);
    }
    SECTION("an operand error at module level is M15 at the operand") {
        // `const X: Boolean = ` is 19 bytes.
        checkDeclarationError("const X: Boolean = \"a\" < 1\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kLessOperand);
        checkDeclarationError("symbol s\nconst Y: Boolean = 1 > s\n" + std::string(kTrailingMain),
                              SourceLocation{2, 24}, kGreaterOperand);
    }
    SECTION("const Z: Boolean = A < 1 before A is declared is used before declaration") {
        checkDeclarationError("const Z: Boolean = A < 1\nconst A: Integer = 1\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 20}, kUsedBeforeDeclaration);
    }
    SECTION("a pseudo-call or call operand is still not allowed in a module-level comparison") {
        checkDeclarationError("const C: Boolean = round(1.5) > 1\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
        // `const Q: Boolean = 1 < ` is 23 bytes.
        checkDeclarationError("function f(): Integer:\n    return 1\n"
                              "const Q: Boolean = 1 < f()\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 24}, kNotAllowedInModuleInitializer);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 14: concatenation (sections 4.13, 4.18, 5.0 M16, 5.3).
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0005 section 5.0 M16.
constexpr std::string_view kConcatOperand = "operand of . must be String";

/// Lines 1-4 of the T5-CAT-2 sources; the statement under test is on line 5, as
/// `    let r: Object = <expression>`, with its expression at column 21.
constexpr std::string_view kConcatenationPrefix =
    "function f(): null:\n    pass\n"
    "function t(q: ?String, n: ?Integer, a: Boolean, o: ?Object, x: Float): Integer:\n"
    "    symbol s\n";

/// kConcatenationPrefix, then `    let r: Object = ` and @p expression on line 5, then the rest of
/// the function and a trailing `main`.
[[nodiscard]] std::string concatenationLine(std::string_view expression) {
    return std::string(kConcatenationPrefix) + "    let r: Object = " + std::string(expression) +
           "\n    return 0\n" + std::string(kTrailingMain);
}

} // namespace

TEST_CASE("T5-CAT-2 a disjoint or nullable . operand is M16 at the operand") {
    const auto cases = std::to_array<OperandCase>({
        {"1 . \"a\"", 21, kConcatOperand},
        {"\"a\" . 1.0", 27, kConcatOperand},
        {"\"a\" . null", 27, kConcatOperand},
        {"\"a\" . true", 27, kConcatOperand},
        {"q . \"a\"", 21, kConcatOperand},
        {"\"a\" . q", 27, kConcatOperand},
        {"n . \"a\"", 21, kConcatOperand},
        {"o . \"a\"", 21, kConcatOperand},
        {"a . \"a\"", 21, kConcatOperand},
        {"f . \"a\"", 21, kConcatOperand},
        {"x . \"a\"", 21, kConcatOperand},
        {"(\"a\" . \"b\") . 1", 35, kConcatOperand},
        {"\"a\" . (1 < 2)", 28, kConcatOperand},
    });
    for (const OperandCase& operandCase : cases) {
        DYNAMIC_SECTION(operandCase.expression) {
            checkDeclarationError(concatenationLine(operandCase.expression),
                                  SourceLocation{5, operandCase.column}, operandCase.message);
        }
    }
    SECTION("the left operand is checked first") {
        checkDeclarationError(concatenationLine("1 . 2"), SourceLocation{5, 21}, kConcatOperand);
    }
    SECTION("the same error in main and in a return value") {
        checkDeclarationError("function main():\n    return 1 . \"a\"\n", SourceLocation{2, 12},
                              kConcatOperand);
    }
}

TEST_CASE("T5-CAT-2 a bare symbol . operand is M16 at the name") {
    struct SymbolCase {
        std::string_view expression;
        std::size_t column;
    };
    const auto cases = std::to_array<SymbolCase>({
        {"s . \"a\"", 21},
        {"\"a\" . s", 27},
    });
    for (const SymbolCase& symbolCase : cases) {
        DYNAMIC_SECTION(symbolCase.expression) {
            checkDeclarationError(concatenationLine(symbolCase.expression),
                                  SourceLocation{5, symbolCase.column}, kConcatOperand);
        }
    }
}

TEST_CASE("T5-CAT-2 Object, dynamic, and String operands are left to runtime or valid") {
    CHECK_NOTHROW(parseAndValidate("function name(): String:\n    return \"n\"\n"
                                   "function c(o: Object, g: Function, u: String): null:\n"
                                   "    let a: String = o . \"x\"\n"
                                   "    let b: String = \"x\" . o\n"
                                   "    let d: String = g() . u\n"
                                   "    let e: String = u . g()\n"
                                   "    let h: String = o . o\n"
                                   "    let k: String = u . (String) 1\n"
                                   "    let m: String = name() . u . \"\"\n"
                                   "    let p: String = (if true then \"a\" else \"b\") . u\n" +
                                   std::string(kTrailingMain)));
}

TEST_CASE("T5-CAT-3 the static type of . is String") {
    SECTION("let s: String = \"a\" . \"b\" is valid") {
        CHECK_NOTHROW(parseAndValidate("function main():\n"
                                       "    let s: String = \"a\" . \"b\"\n"
                                       "    let t: ?String = s . \"c\"\n"
                                       "    let o: Object = s . s\n"
                                       "    echo(s . \"\\n\")\n"));
    }
    SECTION("let i: Integer = \"a\" . \"b\" is a type mismatch at the expression's first byte") {
        // `    let i: Integer = ` is 21 bytes.
        checkDeclarationError("function main():\n    let i: Integer = \"a\" . \"b\"\n",
                              SourceLocation{2, 22}, kTypeMismatch);
    }
    SECTION("\"a\" . \"b\" + 1 is an operand error of + at the expression's first byte") {
        checkDeclarationError("function main():\n    let r: Object = \"a\" . \"b\" + 1\n",
                              SourceLocation{2, 21}, kPlusOperand);
    }
    SECTION("a String function may return a concatenation") {
        CHECK_NOTHROW(parseAndValidate("function greet(n: String): String:\n"
                                       "    return \"Hello, \" . n\n" +
                                       std::string(kTrailingMain)));
    }
}

TEST_CASE("T5-MOD-2 . in module-level initializers") {
    SECTION("GREETING and BIG are valid after const LIMIT: Integer = 200") {
        CHECK_NOTHROW(parseAndValidate("const LIMIT: Integer = 200\n"
                                       "const GREETING: String = \"Hello, \" . \"world\"\n"
                                       "const BIG: Boolean = LIMIT > 100\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("module constants as . operands are valid") {
        CHECK_NOTHROW(parseAndValidate("const A: String = \"x\"\n"
                                       "const B: String = A . A . (String) 1\n" +
                                       std::string(kTrailingMain)));
    }
    SECTION("const D: String = 1 . \"a\" is M16 at the 1") {
        // `const D: String = ` is 18 bytes.
        checkDeclarationError("const D: String = 1 . \"a\"\n" + std::string(kTrailingMain),
                              SourceLocation{1, 19}, kConcatOperand);
    }
    SECTION("const E: Integer = \"a\" . \"b\" is a type mismatch") {
        checkDeclarationError("const E: Integer = \"a\" . \"b\"\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kTypeMismatch);
    }
    SECTION("const C: Boolean = round(1.5) > 1 is still not allowed at round") {
        checkDeclarationError("const C: Boolean = round(1.5) > 1\n" + std::string(kTrailingMain),
                              SourceLocation{1, 20}, kNotAllowedInModuleInitializer);
    }
    SECTION("a call operand of . is not allowed in a module-level initializer") {
        // `const Q: String = "a" . ` is 24 bytes.
        checkDeclarationError("function f(): String:\n    return \"b\"\n"
                              "const Q: String = \"a\" . f()\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{3, 25}, kNotAllowedInModuleInitializer);
    }
    SECTION("a constant used before its declaration is used before declaration") {
        checkDeclarationError("const Z: String = A . \"b\"\nconst A: String = \"a\"\n" +
                                  std::string(kTrailingMain),
                              SourceLocation{1, 19}, kUsedBeforeDeclaration);
    }
}

} // namespace philios::test
