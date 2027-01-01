// Unit tests for src/frontend/parser/parser.hpp (plan 0001 §3.4, D11, D27; task 6).
//
// Per §8, the error cases of T-PARSE-1 and T-LEX-10 (and T-PARSE-2, -4, -5) are CLI golden
// tests; this file checks the accepted cases on the AST.
//
// Plan 0002 T2-TYPE-8 (§3.3, §3.4; task 3): each of the nine declarable types parses to the
// expected DeclaredType as a parameter type and as a return type. The T2-TYPE-4 type-position
// syntax errors are CLI golden tests.
//
// Plan 0002 task 5 (§3.3, §3.8): accepted `echo` and `typeof` pseudo-calls, as statements and as
// expressions, parse to EchoCall and TypeofCall nodes located at the keyword. The pseudo-call
// syntax errors (T2-ECHO-4, T2-TYPEOF-4, T2-TYPEOF-6) are CLI golden tests.
//
// Plan 0003 task 3 (§4.4, §4.11.5, §4.12, §4.14.2, §5.2, §6.1): module items, the new statements,
// the expression levels, the §5.2 syntax errors (class SyntaxError, location, and message where the
// plan gives one), nesting at the 256/257 boundaries, and the parser parts of T3-LEX-1, -3, -5, -6
// and T3-SYM-5. Expected error locations are taken from the lexer's token stream where a token
// is named. T3-NEST-3's no-recursion requirement is checked by the build-asan run.
//
// Plan 0004 task 2 (sections 4.3, 5.2; CH1, D2): `Float` and `?Float` as parameter, return,
// `let`, and `const` types; `UnsignedInteger` and `?UnsignedInteger` stay syntax errors at the
// word; `? Float` fails at the `?`. The AC-2 (PF-1) update moves `let x: Float = 1` out of the
// T3-PARSE-6 malformed-type list into a section that checks it parses.
//
// Plan 0004 task 3 (sections 4.4, 4.5, 5.2; CH7, DQ-5 c): a `Float` literal is a `primary`
// (FloatLiteral, bit-exact value, location of its first byte), negative `Float` literals in the
// Part 1 positions, and `echo(1.5)` and `echo(-1.5)` as syntax errors at the argument.
//
// Plan 0004 task 6 (sections 4.7.1, 4.11, 5.2; P1-T3): `round(...)` and `round_banker(...)` parse
// to NumericCall nodes at the keyword, as expressions and statements; T4-RND-A-3 (arity) and
// T4-RND-A-4 (reserved words) for these two words; T4-RND-N-1 (argument lists are nesting
// levels).
//
// Plan 0004 task 8 (sections 4.7.1, 4.7.4, 4.11, 5.2; P1-T3): `round_float(...)` and
// `round_float_banker(...)` with one or two arguments; T4-RND-A-3 and T4-RND-A-4 for these two
// words.
//
// Plan 0004 task 10 (sections 4.8.2, 5.2): `return +1`, `let b: Float = +1.1`, `return +x`, and
// `return +(1)` fail at the `+` with `invalid expression` (no unary plus).
//
// Plan 0004 task 11 (sections 4.8.7, 4.8.8, 5.2, 6.1; DQ-8, DQ-15, DQ-16, DQ-17): grouping
// parentheses return the inner node; T4-GRP-1, -3, -4, -5, -6, T4-GRP-N-1, and T4-GRP-N-2 (parts
// without arithmetic operators); boundary tests of the tree-height rule with calls,
// pseudo-calls, `!`, `==`, `!=`, and groups, mirroring T4-OP-N-3.
//
// Plan 0004 task 12 (sections 4.8.1, 4.8.2, 4.8.7, 4.8.8, 5.2, 6.1; P2-T3 parts): the `additive`
// and `multiplicative` levels for `+`, `-`, `*`, `/`, and `%` (tree shapes and locations of
// T4-OP-PARSE-1 without `**`, binary subtraction after an operand, T4-OP-PARSE-2, -4, -5), the
// arithmetic parts of T4-GRP-1, -3, -4, -5, T4-GRP-N-1 and T4-GRP-N-3, and the limits and
// locations of T4-OP-N-1 to -4, including a 100,000-operator line.
//
// Plan 0004 task 14 (sections 4.8.1, 4.8.2, 4.8.7, 4.8.8, 5.2, 6.1; P2-T3 parts): the `power`
// level for `**` (right-nested tree shapes and locations of T4-OP-PARSE-1, including `!a ** b` as
// `!(a ** b)`), the negative-literal-base rule of T4-OP-PARSE-3 with its message, the `**`
// missing-operand cases of T4-OP-PARSE-4, the `**` parts of T4-GRP-1 and T4-GRP-4, the tree-height
// rule for a tall base, and the limits and locations of T4-OP-N-1 and T4-OP-N-2 for `**`.
//
// Plan 0004 task 15 (sections 4.8.1, 4.8.2, 4.8.7, 4.8.9, 5.2, 6.1; P2-T3 parts): unary minus
// (UnaryExpr `Negate` at its `-`) with its precedence shapes, the syntax errors of T4-NEG-4
// (`-!!b`), T4-NEG-8 (DQ-19), and T4-NEG-10 (DQ-21), `return - +1` (T4-OP-PARSE-2), the
// missing-operand locations of T4-NEG-11, the accepted forms of T4-NEG-7 and T4-NEG-9, and the
// limits and locations of T4-NEG-N-1 to -3, including 100,000-`-` lines. The AC-2 update of
// T3-LEX-5 checks that `x = - 1` parses as unary minus applied to `1`.
//
// Plan 0004 task 17 (sections 4.7.1, 4.9, 4.11, 5.2; P3-T1): `floor(...)` and `ceil(...)` parse
// to NumericCall nodes at the keyword, as expressions and statements; the parser parts of
// T4-FC-1 (`floor(10 / 3)`) and T4-FC-3 (arity, reserved words, `ciel` as a name); their
// argument lists are nesting levels.
//
// Plan 0004 task 18 (sections 4.7.1, 4.10, 4.11, 5.2; P4-T1): `intdiv(...)` parses to a
// NumericCall at the keyword with the dividend and the divisor, as an expression and a
// statement; the parser parts of T4-IDIV-4 (arity, the reserved word, and `intdiv(7, 2)` as a
// pseudo-call rather than a name followed by a group, moved from T4-GRP-6); its argument list is
// a nesting level.
//
// Plan 0005 task 3 (sections 4.3, 4.4, 4.8, 5.2): `bound:` and its suite parse to a BoundStmt at
// `bound` (T5-PARSE-2 part); the `bound` rows of T5-PARSE-3 (M3, M4, `expected indented block`,
// and module-level `bound`); 255 nested `bound` suites parse and 256 fail at the `Indent` that
// would open level 257 (T5-NEST-1 part).
//
// Plan 0005 task 4 (sections 4.3, 4.6, 5.2, 6.1): `if`/`elseif`/`else` parse to an IfStmt at
// `if` with its clauses and `else` block (T5-PARSE-1); the `if` rows of T5-PARSE-3 (M1, M2, M4,
// M5, M6, `invalid expression`, `expected indented block`, and module-level `if`, `elseif`, and
// `else`); 255 nested `if` suites parse and 256 do not (T5-NEST-1 part); `if` and `elseif`
// conditions at the block-level-plus-height limit (T5-NEST-4); 100,000 `elseif` clauses
// (T5-NEST-5) and a 100,000-clause chain ending `elseif :` (T5-NEST-9 Part A).
//
// Plan 0005 task 5 (sections 4.3, 4.7, 4.14, 5.2, 6.1): `while c:` and `while (c):` parse to the
// same WhileStmt at `while` apart from locations (T5-PARSE-2 part); the `while` rows of
// T5-PARSE-3 (`invalid expression`, M1, M4, `expected indented block`, and module-level
// `while`); 255 nested `while` suites and 255 nested suites cycling `if`, `while`, and `bound`
// parse and 256 do not (T5-NEST-1 parts); `while` conditions at the block-level-plus-height
// limit (T5-NEST-4 part); 255 nested cycling suites whose innermost line is `if c` report M1 at
// the newline that ends that line (T5-NEST-9 Part A).
//
// Plan 0005 task 7 (sections 4.3, 4.9, 4.14, 5.2): a ternary parses to a ConditionalExpr at
// `if`, right-associative, with the `else` branch extending as far right as the expression, in
// every expression position (T5-PARSE-4); M7, M8, `invalid expression` for a missing part or an
// ungrouped ternary operand, M1 for a statement `if c then f() else g()`, and a stray `then`
// (T5-PARSE-5); 255 right-nested ternaries parse and 256 or 100,000 fail at the `if` that would
// open level 257 (T5-NEST-2 parse part); malformed deep ternaries report their error
// (T5-NEST-9 Part B).
//
// Plan 0005 task 12 (sections 4.3, 4.10, 5.2, 6.1): a cast parses to a CastExpr at its `(` in the
// prefix run with `!` and unary `-` (T5-PARSE-6); a missing operand, M9, M10, a cast in the `**`
// exponent, and a statement that starts with a cast report the section 5.2 errors, while
// `(null)` and `(1)` stay groups (T5-PARSE-7); 255 casts before an operand parse and 256 or
// 100,000 fail at the cast's `(` (T5-NEST-3 parse part); mixed runs of `!`, casts, and unary `-`
// fail at the operator that would open level 257, in a function body, in a module-level
// initializer, and on a line of 100,000 tokens (T5-NEST-10 parse part).
//
// Plan 0005 task 13 (sections 4.3, 5.0, 5.2): the comparison level between additive and
// equality parses `<`, `<=`, `>`, and `>=` to non-associative BinaryExpr nodes (T5-PARSE-8
// comparison part); a chained comparison is M14 at the second operator, and a missing operand or
// an ungrouped ternary after a comparison operator is `invalid expression` (T5-PARSE-9 comparison
// part).
//
// Plan 0005 task 14 (sections 4.3, 4.18, 5.2, 6.1): `.` at the additive level, left-associative,
// with `+` and binary `-` (T5-PARSE-8 `.` part); a missing operand or an ungrouped ternary after
// `.` is `invalid expression` (T5-PARSE-9 `.` part); 255 `.` operators in `main` parse and 256 or
// 100,000 fail at the 256th `.` (T5-NEST-7 parse part); the deepest accepted mixed program of
// cycling suites whose conditions mix ternaries, casts, comparisons, and `.` parses, and with the
// innermost line `bound: pass` reports `expected newline after :` at that `pass` (T5-NEST-9
// Part C).

#include "frontend/parser/parser.hpp"
#include "common/errors.hpp"
#include "frontend/ast/ast.hpp"
#include "frontend/lexer/token.hpp"
#include "support/require_value.hpp"
#include "support/source_pipeline.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace philios::test {
namespace {

/// One declarable type (plan 0002 §3.4): its source spelling and the expected DeclaredType.
struct DeclarableTypeCase {
    std::string_view spelling;
    DeclaredType expected;
};

/// The nine declarable types of plan 0002 §3.4.
constexpr std::array<DeclarableTypeCase, 9> kDeclarableTypes{{
    {"Integer", DeclaredType{TypeName::Integer, false}},
    {"String", DeclaredType{TypeName::String, false}},
    {"Function", DeclaredType{TypeName::Function, false}},
    {"Object", DeclaredType{TypeName::Object, false}},
    {"null", DeclaredType{TypeName::Null, false}},
    {"?Integer", DeclaredType{TypeName::Integer, true}},
    {"?String", DeclaredType{TypeName::String, true}},
    {"?Function", DeclaredType{TypeName::Function, true}},
    {"?Object", DeclaredType{TypeName::Object, true}},
}};

} // namespace

TEST_CASE("T-PARSE-1 a pass body is accepted") {
    const Program program = parseSource("function main():\n    pass\n");
    REQUIRE(program.size() == 1);
    REQUIRE(program[0] != nullptr);
    const FunctionDecl& main = *asFunctionDecl(program[0]);
    CHECK(main.name() == "main");
    CHECK(main.params().empty());
    CHECK_FALSE(main.returnType().has_value());
    REQUIRE(main.body().statements().size() == 1);
    CHECK(main.body().statements()[0]->kind() == NodeKind::PassStmt);
}

TEST_CASE("T-PARSE-1 pass mixed with other statements is accepted") {
    const Program program = parseSource("function main():\n    pass\n    f()\n    pass\n"
                                        "function f(): null:\n    pass\n");
    REQUIRE(program.size() == 2);
    const auto& statements = asFunctionDecl(program[0])->body().statements();
    REQUIRE(statements.size() == 3);
    CHECK(statements[0]->kind() == NodeKind::PassStmt);
    CHECK(statements[1]->kind() == NodeKind::ExprStmt);
    CHECK(statements[2]->kind() == NodeKind::PassStmt);
    CHECK(asFunctionDecl(program[1])->returnType() ==
          std::optional<DeclaredType>{DeclaredType{TypeName::Null, false}});
}

TEST_CASE("T-LEX-10 Integer2, integer, and _if are accepted as function and parameter names") {
    const Program program =
        parseSource("function Integer2(integer: Integer, _if: String): null:\n    pass\n"
                    "function integer(Integer2: Function): null:\n    pass\n"
                    "function _if(x: null): null:\n    pass\n"
                    "function main():\n    pass\n");
    REQUIRE(program.size() == 4);
    CHECK(asFunctionDecl(program[0])->name() == "Integer2");
    REQUIRE(asFunctionDecl(program[0])->params().size() == 2);
    CHECK(asFunctionDecl(program[0])->params()[0]->name() == "integer");
    CHECK(asFunctionDecl(program[0])->params()[0]->type() ==
          DeclaredType{TypeName::Integer, false});
    CHECK(asFunctionDecl(program[0])->params()[1]->name() == "_if");
    CHECK(asFunctionDecl(program[0])->params()[1]->type() == DeclaredType{TypeName::String, false});
    CHECK(asFunctionDecl(program[1])->name() == "integer");
    REQUIRE(asFunctionDecl(program[1])->params().size() == 1);
    CHECK(asFunctionDecl(program[1])->params()[0]->name() == "Integer2");
    CHECK(asFunctionDecl(program[1])->params()[0]->type() ==
          DeclaredType{TypeName::Function, false});
    CHECK(asFunctionDecl(program[2])->name() == "_if");
}

TEST_CASE("Parsed nodes carry source locations") {
    const Program program = parseSource("function main():\n    return f(1, \"s\", null, g)\n");
    REQUIRE(program.size() == 1);
    CHECK(asFunctionDecl(program[0])->location() == SourceLocation{1, 10});
    const auto& statements = asFunctionDecl(program[0])->body().statements();
    REQUIRE(statements.size() == 1);
    REQUIRE(statements[0]->kind() == NodeKind::ReturnStmt);
    CHECK(statements[0]->location() == SourceLocation{2, 5});
    const ASTNode* value = static_cast<const ReturnStmt&>(*statements[0]).value();
    REQUIRE(value != nullptr);
    REQUIRE(value->kind() == NodeKind::CallExpr);
    const auto& call = static_cast<const CallExpr&>(*value);
    CHECK(call.callee().name() == "f");
    CHECK(call.location() == SourceLocation{2, 12});
    REQUIRE(call.arguments().size() == 4);
    CHECK(call.arguments()[0]->kind() == NodeKind::IntegerLiteral);
    CHECK(call.arguments()[1]->kind() == NodeKind::StringLiteral);
    CHECK(call.arguments()[2]->kind() == NodeKind::NullLiteral);
    CHECK(call.arguments()[3]->kind() == NodeKind::Identifier);
}

TEST_CASE("T2-TYPE-8 each declarable type parses as a parameter type") {
    for (const DeclarableTypeCase& typeCase : kDeclarableTypes) {
        INFO("parameter type " << typeCase.spelling);
        const std::string source = "function f(x: " + std::string(typeCase.spelling) +
                                   "): null:\n    pass\nfunction main():\n    pass\n";
        const Program program = parseSource(source);
        REQUIRE(program.size() == 2);
        REQUIRE(asFunctionDecl(program[0])->params().size() == 1);
        CHECK(asFunctionDecl(program[0])->params()[0]->type() == typeCase.expected);
        CHECK(asFunctionDecl(program[0])->returnType() ==
              std::optional<DeclaredType>{DeclaredType{TypeName::Null, false}});
    }
}

TEST_CASE("T2-TYPE-8 each declarable type parses as a return type") {
    for (const DeclarableTypeCase& typeCase : kDeclarableTypes) {
        INFO("return type " << typeCase.spelling);
        const std::string source = "function f(): " + std::string(typeCase.spelling) +
                                   ":\n    pass\nfunction main():\n    pass\n";
        const Program program = parseSource(source);
        REQUIRE(program.size() == 2);
        CHECK(asFunctionDecl(program[0])->params().empty());
        CHECK(asFunctionDecl(program[0])->returnType() ==
              std::optional<DeclaredType>{typeCase.expected});
    }
}

TEST_CASE("T2-TYPE-8 nullable and non-nullable types mix in one parameter list") {
    const Program program = parseSource("function f(a: ?Integer, b: Object, c: ?Function): ?String:"
                                        "\n    pass\nfunction main():\n    pass\n");
    REQUIRE(program.size() == 2);
    const auto& params = asFunctionDecl(program[0])->params();
    REQUIRE(params.size() == 3);
    CHECK(params[0]->type() == DeclaredType{TypeName::Integer, true});
    CHECK(params[1]->type() == DeclaredType{TypeName::Object, false});
    CHECK(params[2]->type() == DeclaredType{TypeName::Function, true});
    CHECK(asFunctionDecl(program[0])->returnType() ==
          std::optional<DeclaredType>{DeclaredType{TypeName::String, true}});
}

TEST_CASE("Plan 0002 pseudo-call statements parse to ExprStmt holding EchoCall or TypeofCall") {
    // T2-ECHO-1 and T2-TYPEOF-7 shapes: `echo("Hello World")` and `typeof(1)` as statements.
    const Program program =
        parseSource("function main(): Integer:\n    echo(\"Hello World\")\n    typeof(1)\n"
                    "    return 1\n");
    REQUIRE(program.size() == 1);
    const auto& statements = asFunctionDecl(program[0])->body().statements();
    REQUIRE(statements.size() == 3);

    REQUIRE(statements[0]->kind() == NodeKind::ExprStmt);
    CHECK(statements[0]->location() == SourceLocation{2, 5});
    const ASTNode& echoNode = static_cast<const ExprStmt&>(*statements[0]).expression();
    REQUIRE(echoNode.kind() == NodeKind::EchoCall);
    const auto& echo = static_cast<const EchoCall&>(echoNode);
    CHECK(echo.location() == SourceLocation{2, 5});
    REQUIRE(echo.argument().kind() == NodeKind::StringLiteral);
    CHECK(echo.argument().location() == SourceLocation{2, 10});
    CHECK(static_cast<const StringLiteral&>(echo.argument()).value() == "Hello World");

    REQUIRE(statements[1]->kind() == NodeKind::ExprStmt);
    const ASTNode& typeofNode = static_cast<const ExprStmt&>(*statements[1]).expression();
    REQUIRE(typeofNode.kind() == NodeKind::TypeofCall);
    const auto& typeOf = static_cast<const TypeofCall&>(typeofNode);
    CHECK(typeOf.location() == SourceLocation{3, 5});
    REQUIRE(typeOf.argument().kind() == NodeKind::IntegerLiteral);
    CHECK(typeOf.argument().location() == SourceLocation{3, 12});

    CHECK(statements[2]->kind() == NodeKind::ReturnStmt);
}

TEST_CASE("Plan 0002 pseudo-calls parse as expressions and nest") {
    // T2-ECHO-3 and T2-TYPEOF-2 shapes: `return typeof(x)`, a pseudo-call as a call argument, and
    // `echo(typeof(echo("x")))`, `typeof(-1)`, `typeof(null)`, and `typeof(id)` as arguments.
    const Program program =
        parseSource("function f(x: Object): String:\n    return typeof(x)\n"
                    "function main():\n    echo(typeof(echo(\"x\")))\n    f(typeof(-1))\n"
                    "    echo(typeof(null))\n    echo(typeof(f))\n");
    REQUIRE(program.size() == 2);

    const auto& fStatements = asFunctionDecl(program[0])->body().statements();
    REQUIRE(fStatements.size() == 1);
    REQUIRE(fStatements[0]->kind() == NodeKind::ReturnStmt);
    const ASTNode* returned = static_cast<const ReturnStmt&>(*fStatements[0]).value();
    REQUIRE(returned != nullptr);
    REQUIRE(returned->kind() == NodeKind::TypeofCall);
    CHECK(returned->location() == SourceLocation{2, 12});
    const ASTNode& returnedArgument = static_cast<const TypeofCall&>(*returned).argument();
    REQUIRE(returnedArgument.kind() == NodeKind::Identifier);
    CHECK(static_cast<const Identifier&>(returnedArgument).name() == "x");

    const auto& mainStatements = asFunctionDecl(program[1])->body().statements();
    REQUIRE(mainStatements.size() == 4);

    // echo(typeof(echo("x"))) on line 4.
    REQUIRE(mainStatements[0]->kind() == NodeKind::ExprStmt);
    const ASTNode& outer = static_cast<const ExprStmt&>(*mainStatements[0]).expression();
    REQUIRE(outer.kind() == NodeKind::EchoCall);
    const ASTNode& middle = static_cast<const EchoCall&>(outer).argument();
    REQUIRE(middle.kind() == NodeKind::TypeofCall);
    CHECK(middle.location() == SourceLocation{4, 10});
    const ASTNode& inner = static_cast<const TypeofCall&>(middle).argument();
    REQUIRE(inner.kind() == NodeKind::EchoCall);
    CHECK(inner.location() == SourceLocation{4, 17});
    CHECK(static_cast<const EchoCall&>(inner).argument().kind() == NodeKind::StringLiteral);

    // f(typeof(-1)) on line 5: a pseudo-call as a call argument.
    REQUIRE(mainStatements[1]->kind() == NodeKind::ExprStmt);
    const ASTNode& callNode = static_cast<const ExprStmt&>(*mainStatements[1]).expression();
    REQUIRE(callNode.kind() == NodeKind::CallExpr);
    const auto& call = static_cast<const CallExpr&>(callNode);
    REQUIRE(call.arguments().size() == 1);
    REQUIRE(call.arguments()[0]->kind() == NodeKind::TypeofCall);
    CHECK(call.arguments()[0]->location() == SourceLocation{5, 7});
    const ASTNode& negative = static_cast<const TypeofCall&>(*call.arguments()[0]).argument();
    REQUIRE(negative.kind() == NodeKind::IntegerLiteral);
    CHECK(static_cast<const IntegerLiteral&>(negative).value() == -1);

    // echo(typeof(null)) and echo(typeof(f)) on lines 6 and 7.
    for (std::size_t index = 2; index < 4; ++index) {
        REQUIRE(mainStatements[index]->kind() == NodeKind::ExprStmt);
        const ASTNode& echoNode = static_cast<const ExprStmt&>(*mainStatements[index]).expression();
        REQUIRE(echoNode.kind() == NodeKind::EchoCall);
        CHECK(static_cast<const EchoCall&>(echoNode).argument().kind() == NodeKind::TypeofCall);
    }
    const ASTNode& nullTypeof =
        static_cast<const EchoCall&>(static_cast<const ExprStmt&>(*mainStatements[2]).expression())
            .argument();
    CHECK(static_cast<const TypeofCall&>(nullTypeof).argument().kind() == NodeKind::NullLiteral);
    const ASTNode& functionTypeof =
        static_cast<const EchoCall&>(static_cast<const ExprStmt&>(*mainStatements[3]).expression())
            .argument();
    CHECK(static_cast<const TypeofCall&>(functionTypeof).argument().kind() ==
          NodeKind::Identifier);
}

namespace {

/// A SyntaxError's location and message (plan 0003 §5.2).
struct SyntaxFailure {
    SourceLocation location{};
    std::string message{};
};

/// The SyntaxError raised by parsing @p source, or no value if parsing succeeds. Any other
/// exception (a LexicalError or an InternalError) propagates and fails the test
/// case without aborting the test binary.
[[nodiscard]] std::optional<SyntaxFailure> syntaxFailure(std::string_view source) {
    try {
        [[maybe_unused]] const Program program = parseSource(source);
    } catch (const SyntaxError& error) {
        return SyntaxFailure{error.location(), error.what()};
    }
    return std::nullopt;
}

/// The location of the @p occurrence-th (1-based) token of kind @p kind in @p source's token
/// stream. Fails the test if there is no such token.
[[nodiscard]] SourceLocation tokenLocation(std::string_view source, TokenKind kind,
                                           std::size_t occurrence) {
    const std::vector<Token> tokens = lexSource(source);
    std::size_t seen = 0;
    for (const Token& token : tokens) {
        if (token.kind == kind) {
            ++seen;
            if (seen == occurrence) {
                return token.location;
            }
        }
    }
    failMissingValue();
}

/// @p source for an INFO message: itself if short, otherwise only its size.
[[nodiscard]] std::string describeSource(std::string_view source) {
    constexpr std::size_t kMaxShown = 200;
    if (source.size() <= kMaxShown) {
        return std::string(source);
    }
    return "<" + std::to_string(source.size()) + " bytes>";
}

/// Requires that parsing @p source fails with a SyntaxError at the @p occurrence-th token of kind
/// @p kind, and returns the failure.
SyntaxFailure checkSyntaxErrorAtToken(std::string_view source, TokenKind kind,
                                      std::size_t occurrence) {
    INFO("source: " << describeSource(source));
    const SyntaxFailure failure = requireValue(syntaxFailure(source));
    CHECK(failure.location == tokenLocation(source, kind, occurrence));
    return failure;
}

/// @p statement as the only statement of `main` (line 2, column 5).
[[nodiscard]] std::string inMain(std::string_view statement) {
    return "function main():\n    " + std::string(statement) + "\n";
}

/// @p text repeated @p count times.
[[nodiscard]] std::string repeated(std::string_view text, std::size_t count) {
    std::string result;
    result.reserve(text.size() * count);
    for (std::size_t index = 0; index < count; ++index) {
        result += text;
    }
    return result;
}

/// @p node as a @p Node after requiring that its kind() is @p kind.
template <typename Node>
[[nodiscard]] const Node& nodeAs(const ASTNode& node, NodeKind kind) {
    REQUIRE(node.kind() == kind);
    return static_cast<const Node&>(node);
}

/// @p node as a @p Node after requiring that it is non-null and its kind() is @p kind.
template <typename Node>
[[nodiscard]] const Node& nodeAs(const ASTNode* node, NodeKind kind) {
    REQUIRE(node != nullptr);
    return nodeAs<Node>(*node, kind);
}

/// The statements of `main`, the only item of @p program.
[[nodiscard]] const std::vector<std::unique_ptr<ASTNode>>& mainStatements(const Program& program) {
    REQUIRE(program.size() == 1);
    const std::shared_ptr<const FunctionDecl> main = asFunctionDecl(program[0]);
    REQUIRE(main != nullptr);
    return main->body().statements();
}

/// The value of the single `return` statement of `main`, the only item of @p program.
[[nodiscard]] const ASTNode& returnedValue(const Program& program) {
    const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
    REQUIRE(statements.size() == 1);
    const ASTNode* value = nodeAs<ReturnStmt>(statements[0].get(), NodeKind::ReturnStmt).value();
    REQUIRE(value != nullptr);
    return *value;
}

/// Checks that @p node is an Identifier named @p name.
void checkIdentifier(const ASTNode& node, std::string_view name) {
    CHECK(nodeAs<Identifier>(node, NodeKind::Identifier).name() == name);
}

/// A statement inside `main` whose syntax error is at the @p occurrence-th token of kind @p kind.
struct StatementErrorCase {
    std::string_view statement;
    TokenKind kind;
    std::size_t occurrence;
};

/// The 7 reserved words added by plan 0003 §4.2.2.
constexpr std::array<std::string_view, 7> kPlan0003ReservedWords{
    "let", "const", "true", "false", "symbol", "Boolean", "Symbol"};

/// T3-LEX-1 names (plan 0003 §4.2.1).
constexpr std::array<std::string_view, 7> kValidNames{"count", "_count", "__count", "count_2",
                                                      "a1b2",  "A",      "_a"};

/// T3-LEX-3 near words: not reserved, so valid names.
constexpr std::array<std::string_view, 6> kNearWords{"Let",     "TRUE", "symbols",
                                                     "boolean", "letx", "_true"};

/// The four declarable types added by plan 0003 §4.3.
constexpr std::array<DeclarableTypeCase, 4> kPlan0003Types{{
    {"Boolean", DeclaredType{TypeName::Boolean, false}},
    {"Symbol", DeclaredType{TypeName::Symbol, false}},
    {"?Boolean", DeclaredType{TypeName::Boolean, true}},
    {"?Symbol", DeclaredType{TypeName::Symbol, true}},
}};

} // namespace

TEST_CASE("T3-ARCH-1 module items are ConstDecl, FunctionDecl, SymbolDecl, FunctionDecl in order") {
    const Program program = parseSource("const a: Integer = 1\nfunction f(): Integer:\n"
                                        "    return 1\nsymbol s\nfunction main():\n    pass\n");
    REQUIRE(program.size() == 4);
    for (const ModuleItem& item : program) {
        REQUIRE(item != nullptr);
    }
    CHECK(program[0]->kind() == NodeKind::ConstDecl);
    CHECK(program[1]->kind() == NodeKind::FunctionDecl);
    CHECK(program[2]->kind() == NodeKind::SymbolDecl);
    CHECK(program[3]->kind() == NodeKind::FunctionDecl);

    CHECK(asFunctionDecl(program[0]) == nullptr);
    CHECK(asFunctionDecl(program[2]) == nullptr);
    const std::shared_ptr<const FunctionDecl> f = asFunctionDecl(program[1]);
    REQUIRE(f != nullptr);
    CHECK(f->name() == "f");
    CHECK(f.get() == program[1].get());
    const std::shared_ptr<const FunctionDecl> main = asFunctionDecl(program[3]);
    REQUIRE(main != nullptr);
    CHECK(main->name() == "main");
    CHECK(main.get() == program[3].get());

    const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
    CHECK(constant.location() == SourceLocation{1, 1});
    CHECK(constant.name() == "a");
    CHECK(constant.nameLocation() == SourceLocation{1, 7});
    CHECK(constant.type() == DeclaredType{TypeName::Integer, false});
    const auto& initializer =
        nodeAs<IntegerLiteral>(constant.initializer(), NodeKind::IntegerLiteral);
    CHECK(initializer.value() == 1);
    CHECK(initializer.location() == SourceLocation{1, 20});

    const auto& symbol = nodeAs<SymbolDecl>(*program[2], NodeKind::SymbolDecl);
    CHECK(symbol.name() == "s");
    CHECK(symbol.location() == SourceLocation{4, 8});

    CHECK_THROWS_AS(asFunctionDecl(ModuleItem{}), InternalError);
}

TEST_CASE("T3-PARSE-1 let at module level is a syntax error at let") {
    SECTION("first item") {
        const SyntaxFailure failure = requireValue(
            syntaxFailure("let x: Integer = 1\nfunction main():\n    pass\n"));
        CHECK(failure.location == SourceLocation{1, 1});
    }
    SECTION("after a function") {
        const SyntaxFailure failure = requireValue(
            syntaxFailure("function main():\n    pass\nlet x: Integer = 1\n"));
        CHECK(failure.location == SourceLocation{3, 1});
    }
    SECTION("return at module level keeps its location") {
        const SyntaxFailure failure =
            requireValue(syntaxFailure("return 1\nfunction main():\n    pass\n"));
        CHECK(failure.location == SourceLocation{1, 1});
    }
}

TEST_CASE("T3-PARSE-2 an = inside an expression or a second = is an error at that =") {
    constexpr std::array<StatementErrorCase, 11> cases{{
        {"echo(a = \"x\")", TokenKind::Assign, 1},
        {"echo(a = 1)", TokenKind::Assign, 1},
        {"f(a = 1)", TokenKind::Assign, 1},
        {"return a = 1", TokenKind::Assign, 1},
        {"a = b = 1", TokenKind::Assign, 2},
        {"let x: Integer = y = 1", TokenKind::Assign, 2},
        {"a = = b", TokenKind::Assign, 2},
        {"return a === b", TokenKind::Assign, 1},
        {"return a !== b", TokenKind::Assign, 1},
        {"x = a === b", TokenKind::Assign, 2},
        {"x = a !== b", TokenKind::Assign, 2},
    }};
    for (const StatementErrorCase& errorCase : cases) {
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain(errorCase.statement), errorCase.kind, errorCase.occurrence);
    }
}

TEST_CASE("T3-PARSE-2 statement a === b and a !== b are errors at the second =") {
    // Developer decision (2026-11-22): the second `=` row of §5.2 wins at statement start.
    SECTION("a === b") {
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("a === b")));
        CHECK(failure.location == SourceLocation{2, 9});
    }
    SECTION("a !== b") {
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("a !== b")));
        CHECK(failure.location == SourceLocation{2, 9});
    }
    SECTION("a == b without a following = stays an error at ==") {
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("a == b")));
        CHECK(failure.location == SourceLocation{2, 7});
    }
    SECTION("a != b without a following = stays an error at !=") {
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("a != b")));
        CHECK(failure.location == SourceLocation{2, 7});
    }
}

TEST_CASE("T3-PARSE-3 operator expressions, names, and literals alone are not statements") {
    constexpr std::array<StatementErrorCase, 9> cases{{
        {"a == b", TokenKind::EqualEqual, 1},
        {"a != b", TokenKind::BangEqual, 1},
        {"!a", TokenKind::Bang, 1},
        {"a", TokenKind::Newline, 2},
        {"true", TokenKind::KeywordTrue, 1},
        {"false", TokenKind::KeywordFalse, 1},
        {"1", TokenKind::IntegerLiteral, 1},
        {"\"s\"", TokenKind::StringLiteral, 1},
        {"null", TokenKind::KeywordNull, 1},
    }};
    for (const StatementErrorCase& errorCase : cases) {
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain(errorCase.statement), errorCase.kind, errorCase.occurrence);
    }
}

TEST_CASE("T3-PARSE-4 missing declaration parts and operands are errors where expected") {
    SECTION("in a function body") {
        // Token 1 of Colon, RightParen, and Newline is in the `function main():` header.
        constexpr std::array<StatementErrorCase, 12> cases{{
            {"let x Integer = 1", TokenKind::TypeInteger, 1},
            {"let : Integer", TokenKind::Colon, 2},
            {"let x: = 1", TokenKind::Assign, 1},
            {"let x: Integer =", TokenKind::Newline, 2},
            {"const x: Integer =", TokenKind::Newline, 2},
            {"symbol", TokenKind::Newline, 2},
            {"symbol x = 1", TokenKind::Assign, 1},
            {"symbol x: Symbol", TokenKind::Colon, 2},
            {"return a ==", TokenKind::Newline, 2},
            {"return a !=", TokenKind::Newline, 2},
            {"return !", TokenKind::Newline, 2},
            {"f(!)", TokenKind::RightParen, 2},
        }};
        for (const StatementErrorCase& errorCase : cases) {
            [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
                inMain(errorCase.statement), errorCase.kind, errorCase.occurrence);
        }
    }
    SECTION("operand missing at end of file") {
        [[maybe_unused]] const SyntaxFailure failure =
            checkSyntaxErrorAtToken("function main():\n    return !", TokenKind::Newline, 2);
    }
    SECTION("at module level") {
        [[maybe_unused]] const SyntaxFailure constFailure = checkSyntaxErrorAtToken(
            "const x: Integer =\nfunction main():\n    pass\n", TokenKind::Newline, 1);
        [[maybe_unused]] const SyntaxFailure symbolFailure = checkSyntaxErrorAtToken(
            "symbol\nfunction main():\n    pass\n", TokenKind::Newline, 1);
        [[maybe_unused]] const SyntaxFailure symbolInitFailure = checkSyntaxErrorAtToken(
            "symbol x = 1\nfunction main():\n    pass\n", TokenKind::Assign, 1);
    }
}

TEST_CASE("T3-PARSE-4 a declaration without let or const names the missing keyword at the :") {
    // Colon 1 is in the `function main():` header.
    SECTION("a : followed by anything on the same line") {
        for (const std::string_view statement :
             {"x: String = \"a\"", "x: ?String", "x: Unknown = 1"}) {
            const SyntaxFailure failure =
                checkSyntaxErrorAtToken(inMain(statement), TokenKind::Colon, 2);
            CHECK(failure.message == "expected let or const before declaration");
        }
    }
    SECTION("a : that ends the line stays invalid statement") {
        const SyntaxFailure misspelledElse =
            checkSyntaxErrorAtToken(inMain("esle:\n        pass"), TokenKind::Colon, 2);
        CHECK(misspelledElse.message == "invalid statement");
        const SyntaxFailure endOfFile =
            checkSyntaxErrorAtToken("function main():\n    x:", TokenKind::Colon, 2);
        CHECK(endOfFile.message == "invalid statement");
    }
}

TEST_CASE("T3-PARSE-5 operator expressions have the specified AST shape") {
    SECTION("!a == b is Binary(Equal, Unary(Not, a), b)") {
        const Program program = parseSource(inMain("return !a == b"));
        const auto& binary = nodeAs<BinaryExpr>(returnedValue(program), NodeKind::BinaryExpr);
        CHECK(binary.op() == BinaryOperator::Equal);
        CHECK(binary.location() == SourceLocation{2, 12});
        CHECK(binary.operatorLocation() == SourceLocation{2, 15});
        const auto& unary = nodeAs<UnaryExpr>(binary.left(), NodeKind::UnaryExpr);
        CHECK(unary.op() == UnaryOperator::Not);
        CHECK(unary.location() == SourceLocation{2, 12});
        checkIdentifier(unary.operand(), "a");
        CHECK(unary.operand().location() == SourceLocation{2, 13});
        checkIdentifier(binary.right(), "b");
        CHECK(binary.right().location() == SourceLocation{2, 18});
    }
    SECTION("a == b != c is Binary(NotEqual, Binary(Equal, a, b), c)") {
        const Program program = parseSource(inMain("return a == b != c"));
        const auto& outer = nodeAs<BinaryExpr>(returnedValue(program), NodeKind::BinaryExpr);
        CHECK(outer.op() == BinaryOperator::NotEqual);
        CHECK(outer.location() == SourceLocation{2, 12});
        CHECK(outer.operatorLocation() == SourceLocation{2, 19});
        const auto& inner = nodeAs<BinaryExpr>(outer.left(), NodeKind::BinaryExpr);
        CHECK(inner.op() == BinaryOperator::Equal);
        CHECK(inner.operatorLocation() == SourceLocation{2, 14});
        checkIdentifier(inner.left(), "a");
        checkIdentifier(inner.right(), "b");
        checkIdentifier(outer.right(), "c");
    }
    SECTION("a == b == c is left-associative") {
        const Program program = parseSource(inMain("return a == b == c"));
        const auto& outer = nodeAs<BinaryExpr>(returnedValue(program), NodeKind::BinaryExpr);
        CHECK(outer.op() == BinaryOperator::Equal);
        const auto& inner = nodeAs<BinaryExpr>(outer.left(), NodeKind::BinaryExpr);
        CHECK(inner.op() == BinaryOperator::Equal);
        checkIdentifier(inner.left(), "a");
        checkIdentifier(inner.right(), "b");
        checkIdentifier(outer.right(), "c");
    }
    SECTION("a == !b is Binary(Equal, a, Unary(Not, b))") {
        const Program program = parseSource(inMain("return a == !b"));
        const auto& binary = nodeAs<BinaryExpr>(returnedValue(program), NodeKind::BinaryExpr);
        CHECK(binary.op() == BinaryOperator::Equal);
        checkIdentifier(binary.left(), "a");
        const auto& unary = nodeAs<UnaryExpr>(binary.right(), NodeKind::UnaryExpr);
        CHECK(unary.op() == UnaryOperator::Not);
        CHECK(unary.location() == SourceLocation{2, 17});
        checkIdentifier(unary.operand(), "b");
    }
    SECTION("!f(!a) is Unary(Not, Call(f, Unary(Not, a)))") {
        const Program program = parseSource(inMain("return !f(!a)"));
        const auto& outer = nodeAs<UnaryExpr>(returnedValue(program), NodeKind::UnaryExpr);
        CHECK(outer.op() == UnaryOperator::Not);
        const auto& call = nodeAs<CallExpr>(outer.operand(), NodeKind::CallExpr);
        CHECK(call.callee().name() == "f");
        REQUIRE(call.arguments().size() == 1);
        const auto& inner = nodeAs<UnaryExpr>(call.arguments()[0].get(), NodeKind::UnaryExpr);
        CHECK(inner.op() == UnaryOperator::Not);
        CHECK(inner.location() == SourceLocation{2, 15});
        checkIdentifier(inner.operand(), "a");
    }
    SECTION("true and false are BooleanLiteral operands") {
        const Program program = parseSource(inMain("return !true != false"));
        const auto& binary = nodeAs<BinaryExpr>(returnedValue(program), NodeKind::BinaryExpr);
        CHECK(binary.op() == BinaryOperator::NotEqual);
        const auto& unary = nodeAs<UnaryExpr>(binary.left(), NodeKind::UnaryExpr);
        const auto& trueLiteral = nodeAs<BooleanLiteral>(unary.operand(), NodeKind::BooleanLiteral);
        CHECK(trueLiteral.value());
        CHECK(trueLiteral.location() == SourceLocation{2, 13});
        const auto& falseLiteral = nodeAs<BooleanLiteral>(binary.right(), NodeKind::BooleanLiteral);
        CHECK_FALSE(falseLiteral.value());
        CHECK(falseLiteral.location() == SourceLocation{2, 21});
    }
}

TEST_CASE("Plan 0003 function-scope declarations and assignment parse with their parts") {
    const Program program = parseSource("function main():\n    let x: Integer = 1\n"
                                        "    const c: ?String\n    symbol s\n    x = 2\n"
                                        "    let b: Boolean = a == !c\n");
    const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
    REQUIRE(statements.size() == 5);

    const auto& let = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
    CHECK(let.location() == SourceLocation{2, 5});
    CHECK(let.name() == "x");
    CHECK(let.nameLocation() == SourceLocation{2, 9});
    CHECK(let.type() == DeclaredType{TypeName::Integer, false});
    const auto& letValue = nodeAs<IntegerLiteral>(let.initializer(), NodeKind::IntegerLiteral);
    CHECK(letValue.value() == 1);
    CHECK(letValue.location() == SourceLocation{2, 22});

    const auto& constant = nodeAs<ConstDecl>(statements[1].get(), NodeKind::ConstDecl);
    CHECK(constant.location() == SourceLocation{3, 5});
    CHECK(constant.name() == "c");
    CHECK(constant.nameLocation() == SourceLocation{3, 11});
    CHECK(constant.type() == DeclaredType{TypeName::String, true});
    CHECK(constant.initializer() == nullptr);

    const auto& symbol = nodeAs<SymbolDecl>(statements[2].get(), NodeKind::SymbolDecl);
    CHECK(symbol.name() == "s");
    CHECK(symbol.location() == SourceLocation{4, 12});

    const auto& assignment = nodeAs<AssignStmt>(statements[3].get(), NodeKind::AssignStmt);
    CHECK(assignment.location() == SourceLocation{5, 5});
    CHECK(assignment.name() == "x");
    const auto& assigned = nodeAs<IntegerLiteral>(assignment.value(), NodeKind::IntegerLiteral);
    CHECK(assigned.value() == 2);
    CHECK(assigned.location() == SourceLocation{5, 9});

    const auto& booleanLet = nodeAs<LetDecl>(statements[4].get(), NodeKind::LetDecl);
    CHECK(booleanLet.type() == DeclaredType{TypeName::Boolean, false});
    const auto& equality = nodeAs<BinaryExpr>(booleanLet.initializer(), NodeKind::BinaryExpr);
    CHECK(equality.op() == BinaryOperator::Equal);
    checkIdentifier(equality.left(), "a");
    CHECK(nodeAs<UnaryExpr>(equality.right(), NodeKind::UnaryExpr).op() == UnaryOperator::Not);
}

TEST_CASE("T3-PARSE-6 Boolean and Symbol types parse; malformed type annotations fail") {
    SECTION("as parameter, return, let, and const types") {
        for (const DeclarableTypeCase& typeCase : kPlan0003Types) {
            INFO("type " << typeCase.spelling);
            const std::string spelling(typeCase.spelling);
            const std::string source = "function f(p: " + spelling + "): " + spelling +
                                       ":\n    let v: " + spelling + " = p\n    const c: " +
                                       spelling + " = p\n    return p\n";
            const Program program = parseSource(source);
            REQUIRE(program.size() == 1);
            const std::shared_ptr<const FunctionDecl> f = asFunctionDecl(program[0]);
            REQUIRE(f != nullptr);
            REQUIRE(f->params().size() == 1);
            CHECK(f->params()[0]->type() == typeCase.expected);
            CHECK(f->returnType() == std::optional<DeclaredType>{typeCase.expected});
            const std::vector<std::unique_ptr<ASTNode>>& statements = f->body().statements();
            REQUIRE(statements.size() == 3);
            CHECK(nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl).type() ==
                  typeCase.expected);
            CHECK(nodeAs<ConstDecl>(statements[1].get(), NodeKind::ConstDecl).type() ==
                  typeCase.expected);
        }
    }
    SECTION("nullable let declarations without an initializer") {
        const Program program =
            parseSource("function main():\n    let x: ?Boolean\n    let s: ?Symbol\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& x = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
        CHECK(x.type() == DeclaredType{TypeName::Boolean, true});
        CHECK(x.initializer() == nullptr);
        const auto& s = nodeAs<LetDecl>(statements[1].get(), NodeKind::LetDecl);
        CHECK(s.type() == DeclaredType{TypeName::Symbol, true});
        CHECK(s.initializer() == nullptr);
    }
    SECTION("module-level const types") {
        const Program program =
            parseSource("const b: Boolean = true\nconst n: ?Symbol\nfunction main():\n    pass\n");
        REQUIRE(program.size() == 3);
        CHECK(nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl).type() ==
              DeclaredType{TypeName::Boolean, false});
        CHECK(nodeAs<ConstDecl>(*program[1], NodeKind::ConstDecl).type() ==
              DeclaredType{TypeName::Symbol, true});
    }
    SECTION("malformed let and const types") {
        constexpr std::array<StatementErrorCase, 4> cases{{
            {"let x: ? Boolean", TokenKind::Question, 1},
            {"let x: ?null", TokenKind::KeywordNull, 1},
            {"const x: ? Symbol", TokenKind::Question, 1},
            {"const x: ?null", TokenKind::KeywordNull, 1},
        }};
        for (const StatementErrorCase& errorCase : cases) {
            [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
                inMain(errorCase.statement), errorCase.kind, errorCase.occurrence);
        }
    }
    SECTION("let x: Float = 1 parses as a Float LetDecl (plan 0004 AC-2, CH1)") {
        // Its declaration error (`type mismatch` at `1`) is checked by T4-FLT-TYPE-2.
        const Program program = parseSource(inMain("let x: Float = 1"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const auto& x = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
        CHECK(x.type() == DeclaredType{TypeName::Float, false});
        CHECK(nodeAs<IntegerLiteral>(x.initializer(), NodeKind::IntegerLiteral).value() == 1);
    }
}

TEST_CASE("T3-PARSE-7 f() = 1 fails at = and 1 = x fails at 1") {
    [[maybe_unused]] const SyntaxFailure callTarget =
        checkSyntaxErrorAtToken(inMain("f() = 1"), TokenKind::Assign, 1);
    [[maybe_unused]] const SyntaxFailure literalTarget =
        checkSyntaxErrorAtToken(inMain("1 = x"), TokenKind::IntegerLiteral, 1);
}

TEST_CASE("T3-PARSE-8 echo(true) and echo(false) fail at the argument; typeof(true) parses") {
    SECTION("echo literal arguments") {
        const SyntaxFailure trueFailure =
            checkSyntaxErrorAtToken(inMain("echo(true)"), TokenKind::KeywordTrue, 1);
        CHECK(trueFailure.location == SourceLocation{2, 10});
        const SyntaxFailure falseFailure =
            checkSyntaxErrorAtToken(inMain("echo(false)"), TokenKind::KeywordFalse, 1);
        CHECK(falseFailure.location == SourceLocation{2, 10});
    }
    SECTION("typeof(true) as a statement") {
        const Program program = parseSource(inMain("typeof(true)"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const auto& statement = nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt);
        const auto& typeOf = nodeAs<TypeofCall>(statement.expression(), NodeKind::TypeofCall);
        const auto& literal = nodeAs<BooleanLiteral>(typeOf.argument(), NodeKind::BooleanLiteral);
        CHECK(literal.value());
        CHECK(literal.location() == SourceLocation{2, 12});
    }
    SECTION("typeof(false) as a returned expression") {
        const Program program = parseSource(inMain("return typeof(false)"));
        const auto& typeOf = nodeAs<TypeofCall>(returnedValue(program), NodeKind::TypeofCall);
        CHECK_FALSE(
            nodeAs<BooleanLiteral>(typeOf.argument(), NodeKind::BooleanLiteral).value());
    }
    SECTION("echo of a non-literal Boolean expression is not a syntax error") {
        const Program program = parseSource(inMain("echo(!true)"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const auto& statement = nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt);
        const auto& echo = nodeAs<EchoCall>(statement.expression(), NodeKind::EchoCall);
        CHECK(echo.argument().kind() == NodeKind::UnaryExpr);
    }
}

TEST_CASE("T3-PARSE-9 module level accepts const and symbol mixed with functions in any order") {
    const Program program =
        parseSource("symbol s\nconst c: ?String\nfunction main():\n    pass\n"
                    "const d: Boolean = true\nsymbol t\nfunction f():\n    pass\n"
                    "const e: Symbol = s\n");
    REQUIRE(program.size() == 7);
    constexpr std::array<NodeKind, 7> expectedKinds{
        NodeKind::SymbolDecl, NodeKind::ConstDecl, NodeKind::FunctionDecl, NodeKind::ConstDecl,
        NodeKind::SymbolDecl, NodeKind::FunctionDecl, NodeKind::ConstDecl};
    for (std::size_t index = 0; index < expectedKinds.size(); ++index) {
        INFO("item " << index);
        REQUIRE(program[index] != nullptr);
        CHECK(program[index]->kind() == expectedKinds[index]);
    }
    CHECK(nodeAs<SymbolDecl>(*program[0], NodeKind::SymbolDecl).name() == "s");
    CHECK(nodeAs<ConstDecl>(*program[1], NodeKind::ConstDecl).initializer() == nullptr);
    const auto& d = nodeAs<ConstDecl>(*program[3], NodeKind::ConstDecl);
    CHECK(d.name() == "d");
    CHECK(nodeAs<BooleanLiteral>(d.initializer(), NodeKind::BooleanLiteral).value());
    CHECK(nodeAs<SymbolDecl>(*program[4], NodeKind::SymbolDecl).name() == "t");
    const std::shared_ptr<const FunctionDecl> f = asFunctionDecl(program[5]);
    REQUIRE(f != nullptr);
    CHECK(f->name() == "f");
    const auto& e = nodeAs<ConstDecl>(*program[6], NodeKind::ConstDecl);
    CHECK(e.location() == SourceLocation{9, 1});
    CHECK(nodeAs<Identifier>(e.initializer(), NodeKind::Identifier).name() == "s");
}

TEST_CASE("T3-PARSE-10 a ! directly followed by ! is an error at the second !") {
    SECTION("in a function body") {
        constexpr std::array<std::string_view, 5> statements{
            "return !!a", "return ! !a", "let b: Boolean = !!true", "f(!!a)",
            "return a == !!b"};
        for (const std::string_view statement : statements) {
            const SyntaxFailure failure =
                checkSyntaxErrorAtToken(inMain(statement), TokenKind::Bang, 2);
            CHECK(failure.message == "repeated ! is not allowed");
        }
    }
    SECTION("in a module-level initializer") {
        const SyntaxFailure failure = checkSyntaxErrorAtToken(
            "const b: Boolean = !!true\nfunction main():\n    pass\n", TokenKind::Bang, 2);
        CHECK(failure.message == "repeated ! is not allowed");
    }
}

TEST_CASE("T3-LEX-1 valid names and near words are accepted in every name position") {
    std::vector<std::string_view> names(kValidNames.begin(), kValidNames.end());
    names.insert(names.end(), kNearWords.begin(), kNearWords.end());
    for (const std::string_view name : names) {
        INFO("name " << name);
        const std::string n(name);
        const Program program =
            parseSource("const " + n + ": Integer = 1\nsymbol " + n + "\nfunction " + n + "(" +
                        n + ": Integer):\n    let " + n + ": Integer = 1\n    const " + n +
                        ": Integer = 1\n    symbol " + n + "\n    " + n + " = 2\n");
        REQUIRE(program.size() == 3);
        CHECK(nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl).name() == name);
        CHECK(nodeAs<SymbolDecl>(*program[1], NodeKind::SymbolDecl).name() == name);
        const std::shared_ptr<const FunctionDecl> declaration = asFunctionDecl(program[2]);
        REQUIRE(declaration != nullptr);
        CHECK(declaration->name() == name);
        REQUIRE(declaration->params().size() == 1);
        CHECK(declaration->params()[0]->name() == name);
        const std::vector<std::unique_ptr<ASTNode>>& statements = declaration->body().statements();
        REQUIRE(statements.size() == 4);
        CHECK(nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl).name() == name);
        CHECK(nodeAs<ConstDecl>(statements[1].get(), NodeKind::ConstDecl).name() == name);
        CHECK(nodeAs<SymbolDecl>(statements[2].get(), NodeKind::SymbolDecl).name() == name);
        CHECK(nodeAs<AssignStmt>(statements[3].get(), NodeKind::AssignStmt).name() == name);
    }
}

TEST_CASE("T3-LEX-3 a plan 0003 reserved word in a name position is a syntax error at the word") {
    for (const std::string_view word : kPlan0003ReservedWords) {
        INFO("word " << word);
        const std::string w(word);
        struct PositionCase {
            std::string source;
            SourceLocation expected;
        };
        const std::array<PositionCase, 7> positions{{
            {"function " + w + "():\n    pass\n", SourceLocation{1, 10}},
            {"function f(" + w + ": Integer):\n    pass\n", SourceLocation{1, 12}},
            {inMain("let " + w + ": Integer = 1"), SourceLocation{2, 9}},
            {inMain("const " + w + ": Integer = 1"), SourceLocation{2, 11}},
            {inMain("symbol " + w), SourceLocation{2, 12}},
            {"const " + w + ": Integer = 1\nfunction main():\n    pass\n", SourceLocation{1, 7}},
            {"symbol " + w + "\nfunction main():\n    pass\n", SourceLocation{1, 8}},
        }};
        for (const PositionCase& position : positions) {
            INFO("source: " << position.source);
            const SyntaxFailure failure = requireValue(syntaxFailure(position.source));
            CHECK(failure.location == position.expected);
        }
    }
}

TEST_CASE("T3-LEX-5 negative literals parse at the new expression starts; x = - 1 negates 1") {
    SECTION("x = - 1") {
        const Program program = parseSource(inMain("x = - 1"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const auto& assignment = nodeAs<AssignStmt>(statements[0].get(), NodeKind::AssignStmt);
        CHECK(assignment.name() == "x");
        const auto& negation = nodeAs<UnaryExpr>(assignment.value(), NodeKind::UnaryExpr);
        CHECK(negation.op() == UnaryOperator::Negate);
        CHECK(negation.location() == SourceLocation{2, 9});
        const auto& operand = nodeAs<IntegerLiteral>(negation.operand(), NodeKind::IntegerLiteral);
        CHECK(operand.value() == 1);
        CHECK(operand.location() == SourceLocation{2, 11});
    }
    SECTION("accepted negative literals") {
        const Program program =
            parseSource("function main():\n    let x: Integer = -1\n"
                        "    x = -9223372036854775808\n    let b: Boolean = x == -1\n"
                        "    b = x != -1\n    b = !-1\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 5);
        const auto& let = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
        CHECK(nodeAs<IntegerLiteral>(let.initializer(), NodeKind::IntegerLiteral).value() == -1);
        const auto& minimum = nodeAs<AssignStmt>(statements[1].get(), NodeKind::AssignStmt);
        CHECK(nodeAs<IntegerLiteral>(minimum.value(), NodeKind::IntegerLiteral).value() ==
              std::numeric_limits<std::int64_t>::min());
        const auto& equal = nodeAs<BinaryExpr>(
            nodeAs<LetDecl>(statements[2].get(), NodeKind::LetDecl).initializer(),
            NodeKind::BinaryExpr);
        CHECK(nodeAs<IntegerLiteral>(equal.right(), NodeKind::IntegerLiteral).value() == -1);
        const auto& notEqual = nodeAs<BinaryExpr>(
            nodeAs<AssignStmt>(statements[3].get(), NodeKind::AssignStmt).value(),
            NodeKind::BinaryExpr);
        CHECK(notEqual.op() == BinaryOperator::NotEqual);
        CHECK(nodeAs<IntegerLiteral>(notEqual.right(), NodeKind::IntegerLiteral).value() == -1);
        const auto& negation = nodeAs<UnaryExpr>(
            nodeAs<AssignStmt>(statements[4].get(), NodeKind::AssignStmt).value(),
            NodeKind::UnaryExpr);
        CHECK(nodeAs<IntegerLiteral>(negation.operand(), NodeKind::IntegerLiteral).value() == -1);
    }
}

TEST_CASE("T3-LEX-6 ; continuation after =, after ==, and between let x: and the type parses") {
    const Program program =
        parseSource("function main():\n    let x: Integer =;\n        -1\n"
                    "    let y:;\n        Integer = 1\n    return x ==;\n        y\n");
    const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
    REQUIRE(statements.size() == 3);
    const auto& x = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
    CHECK(x.name() == "x");
    const auto& xValue = nodeAs<IntegerLiteral>(x.initializer(), NodeKind::IntegerLiteral);
    CHECK(xValue.value() == -1);
    CHECK(xValue.location() == SourceLocation{3, 9});
    const auto& y = nodeAs<LetDecl>(statements[1].get(), NodeKind::LetDecl);
    CHECK(y.type() == DeclaredType{TypeName::Integer, false});
    const ASTNode* returned =
        nodeAs<ReturnStmt>(statements[2].get(), NodeKind::ReturnStmt).value();
    const auto& equality = nodeAs<BinaryExpr>(returned, NodeKind::BinaryExpr);
    checkIdentifier(equality.left(), "x");
    checkIdentifier(equality.right(), "y");
    CHECK(equality.right().location() == SourceLocation{7, 9});
}

TEST_CASE("T3-SYM-5 symbol x = 1 is a syntax error at =") {
    [[maybe_unused]] const SyntaxFailure inFunction =
        checkSyntaxErrorAtToken(inMain("symbol x = 1"), TokenKind::Assign, 1);
    [[maybe_unused]] const SyntaxFailure atModuleLevel = checkSyntaxErrorAtToken(
        "symbol x = 1\nfunction main():\n    pass\n", TokenKind::Assign, 1);
}

TEST_CASE("T3-NEST-1 a function-body equality chain is accepted at 255 operators, not 256") {
    // The body is level 1; each operator adds a level, so operator 255 opens level 256.
    for (const std::string_view op : {std::string_view{" == a"}, std::string_view{" != a"}}) {
        INFO("operator" << op);
        const Program program = parseSource(inMain("return a" + repeated(op, 255)));
        const ASTNode* node = &returnedValue(program);
        std::size_t depth = 0;
        while (node->kind() == NodeKind::BinaryExpr) {
            node = &static_cast<const BinaryExpr&>(*node).left();
            ++depth;
        }
        CHECK(depth == 255);
        checkIdentifier(*node, "a");

        const TokenKind kind = op == " == a" ? TokenKind::EqualEqual : TokenKind::BangEqual;
        [[maybe_unused]] const SyntaxFailure failure =
            checkSyntaxErrorAtToken(inMain("return a" + repeated(op, 256)), kind, 256);
    }
}

TEST_CASE("T3-NEST-2 ! through call argument lists is accepted at level 256, not 257") {
    // From level 1, openers alternate `!` and `(`; the 255th opener opens level 256.
    SECTION("accepted: the innermost ! opens level 256") {
        const Program program =
            parseSource(inMain("return " + repeated("!f(", 127) + "!a" + repeated(")", 127)));
        CHECK(returnedValue(program).kind() == NodeKind::UnaryExpr);
    }
    SECTION("rejected at the ( that opens level 257") {
        // Token 1 of LeftParen is in the `function main():` header.
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain("return " + repeated("!f(", 128) + "a" + repeated(")", 128)),
            TokenKind::LeftParen, 129);
    }
    SECTION("rejected at the ! that opens level 257") {
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain("return f(" + repeated("!f(", 127) + "!a" + repeated(")", 128)),
            TokenKind::Bang, 128);
    }
}

TEST_CASE("T3-NEST-3 100,000 ! tokens and a 100,000-operator chain fail without recursion") {
    constexpr std::size_t kOperators = 100'000;
    SECTION("100,000 ! tokens fail at the second !") {
        const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain("return " + repeated("!", kOperators) + "a"), TokenKind::Bang, 2);
        CHECK(failure.message == "repeated ! is not allowed");
    }
    SECTION("100,000 ! tokens in a let initializer fail at the second !") {
        const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain("let b: Boolean = " + repeated("!", kOperators) + "true"), TokenKind::Bang, 2);
        CHECK(failure.message == "repeated ! is not allowed");
    }
    SECTION("a 100,000-operator chain in a function body fails at operator 256") {
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain("return a" + repeated(" == a", kOperators)), TokenKind::EqualEqual, 256);
    }
    SECTION("a 100,000-operator chain in a module-level initializer fails at operator 257") {
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            "const c: Boolean = a" + repeated(" != a", kOperators) +
                "\nfunction main():\n    pass\n",
            TokenKind::BangEqual, 257);
    }
}

TEST_CASE("T3-NEST-4 mixed call, !, and equality nesting is accepted at 256, not 257") {
    // Level 1 is the body; 200 call argument lists reach level 201.
    SECTION("a 55-operator chain inside 200 calls") {
        const Program program = parseSource(inMain("return " + repeated("f(", 200) + "a" +
                                                   repeated(" == a", 55) + repeated(")", 200)));
        CHECK(returnedValue(program).kind() == NodeKind::CallExpr);
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain("return " + repeated("f(", 200) + "a" + repeated(" == a", 56) +
                   repeated(")", 200)),
            TokenKind::EqualEqual, 56);
    }
    SECTION("a 55-operator chain inside 100 !-prefixed calls") {
        const Program program = parseSource(inMain("return " + repeated("!f(", 100) + "a" +
                                                   repeated(" != a", 55) + repeated(")", 100)));
        CHECK(returnedValue(program).kind() == NodeKind::UnaryExpr);
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain("return " + repeated("!f(", 100) + "a" + repeated(" != a", 56) +
                   repeated(")", 100)),
            TokenKind::BangEqual, 56);
    }
    SECTION("! and calls inside 200 calls") {
        const Program program = parseSource(inMain("return " + repeated("f(", 200) +
                                                   repeated("!g(", 27) + "!a" +
                                                   repeated(")", 227)));
        CHECK(returnedValue(program).kind() == NodeKind::CallExpr);
        [[maybe_unused]] const SyntaxFailure atBang = checkSyntaxErrorAtToken(
            inMain("return " + repeated("f(", 201) + repeated("!g(", 27) + "!a" +
                   repeated(")", 228)),
            TokenKind::Bang, 28);
        // Token 1 of LeftParen is in the `function main():` header.
        [[maybe_unused]] const SyntaxFailure atParen = checkSyntaxErrorAtToken(
            inMain("return " + repeated("f(", 200) + repeated("!g(", 28) + "a" +
                   repeated(")", 228)),
            TokenKind::LeftParen, 229);
    }
}

TEST_CASE("T3-NEST-6 a module-level initializer chain is accepted at 256 operators, not 257") {
    // A module-level initializer starts at level 0, so operator 256 opens level 256.
    const std::string tail = "\nfunction main():\n    pass\n";
    const Program program = parseSource("const c: Boolean = 1" + repeated(" == 1", 256) + tail);
    REQUIRE(program.size() == 2);
    const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
    CHECK(constant.initializer() != nullptr);
    [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
        "const c: Boolean = 1" + repeated(" == 1", 257) + tail, TokenKind::EqualEqual, 257);
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 2: `Float` as a declared type (sections 4.3, 5.2; CH1, D2; T4-FLT-TYPE-1 and
// T4-FLT-TYPE-2 parser parts, T4-FLT-TYPE-3).
// ---------------------------------------------------------------------------------------------

namespace {

/// The two declarable types added by plan 0004 section 4.3.
constexpr std::array<DeclarableTypeCase, 2> kPlan0004Types{{
    {"Float", DeclaredType{TypeName::Float, false}},
    {"?Float", DeclaredType{TypeName::Float, true}},
}};

} // namespace

TEST_CASE("T4-FLT-TYPE-1 Float and ?Float parse as parameter, return, let, and const types") {
    for (const DeclarableTypeCase& typeCase : kPlan0004Types) {
        INFO("type " << typeCase.spelling);
        const std::string spelling(typeCase.spelling);
        const std::string source = "function f(p: " + spelling + "): " + spelling +
                                   ":\n    let v: " + spelling + " = p\n    const c: " +
                                   spelling + " = p\n    return p\n";
        const Program program = parseSource(source);
        REQUIRE(program.size() == 1);
        const std::shared_ptr<const FunctionDecl> f = asFunctionDecl(program[0]);
        REQUIRE(f != nullptr);
        REQUIRE(f->params().size() == 1);
        CHECK(f->params()[0]->type() == typeCase.expected);
        CHECK(f->returnType() == std::optional<DeclaredType>{typeCase.expected});
        const std::vector<std::unique_ptr<ASTNode>>& statements = f->body().statements();
        REQUIRE(statements.size() == 3);
        CHECK(nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl).type() ==
              typeCase.expected);
        CHECK(nodeAs<ConstDecl>(statements[1].get(), NodeKind::ConstDecl).type() ==
              typeCase.expected);
    }
}

TEST_CASE("T4-FLT-TYPE-1 ?Float let and module-level const declarations parse") {
    SECTION("let n: ?Float = null") {
        const Program program = parseSource(inMain("let n: ?Float = null"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const auto& n = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
        CHECK(n.type() == DeclaredType{TypeName::Float, true});
        CHECK(nodeAs<NullLiteral>(n.initializer(), NodeKind::NullLiteral).location() ==
              SourceLocation{2, 21});
    }
    SECTION("let n: ?Float without an initializer") {
        const Program program = parseSource(inMain("let n: ?Float"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const auto& n = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
        CHECK(n.type() == DeclaredType{TypeName::Float, true});
        CHECK(n.initializer() == nullptr);
    }
    SECTION("module-level const types") {
        const Program program =
            parseSource("const f: Float = 1\nconst n: ?Float\nfunction main():\n    pass\n");
        REQUIRE(program.size() == 3);
        CHECK(nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl).type() ==
              DeclaredType{TypeName::Float, false});
        CHECK(nodeAs<ConstDecl>(*program[1], NodeKind::ConstDecl).type() ==
              DeclaredType{TypeName::Float, true});
    }
    SECTION("Float mixed with other types in one parameter list") {
        const Program program = parseSource("function f(a: ?Integer, b: Float, c: ?Float): Object:"
                                            "\n    pass\nfunction main():\n    pass\n");
        REQUIRE(program.size() == 2);
        const auto& params = asFunctionDecl(program[0])->params();
        REQUIRE(params.size() == 3);
        CHECK(params[0]->type() == DeclaredType{TypeName::Integer, true});
        CHECK(params[1]->type() == DeclaredType{TypeName::Float, false});
        CHECK(params[2]->type() == DeclaredType{TypeName::Float, true});
    }
}

TEST_CASE("T4-FLT-TYPE-3 UnsignedInteger stays non-declarable; ? Float fails at ?") {
    SECTION("UnsignedInteger and ?UnsignedInteger as let types fail at the word (D2)") {
        constexpr std::array<StatementErrorCase, 4> cases{{
            {"let u: UnsignedInteger = 1", TokenKind::TypeUnsignedInteger, 1},
            {"let u: ?UnsignedInteger = null", TokenKind::TypeUnsignedInteger, 1},
            {"let u: ?UnsignedInteger", TokenKind::TypeUnsignedInteger, 1},
            {"const u: UnsignedInteger = 1", TokenKind::TypeUnsignedInteger, 1},
        }};
        for (const StatementErrorCase& errorCase : cases) {
            [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
                inMain(errorCase.statement), errorCase.kind, errorCase.occurrence);
        }
    }
    SECTION("UnsignedInteger and ?UnsignedInteger as parameter and return types fail at the word") {
        constexpr std::array<std::string_view, 4> sources{
            "function f(x: UnsignedInteger): null:\n    pass\nfunction main():\n    pass\n",
            "function f(x: ?UnsignedInteger): null:\n    pass\nfunction main():\n    pass\n",
            "function f(): UnsignedInteger:\n    pass\nfunction main():\n    pass\n",
            "function f(): ?UnsignedInteger:\n    pass\nfunction main():\n    pass\n",
        };
        for (const std::string_view source : sources) {
            const SyntaxFailure failure =
                checkSyntaxErrorAtToken(source, TokenKind::TypeUnsignedInteger, 1);
            CHECK(failure.location.line == 1);
        }
    }
    SECTION("? Float fails at the ? as other nullable types do") {
        constexpr std::array<StatementErrorCase, 3> cases{{
            {"let x: ? Float", TokenKind::Question, 1},
            {"let x: ? Float = null", TokenKind::Question, 1},
            {"const x: ? Float", TokenKind::Question, 1},
        }};
        for (const StatementErrorCase& errorCase : cases) {
            [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
                inMain(errorCase.statement), errorCase.kind, errorCase.occurrence);
        }
        [[maybe_unused]] const SyntaxFailure parameter = checkSyntaxErrorAtToken(
            "function f(x: ? Float): null:\n    pass\nfunction main():\n    pass\n",
            TokenKind::Question, 1);
    }
    SECTION("?? Float and ?/*c*/Float fail as other nullable types do") {
        // A `?` after an adjacent `?` is an error at the second `?` (D10); a comment between
        // `?` and the word makes the `?` non-adjacent (D25).
        [[maybe_unused]] const SyntaxFailure doubled =
            checkSyntaxErrorAtToken(inMain("let x: ??Float"), TokenKind::Question, 2);
        [[maybe_unused]] const SyntaxFailure commented =
            checkSyntaxErrorAtToken(inMain("let x: ?/*c*/Float"), TokenKind::Question, 1);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 3: `Float` literals as a `primary` and the `echo` literal rule (sections 4.4,
// 4.5, 5.2; CH7, DQ-5 c, DQ-5 d; T4-FLT-LEX-1, T4-FLT-LEX-10, and T4-FLT-TYPE-4 parser parts).
// Values are compared bit-exactly.
// ---------------------------------------------------------------------------------------------

namespace {

/// The bit pattern of @p value, for bit-exact comparison.
[[nodiscard]] std::uint64_t floatBits(double value) noexcept {
    return std::bit_cast<std::uint64_t>(value);
}

/// Checks that @p node is a FloatLiteral holding exactly @p value at @p location.
void checkFloatLiteral(const ASTNode& node, double value, SourceLocation location) {
    const auto& literal = nodeAs<FloatLiteral>(node, NodeKind::FloatLiteral);
    CHECK(floatBits(literal.value()) == floatBits(value));
    CHECK(literal.location() == location);
}

} // namespace

TEST_CASE("T4-FLT-LEX-1 a Float literal is a primary holding the lexer's value") {
    SECTION("return 1.5") {
        const Program program = parseSource(inMain("return 1.5"));
        checkFloatLiteral(returnedValue(program), 1.5, SourceLocation{2, 12});
    }
    SECTION("the draft's legal literals as let initializers") {
        struct LiteralCase {
            std::string_view text;
            double value;
        };
        constexpr std::array<LiteralCase, 9> cases{{
            {"0.0", 0.0},
            {"1.0", 1.0},
            {"1.1", 1.1},
            {"3.14159", 3.14159},
            {"0.5", 0.5},
            {"1.000", 1.0},
            {"100.25", 100.25},
            {"-4.0", -4.0},
            {"-0.5", -0.5},
        }};
        for (const LiteralCase& literalCase : cases) {
            INFO("literal " << literalCase.text);
            const Program program =
                parseSource(inMain("let a: Float = " + std::string(literalCase.text)));
            const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
            REQUIRE(statements.size() == 1);
            const auto& let = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
            REQUIRE(let.initializer() != nullptr);
            checkFloatLiteral(*let.initializer(), literalCase.value, SourceLocation{2, 20});
        }
    }
    SECTION("-0.5 after = in an assignment is one literal located at its -") {
        const Program program = parseSource("function main():\n    let x: Float = 1.0\n"
                                            "    x = -0.5\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& assignment = nodeAs<AssignStmt>(statements[1].get(), NodeKind::AssignStmt);
        checkFloatLiteral(assignment.value(), -0.5, SourceLocation{3, 9});
    }
    SECTION("const PI: Float = 3.14159 at module level") {
        const Program program =
            parseSource("const PI: Float = 3.14159\nfunction main():\n    pass\n");
        REQUIRE(program.size() == 2);
        const auto& pi = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        CHECK(pi.type() == DeclaredType{TypeName::Float, false});
        REQUIRE(pi.initializer() != nullptr);
        checkFloatLiteral(*pi.initializer(), 3.14159, SourceLocation{1, 19});
    }
}

TEST_CASE("T4-FLT-LEX-10 negative Float literals parse in every Part 1 position") {
    SECTION("after return, (, ,, ==, and !=") {
        // `f(-1.5, -2.5) == -3.5 != -4.5` is `((f(...) == -3.5) != -4.5)` (plan 0003 §4.4).
        const Program program = parseSource(inMain("return f(-1.5, -2.5) == -3.5 != -4.5"));
        const auto& notEqual = nodeAs<BinaryExpr>(returnedValue(program), NodeKind::BinaryExpr);
        CHECK(notEqual.op() == BinaryOperator::NotEqual);
        checkFloatLiteral(notEqual.right(), -4.5, SourceLocation{2, 37});
        const auto& equal = nodeAs<BinaryExpr>(notEqual.left(), NodeKind::BinaryExpr);
        CHECK(equal.op() == BinaryOperator::Equal);
        checkFloatLiteral(equal.right(), -3.5, SourceLocation{2, 29});
        const auto& call = nodeAs<CallExpr>(equal.left(), NodeKind::CallExpr);
        REQUIRE(call.arguments().size() == 2);
        checkFloatLiteral(*call.arguments()[0], -1.5, SourceLocation{2, 14});
        checkFloatLiteral(*call.arguments()[1], -2.5, SourceLocation{2, 20});
    }
    SECTION("return -1.5") {
        const Program program = parseSource(inMain("return -1.5"));
        checkFloatLiteral(returnedValue(program), -1.5, SourceLocation{2, 12});
    }
    SECTION("after ! the operand is the negative literal (rejected later by the validator)") {
        const Program program = parseSource(inMain("return !-1.5"));
        const auto& negation = nodeAs<UnaryExpr>(returnedValue(program), NodeKind::UnaryExpr);
        CHECK(negation.op() == UnaryOperator::Not);
        checkFloatLiteral(negation.operand(), -1.5, SourceLocation{2, 13});
    }
}

TEST_CASE("T4-FLT-TYPE-4 echo with a Float literal argument fails at the argument") {
    SECTION("echo(1.5) and echo(-1.5)") {
        for (const std::string_view statement : {"echo(1.5)", "echo(-1.5)"}) {
            const SyntaxFailure failure =
                checkSyntaxErrorAtToken(inMain(statement), TokenKind::FloatLiteral, 1);
            CHECK(failure.location == SourceLocation{2, 10});
        }
    }
    SECTION("echo(1.5) as a returned expression") {
        const SyntaxFailure failure =
            checkSyntaxErrorAtToken(inMain("return echo(1.5)"), TokenKind::FloatLiteral, 1);
        CHECK(failure.location == SourceLocation{2, 17});
    }
    SECTION("typeof(1.5) and typeof(-1.5) parse") {
        const Program program =
            parseSource("function main():\n    typeof(1.5)\n    return typeof(-1.5)\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& statement = nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt);
        const auto& first = nodeAs<TypeofCall>(statement.expression(), NodeKind::TypeofCall);
        checkFloatLiteral(first.argument(), 1.5, SourceLocation{2, 12});
        const ASTNode* returned =
            nodeAs<ReturnStmt>(statements[1].get(), NodeKind::ReturnStmt).value();
        const auto& second = nodeAs<TypeofCall>(returned, NodeKind::TypeofCall);
        checkFloatLiteral(second.argument(), -1.5, SourceLocation{3, 19});
    }
    SECTION("echo of a non-literal Float expression is not a syntax error") {
        const Program program = parseSource(inMain("echo(typeof(1.5))"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const auto& statement = nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt);
        const auto& echo = nodeAs<EchoCall>(statement.expression(), NodeKind::EchoCall);
        CHECK(echo.argument().kind() == NodeKind::TypeofCall);
    }
}

TEST_CASE("T4-FLT-LEX-1 a statement starting with a Float literal fails at the literal") {
    // Plan 0003 §5.2: a statement that starts with a literal is an error at that token.
    for (const std::string_view statement : {"1.5", "1.5 == 1.5"}) {
        [[maybe_unused]] const SyntaxFailure failure =
            checkSyntaxErrorAtToken(inMain(statement), TokenKind::FloatLiteral, 1);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 6: `round` and `round_banker` pseudo-calls (sections 4.7.1, 4.11, 5.2; P1-T3;
// T4-RND-A-3 and T4-RND-A-4 for these two words, T4-RND-N-1). A numeric pseudo-call parses to a
// NumericCall located at its keyword, as an expression and, like every pseudo-call, as a
// statement. Wrong arity and any use other than a call are syntax errors at the word.
// ---------------------------------------------------------------------------------------------

namespace {

/// The two numeric pseudo-function keywords this task gives a grammar rule.
struct NumericKeywordCase {
    std::string_view word;
    TokenKind kind;
    NumericFunction function;
};

constexpr std::array<NumericKeywordCase, 2> kRoundingKeywords{{
    {"round", TokenKind::KeywordRound, NumericFunction::Round},
    {"round_banker", TokenKind::KeywordRoundBanker, NumericFunction::RoundBanker},
}};

/// Checks that @p node is a NumericCall of @p function at @p location with no second argument,
/// and returns it.
const NumericCall& checkOneArgumentNumericCall(const ASTNode& node, NumericFunction function,
                                               SourceLocation location) {
    const auto& call = nodeAs<NumericCall>(node, NodeKind::NumericCall);
    CHECK(call.function() == function);
    CHECK(call.location() == location);
    CHECK(call.secondArgument() == nullptr);
    return call;
}

} // namespace

TEST_CASE("Plan 0004 round(1.5) and round_banker(1.5) parse to NumericCall at the keyword") {
    SECTION("round(1.5)") {
        const Program program = parseSource(inMain("return round(1.5)"));
        const NumericCall& call = checkOneArgumentNumericCall(
            returnedValue(program), NumericFunction::Round, SourceLocation{2, 12});
        checkFloatLiteral(call.firstArgument(), 1.5, SourceLocation{2, 18});
    }
    SECTION("round_banker(1.5)") {
        const Program program = parseSource(inMain("return round_banker(1.5)"));
        const NumericCall& call = checkOneArgumentNumericCall(
            returnedValue(program), NumericFunction::RoundBanker, SourceLocation{2, 12});
        checkFloatLiteral(call.firstArgument(), 1.5, SourceLocation{2, 25});
    }
    SECTION("a negative literal argument is one literal at its -") {
        const Program program = parseSource(inMain("return round(-2.5)"));
        const NumericCall& call = checkOneArgumentNumericCall(
            returnedValue(program), NumericFunction::Round, SourceLocation{2, 12});
        checkFloatLiteral(call.firstArgument(), -2.5, SourceLocation{2, 18});
    }
    SECTION("arguments of any kind parse; their types are checked at runtime (DQ-5 b)") {
        for (const std::string_view argument : {"1", "null", "\"a\"", "true", "x", "f()"}) {
            for (const NumericKeywordCase& keyword : kRoundingKeywords) {
                const std::string statement =
                    "return " + std::string(keyword.word) + "(" + std::string(argument) + ")";
                INFO("statement: " << statement);
                const Program program = parseSource(inMain(statement));
                const NumericCall& call = checkOneArgumentNumericCall(
                    returnedValue(program), keyword.function, SourceLocation{2, 12});
                CHECK(call.firstArgument().location() ==
                      SourceLocation{2, 12 + keyword.word.size() + 1});
            }
        }
    }
}

TEST_CASE("Plan 0004 numeric pseudo-calls parse as statements and inside expressions") {
    SECTION("round(1.5) and round_banker(x) alone on a line are ExprStmt") {
        const Program program =
            parseSource("function main():\n    round(1.5)\n    round_banker(x)\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& first = nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt);
        const NumericCall& round = checkOneArgumentNumericCall(
            first.expression(), NumericFunction::Round, SourceLocation{2, 5});
        checkFloatLiteral(round.firstArgument(), 1.5, SourceLocation{2, 11});
        const auto& second = nodeAs<ExprStmt>(statements[1].get(), NodeKind::ExprStmt);
        const NumericCall& banker = checkOneArgumentNumericCall(
            second.expression(), NumericFunction::RoundBanker, SourceLocation{3, 5});
        checkIdentifier(banker.firstArgument(), "x");
    }
    SECTION("inside typeof, echo, a call, equality, !, and a let initializer") {
        const Program program = parseSource("function main():\n"
                                            "    echo(typeof(round(1.5)))\n"
                                            "    let i: Integer = round_banker(-2.5)\n"
                                            "    let b: Boolean = round(x) == f(round_banker(y))\n"
                                            "    b = !round(z)\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 4);

        const auto& echo = nodeAs<EchoCall>(
            nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt).expression(),
            NodeKind::EchoCall);
        const auto& typeOf = nodeAs<TypeofCall>(echo.argument(), NodeKind::TypeofCall);
        [[maybe_unused]] const NumericCall& inTypeof = checkOneArgumentNumericCall(
            typeOf.argument(), NumericFunction::Round, SourceLocation{2, 17});

        const auto& let = nodeAs<LetDecl>(statements[1].get(), NodeKind::LetDecl);
        REQUIRE(let.initializer() != nullptr);
        const NumericCall& initializer = checkOneArgumentNumericCall(
            *let.initializer(), NumericFunction::RoundBanker, SourceLocation{3, 22});
        checkFloatLiteral(initializer.firstArgument(), -2.5, SourceLocation{3, 35});

        const auto& equality = nodeAs<BinaryExpr>(
            nodeAs<LetDecl>(statements[2].get(), NodeKind::LetDecl).initializer(),
            NodeKind::BinaryExpr);
        CHECK(equality.op() == BinaryOperator::Equal);
        [[maybe_unused]] const NumericCall& left = checkOneArgumentNumericCall(
            equality.left(), NumericFunction::Round, SourceLocation{4, 22});
        const auto& call = nodeAs<CallExpr>(equality.right(), NodeKind::CallExpr);
        REQUIRE(call.arguments().size() == 1);
        [[maybe_unused]] const NumericCall& inCall = checkOneArgumentNumericCall(
            *call.arguments()[0], NumericFunction::RoundBanker, SourceLocation{4, 36});

        const auto& negation = nodeAs<UnaryExpr>(
            nodeAs<AssignStmt>(statements[3].get(), NodeKind::AssignStmt).value(),
            NodeKind::UnaryExpr);
        [[maybe_unused]] const NumericCall& operand = checkOneArgumentNumericCall(
            negation.operand(), NumericFunction::Round, SourceLocation{5, 10});
    }
    SECTION("nested numeric pseudo-calls") {
        const Program program = parseSource(inMain("return round(round_banker(1.5))"));
        const NumericCall& outer = checkOneArgumentNumericCall(
            returnedValue(program), NumericFunction::Round, SourceLocation{2, 12});
        const NumericCall& inner = checkOneArgumentNumericCall(
            outer.firstArgument(), NumericFunction::RoundBanker, SourceLocation{2, 18});
        checkFloatLiteral(inner.firstArgument(), 1.5, SourceLocation{2, 31});
    }
    SECTION("a module-level initializer parses (the validator rejects it, DQ-5 a)") {
        const Program program =
            parseSource("const X: Integer = round(1.5)\nfunction main():\n    pass\n");
        REQUIRE(program.size() == 2);
        const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        REQUIRE(constant.initializer() != nullptr);
        [[maybe_unused]] const NumericCall& call = checkOneArgumentNumericCall(
            *constant.initializer(), NumericFunction::Round, SourceLocation{1, 20});
    }
}

TEST_CASE("T4-RND-A-3 round and round_banker without exactly one argument fail at the keyword") {
    for (const NumericKeywordCase& keyword : kRoundingKeywords) {
        const std::string word(keyword.word);
        for (const std::string& arguments :
             {std::string("()"), std::string("(1.5, 2)"), std::string("(1.5, 0)"),
              std::string("(1.5, 2, 3)"), std::string("(x, y)")}) {
            const SyntaxFailure asStatement =
                checkSyntaxErrorAtToken(inMain(word + arguments), keyword.kind, 1);
            CHECK(asStatement.message == "pseudo-call requires exactly one argument");
            const SyntaxFailure asReturn =
                checkSyntaxErrorAtToken(inMain("return " + word + arguments), keyword.kind, 1);
            CHECK(asReturn.message == "pseudo-call requires exactly one argument");
            const SyntaxFailure asArgument = checkSyntaxErrorAtToken(
                inMain("return typeof(" + word + arguments + ")"), keyword.kind, 1);
            CHECK(asArgument.message == "pseudo-call requires exactly one argument");
        }
    }
    SECTION("a trailing comma is the existing error at the )") {
        [[maybe_unused]] const SyntaxFailure failure =
            checkSyntaxErrorAtToken(inMain("return round(1.5,)"), TokenKind::RightParen, 2);
    }
}

TEST_CASE("T4-RND-A-4 round and round_banker are syntax errors at the word except in a call") {
    SECTION("as a function, parameter, let, const, or symbol name") {
        for (const NumericKeywordCase& keyword : kRoundingKeywords) {
            const std::string w(keyword.word);
            struct PositionCase {
                std::string source;
                SourceLocation expected;
            };
            const std::array<PositionCase, 7> positions{{
                {"function " + w + "():\n    pass\n", SourceLocation{1, 10}},
                {"function f(" + w + ": Float):\n    pass\n", SourceLocation{1, 12}},
                {inMain("let " + w + ": Integer = 1"), SourceLocation{2, 9}},
                {inMain("const " + w + ": Integer = 1"), SourceLocation{2, 11}},
                {inMain("symbol " + w), SourceLocation{2, 12}},
                {"const " + w + ": Integer = 1\nfunction main():\n    pass\n",
                 SourceLocation{1, 7}},
                {"symbol " + w + "\nfunction main():\n    pass\n", SourceLocation{1, 8}},
            }};
            for (const PositionCase& position : positions) {
                INFO("source: " << position.source);
                const SyntaxFailure failure = requireValue(syntaxFailure(position.source));
                CHECK(failure.location == position.expected);
            }
        }
    }
    SECTION("not followed by (") {
        for (const NumericKeywordCase& keyword : kRoundingKeywords) {
            const std::string w(keyword.word);
            for (const std::string& statement :
                 {"return " + w, "typeof(" + w + ")", "return f(" + w + ")", w, w + " = 1",
                  "let x: Object = " + w, "return " + w + " == 1", "return !" + w,
                  "echo(" + w + ")"}) {
                [[maybe_unused]] const SyntaxFailure failure =
                    checkSyntaxErrorAtToken(inMain(statement), keyword.kind, 1);
            }
        }
    }
    SECTION("Round, rounding, and round_ are valid names") {
        for (const std::string_view name : {"Round", "rounding", "round_", "round_bankers"}) {
            INFO("name " << name);
            const std::string n(name);
            const Program program = parseSource("function " + n + "(" + n +
                                                ": Integer): Integer:\n    let x: Integer = " + n +
                                                "\n    return " + n + "(x)\n");
            REQUIRE(program.size() == 1);
            const std::shared_ptr<const FunctionDecl> declaration = asFunctionDecl(program[0]);
            REQUIRE(declaration != nullptr);
            CHECK(declaration->name() == name);
        }
    }
}

TEST_CASE("T4-RND-N-1 numeric pseudo-call argument lists count toward the nesting limit") {
    // The body is level 1; each argument list adds a level, so list 255 opens level 256 and
    // list 256 opens level 257. Token 1 of LeftParen is in the `function main():` header.
    SECTION("accepted: rounding and call argument lists, the innermost ( opens level 256") {
        const Program program = parseSource(
            inMain("return " + repeated("round(f(", 127) + "round(1.5" + repeated(")", 255)));
        const NumericCall& outer = checkOneArgumentNumericCall(
            returnedValue(program), NumericFunction::Round, SourceLocation{2, 12});
        CHECK(outer.firstArgument().kind() == NodeKind::CallExpr);
    }
    SECTION("accepted: 255 nested round_banker calls") {
        const Program program = parseSource(inMain(
            "return " + repeated("round_banker(", 255) + "1.5" + repeated(")", 255)));
        const ASTNode* node = &returnedValue(program);
        std::size_t depth = 0;
        while (node->kind() == NodeKind::NumericCall) {
            node = &static_cast<const NumericCall&>(*node).firstArgument();
            ++depth;
        }
        CHECK(depth == 255);
        checkFloatLiteral(*node, 1.5, SourceLocation{2, 12 + (255 * 13)});
    }
    SECTION("rejected at the round_banker ( that opens level 257") {
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain("return " + repeated("f(round_banker(", 128) + "1.5" + repeated(")", 256)),
            TokenKind::LeftParen, 257);
    }
    SECTION("rejected at the round ( that opens level 257") {
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain("return " + repeated("round(", 256) + "1.5" + repeated(")", 256)),
            TokenKind::LeftParen, 257);
    }
    SECTION("rejected inside a statement-level round") {
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain(repeated("round(", 256) + "1.5" + repeated(")", 256)), TokenKind::LeftParen,
            257);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 8: `round_float` and `round_float_banker` pseudo-calls (sections 4.7.1, 4.7.4,
// 4.11, 5.2; P1-T3; T4-RND-A-3 and T4-RND-A-4 for these two words). Each takes `value` and an
// optional `precision`, parses to a NumericCall located at its keyword (as an expression and as
// a statement), and is a syntax error at the word for any other arity or any use other than a
// call. Wrong-arity diagnostics for these words use
// `pseudo-call requires one or two arguments` (developer decision 2026-12-07).
// ---------------------------------------------------------------------------------------------

namespace {

constexpr std::array<NumericKeywordCase, 2> kPrecisionRoundingKeywords{{
    {"round_float", TokenKind::KeywordRoundFloat, NumericFunction::RoundFloat},
    {"round_float_banker", TokenKind::KeywordRoundFloatBanker, NumericFunction::RoundFloatBanker},
}};

/// Checks that @p node is a NumericCall of @p function at @p location with a second argument,
/// and returns it.
const NumericCall& checkTwoArgumentNumericCall(const ASTNode& node, NumericFunction function,
                                               SourceLocation location) {
    const auto& call = nodeAs<NumericCall>(node, NodeKind::NumericCall);
    CHECK(call.function() == function);
    CHECK(call.location() == location);
    REQUIRE(call.secondArgument() != nullptr);
    return call;
}

/// Checks that @p node is an IntegerLiteral holding @p value at @p location.
void checkIntegerLiteralAt(const ASTNode& node, std::int64_t value, SourceLocation location) {
    const auto& literal = nodeAs<IntegerLiteral>(node, NodeKind::IntegerLiteral);
    CHECK(literal.value() == value);
    CHECK(literal.location() == location);
}

} // namespace

TEST_CASE("Plan 0004 round_float(1.5, 2) parses to NumericCall with value and precision") {
    SECTION("round_float(1.5, 2)") {
        const Program program = parseSource(inMain("return round_float(1.5, 2)"));
        const NumericCall& call = checkTwoArgumentNumericCall(
            returnedValue(program), NumericFunction::RoundFloat, SourceLocation{2, 12});
        checkFloatLiteral(call.firstArgument(), 1.5, SourceLocation{2, 24});
        checkIntegerLiteralAt(*call.secondArgument(), 2, SourceLocation{2, 29});
    }
    SECTION("round_float_banker(0.125, 2)") {
        const Program program = parseSource(inMain("return round_float_banker(0.125, 2)"));
        const NumericCall& call = checkTwoArgumentNumericCall(
            returnedValue(program), NumericFunction::RoundFloatBanker, SourceLocation{2, 12});
        checkFloatLiteral(call.firstArgument(), 0.125, SourceLocation{2, 31});
        checkIntegerLiteralAt(*call.secondArgument(), 2, SourceLocation{2, 38});
    }
    SECTION("one argument: precision is omitted, not filled in by the parser") {
        for (const NumericKeywordCase& keyword : kPrecisionRoundingKeywords) {
            const std::string statement = "return " + std::string(keyword.word) + "(3.6)";
            INFO("statement: " << statement);
            const Program program = parseSource(inMain(statement));
            const NumericCall& call = checkOneArgumentNumericCall(
                returnedValue(program), keyword.function, SourceLocation{2, 12});
            checkFloatLiteral(call.firstArgument(), 3.6,
                              SourceLocation{2, 12 + keyword.word.size() + 1});
        }
    }
    SECTION("negative literals in both positions, including INT64_MIN as precision") {
        const Program program = parseSource(inMain("return round_float(-1234.5, -2)"));
        const NumericCall& call = checkTwoArgumentNumericCall(
            returnedValue(program), NumericFunction::RoundFloat, SourceLocation{2, 12});
        checkFloatLiteral(call.firstArgument(), -1234.5, SourceLocation{2, 24});
        checkIntegerLiteralAt(*call.secondArgument(), -2, SourceLocation{2, 33});

        const Program minimum =
            parseSource(inMain("return round_float_banker(1234.5, -9223372036854775808)"));
        const NumericCall& minimumCall = checkTwoArgumentNumericCall(
            returnedValue(minimum), NumericFunction::RoundFloatBanker, SourceLocation{2, 12});
        checkIntegerLiteralAt(*minimumCall.secondArgument(),
                              std::numeric_limits<std::int64_t>::min(), SourceLocation{2, 39});
    }
    SECTION("arguments of any kind parse; their types are checked at runtime (DQ-5 b)") {
        for (const std::string_view arguments :
             {"1, 2", "1.5, 2.0", "1.5, null", "x, y", "f(), g()", "\"a\", true", "null"}) {
            for (const NumericKeywordCase& keyword : kPrecisionRoundingKeywords) {
                const std::string statement =
                    "return " + std::string(keyword.word) + "(" + std::string(arguments) + ")";
                INFO("statement: " << statement);
                const Program program = parseSource(inMain(statement));
                const auto& call =
                    nodeAs<NumericCall>(returnedValue(program), NodeKind::NumericCall);
                CHECK(call.function() == keyword.function);
                CHECK(call.location() == SourceLocation{2, 12});
                CHECK(call.firstArgument().location() ==
                      SourceLocation{2, 12 + keyword.word.size() + 1});
                CHECK((call.secondArgument() != nullptr) == (arguments.find(',') !=
                                                             std::string_view::npos));
            }
        }
    }
}

TEST_CASE("Plan 0004 round_float pseudo-calls parse as statements and inside expressions") {
    SECTION("round_float(1.5) and round_float_banker(x, p) alone on a line are ExprStmt") {
        const Program program =
            parseSource("function main():\n    round_float(1.5)\n    round_float_banker(x, p)\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& first = nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt);
        const NumericCall& roundFloat = checkOneArgumentNumericCall(
            first.expression(), NumericFunction::RoundFloat, SourceLocation{2, 5});
        checkFloatLiteral(roundFloat.firstArgument(), 1.5, SourceLocation{2, 17});
        const auto& second = nodeAs<ExprStmt>(statements[1].get(), NodeKind::ExprStmt);
        const NumericCall& banker = checkTwoArgumentNumericCall(
            second.expression(), NumericFunction::RoundFloatBanker, SourceLocation{3, 5});
        checkIdentifier(banker.firstArgument(), "x");
        checkIdentifier(*banker.secondArgument(), "p");
    }
    SECTION("inside typeof, equality, a call, and a let initializer; nested in each argument") {
        const Program program =
            parseSource("function main():\n"
                        "    echo(typeof(round_float(1.5, 1)))\n"
                        "    let b: Boolean = round_float(-0.4) == f(round_float_banker(y))\n"
                        "    let r: Float = round_float(round_float_banker(1.5), round(2.5))\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 3);

        const auto& echo = nodeAs<EchoCall>(
            nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt).expression(),
            NodeKind::EchoCall);
        const auto& typeOf = nodeAs<TypeofCall>(echo.argument(), NodeKind::TypeofCall);
        const NumericCall& inTypeof = checkTwoArgumentNumericCall(
            typeOf.argument(), NumericFunction::RoundFloat, SourceLocation{2, 17});
        checkIntegerLiteralAt(*inTypeof.secondArgument(), 1, SourceLocation{2, 34});

        const auto& equality = nodeAs<BinaryExpr>(
            nodeAs<LetDecl>(statements[1].get(), NodeKind::LetDecl).initializer(),
            NodeKind::BinaryExpr);
        CHECK(equality.op() == BinaryOperator::Equal);
        const NumericCall& left = checkOneArgumentNumericCall(
            equality.left(), NumericFunction::RoundFloat, SourceLocation{3, 22});
        checkFloatLiteral(left.firstArgument(), -0.4, SourceLocation{3, 34});
        const auto& call = nodeAs<CallExpr>(equality.right(), NodeKind::CallExpr);
        REQUIRE(call.arguments().size() == 1);
        [[maybe_unused]] const NumericCall& inCall = checkOneArgumentNumericCall(
            *call.arguments()[0], NumericFunction::RoundFloatBanker, SourceLocation{3, 45});

        const auto& let = nodeAs<LetDecl>(statements[2].get(), NodeKind::LetDecl);
        REQUIRE(let.initializer() != nullptr);
        const NumericCall& outer = checkTwoArgumentNumericCall(
            *let.initializer(), NumericFunction::RoundFloat, SourceLocation{4, 20});
        [[maybe_unused]] const NumericCall& value = checkOneArgumentNumericCall(
            outer.firstArgument(), NumericFunction::RoundFloatBanker, SourceLocation{4, 32});
        [[maybe_unused]] const NumericCall& precision = checkOneArgumentNumericCall(
            *outer.secondArgument(), NumericFunction::Round, SourceLocation{4, 57});
    }
    SECTION("a module-level initializer parses (the validator rejects it, DQ-5 a)") {
        const Program program =
            parseSource("const X: Float = round_float(1.5, 1)\nfunction main():\n    pass\n");
        REQUIRE(program.size() == 2);
        const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        REQUIRE(constant.initializer() != nullptr);
        [[maybe_unused]] const NumericCall& call = checkTwoArgumentNumericCall(
            *constant.initializer(), NumericFunction::RoundFloat, SourceLocation{1, 18});
    }
}

TEST_CASE("T4-RND-A-3 round_float and round_float_banker without one or two arguments fail") {
    for (const NumericKeywordCase& keyword : kPrecisionRoundingKeywords) {
        const std::string word(keyword.word);
        for (const std::string& arguments :
             {std::string("()"), std::string("(1.5, 2, 3)"), std::string("(x, y, z)"),
              std::string("(1.5, 2, 3, 4)")}) {
            const SyntaxFailure asStatement =
                checkSyntaxErrorAtToken(inMain(word + arguments), keyword.kind, 1);
            CHECK(asStatement.message == "pseudo-call requires one or two arguments");
            const SyntaxFailure asReturn =
                checkSyntaxErrorAtToken(inMain("return " + word + arguments), keyword.kind, 1);
            CHECK(asReturn.message == "pseudo-call requires one or two arguments");
            const SyntaxFailure asArgument = checkSyntaxErrorAtToken(
                inMain("return typeof(" + word + arguments + ")"), keyword.kind, 1);
            CHECK(asArgument.message == "pseudo-call requires one or two arguments");
        }
    }
    SECTION("a trailing comma is the existing error at the )") {
        [[maybe_unused]] const SyntaxFailure afterValue = checkSyntaxErrorAtToken(
            inMain("return round_float(1.5,)"), TokenKind::RightParen, 2);
        [[maybe_unused]] const SyntaxFailure afterPrecision = checkSyntaxErrorAtToken(
            inMain("return round_float_banker(1.5, 2,)"), TokenKind::RightParen, 2);
    }
}

TEST_CASE("T4-RND-A-4 round_float and round_float_banker are syntax errors except in a call") {
    SECTION("as a function, parameter, let, const, or symbol name") {
        for (const NumericKeywordCase& keyword : kPrecisionRoundingKeywords) {
            const std::string w(keyword.word);
            struct PositionCase {
                std::string source;
                SourceLocation expected;
            };
            const std::array<PositionCase, 7> positions{{
                {"function " + w + "():\n    pass\n", SourceLocation{1, 10}},
                {"function f(" + w + ": Float):\n    pass\n", SourceLocation{1, 12}},
                {inMain("let " + w + ": Float = 1.5"), SourceLocation{2, 9}},
                {inMain("const " + w + ": Float = 1.5"), SourceLocation{2, 11}},
                {inMain("symbol " + w), SourceLocation{2, 12}},
                {"const " + w + ": Float = 1.5\nfunction main():\n    pass\n",
                 SourceLocation{1, 7}},
                {"symbol " + w + "\nfunction main():\n    pass\n", SourceLocation{1, 8}},
            }};
            for (const PositionCase& position : positions) {
                INFO("source: " << position.source);
                const SyntaxFailure failure = requireValue(syntaxFailure(position.source));
                CHECK(failure.location == position.expected);
            }
        }
    }
    SECTION("not followed by (") {
        for (const NumericKeywordCase& keyword : kPrecisionRoundingKeywords) {
            const std::string w(keyword.word);
            for (const std::string& statement :
                 {"return " + w, "typeof(" + w + ")", "return f(" + w + ")", w, w + " = 1",
                  "let x: Object = " + w, "return " + w + " == 1", "return !" + w,
                  "echo(" + w + ")", "return round_float(1.5, " + w + ")"}) {
                const std::size_t occurrence =
                    statement.starts_with("return round_float(") &&
                            keyword.kind == TokenKind::KeywordRoundFloat
                        ? 2
                        : 1;
                [[maybe_unused]] const SyntaxFailure failure =
                    checkSyntaxErrorAtToken(inMain(statement), keyword.kind, occurrence);
            }
        }
    }
    SECTION("near names are valid") {
        for (const std::string_view name :
             {"Round_float", "round_floats", "round_float_", "roundfloat", "round_float_bank"}) {
            INFO("name " << name);
            const std::string n(name);
            const Program program = parseSource("function " + n + "(" + n +
                                                ": Float): Float:\n    let x: Float = " + n +
                                                "\n    return " + n + "(x)\n");
            REQUIRE(program.size() == 1);
            const std::shared_ptr<const FunctionDecl> declaration = asFunctionDecl(program[0]);
            REQUIRE(declaration != nullptr);
            CHECK(declaration->name() == name);
        }
    }
}

TEST_CASE("Plan 0004 round_float argument lists count toward the nesting limit") {
    // As T4-RND-N-1: the body is level 1, so list 255 opens level 256 and list 256 opens 257.
    SECTION("accepted: 255 nested round_float_banker calls through the value argument") {
        const Program program = parseSource(inMain(
            "return " + repeated("round_float_banker(", 255) + "1.5" + repeated(", 1)", 255)));
        const ASTNode* node = &returnedValue(program);
        std::size_t depth = 0;
        while (node->kind() == NodeKind::NumericCall) {
            const auto& call = static_cast<const NumericCall&>(*node);
            CHECK(call.function() == NumericFunction::RoundFloatBanker);
            CHECK(call.secondArgument() != nullptr);
            node = &call.firstArgument();
            ++depth;
        }
        CHECK(depth == 255);
    }
    SECTION("rejected at the ( that opens level 257, through the value argument") {
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain("return " + repeated("round_float(", 256) + "1.5" + repeated(")", 256)),
            TokenKind::LeftParen, 257);
    }
    SECTION("rejected at the ( that opens level 257, through the precision argument") {
        [[maybe_unused]] const SyntaxFailure failure = checkSyntaxErrorAtToken(
            inMain("return " + repeated("round_float(1.5, ", 256) + "1" + repeated(")", 256)),
            TokenKind::LeftParen, 257);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 10 (sections 4.8.2, 5.2; P2-T3 "No unary plus"): once `+` is a token, a Plus
// where an operand is expected reaches the existing `invalid expression` error at the `+`. No
// parser change; T4-OP-PARSE-2 and the `+1.1` case of T4-FLT-LEX-2.
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-OP-PARSE-2 T4-FLT-LEX-2 a + where an operand is expected fails at the +") {
    struct PlusCase {
        std::string_view statement;
        SourceLocation location;
    };
    const auto cases = std::to_array<PlusCase>({
        {"return +1", {2, 12}},
        {"let b: Float = +1.1", {2, 20}},
        {"return +x", {2, 12}},
        {"return +(1)", {2, 12}},
    });
    for (const PlusCase& plusCase : cases) {
        const SyntaxFailure failure =
            checkSyntaxErrorAtToken(inMain(plusCase.statement), TokenKind::Plus, 1);
        CHECK(failure.location == plusCase.location);
        CHECK(failure.message == "invalid expression");
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 11 (sections 4.8.1, 4.8.7, 4.8.8, 5.2, 6.1; P2-T3 parts; DQ-8, DQ-15, DQ-16,
// DQ-17): grouping parentheses and the expression tree-height rule, using only the constructs
// that exist before the arithmetic operators (literals, names, calls, pseudo-calls, `!`, `==`,
// `!=`, and groups). T4-GRP-1, -3, -4, -5, -6, T4-GRP-N-1, and T4-GRP-N-2 (the parts without
// arithmetic), and boundary tests of the section 4.8.7 rule that mirror T4-OP-N-3. Error cases
// check the location and the message where plan section 5.2 gives it in `code`, or the
// enclosing rule's existing message where the plan says "existing".
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0003 section 5.2 nesting message, reused by plan 0004 sections 4.8.7 and 4.8.8.
constexpr std::string_view kNestingLimitMessage = "nesting exceeds parser limit";

/// Plan 0004 section 5.2 (DQ-18): a grouping `(` with no matching `)`.
constexpr std::string_view kMissingGroupCloseMessage = "expected ) after expression";

/// The trailing `main` for module-level sources.
constexpr std::string_view kGroupTrailingMain = "\nfunction main():\n    pass\n";

/// Requires that parsing @p source fails at the @p occurrence-th token of kind @p kind with the
/// message @p message.
void checkSyntaxErrorWithMessage(std::string_view source, TokenKind kind, std::size_t occurrence,
                                 std::string_view message) {
    const SyntaxFailure failure = checkSyntaxErrorAtToken(source, kind, occurrence);
    CHECK(failure.message == message);
}

/// The number of BinaryExpr nodes on the left spine of @p node; @p leftmost receives the first
/// node on that spine that is not a BinaryExpr.
[[nodiscard]] std::size_t leftChainLength(const ASTNode& node, const ASTNode*& leftmost) {
    const ASTNode* current = &node;
    std::size_t length = 0;
    while (current->kind() == NodeKind::BinaryExpr) {
        current = &static_cast<const BinaryExpr&>(*current).left();
        ++length;
    }
    leftmost = current;
    return length;
}

} // namespace

TEST_CASE("T4-GRP-1 a group returns the inner expression's node with no extra node") {
    SECTION("return (1)") {
        const Program program = parseSource(inMain("return (1)"));
        checkIntegerLiteralAt(returnedValue(program), 1, SourceLocation{2, 13});
    }
    SECTION("return ((((1))))") {
        const Program program = parseSource(inMain("return ((((1))))"));
        checkIntegerLiteralAt(returnedValue(program), 1, SourceLocation{2, 16});
    }
    SECTION("return !(1 == 2) is Unary(Not, Binary(Equal, 1, 2))") {
        const Program program = parseSource(inMain("return !(1 == 2)"));
        const auto& unary = nodeAs<UnaryExpr>(returnedValue(program), NodeKind::UnaryExpr);
        CHECK(unary.op() == UnaryOperator::Not);
        CHECK(unary.location() == SourceLocation{2, 12});
        const auto& binary = nodeAs<BinaryExpr>(unary.operand(), NodeKind::BinaryExpr);
        CHECK(binary.op() == BinaryOperator::Equal);
        CHECK(binary.location() == SourceLocation{2, 14});
        CHECK(binary.operatorLocation() == SourceLocation{2, 16});
        checkIntegerLiteralAt(binary.left(), 1, SourceLocation{2, 14});
        checkIntegerLiteralAt(binary.right(), 2, SourceLocation{2, 19});
    }
    SECTION("return !(!true) is Unary(Not, Unary(Not, true)) (DQ-17)") {
        const Program program = parseSource(inMain("return !(!true)"));
        const auto& outer = nodeAs<UnaryExpr>(returnedValue(program), NodeKind::UnaryExpr);
        CHECK(outer.op() == UnaryOperator::Not);
        CHECK(outer.location() == SourceLocation{2, 12});
        const auto& inner = nodeAs<UnaryExpr>(outer.operand(), NodeKind::UnaryExpr);
        CHECK(inner.op() == UnaryOperator::Not);
        CHECK(inner.location() == SourceLocation{2, 14});
        const auto& literal = nodeAs<BooleanLiteral>(inner.operand(), NodeKind::BooleanLiteral);
        CHECK(literal.value());
        CHECK(literal.location() == SourceLocation{2, 15});
    }
    SECTION("(a == b) == c: the left child is the inner Equal node, located at a") {
        const Program program = parseSource(inMain("return (a == b) == c"));
        const auto& outer = nodeAs<BinaryExpr>(returnedValue(program), NodeKind::BinaryExpr);
        CHECK(outer.op() == BinaryOperator::Equal);
        CHECK(outer.location() == SourceLocation{2, 13});
        CHECK(outer.operatorLocation() == SourceLocation{2, 21});
        const auto& inner = nodeAs<BinaryExpr>(outer.left(), NodeKind::BinaryExpr);
        CHECK(inner.op() == BinaryOperator::Equal);
        CHECK(inner.location() == SourceLocation{2, 13});
        CHECK(inner.operatorLocation() == SourceLocation{2, 15});
        checkIdentifier(inner.left(), "a");
        checkIdentifier(inner.right(), "b");
        checkIdentifier(outer.right(), "c");
    }
    SECTION("a != (b == c): the group overrides left associativity") {
        const Program program = parseSource(inMain("return a != (b == c)"));
        const auto& outer = nodeAs<BinaryExpr>(returnedValue(program), NodeKind::BinaryExpr);
        CHECK(outer.op() == BinaryOperator::NotEqual);
        checkIdentifier(outer.left(), "a");
        const auto& inner = nodeAs<BinaryExpr>(outer.right(), NodeKind::BinaryExpr);
        CHECK(inner.op() == BinaryOperator::Equal);
        CHECK(inner.location() == SourceLocation{2, 18});
        checkIdentifier(inner.left(), "b");
        checkIdentifier(inner.right(), "c");
    }
    SECTION("groups around a string, a negative literal, a name, and a call") {
        const Program stringProgram = parseSource(inMain("return (\"s\")"));
        CHECK(nodeAs<StringLiteral>(returnedValue(stringProgram), NodeKind::StringLiteral)
                  .location() == SourceLocation{2, 13});
        const Program negativeProgram = parseSource(inMain("return (-2)"));
        checkIntegerLiteralAt(returnedValue(negativeProgram), -2, SourceLocation{2, 13});
        const Program floatProgram = parseSource(inMain("return ((-0.5))"));
        checkFloatLiteral(returnedValue(floatProgram), -0.5, SourceLocation{2, 14});
        const Program nameProgram = parseSource(inMain("return (a)"));
        checkIdentifier(returnedValue(nameProgram), "a");
        const Program callProgram = parseSource(inMain("return (f(1))"));
        const auto& call = nodeAs<CallExpr>(returnedValue(callProgram), NodeKind::CallExpr);
        CHECK(call.callee().name() == "f");
        REQUIRE(call.arguments().size() == 1);
        checkIntegerLiteralAt(*call.arguments()[0], 1, SourceLocation{2, 15});
    }
}

TEST_CASE("T4-GRP-3 groups parse in every operand context") {
    SECTION("call and pseudo-call arguments") {
        const Program program = parseSource(inMain("return f((1), (a))"));
        const auto& call = nodeAs<CallExpr>(returnedValue(program), NodeKind::CallExpr);
        REQUIRE(call.arguments().size() == 2);
        checkIntegerLiteralAt(*call.arguments()[0], 1, SourceLocation{2, 15});
        checkIdentifier(*call.arguments()[1], "a");

        const Program roundProgram = parseSource(inMain("return round((1.5))"));
        const NumericCall& round = checkOneArgumentNumericCall(
            returnedValue(roundProgram), NumericFunction::Round, SourceLocation{2, 12});
        checkFloatLiteral(round.firstArgument(), 1.5, SourceLocation{2, 19});
    }
    SECTION("echo(typeof((1.5))) is EchoCall(TypeofCall(1.5))") {
        const Program program = parseSource(inMain("echo(typeof((1.5)))"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const auto& statement = nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt);
        const auto& echo = nodeAs<EchoCall>(statement.expression(), NodeKind::EchoCall);
        const auto& typeOf = nodeAs<TypeofCall>(echo.argument(), NodeKind::TypeofCall);
        checkFloatLiteral(typeOf.argument(), 1.5, SourceLocation{2, 18});
    }
    SECTION("a let initializer, an assignment, and a statement-level call argument") {
        const Program program =
            parseSource(inMain("let x: Integer = (1)\n    x = ((2))\n    f((3))"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 3);
        const auto& let = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
        REQUIRE(let.initializer() != nullptr);
        checkIntegerLiteralAt(*let.initializer(), 1, SourceLocation{2, 23});
        const auto& assignment = nodeAs<AssignStmt>(statements[1].get(), NodeKind::AssignStmt);
        checkIntegerLiteralAt(assignment.value(), 2, SourceLocation{3, 11});
        const auto& statement = nodeAs<ExprStmt>(statements[2].get(), NodeKind::ExprStmt);
        const auto& call = nodeAs<CallExpr>(statement.expression(), NodeKind::CallExpr);
        REQUIRE(call.arguments().size() == 1);
        checkIntegerLiteralAt(*call.arguments()[0], 3, SourceLocation{4, 8});
    }
    SECTION("module-level initializers: const C: Integer = (1); (round(1.5)) still parses") {
        const Program program = parseSource("const C: Integer = (1)\n"
                                            "const P: Integer = (round(1.5))" +
                                            std::string(kGroupTrailingMain));
        REQUIRE(program.size() == 3);
        const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        REQUIRE(constant.initializer() != nullptr);
        checkIntegerLiteralAt(*constant.initializer(), 1, SourceLocation{1, 21});
        const auto& rounded = nodeAs<ConstDecl>(*program[1], NodeKind::ConstDecl);
        REQUIRE(rounded.initializer() != nullptr);
        [[maybe_unused]] const NumericCall& call = checkOneArgumentNumericCall(
            *rounded.initializer(), NumericFunction::Round, SourceLocation{2, 21});
    }
}

TEST_CASE("T4-GRP-4 the echo literal rule sees through groups (DQ-16)") {
    struct EchoLiteralCase {
        std::string_view statement;
        TokenKind kind;
    };
    const auto cases = std::to_array<EchoLiteralCase>({
        {"echo((1))", TokenKind::IntegerLiteral},
        {"echo((null))", TokenKind::KeywordNull},
        {"echo((true))", TokenKind::KeywordTrue},
        {"echo((false))", TokenKind::KeywordFalse},
        {"echo((-1.5))", TokenKind::FloatLiteral},
        {"echo((-1))", TokenKind::IntegerLiteral},
        {"echo(((1.5)))", TokenKind::FloatLiteral},
    });
    for (const EchoLiteralCase& echoCase : cases) {
        const SyntaxFailure failure =
            checkSyntaxErrorAtToken(inMain(echoCase.statement), echoCase.kind, 1);
        CHECK(failure.message == "echo does not accept this literal");
    }
    SECTION("echo((s)) and typeof((1)) parse") {
        const Program program = parseSource(inMain("echo((s))\n    echo(typeof((1)))"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& first = nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt);
        const auto& echo = nodeAs<EchoCall>(first.expression(), NodeKind::EchoCall);
        checkIdentifier(echo.argument(), "s");
        CHECK(echo.argument().location() == SourceLocation{2, 11});
        const auto& second = nodeAs<ExprStmt>(statements[1].get(), NodeKind::ExprStmt);
        const auto& outer = nodeAs<EchoCall>(second.expression(), NodeKind::EchoCall);
        const auto& typeOf = nodeAs<TypeofCall>(outer.argument(), NodeKind::TypeofCall);
        checkIntegerLiteralAt(typeOf.argument(), 1, SourceLocation{3, 18});
    }
}

TEST_CASE("T4-GRP-5 malformed groups fail at their plan location") {
    SECTION("empty () where an operand is expected is invalid expression at the )") {
        // Token 1 of RightParen is in the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("return ()"), TokenKind::RightParen, 2,
                                    "invalid expression");
        checkSyntaxErrorWithMessage(inMain("f(())"), TokenKind::RightParen, 2,
                                    "invalid expression");
        checkSyntaxErrorWithMessage(inMain("echo(())"), TokenKind::RightParen, 2,
                                    "invalid expression");
        checkSyntaxErrorWithMessage(inMain("return !()"), TokenKind::RightParen, 2,
                                    "invalid expression");
        checkSyntaxErrorWithMessage(inMain("return a == ()"), TokenKind::RightParen, 2,
                                    "invalid expression");
        checkSyntaxErrorWithMessage(inMain("x = ()"), TokenKind::RightParen, 2,
                                    "invalid expression");
    }
    SECTION("a missing ) is expected ) after expression at the newline or end of file") {
        // Token 1 of Newline ends the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("return ((1)"), TokenKind::Newline, 2,
                                    kMissingGroupCloseMessage);
        checkSyntaxErrorWithMessage("function main():\n    return ((1)", TokenKind::Newline, 2,
                                    kMissingGroupCloseMessage);
        checkSyntaxErrorWithMessage(inMain("return (1"), TokenKind::Newline, 2,
                                    kMissingGroupCloseMessage);
        checkSyntaxErrorWithMessage("function main():\n    return (1", TokenKind::Newline, 2,
                                    kMissingGroupCloseMessage);
        checkSyntaxErrorWithMessage(inMain("let a: Integer = (a == b"), TokenKind::Newline, 2,
                                    kMissingGroupCloseMessage);
        checkSyntaxErrorWithMessage("const C: Integer = (1\nfunction main():\n    pass\n",
                                    TokenKind::Newline, 1, kMissingGroupCloseMessage);
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("return ((1)")));
        CHECK(failure.location == SourceLocation{2, 16});
    }
    SECTION("a comma inside a group is expected ) after expression at the ,") {
        checkSyntaxErrorWithMessage(inMain("return (1, 2)"), TokenKind::Comma, 1,
                                    kMissingGroupCloseMessage);
        checkSyntaxErrorWithMessage(inMain("f((1, 2))"), TokenKind::Comma, 1,
                                    kMissingGroupCloseMessage);
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("return (1, 2)")));
        CHECK(failure.location == SourceLocation{2, 14});
    }
    SECTION("an unmatched ) fails there with the enclosing rule's message") {
        checkSyntaxErrorWithMessage(inMain("return 1)"), TokenKind::RightParen, 2,
                                    "expected newline after return");
        checkSyntaxErrorWithMessage(inMain("return (1))"), TokenKind::RightParen, 3,
                                    "expected newline after return");
        checkSyntaxErrorWithMessage(inMain("let a: Integer = 1)"), TokenKind::RightParen, 2,
                                    "expected newline");
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("return (1))")));
        CHECK(failure.location == SourceLocation{2, 15});
    }
    SECTION("a ( after a complete operand fails at that ( (a group is not a callee)") {
        // Token 1 of LeftParen is in the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("return (f)(1)"), TokenKind::LeftParen, 3,
                                    "expected newline after return");
        checkSyntaxErrorWithMessage(inMain("return (1)(2)"), TokenKind::LeftParen, 3,
                                    "expected newline after return");
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("return (f)(1)")));
        CHECK(failure.location == SourceLocation{2, 15});
    }
    SECTION("a statement that starts with a grouping ( is invalid statement at the (") {
        checkSyntaxErrorWithMessage(inMain("(f())"), TokenKind::LeftParen, 2,
                                    "invalid statement");
        checkSyntaxErrorWithMessage(inMain("(a == b)"), TokenKind::LeftParen, 2,
                                    "invalid statement");
        checkSyntaxErrorWithMessage(inMain("(1)"), TokenKind::LeftParen, 2, "invalid statement");
    }
    SECTION("return (+1) is invalid expression at the +") {
        checkSyntaxErrorWithMessage(inMain("return (+1)"), TokenKind::Plus, 1,
                                    "invalid expression");
    }
    SECTION("!! is still repeated ! is not allowed, also inside a group") {
        checkSyntaxErrorWithMessage(inMain("return !!x"), TokenKind::Bang, 2,
                                    "repeated ! is not allowed");
        checkSyntaxErrorWithMessage(inMain("return !(!!x)"), TokenKind::Bang, 3,
                                    "repeated ! is not allowed");
    }
}

TEST_CASE("T4-GRP-6 calls and pseudo-calls still parse as calls, not as a name and a group") {
    SECTION("f(1) and f (1)") {
        for (const std::string_view statement : {std::string_view{"return f(1)"},
                                                 std::string_view{"return f (1)"}}) {
            INFO("statement: " << statement);
            const Program program = parseSource(inMain(statement));
            const auto& call = nodeAs<CallExpr>(returnedValue(program), NodeKind::CallExpr);
            CHECK(call.callee().name() == "f");
            REQUIRE(call.arguments().size() == 1);
            CHECK(call.arguments()[0]->kind() == NodeKind::IntegerLiteral);
        }
        const Program statementProgram = parseSource(inMain("f (1)"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(statementProgram);
        REQUIRE(statements.size() == 1);
        const auto& statement = nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt);
        CHECK(statement.expression().kind() == NodeKind::CallExpr);
    }
    SECTION("echo(\"a\"), typeof(x), and round_float(1.5, 2)") {
        const Program program =
            parseSource(inMain("echo(\"a\")\n    echo(typeof(x))\n    return round_float(1.5, 2)"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 3);
        const auto& echoStatement = nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt);
        CHECK(echoStatement.expression().kind() == NodeKind::EchoCall);
        const auto& typeofStatement = nodeAs<ExprStmt>(statements[1].get(), NodeKind::ExprStmt);
        const auto& echo = nodeAs<EchoCall>(typeofStatement.expression(), NodeKind::EchoCall);
        const auto& typeOf = nodeAs<TypeofCall>(echo.argument(), NodeKind::TypeofCall);
        checkIdentifier(typeOf.argument(), "x");
        const ASTNode* value =
            nodeAs<ReturnStmt>(statements[2].get(), NodeKind::ReturnStmt).value();
        REQUIRE(value != nullptr);
        const auto& call = nodeAs<NumericCall>(*value, NodeKind::NumericCall);
        CHECK(call.function() == NumericFunction::RoundFloat);
        CHECK(call.secondArgument() != nullptr);
    }
    SECTION("f(1,) keeps its trailing-comma error at the )") {
        checkSyntaxErrorWithMessage(inMain("return f(1,)"), TokenKind::RightParen, 2,
                                    "trailing comma in argument list");
    }
}

TEST_CASE("T4-GRP-N-1 nested groups are accepted up to the nesting limit") {
    // A function body is level 1, so group 255 opens level 256 and group 256 would open 257. A
    // module-level initializer is level 0, so it accepts one more. Token 1 of LeftParen is in the
    // `function main():` header; a module-level `const` comes before it.
    for (const std::string_view inner : {std::string_view{"1"}, std::string_view{"-2"}}) {
        INFO("innermost operand " << inner);
        const std::int64_t value = inner == "1" ? 1 : -2;
        const std::string body(inner);

        const Program accepted =
            parseSource(inMain("return " + repeated("(", 255) + body + repeated(")", 255)));
        checkIntegerLiteralAt(returnedValue(accepted), value, SourceLocation{2, 267});
        checkSyntaxErrorWithMessage(
            inMain("return " + repeated("(", 256) + body + repeated(")", 256)),
            TokenKind::LeftParen, 257, kNestingLimitMessage);

        const Program module = parseSource("const C: Integer = " + repeated("(", 256) + body +
                                           repeated(")", 256) + std::string(kGroupTrailingMain));
        REQUIRE(module.size() == 2);
        const auto& constant = nodeAs<ConstDecl>(*module[0], NodeKind::ConstDecl);
        REQUIRE(constant.initializer() != nullptr);
        checkIntegerLiteralAt(*constant.initializer(), value, SourceLocation{1, 276});
        checkSyntaxErrorWithMessage("const C: Integer = " + repeated("(", 257) + body +
                                        repeated(")", 257) + std::string(kGroupTrailingMain),
                                    TokenKind::LeftParen, 257, kNestingLimitMessage);
    }
    SECTION("groups alternating with call argument lists") {
        // Each `(f(` adds two levels; 127 of them reach level 255 and the inner group opens 256.
        const Program accepted = parseSource(
            inMain("return " + repeated("(f(", 127) + "(1)" + repeated("))", 127)));
        CHECK(returnedValue(accepted).kind() == NodeKind::CallExpr);
        // The 128th `(f(`: its group opens level 256 and its call's `(` would open 257.
        checkSyntaxErrorWithMessage(
            inMain("return " + repeated("(f(", 128) + "1" + repeated("))", 128)),
            TokenKind::LeftParen, 257, kNestingLimitMessage);
    }
}

TEST_CASE("T4-GRP-N-2 100,000 ( fail at the limit without a stack overflow") {
    constexpr std::size_t kGroups = 100'000;
    SECTION("100,000 ( followed by 1 and no )") {
        checkSyntaxErrorWithMessage(inMain("return " + repeated("(", kGroups) + "1"),
                                    TokenKind::LeftParen, 257, kNestingLimitMessage);
    }
    SECTION("100,000 matched pairs") {
        checkSyntaxErrorWithMessage(
            inMain("return " + repeated("(", kGroups) + "1" + repeated(")", kGroups)),
            TokenKind::LeftParen, 257, kNestingLimitMessage);
    }
    SECTION("100,000 matched pairs in a module-level initializer fail at the 257th (") {
        checkSyntaxErrorWithMessage("const C: Integer = " + repeated("(", kGroups) + "1" +
                                        repeated(")", kGroups) + std::string(kGroupTrailingMain),
                                    TokenKind::LeftParen, 257, kNestingLimitMessage);
    }
}

TEST_CASE("Plan 0004 section 4.8.7 a chain on a deep left operand is bounded by tree height") {
    // Mirrors T4-OP-N-3 with `==` and `!=`: the left operand is built first and released from
    // the top-down count, so only the height rule (block level + height <= 256) rejects these.
    // Each case's top-down count never passes 203.
    for (const std::string_view op : {std::string_view{" == a"}, std::string_view{" != a"}}) {
        INFO("operator" << op);
        const TokenKind kind = op == " == a" ? TokenKind::EqualEqual : TokenKind::BangEqual;
        DYNAMIC_SECTION("200 calls, then 55 operators (1 + 200 + 55 = 256);" << op) {
            const std::string calls = repeated("f(", 200) + "a" + repeated(")", 200);
            const Program program = parseSource(inMain("return " + calls + repeated(op, 55)));
            const ASTNode* leftmost = nullptr;
            CHECK(leftChainLength(returnedValue(program), leftmost) == 55);
            REQUIRE(leftmost != nullptr);
            CHECK(leftmost->kind() == NodeKind::CallExpr);
            checkSyntaxErrorWithMessage(inMain("return " + calls + repeated(op, 56)), kind, 56,
                                        kNestingLimitMessage);
        }
        DYNAMIC_SECTION("200 groups, then 55 operators;" << op) {
            const std::string groups = repeated("(", 200) + "a" + repeated(")", 200);
            const Program program = parseSource(inMain("return " + groups + repeated(op, 55)));
            const ASTNode* leftmost = nullptr;
            CHECK(leftChainLength(returnedValue(program), leftmost) == 55);
            REQUIRE(leftmost != nullptr);
            checkIdentifier(*leftmost, "a");
            checkSyntaxErrorWithMessage(inMain("return " + groups + repeated(op, 56)), kind, 56,
                                        kNestingLimitMessage);
        }
        DYNAMIC_SECTION("a group around 200 calls, then 54 operators;" << op) {
            const std::string grouped = "(" + repeated("f(", 200) + "a" + repeated(")", 201);
            [[maybe_unused]] const Program program =
                parseSource(inMain("return " + grouped + repeated(op, 54)));
            checkSyntaxErrorWithMessage(inMain("return " + grouped + repeated(op, 55)), kind,
                                        55, kNestingLimitMessage);
        }
        DYNAMIC_SECTION("! on a group around 198 calls, then 55 operators;" << op) {
            // Heights: calls 198, group 199, ! 200; 1 + 200 + 55 = 256.
            const std::string negated = "!(" + repeated("f(", 198) + "a" + repeated(")", 199);
            const Program program = parseSource(inMain("return " + negated + repeated(op, 55)));
            const ASTNode* leftmost = nullptr;
            CHECK(leftChainLength(returnedValue(program), leftmost) == 55);
            REQUIRE(leftmost != nullptr);
            CHECK(leftmost->kind() == NodeKind::UnaryExpr);
            checkSyntaxErrorWithMessage(inMain("return " + negated + repeated(op, 56)), kind, 56,
                                        kNestingLimitMessage);
        }
        DYNAMIC_SECTION("let initializer and assignment right-hand side;" << op) {
            const std::string calls = repeated("f(", 200) + "a" + repeated(")", 200);
            [[maybe_unused]] const Program letProgram =
                parseSource(inMain("let b: Boolean = " + calls + repeated(op, 55)));
            checkSyntaxErrorWithMessage(inMain("let b: Boolean = " + calls + repeated(op, 56)),
                                        kind, 56, kNestingLimitMessage);
            [[maybe_unused]] const Program assignProgram =
                parseSource(inMain("b = " + calls + repeated(op, 55)));
            checkSyntaxErrorWithMessage(inMain("b = " + calls + repeated(op, 56)), kind, 56,
                                        kNestingLimitMessage);
        }
        DYNAMIC_SECTION("module level: 200 groups, then 56 operators;" << op) {
            const std::string groups = repeated("(", 200) + "a" + repeated(")", 200);
            const std::string tail(kGroupTrailingMain);
            const Program program =
                parseSource("const c: Boolean = " + groups + repeated(op, 56) + tail);
            REQUIRE(program.size() == 2);
            checkSyntaxErrorWithMessage("const c: Boolean = " + groups + repeated(op, 57) + tail,
                                        kind, 57, kNestingLimitMessage);
        }
    }
}

TEST_CASE("Plan 0004 section 4.8.7 a too-tall call, pseudo-call, group, or ! fails at its token") {
    // The argument or operand is 200 nested calls (height 200) followed by a chain, so every
    // node inside it passes the rule and only the enclosing node or group breaks it. Token 1 of
    // LeftParen is in the `function main():` header, so token 2 is the enclosing `(`.
    const std::string calls = repeated("g(", 200) + "a" + repeated(")", 200);
    SECTION("a call: its argument has height 255, so the call (256) fails at its (") {
        [[maybe_unused]] const Program accepted =
            parseSource(inMain("return f(" + calls + repeated(" == a", 54) + ")"));
        checkSyntaxErrorWithMessage(inMain("return f(" + calls + repeated(" == a", 55) + ")"),
                                    TokenKind::LeftParen, 2, kNestingLimitMessage);
    }
    SECTION("a statement-level call fails at its (") {
        [[maybe_unused]] const Program accepted =
            parseSource(inMain("f(" + calls + repeated(" != a", 54) + ")"));
        checkSyntaxErrorWithMessage(inMain("f(" + calls + repeated(" != a", 55) + ")"),
                                    TokenKind::LeftParen, 2, kNestingLimitMessage);
    }
    SECTION("pseudo-calls fail at their (") {
        for (const std::string_view keyword :
             {std::string_view{"typeof("}, std::string_view{"echo("},
              std::string_view{"round("}, std::string_view{"round_float_banker("}}) {
            INFO("keyword " << keyword);
            const std::string open(keyword);
            [[maybe_unused]] const Program accepted =
                parseSource(inMain("return " + open + calls + repeated(" == a", 54) + ")"));
            checkSyntaxErrorWithMessage(
                inMain("return " + open + calls + repeated(" == a", 55) + ")"),
                TokenKind::LeftParen, 2, kNestingLimitMessage);
        }
    }
    SECTION("a group fails at its (, detected at its )") {
        [[maybe_unused]] const Program accepted =
            parseSource(inMain("return (" + calls + repeated(" == a", 54) + ")"));
        checkSyntaxErrorWithMessage(inMain("return (" + calls + repeated(" == a", 55) + ")"),
                                    TokenKind::LeftParen, 2, kNestingLimitMessage);
        // T4-GRP-N-3 with == instead of +: a second group around an accepted group fails at the
        // outer (.
        checkSyntaxErrorWithMessage(inMain("return ((" + calls + repeated(" == a", 54) + "))"),
                                    TokenKind::LeftParen, 2, kNestingLimitMessage);
    }
    SECTION("a ! fails at the !") {
        [[maybe_unused]] const Program accepted =
            parseSource(inMain("return !(" + calls + repeated(" == a", 53) + ")"));
        checkSyntaxErrorWithMessage(inMain("return !(" + calls + repeated(" == a", 54) + ")"),
                                    TokenKind::Bang, 1, kNestingLimitMessage);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 12 (sections 4.8.1, 4.8.2, 4.8.7, 4.8.8, 5.2, 6.1; P2-T3 parts): `+`, `-`, `*`,
// `/`, and `%`. `additive := multiplicative { ('+' | '-') multiplicative }` and
// `multiplicative := unary { ('*' | '/' | '%') unary }`, each left-associative and read with a
// loop. Each node is located at its left operand and records its operator token. Each operator
// enters one nesting level, and the tree-height rule of section 4.8.7 applies to each node.
// Error cases check the location and the message where plan section 5.2 gives it in `code`
// (`invalid expression`, `expected ) after expression`, `nesting exceeds parser limit`), or the
// existing message where the plan says "existing".
// ---------------------------------------------------------------------------------------------

namespace {

/// Requires that @p node is a BinaryExpr with operator @p op, located at @p location, whose
/// operator token is at @p operatorLocation, and returns it.
const BinaryExpr& checkBinaryAt(const ASTNode& node, BinaryOperator op, SourceLocation location,
                                SourceLocation operatorLocation) {
    const auto& binary = nodeAs<BinaryExpr>(node, NodeKind::BinaryExpr);
    CHECK(binary.op() == op);
    CHECK(binary.location() == location);
    CHECK(binary.operatorLocation() == operatorLocation);
    return binary;
}

/// One arithmetic operator: its spelling between spaces, its token kind, and its BinaryOperator.
struct ArithmeticOperatorCase {
    std::string_view spelling;
    TokenKind kind;
    BinaryOperator op;
};

/// The five operators of plan 0004 section 4.8.4.
constexpr std::array<ArithmeticOperatorCase, 5> kArithmeticOperatorCases{{
    {" + ", TokenKind::Plus, BinaryOperator::Add},
    {" - ", TokenKind::Minus, BinaryOperator::Subtract},
    {" * ", TokenKind::Star, BinaryOperator::Multiply},
    {" / ", TokenKind::Slash, BinaryOperator::Divide},
    {" % ", TokenKind::Percent, BinaryOperator::Remainder},
}};

/// `1 OP 1 OP ... 1` with @p count operators spelled @p spelling.
[[nodiscard]] std::string operatorChain(std::string_view spelling, std::size_t count) {
    return "1" + repeated(std::string(spelling) + "1", count);
}

/// `f(f(...f(<inner>)...))` with @p depth calls.
[[nodiscard]] std::string nestedCalls(std::size_t depth, std::string_view inner) {
    return repeated("f(", depth) + std::string(inner) + repeated(")", depth);
}

/// T4-OP-N-4: `f(f(...f(x + 1 + ... + 1) + 1 + ... + 1)...)`, one call per entry of
/// @p chainLengths from the innermost; each call's argument is the previous call (or `x`)
/// followed by that many `+ 1`.
[[nodiscard]] std::string nestedChains(const std::vector<std::size_t>& chainLengths) {
    std::string text = "x";
    for (const std::size_t length : chainLengths) {
        text = "f(" + text + repeated(" + 1", length) + ")";
    }
    return text;
}

} // namespace

TEST_CASE("T4-OP-PARSE-1 arithmetic precedence and left associativity build the plan's trees") {
    SECTION("1 + 2 * 3 is Add(1, Multiply(2, 3))") {
        const Program program = parseSource(inMain("return 1 + 2 * 3"));
        const BinaryExpr& add = checkBinaryAt(returnedValue(program), BinaryOperator::Add,
                                              SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIntegerLiteralAt(add.left(), 1, SourceLocation{2, 12});
        const BinaryExpr& multiply = checkBinaryAt(add.right(), BinaryOperator::Multiply,
                                                   SourceLocation{2, 16}, SourceLocation{2, 18});
        checkIntegerLiteralAt(multiply.left(), 2, SourceLocation{2, 16});
        checkIntegerLiteralAt(multiply.right(), 3, SourceLocation{2, 20});
    }
    SECTION("10 - 4 - 3 is Subtract(Subtract(10, 4), 3)") {
        const Program program = parseSource(inMain("return 10 - 4 - 3"));
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Subtract,
                                                SourceLocation{2, 12}, SourceLocation{2, 19});
        const BinaryExpr& inner = checkBinaryAt(outer.left(), BinaryOperator::Subtract,
                                                SourceLocation{2, 12}, SourceLocation{2, 15});
        checkIntegerLiteralAt(inner.left(), 10, SourceLocation{2, 12});
        checkIntegerLiteralAt(inner.right(), 4, SourceLocation{2, 17});
        checkIntegerLiteralAt(outer.right(), 3, SourceLocation{2, 21});
    }
    SECTION("100 / 10 / 5 is Divide(Divide(100, 10), 5)") {
        const Program program = parseSource(inMain("return 100 / 10 / 5"));
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Divide,
                                                SourceLocation{2, 12}, SourceLocation{2, 21});
        const BinaryExpr& inner = checkBinaryAt(outer.left(), BinaryOperator::Divide,
                                                SourceLocation{2, 12}, SourceLocation{2, 16});
        checkIntegerLiteralAt(inner.left(), 100, SourceLocation{2, 12});
        checkIntegerLiteralAt(inner.right(), 10, SourceLocation{2, 18});
        checkIntegerLiteralAt(outer.right(), 5, SourceLocation{2, 23});
    }
    SECTION("7 % 4 % 2 is Remainder(Remainder(7, 4), 2)") {
        const Program program = parseSource(inMain("return 7 % 4 % 2"));
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Remainder,
                                                SourceLocation{2, 12}, SourceLocation{2, 18});
        const BinaryExpr& inner = checkBinaryAt(outer.left(), BinaryOperator::Remainder,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIntegerLiteralAt(inner.left(), 7, SourceLocation{2, 12});
        checkIntegerLiteralAt(inner.right(), 4, SourceLocation{2, 16});
        checkIntegerLiteralAt(outer.right(), 2, SourceLocation{2, 20});
    }
    SECTION("20 - 6 / 3 is Subtract(20, Divide(6, 3))") {
        const Program program = parseSource(inMain("return 20 - 6 / 3"));
        const BinaryExpr& subtract = checkBinaryAt(returnedValue(program),
                                                   BinaryOperator::Subtract,
                                                   SourceLocation{2, 12}, SourceLocation{2, 15});
        checkIntegerLiteralAt(subtract.left(), 20, SourceLocation{2, 12});
        const BinaryExpr& divide = checkBinaryAt(subtract.right(), BinaryOperator::Divide,
                                                 SourceLocation{2, 17}, SourceLocation{2, 19});
        checkIntegerLiteralAt(divide.left(), 6, SourceLocation{2, 17});
        checkIntegerLiteralAt(divide.right(), 3, SourceLocation{2, 21});
    }
    SECTION("2 + 3 % 2 is Add(2, Remainder(3, 2))") {
        const Program program = parseSource(inMain("return 2 + 3 % 2"));
        const BinaryExpr& add = checkBinaryAt(returnedValue(program), BinaryOperator::Add,
                                              SourceLocation{2, 12}, SourceLocation{2, 14});
        const BinaryExpr& remainder = checkBinaryAt(add.right(), BinaryOperator::Remainder,
                                                    SourceLocation{2, 16}, SourceLocation{2, 18});
        checkIntegerLiteralAt(remainder.left(), 3, SourceLocation{2, 16});
        checkIntegerLiteralAt(remainder.right(), 2, SourceLocation{2, 20});
    }
    SECTION("1 + 2 == 3 is Equal(Add(1, 2), 3)") {
        const Program program = parseSource(inMain("return 1 + 2 == 3"));
        const BinaryExpr& equal = checkBinaryAt(returnedValue(program), BinaryOperator::Equal,
                                                SourceLocation{2, 12}, SourceLocation{2, 18});
        const BinaryExpr& add = checkBinaryAt(equal.left(), BinaryOperator::Add,
                                              SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIntegerLiteralAt(add.right(), 2, SourceLocation{2, 16});
        checkIntegerLiteralAt(equal.right(), 3, SourceLocation{2, 21});
    }
    SECTION("a == b + c * d is Equal(a, Add(b, Multiply(c, d)))") {
        const Program program = parseSource(inMain("return a == b + c * d"));
        const BinaryExpr& equal = checkBinaryAt(returnedValue(program), BinaryOperator::Equal,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIdentifier(equal.left(), "a");
        const BinaryExpr& add = checkBinaryAt(equal.right(), BinaryOperator::Add,
                                              SourceLocation{2, 17}, SourceLocation{2, 19});
        checkIdentifier(add.left(), "b");
        const BinaryExpr& multiply = checkBinaryAt(add.right(), BinaryOperator::Multiply,
                                                   SourceLocation{2, 21}, SourceLocation{2, 23});
        checkIdentifier(multiply.left(), "c");
        checkIdentifier(multiply.right(), "d");
    }
    SECTION("!a * b is Multiply(Not(a), b)") {
        const Program program = parseSource(inMain("return !a * b"));
        const BinaryExpr& multiply = checkBinaryAt(returnedValue(program),
                                                   BinaryOperator::Multiply,
                                                   SourceLocation{2, 12}, SourceLocation{2, 15});
        const auto& negated = nodeAs<UnaryExpr>(multiply.left(), NodeKind::UnaryExpr);
        CHECK(negated.op() == UnaryOperator::Not);
        CHECK(negated.location() == SourceLocation{2, 12});
        checkIdentifier(negated.operand(), "a");
        checkIdentifier(multiply.right(), "b");
    }
    SECTION("!a + 1 is Add(Not(a), 1)") {
        const Program program = parseSource(inMain("return !a + 1"));
        const BinaryExpr& add = checkBinaryAt(returnedValue(program), BinaryOperator::Add,
                                              SourceLocation{2, 12}, SourceLocation{2, 15});
        const auto& negated = nodeAs<UnaryExpr>(add.left(), NodeKind::UnaryExpr);
        CHECK(negated.op() == UnaryOperator::Not);
        checkIdentifier(negated.operand(), "a");
        checkIntegerLiteralAt(add.right(), 1, SourceLocation{2, 17});
    }
    SECTION("2*3+4/2%3 without spaces is Add(Multiply(2, 3), Remainder(Divide(4, 2), 3))") {
        const Program program = parseSource(inMain("return 2*3+4/2%3"));
        const BinaryExpr& add = checkBinaryAt(returnedValue(program), BinaryOperator::Add,
                                              SourceLocation{2, 12}, SourceLocation{2, 15});
        const BinaryExpr& multiply = checkBinaryAt(add.left(), BinaryOperator::Multiply,
                                                   SourceLocation{2, 12}, SourceLocation{2, 13});
        checkIntegerLiteralAt(multiply.right(), 3, SourceLocation{2, 14});
        const BinaryExpr& remainder = checkBinaryAt(add.right(), BinaryOperator::Remainder,
                                                    SourceLocation{2, 16}, SourceLocation{2, 19});
        const BinaryExpr& divide = checkBinaryAt(remainder.left(), BinaryOperator::Divide,
                                                 SourceLocation{2, 16}, SourceLocation{2, 17});
        checkIntegerLiteralAt(divide.left(), 4, SourceLocation{2, 16});
        checkIntegerLiteralAt(divide.right(), 2, SourceLocation{2, 18});
        checkIntegerLiteralAt(remainder.right(), 3, SourceLocation{2, 20});
    }
    SECTION("each operator in a let initializer, an assignment, and a call argument") {
        for (const ArithmeticOperatorCase& operatorCase : kArithmeticOperatorCases) {
            INFO("operator" << operatorCase.spelling);
            const std::string spelling(operatorCase.spelling);
            const Program program = parseSource(inMain("let v: Object = a" + spelling + "b\n" +
                                                       "    v = a" + spelling + "b\n" +
                                                       "    f(a" + spelling + "b)"));
            const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
            REQUIRE(statements.size() == 3);
            const auto& let = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
            REQUIRE(let.initializer() != nullptr);
            checkBinaryAt(*let.initializer(), operatorCase.op, SourceLocation{2, 21},
                          SourceLocation{2, 23});
            const auto& assignment = nodeAs<AssignStmt>(statements[1].get(), NodeKind::AssignStmt);
            checkBinaryAt(assignment.value(), operatorCase.op, SourceLocation{3, 9},
                          SourceLocation{3, 11});
            const auto& statement = nodeAs<ExprStmt>(statements[2].get(), NodeKind::ExprStmt);
            const auto& call = nodeAs<CallExpr>(statement.expression(), NodeKind::CallExpr);
            REQUIRE(call.arguments().size() == 1);
            checkBinaryAt(*call.arguments()[0], operatorCase.op, SourceLocation{4, 7},
                          SourceLocation{4, 9});
        }
    }
}

TEST_CASE("T4-OP-LEX-2 T4-GRP-2 a - after an operand is binary subtraction (CH11)") {
    struct SubtractionCase {
        std::string_view statement;
        SourceLocation location;
        SourceLocation operatorLocation;
        std::int64_t right;
        SourceLocation rightLocation;
    };
    const auto cases = std::to_array<SubtractionCase>({
        {"return a-1", {2, 12}, {2, 13}, 1, {2, 14}},
        {"return a -1", {2, 12}, {2, 14}, 1, {2, 15}},
        {"return f(1)-1", {2, 12}, {2, 16}, 1, {2, 17}},
        {"return f(1)-0", {2, 12}, {2, 16}, 0, {2, 17}},
        {"return null -1", {2, 12}, {2, 17}, 1, {2, 18}},
        {"return (a)-1", {2, 13}, {2, 15}, 1, {2, 16}},
        {"return (a) -1", {2, 13}, {2, 16}, 1, {2, 17}},
        {"return (1)-1", {2, 13}, {2, 15}, 1, {2, 16}},
    });
    for (const SubtractionCase& subtraction : cases) {
        INFO("statement: " << subtraction.statement);
        const Program program = parseSource(inMain(subtraction.statement));
        const BinaryExpr& binary =
            checkBinaryAt(returnedValue(program), BinaryOperator::Subtract,
                          subtraction.location, subtraction.operatorLocation);
        checkIntegerLiteralAt(binary.right(), subtraction.right, subtraction.rightLocation);
    }
    SECTION("x-y subtracts two names") {
        const Program program = parseSource(inMain("return x-y"));
        const BinaryExpr& binary = checkBinaryAt(returnedValue(program), BinaryOperator::Subtract,
                                                 SourceLocation{2, 12}, SourceLocation{2, 13});
        checkIdentifier(binary.left(), "x");
        checkIdentifier(binary.right(), "y");
    }
    SECTION("a digit-led - after an operator is a negative literal operand") {
        struct NegativeOperandCase {
            std::string_view statement;
            BinaryOperator op;
            SourceLocation operatorLocation;
            std::int64_t right;
            SourceLocation rightLocation;
        };
        const auto negativeCases = std::to_array<NegativeOperandCase>({
            {"return 5 - -1", BinaryOperator::Subtract, {2, 14}, -1, {2, 16}},
            {"return 1+-1", BinaryOperator::Add, {2, 13}, -1, {2, 14}},
            {"return 2*-3", BinaryOperator::Multiply, {2, 13}, -3, {2, 14}},
            {"return 6/-2", BinaryOperator::Divide, {2, 13}, -2, {2, 14}},
            {"return 7 % -3", BinaryOperator::Remainder, {2, 14}, -3, {2, 16}},
        });
        for (const NegativeOperandCase& negative : negativeCases) {
            INFO("statement: " << negative.statement);
            const Program program = parseSource(inMain(negative.statement));
            const BinaryExpr& binary = checkBinaryAt(returnedValue(program), negative.op,
                                                     SourceLocation{2, 12},
                                                     negative.operatorLocation);
            checkIntegerLiteralAt(binary.right(), negative.right, negative.rightLocation);
        }
        const Program program = parseSource(inMain("return 1.5 - -0.5"));
        const BinaryExpr& binary = checkBinaryAt(returnedValue(program), BinaryOperator::Subtract,
                                                 SourceLocation{2, 12}, SourceLocation{2, 16});
        checkFloatLiteral(binary.left(), 1.5, SourceLocation{2, 12});
        checkFloatLiteral(binary.right(), -0.5, SourceLocation{2, 18});
    }
}

TEST_CASE("T4-OP-PARSE-2 pass -1 and a line -x alone are still syntax errors at the -") {
    checkSyntaxErrorWithMessage(inMain("pass -1"), TokenKind::Minus, 1,
                                "expected newline after pass");
    checkSyntaxErrorWithMessage(inMain("let x: Integer = 1\n    -x"), TokenKind::Minus, 1,
                                "invalid statement");
}

TEST_CASE("T4-OP-PARSE-4 an operator with no operand fails where the operand is expected") {
    SECTION("return 1 + at the end of a line and at the end of the file fails at the newline") {
        // Token 1 of Newline ends the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("return 1 +"), TokenKind::Newline, 2,
                                    "invalid expression");
        checkSyntaxErrorWithMessage("function main():\n    return 1 +", TokenKind::Newline, 2,
                                    "invalid expression");
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("return 1 +")));
        CHECK(failure.location == SourceLocation{2, 15});
    }
    SECTION("each operator at the end of a line") {
        for (const ArithmeticOperatorCase& operatorCase : kArithmeticOperatorCases) {
            INFO("operator" << operatorCase.spelling);
            const std::string spelling(operatorCase.spelling);
            checkSyntaxErrorWithMessage(inMain("return 1" + spelling), TokenKind::Newline, 2,
                                        "invalid expression");
            checkSyntaxErrorWithMessage(inMain("let a: Integer = 2" + spelling),
                                        TokenKind::Newline, 2, "invalid expression");
            checkSyntaxErrorWithMessage(inMain("x = 7" + spelling), TokenKind::Newline, 2,
                                        "invalid expression");
            checkSyntaxErrorWithMessage("const C: Integer = 1" + spelling +
                                            std::string(kGroupTrailingMain),
                                        TokenKind::Newline, 1, "invalid expression");
        }
    }
    SECTION("return 1 + * 2 fails at the *; another operator in operand position fails there") {
        checkSyntaxErrorWithMessage(inMain("return 1 + * 2"), TokenKind::Star, 1,
                                    "invalid expression");
        checkSyntaxErrorWithMessage(inMain("return 1 * / 2"), TokenKind::Slash, 1,
                                    "invalid expression");
        checkSyntaxErrorWithMessage(inMain("return 1 % % 2"), TokenKind::Percent, 2,
                                    "invalid expression");
        checkSyntaxErrorWithMessage(inMain("return 1 + + 2"), TokenKind::Plus, 2,
                                    "invalid expression");
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("return 1 + * 2")));
        CHECK(failure.location == SourceLocation{2, 16});
    }
    SECTION("f(1 +) and return 1 + ) fail at the ); f(1 +, 2) fails at the ,") {
        // Token 1 of RightParen is in the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("f(1 +)"), TokenKind::RightParen, 2,
                                    "invalid expression");
        checkSyntaxErrorWithMessage(inMain("return 1 + )"), TokenKind::RightParen, 2,
                                    "invalid expression");
        checkSyntaxErrorWithMessage(inMain("f(1 +, 2)"), TokenKind::Comma, 1,
                                    "invalid expression");
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("f(1 +)")));
        CHECK(failure.location == SourceLocation{2, 10});
    }
}

TEST_CASE("T4-OP-PARSE-5 a statement that starts with an arithmetic expression is an error") {
    SECTION("a + b alone fails at the +") {
        checkSyntaxErrorWithMessage(inMain("a + b"), TokenKind::Plus, 1, "invalid statement");
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("a + b")));
        CHECK(failure.location == SourceLocation{2, 7});
    }
    SECTION("f() + 1 alone fails at the +") {
        checkSyntaxErrorWithMessage(inMain("f() + 1"), TokenKind::Plus, 1,
                                    "expected newline after expression statement");
    }
    SECTION("1 + 2 alone fails at the 1") {
        checkSyntaxErrorWithMessage(inMain("1 + 2"), TokenKind::IntegerLiteral, 1,
                                    "invalid statement");
    }
    SECTION("(a + b) * c alone is invalid statement at the (") {
        // Token 1 of LeftParen is in the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("(a + b) * c"), TokenKind::LeftParen, 2,
                                    "invalid statement");
    }
}

TEST_CASE("T4-GRP-1 T4-GRP-4 groups override arithmetic precedence with no extra node") {
    SECTION("(1 + 2) * 3 is Multiply whose left child is the Add node") {
        const Program program = parseSource(inMain("return (1 + 2) * 3"));
        const BinaryExpr& multiply = checkBinaryAt(returnedValue(program),
                                                   BinaryOperator::Multiply,
                                                   SourceLocation{2, 13}, SourceLocation{2, 20});
        const BinaryExpr& add = checkBinaryAt(multiply.left(), BinaryOperator::Add,
                                              SourceLocation{2, 13}, SourceLocation{2, 15});
        checkIntegerLiteralAt(add.left(), 1, SourceLocation{2, 13});
        checkIntegerLiteralAt(add.right(), 2, SourceLocation{2, 17});
        checkIntegerLiteralAt(multiply.right(), 3, SourceLocation{2, 22});
    }
    SECTION("2 * (3 + 4) is Multiply(2, Add(3, 4))") {
        const Program program = parseSource(inMain("return 2 * (3 + 4)"));
        const BinaryExpr& multiply = checkBinaryAt(returnedValue(program),
                                                   BinaryOperator::Multiply,
                                                   SourceLocation{2, 12}, SourceLocation{2, 14});
        checkBinaryAt(multiply.right(), BinaryOperator::Add, SourceLocation{2, 17},
                      SourceLocation{2, 19});
    }
    SECTION("10 - (4 - 3) is Subtract(10, Subtract(4, 3))") {
        const Program program = parseSource(inMain("return 10 - (4 - 3)"));
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Subtract,
                                                SourceLocation{2, 12}, SourceLocation{2, 15});
        checkIntegerLiteralAt(outer.left(), 10, SourceLocation{2, 12});
        const BinaryExpr& inner = checkBinaryAt(outer.right(), BinaryOperator::Subtract,
                                                SourceLocation{2, 18}, SourceLocation{2, 20});
        checkIntegerLiteralAt(inner.right(), 3, SourceLocation{2, 22});
    }
    SECTION("(10 - 4) - 3 is Subtract(Subtract(10, 4), 3)") {
        const Program program = parseSource(inMain("return (10 - 4) - 3"));
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Subtract,
                                                SourceLocation{2, 13}, SourceLocation{2, 21});
        checkBinaryAt(outer.left(), BinaryOperator::Subtract, SourceLocation{2, 13},
                      SourceLocation{2, 16});
        checkIntegerLiteralAt(outer.right(), 3, SourceLocation{2, 23});
    }
    SECTION("(7 / 2) * 2 and (1 + 1) == 2") {
        const Program product = parseSource(inMain("return (7 / 2) * 2"));
        const BinaryExpr& multiply = checkBinaryAt(returnedValue(product),
                                                   BinaryOperator::Multiply,
                                                   SourceLocation{2, 13}, SourceLocation{2, 20});
        checkBinaryAt(multiply.left(), BinaryOperator::Divide, SourceLocation{2, 13},
                      SourceLocation{2, 15});
        const Program comparison = parseSource(inMain("return (1 + 1) == 2"));
        const BinaryExpr& equal = checkBinaryAt(returnedValue(comparison), BinaryOperator::Equal,
                                                SourceLocation{2, 13}, SourceLocation{2, 20});
        checkBinaryAt(equal.left(), BinaryOperator::Add, SourceLocation{2, 13},
                      SourceLocation{2, 15});
    }
    SECTION("!(1 + 2) is Not(Add(1, 2))") {
        const Program program = parseSource(inMain("return !(1 + 2)"));
        const auto& negated = nodeAs<UnaryExpr>(returnedValue(program), NodeKind::UnaryExpr);
        checkBinaryAt(negated.operand(), BinaryOperator::Add, SourceLocation{2, 14},
                      SourceLocation{2, 16});
    }
}

TEST_CASE("T4-GRP-3 T4-OP-CTX-1 arithmetic parses in every operand context") {
    SECTION("f((1 + 2)) and round((7 / 2))") {
        const Program callProgram = parseSource(inMain("return f((1 + 2))"));
        const auto& call = nodeAs<CallExpr>(returnedValue(callProgram), NodeKind::CallExpr);
        REQUIRE(call.arguments().size() == 1);
        checkBinaryAt(*call.arguments()[0], BinaryOperator::Add, SourceLocation{2, 15},
                      SourceLocation{2, 17});
        const Program roundProgram = parseSource(inMain("return round((7 / 2))"));
        const NumericCall& round = checkOneArgumentNumericCall(
            returnedValue(roundProgram), NumericFunction::Round, SourceLocation{2, 12});
        checkBinaryAt(round.firstArgument(), BinaryOperator::Divide, SourceLocation{2, 19},
                      SourceLocation{2, 21});
    }
    SECTION("let a: Integer = (2 + 3) * 4 and a = (a + 1) * 2") {
        const Program program =
            parseSource(inMain("let a: Integer = (2 + 3) * 4\n    a = (a + 1) * 2"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& let = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
        REQUIRE(let.initializer() != nullptr);
        const BinaryExpr& initializer = checkBinaryAt(
            *let.initializer(), BinaryOperator::Multiply, SourceLocation{2, 23},
            SourceLocation{2, 30});
        checkBinaryAt(initializer.left(), BinaryOperator::Add, SourceLocation{2, 23},
                      SourceLocation{2, 25});
        const auto& assignment = nodeAs<AssignStmt>(statements[1].get(), NodeKind::AssignStmt);
        checkBinaryAt(assignment.value(), BinaryOperator::Multiply, SourceLocation{3, 10},
                      SourceLocation{3, 17});
    }
    SECTION("module-level initializers") {
        const Program program = parseSource("const N: Integer = (2 + 3) * 4\n"
                                            "const TAU: Float = 2.0 * 3.14159\n"
                                            "const M: Integer = 2 + 3 * 4" +
                                            std::string(kGroupTrailingMain));
        REQUIRE(program.size() == 4);
        const auto& grouped = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        REQUIRE(grouped.initializer() != nullptr);
        checkBinaryAt(*grouped.initializer(), BinaryOperator::Multiply, SourceLocation{1, 21},
                      SourceLocation{1, 28});
        const auto& tau = nodeAs<ConstDecl>(*program[1], NodeKind::ConstDecl);
        REQUIRE(tau.initializer() != nullptr);
        const BinaryExpr& product = checkBinaryAt(*tau.initializer(), BinaryOperator::Multiply,
                                                  SourceLocation{2, 20}, SourceLocation{2, 24});
        checkFloatLiteral(product.left(), 2.0, SourceLocation{2, 20});
        checkFloatLiteral(product.right(), 3.14159, SourceLocation{2, 26});
        const auto& sum = nodeAs<ConstDecl>(*program[2], NodeKind::ConstDecl);
        REQUIRE(sum.initializer() != nullptr);
        const BinaryExpr& add = checkBinaryAt(*sum.initializer(), BinaryOperator::Add,
                                              SourceLocation{3, 20}, SourceLocation{3, 22});
        checkBinaryAt(add.right(), BinaryOperator::Multiply, SourceLocation{3, 24},
                      SourceLocation{3, 26});
    }
}

TEST_CASE("T4-GRP-5 malformed groups with arithmetic fail at their plan location") {
    SECTION("return 1 + () is invalid expression at the inner )") {
        // Token 1 of RightParen is in the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("return 1 + ()"), TokenKind::RightParen, 2,
                                    "invalid expression");
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("return 1 + ()")));
        CHECK(failure.location == SourceLocation{2, 17});
    }
    SECTION("return (1 + 2 at the end of a line and at the end of the file") {
        // Token 1 of Newline ends the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("return (1 + 2"), TokenKind::Newline, 2,
                                    kMissingGroupCloseMessage);
        checkSyntaxErrorWithMessage("function main():\n    return (1 + 2", TokenKind::Newline, 2,
                                    kMissingGroupCloseMessage);
        const SyntaxFailure failure = requireValue(syntaxFailure(inMain("return (1 + 2")));
        CHECK(failure.location == SourceLocation{2, 18});
    }
    SECTION("(a + b) * c alone is invalid statement at the (") {
        checkSyntaxErrorWithMessage(inMain("(a + b) * c"), TokenKind::LeftParen, 2,
                                    "invalid statement");
    }
}

TEST_CASE("T4-OP-N-1 a chain of 255 operators is accepted in a function body and 256 fail") {
    for (const ArithmeticOperatorCase& operatorCase : kArithmeticOperatorCases) {
        INFO("operator" << operatorCase.spelling);
        DYNAMIC_SECTION("function body:" << operatorCase.spelling) {
            const Program program =
                parseSource(inMain("return " + operatorChain(operatorCase.spelling, 255)));
            const ASTNode* leftmost = nullptr;
            CHECK(leftChainLength(returnedValue(program), leftmost) == 255);
            REQUIRE(leftmost != nullptr);
            checkIntegerLiteralAt(*leftmost, 1, SourceLocation{2, 12});
            CHECK(static_cast<const BinaryExpr&>(returnedValue(program)).op() ==
                  operatorCase.op);
            checkSyntaxErrorWithMessage(
                inMain("return " + operatorChain(operatorCase.spelling, 256)),
                operatorCase.kind, 256, kNestingLimitMessage);
        }
        DYNAMIC_SECTION("module-level initializer accepts one more:" << operatorCase.spelling) {
            const std::string tail(kGroupTrailingMain);
            const Program program = parseSource(
                "const C: Integer = " + operatorChain(operatorCase.spelling, 256) + tail);
            REQUIRE(program.size() == 2);
            const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
            REQUIRE(constant.initializer() != nullptr);
            const ASTNode* leftmost = nullptr;
            CHECK(leftChainLength(*constant.initializer(), leftmost) == 256);
            checkSyntaxErrorWithMessage(
                "const C: Integer = " + operatorChain(operatorCase.spelling, 257) + tail,
                operatorCase.kind, 257, kNestingLimitMessage);
        }
    }
}

TEST_CASE("T4-OP-N-2 100,000 operators fail at the limit without a stack overflow") {
    constexpr std::size_t kOperators = 100'000;
    for (const ArithmeticOperatorCase& operatorCase : kArithmeticOperatorCases) {
        DYNAMIC_SECTION("function body:" << operatorCase.spelling) {
            checkSyntaxErrorWithMessage(
                inMain("return " + operatorChain(operatorCase.spelling, kOperators)),
                operatorCase.kind, 256, kNestingLimitMessage);
        }
    }
    SECTION("100,000 unspaced + in a module-level initializer fail at the 257th +") {
        checkSyntaxErrorWithMessage("const C: Integer = 1" + repeated("+1", kOperators) +
                                        std::string(kGroupTrailingMain),
                                    TokenKind::Plus, 257, kNestingLimitMessage);
    }
}

TEST_CASE("T4-OP-N-3 a chain on a deep left operand is bounded by tree height") {
    // Each case's top-down count never passes 201; only the section 4.8.7 rule rejects them.
    const std::string calls = nestedCalls(200, "a");
    SECTION("200 calls, then 55 + (1 + 200 + 55 = 256); 56 fail at the 56th +") {
        const Program program = parseSource(inMain("return " + calls + repeated(" + 1", 55)));
        const ASTNode* leftmost = nullptr;
        CHECK(leftChainLength(returnedValue(program), leftmost) == 55);
        REQUIRE(leftmost != nullptr);
        CHECK(leftmost->kind() == NodeKind::CallExpr);
        checkSyntaxErrorWithMessage(inMain("return " + calls + repeated(" + 1", 56)),
                                    TokenKind::Plus, 56, kNestingLimitMessage);
    }
    SECTION("200 calls, then 55 *; 56 fail at the 56th *") {
        [[maybe_unused]] const Program program =
            parseSource(inMain("return " + calls + repeated(" * 1", 55)));
        checkSyntaxErrorWithMessage(inMain("return " + calls + repeated(" * 1", 56)),
                                    TokenKind::Star, 56, kNestingLimitMessage);
    }
    SECTION("a * chain of 200 as the deep left operand, then 55 +; 56 fail at the 56th +") {
        const std::string product = "a" + repeated(" * a", 200);
        const Program program = parseSource(inMain("return " + product + repeated(" + 1", 55)));
        const ASTNode* leftmost = nullptr;
        CHECK(leftChainLength(returnedValue(program), leftmost) == 255);
        REQUIRE(leftmost != nullptr);
        checkIdentifier(*leftmost, "a");
        checkSyntaxErrorWithMessage(inMain("return " + product + repeated(" + 1", 56)),
                                    TokenKind::Plus, 56, kNestingLimitMessage);
    }
    SECTION("let initializer and assignment right-hand side") {
        [[maybe_unused]] const Program letProgram =
            parseSource(inMain("let b: Integer = " + calls + repeated(" - 1", 55)));
        checkSyntaxErrorWithMessage(inMain("let b: Integer = " + calls + repeated(" - 1", 56)),
                                    TokenKind::Minus, 56, kNestingLimitMessage);
        [[maybe_unused]] const Program assignProgram =
            parseSource(inMain("b = " + calls + repeated(" % 1", 55)));
        checkSyntaxErrorWithMessage(inMain("b = " + calls + repeated(" % 1", 56)),
                                    TokenKind::Percent, 56, kNestingLimitMessage);
    }
    SECTION("module level: 200 groups, then 56 +; 57 fail at the 57th +") {
        const std::string groups = repeated("(", 200) + "a" + repeated(")", 200);
        const std::string tail(kGroupTrailingMain);
        const Program program =
            parseSource("const c: Integer = " + groups + repeated(" + 1", 56) + tail);
        REQUIRE(program.size() == 2);
        checkSyntaxErrorWithMessage("const c: Integer = " + groups + repeated(" + 1", 57) + tail,
                                    TokenKind::Plus, 57, kNestingLimitMessage);
    }
}

TEST_CASE("T4-OP-N-4 nested chains in call arguments are rejected once the height passes 256") {
    // Heights: each call level adds 1 plus its chain, so after two levels of 100 the argument of
    // a third call starts at height 202 (1 + 100 + 1 + 100). In a function body (level 1) its
    // chain may grow to 254 and the call to 255. Token 1 of LeftParen is in the
    // `function main():` header, so token 2 is the outermost call's `(`.
    SECTION("three levels of 100 fail at the 54th + of the third chain (the 254th +)") {
        checkSyntaxErrorWithMessage(inMain("return " + nestedChains({100, 100, 100})),
                                    TokenKind::Plus, 254, kNestingLimitMessage);
    }
    SECTION("ten levels of 100 fail at the same + and never build a deeper tree") {
        checkSyntaxErrorWithMessage(inMain("return " + nestedChains(std::vector<std::size_t>(10,
                                                                                         100))),
                                    TokenKind::Plus, 254, kNestingLimitMessage);
    }
    SECTION("the deepest accepted input: 100, 100, then 52") {
        const Program program = parseSource(inMain("return " + nestedChains({100, 100, 52})));
        CHECK(returnedValue(program).kind() == NodeKind::CallExpr);
        const Program twoLevels = parseSource(inMain("return " + nestedChains({100, 100})));
        CHECK(returnedValue(twoLevels).kind() == NodeKind::CallExpr);
    }
    SECTION("100, 100, then 53: the outermost call (height 256) fails at its (") {
        checkSyntaxErrorWithMessage(inMain("return " + nestedChains({100, 100, 53})),
                                    TokenKind::LeftParen, 2, kNestingLimitMessage);
    }
}

TEST_CASE("T4-GRP-N-1 alternating (1 + levels are accepted up to the nesting limit") {
    // Each level adds one group and one + (two top-down levels and two levels of height). In a
    // function body, 127 levels reach 255; the 128th ( opens 256 and its + would open 257.
    const auto alternating = [](std::size_t levels) {
        return "return " + repeated("(1 + ", levels) + "1" + repeated(")", levels);
    };
    const Program program = parseSource(inMain(alternating(3)));
    const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Add,
                                            SourceLocation{2, 13}, SourceLocation{2, 15});
    checkBinaryAt(outer.right(), BinaryOperator::Add, SourceLocation{2, 18},
                  SourceLocation{2, 20});
    const Program accepted = parseSource(inMain(alternating(127)));
    CHECK(returnedValue(accepted).kind() == NodeKind::BinaryExpr);
    checkSyntaxErrorWithMessage(inMain(alternating(128)), TokenKind::Plus, 128,
                                kNestingLimitMessage);
}

TEST_CASE("T4-GRP-N-3 a group around a deep call and a chain is bounded by tree height") {
    // Heights: 200 calls, the group adds 1, and 54 + add 54: 1 + 1 + 200 + 54 = 256. Token 1 of
    // LeftParen is in the `function main():` header, so token 2 is the outermost group's `(`.
    const std::string calls = nestedCalls(200, "a");
    SECTION("one group holding 200 calls and 54 + is accepted; a second group fails at its (") {
        const std::string grouped = "(" + calls + repeated(" + 1", 54) + ")";
        const Program program = parseSource(inMain("return " + grouped));
        const ASTNode* leftmost = nullptr;
        CHECK(leftChainLength(returnedValue(program), leftmost) == 54);
        REQUIRE(leftmost != nullptr);
        CHECK(leftmost->kind() == NodeKind::CallExpr);
        checkSyntaxErrorWithMessage(inMain("return (" + grouped + ")"), TokenKind::LeftParen, 2,
                                    kNestingLimitMessage);
    }
    SECTION("a group around 200 calls, then 54 + is accepted; 55 fail at the 55th +") {
        const std::string grouped = "(" + calls + ")";
        [[maybe_unused]] const Program program =
            parseSource(inMain("return " + grouped + repeated(" + 1", 54)));
        checkSyntaxErrorWithMessage(inMain("return " + grouped + repeated(" + 1", 55)),
                                    TokenKind::Plus, 55, kNestingLimitMessage);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 14 (sections 4.8.1, 4.8.2, 4.8.7, 4.8.8, 5.2, 6.1; P2-T3 parts): `**`.
// `power := primary [ '**' exponent ]` with `exponent := power` is right-associative and is read
// with a loop. Each node is located at its left operand and records its `**` token; each `**`
// enters one nesting level, and the tree-height rule of section 4.8.7 applies to each node. A
// negative literal token directly followed by `**` is a syntax error at the literal's `-` with
// the section 5.2 message (DQ-11, DQ-18); a group ends the literal's reach.
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0004 section 5.2 (DQ-11, DQ-18): a negative literal directly followed by `**`.
constexpr std::string_view kNegativeBaseMessage =
    "negative literal cannot be the base of **; use parentheses, as in (-2) ** 2";

/// The number of BinaryExpr nodes on the right spine of @p node; @p rightmost receives the first
/// node on that spine that is not a BinaryExpr.
[[nodiscard]] std::size_t rightChainLength(const ASTNode& node, const ASTNode*& rightmost) {
    const ASTNode* current = &node;
    std::size_t length = 0;
    while (current->kind() == NodeKind::BinaryExpr) {
        current = &static_cast<const BinaryExpr&>(*current).right();
        ++length;
    }
    rightmost = current;
    return length;
}

/// A source that must fail, and the token where it fails: the @p occurrence-th token of kind
/// @p kind.
struct PowerErrorCase {
    std::string source;
    TokenKind kind;
    std::size_t occurrence;
};

} // namespace

TEST_CASE("T4-OP-PARSE-1 ** binds tighter than *, /, %, and ! and is right-associative") {
    SECTION("2 * 3 ** 2 is Multiply(2, Power(3, 2))") {
        const Program program = parseSource(inMain("return 2 * 3 ** 2"));
        const BinaryExpr& multiply = checkBinaryAt(returnedValue(program),
                                                   BinaryOperator::Multiply,
                                                   SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIntegerLiteralAt(multiply.left(), 2, SourceLocation{2, 12});
        const BinaryExpr& power = checkBinaryAt(multiply.right(), BinaryOperator::Power,
                                                SourceLocation{2, 16}, SourceLocation{2, 18});
        checkIntegerLiteralAt(power.left(), 3, SourceLocation{2, 16});
        checkIntegerLiteralAt(power.right(), 2, SourceLocation{2, 21});
    }
    SECTION("2 ** 3 ** 2 is Power(2, Power(3, 2))") {
        const Program program = parseSource(inMain("return 2 ** 3 ** 2"));
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIntegerLiteralAt(outer.left(), 2, SourceLocation{2, 12});
        const BinaryExpr& inner = checkBinaryAt(outer.right(), BinaryOperator::Power,
                                                SourceLocation{2, 17}, SourceLocation{2, 19});
        checkIntegerLiteralAt(inner.left(), 3, SourceLocation{2, 17});
        checkIntegerLiteralAt(inner.right(), 2, SourceLocation{2, 22});
    }
    SECTION("unspaced 2**3**2 is Power(2, Power(3, 2))") {
        const Program program = parseSource(inMain("return 2**3**2"));
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 13});
        const BinaryExpr& inner = checkBinaryAt(outer.right(), BinaryOperator::Power,
                                                SourceLocation{2, 15}, SourceLocation{2, 16});
        checkIntegerLiteralAt(inner.right(), 2, SourceLocation{2, 18});
    }
    SECTION("2 ** 3 * 2 is Multiply(Power(2, 3), 2)") {
        const Program program = parseSource(inMain("return 2 ** 3 * 2"));
        const BinaryExpr& multiply = checkBinaryAt(returnedValue(program),
                                                   BinaryOperator::Multiply,
                                                   SourceLocation{2, 12}, SourceLocation{2, 19});
        const BinaryExpr& power = checkBinaryAt(multiply.left(), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIntegerLiteralAt(power.right(), 3, SourceLocation{2, 17});
        checkIntegerLiteralAt(multiply.right(), 2, SourceLocation{2, 21});
    }
    SECTION("1 + 2 ** 3 is Add(1, Power(2, 3))") {
        const Program program = parseSource(inMain("return 1 + 2 ** 3"));
        const BinaryExpr& add = checkBinaryAt(returnedValue(program), BinaryOperator::Add,
                                              SourceLocation{2, 12}, SourceLocation{2, 14});
        checkBinaryAt(add.right(), BinaryOperator::Power, SourceLocation{2, 16},
                      SourceLocation{2, 18});
    }
    SECTION("a ** b == c is Equal(Power(a, b), c)") {
        const Program program = parseSource(inMain("return a ** b == c"));
        const BinaryExpr& equal = checkBinaryAt(returnedValue(program), BinaryOperator::Equal,
                                                SourceLocation{2, 12}, SourceLocation{2, 19});
        const BinaryExpr& power = checkBinaryAt(equal.left(), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIdentifier(power.left(), "a");
        checkIdentifier(power.right(), "b");
        checkIdentifier(equal.right(), "c");
    }
    SECTION("!a ** b is Not(Power(a, b))") {
        const Program program = parseSource(inMain("return !a ** b"));
        const auto& negated = nodeAs<UnaryExpr>(returnedValue(program), NodeKind::UnaryExpr);
        CHECK(negated.op() == UnaryOperator::Not);
        CHECK(negated.location() == SourceLocation{2, 12});
        const BinaryExpr& power = checkBinaryAt(negated.operand(), BinaryOperator::Power,
                                                SourceLocation{2, 13}, SourceLocation{2, 15});
        checkIdentifier(power.left(), "a");
        checkIdentifier(power.right(), "b");
    }
    SECTION("!a ** b * c is Multiply(Not(Power(a, b)), c)") {
        const Program program = parseSource(inMain("return !a ** b * c"));
        const BinaryExpr& multiply = checkBinaryAt(returnedValue(program),
                                                   BinaryOperator::Multiply,
                                                   SourceLocation{2, 12}, SourceLocation{2, 20});
        const auto& negated = nodeAs<UnaryExpr>(multiply.left(), NodeKind::UnaryExpr);
        CHECK(negated.op() == UnaryOperator::Not);
        checkBinaryAt(negated.operand(), BinaryOperator::Power, SourceLocation{2, 13},
                      SourceLocation{2, 15});
        checkIdentifier(multiply.right(), "c");
    }
    SECTION("a negative literal exponent: 2 ** -3 and 2.0 ** -1") {
        const Program integerProgram = parseSource(inMain("return 2 ** -3"));
        const BinaryExpr& integerPower =
            checkBinaryAt(returnedValue(integerProgram), BinaryOperator::Power,
                          SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIntegerLiteralAt(integerPower.right(), -3, SourceLocation{2, 17});
        const Program floatProgram = parseSource(inMain("return 2.0 ** -1"));
        const BinaryExpr& floatPower = checkBinaryAt(returnedValue(floatProgram),
                                                     BinaryOperator::Power,
                                                     SourceLocation{2, 12}, SourceLocation{2, 16});
        checkFloatLiteral(floatPower.left(), 2.0, SourceLocation{2, 12});
        checkIntegerLiteralAt(floatPower.right(), -1, SourceLocation{2, 19});
    }
    SECTION("f() ** g() ** h() is Power(f(), Power(g(), h()))") {
        const Program program = parseSource(inMain("return f() ** g() ** h()"));
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 16});
        CHECK(outer.left().kind() == NodeKind::CallExpr);
        const BinaryExpr& inner = checkBinaryAt(outer.right(), BinaryOperator::Power,
                                                SourceLocation{2, 19}, SourceLocation{2, 23});
        CHECK(inner.left().kind() == NodeKind::CallExpr);
        CHECK(inner.right().kind() == NodeKind::CallExpr);
        CHECK(inner.right().location() == SourceLocation{2, 26});
    }
}

TEST_CASE("T4-OP-PARSE-3 a negative literal directly followed by ** fails at its -") {
    SECTION("the plan cases, with their locations") {
        checkSyntaxErrorWithMessage(inMain("return -2 ** 2"), TokenKind::IntegerLiteral, 1,
                                    kNegativeBaseMessage);
        CHECK(requireValue(syntaxFailure(inMain("return -2 ** 2"))).location ==
              SourceLocation{2, 12});
        checkSyntaxErrorWithMessage(inMain("return -2.0 ** 2"), TokenKind::FloatLiteral, 1,
                                    kNegativeBaseMessage);
        CHECK(requireValue(syntaxFailure(inMain("return -2.0 ** 2"))).location ==
              SourceLocation{2, 12});
        checkSyntaxErrorWithMessage(inMain("return x ** -2 ** 2"), TokenKind::IntegerLiteral, 1,
                                    kNegativeBaseMessage);
        CHECK(requireValue(syntaxFailure(inMain("return x ** -2 ** 2"))).location ==
              SourceLocation{2, 17});
        checkSyntaxErrorWithMessage(inMain("return (-2 ** 2)"), TokenKind::IntegerLiteral, 1,
                                    kNegativeBaseMessage);
        CHECK(requireValue(syntaxFailure(inMain("return (-2 ** 2)"))).location ==
              SourceLocation{2, 13});
    }
    SECTION("the same rule in every position where a negative literal can stand") {
        const std::string tail(kGroupTrailingMain);
        const std::vector<PowerErrorCase> cases{
            {inMain("return -2**2"), TokenKind::IntegerLiteral, 1},
            {inMain("return 1 + -2 ** 2"), TokenKind::IntegerLiteral, 2},
            {inMain("return 2 * -2 ** 2"), TokenKind::IntegerLiteral, 2},
            {inMain("return 1 == -2 ** 2"), TokenKind::IntegerLiteral, 2},
            {inMain("return !-2 ** 2"), TokenKind::IntegerLiteral, 1},
            {inMain("return 2 ** 3 ** -2 ** 2"), TokenKind::IntegerLiteral, 3},
            {inMain("return ((-2 ** 2))"), TokenKind::IntegerLiteral, 1},
            {inMain("let a: Integer = -2 ** 2"), TokenKind::IntegerLiteral, 1},
            {inMain("x = -2 ** 2"), TokenKind::IntegerLiteral, 1},
            {inMain("f(-2 ** 2)"), TokenKind::IntegerLiteral, 1},
            {inMain("f(1, -2 ** 2)"), TokenKind::IntegerLiteral, 2},
            {inMain("return round(-2.5 ** 2)"), TokenKind::FloatLiteral, 1},
            {inMain("return -9223372036854775808 ** 2"), TokenKind::IntegerLiteral, 1},
            {"const C: Integer = -2 ** 2" + tail, TokenKind::IntegerLiteral, 1},
            {"const C: Float = 1.0 - -0.5 ** 2" + tail, TokenKind::FloatLiteral, 2},
        };
        for (const PowerErrorCase& errorCase : cases) {
            checkSyntaxErrorWithMessage(errorCase.source, errorCase.kind, errorCase.occurrence,
                                        kNegativeBaseMessage);
        }
    }
    SECTION("a group ends the literal's reach: (-2) ** 2, ((-2)) ** 2, (-2.0) ** 2") {
        const Program program = parseSource(inMain("return (-2) ** 2"));
        const BinaryExpr& power = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 13}, SourceLocation{2, 17});
        checkIntegerLiteralAt(power.left(), -2, SourceLocation{2, 13});
        checkIntegerLiteralAt(power.right(), 2, SourceLocation{2, 20});
        const Program doubled = parseSource(inMain("return ((-2)) ** 2"));
        const BinaryExpr& doubledPower = checkBinaryAt(
            returnedValue(doubled), BinaryOperator::Power, SourceLocation{2, 14},
            SourceLocation{2, 19});
        checkIntegerLiteralAt(doubledPower.left(), -2, SourceLocation{2, 14});
        const Program floatBase = parseSource(inMain("return (-2.0) ** 2"));
        const BinaryExpr& floatPower = checkBinaryAt(returnedValue(floatBase),
                                                     BinaryOperator::Power,
                                                     SourceLocation{2, 13}, SourceLocation{2, 19});
        checkFloatLiteral(floatPower.left(), -2.0, SourceLocation{2, 13});
    }
    SECTION("0 - 2 ** 2 and 0 - (2 ** 2) are Subtract(0, Power(2, 2))") {
        const Program program = parseSource(inMain("return 0 - 2 ** 2"));
        const BinaryExpr& subtract = checkBinaryAt(returnedValue(program),
                                                   BinaryOperator::Subtract,
                                                   SourceLocation{2, 12}, SourceLocation{2, 14});
        checkBinaryAt(subtract.right(), BinaryOperator::Power, SourceLocation{2, 16},
                      SourceLocation{2, 18});
        const Program grouped = parseSource(inMain("return 0 - (2 ** 2)"));
        const BinaryExpr& groupedSubtract = checkBinaryAt(
            returnedValue(grouped), BinaryOperator::Subtract, SourceLocation{2, 12},
            SourceLocation{2, 14});
        checkBinaryAt(groupedSubtract.right(), BinaryOperator::Power, SourceLocation{2, 17},
                      SourceLocation{2, 19});
    }
    SECTION("x ** (-2) ** 2 and x ** (0 - 2 ** 2) parse") {
        const Program program = parseSource(inMain("return x ** (-2) ** 2"));
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIdentifier(outer.left(), "x");
        const BinaryExpr& inner = checkBinaryAt(outer.right(), BinaryOperator::Power,
                                                SourceLocation{2, 18}, SourceLocation{2, 22});
        checkIntegerLiteralAt(inner.left(), -2, SourceLocation{2, 18});
        const Program subtracted = parseSource(inMain("return x ** (0 - 2 ** 2)"));
        const BinaryExpr& subtractedOuter = checkBinaryAt(
            returnedValue(subtracted), BinaryOperator::Power, SourceLocation{2, 12},
            SourceLocation{2, 14});
        checkBinaryAt(subtractedOuter.right(), BinaryOperator::Subtract, SourceLocation{2, 18},
                      SourceLocation{2, 20});
    }
    SECTION("a negative literal not directly followed by ** is unaffected") {
        const Program product = parseSource(inMain("return -2 * 3"));
        checkBinaryAt(returnedValue(product), BinaryOperator::Multiply, SourceLocation{2, 12},
                      SourceLocation{2, 15});
        const Program sum = parseSource(inMain("return 2 ** 2 + -2"));
        checkBinaryAt(returnedValue(sum), BinaryOperator::Add, SourceLocation{2, 12},
                      SourceLocation{2, 19});
    }
}

TEST_CASE("T4-OP-PARSE-4 ** with no operand fails where the operand is expected") {
    SECTION("return 1 ** ** 2 fails at the second **") {
        checkSyntaxErrorWithMessage(inMain("return 1 ** ** 2"), TokenKind::StarStar, 2,
                                    "invalid expression");
        CHECK(requireValue(syntaxFailure(inMain("return 1 ** ** 2"))).location ==
              SourceLocation{2, 17});
    }
    SECTION("return 2 ** !b fails at the !") {
        checkSyntaxErrorWithMessage(inMain("return 2 ** !b"), TokenKind::Bang, 1,
                                    "invalid expression");
        CHECK(requireValue(syntaxFailure(inMain("return 2 ** !b"))).location ==
              SourceLocation{2, 17});
    }
    SECTION("other missing operands of **") {
        // Token 1 of Newline and of RightParen is in the `function main():` header.
        const std::string tail(kGroupTrailingMain);
        const std::vector<PowerErrorCase> cases{
            {inMain("return 2 **"), TokenKind::Newline, 2},
            {"function main():\n    return 2 **", TokenKind::Newline, 2},
            {inMain("return 2 *** 3"), TokenKind::Star, 1},
            {inMain("return 2 ** * 3"), TokenKind::Star, 1},
            {inMain("return 2 ** + 1"), TokenKind::Plus, 1},
            {inMain("return ** 2"), TokenKind::StarStar, 1},
            {inMain("return 2 ** )"), TokenKind::RightParen, 2},
            {inMain("f(2 **)"), TokenKind::RightParen, 2},
            {inMain("f(2 **, 1)"), TokenKind::Comma, 1},
            {inMain("let a: Integer = 2 **"), TokenKind::Newline, 2},
            {inMain("x = 2 **"), TokenKind::Newline, 2},
            {"const C: Integer = 2 **" + tail, TokenKind::Newline, 1},
        };
        for (const PowerErrorCase& errorCase : cases) {
            checkSyntaxErrorWithMessage(errorCase.source, errorCase.kind, errorCase.occurrence,
                                        "invalid expression");
        }
    }
}

TEST_CASE("T4-GRP-1 T4-GRP-4 groups around ** build the plan's trees with no extra node") {
    SECTION("(2 ** 3) ** 2 is Power(Power(2, 3), 2)") {
        const Program program = parseSource(inMain("return (2 ** 3) ** 2"));
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 13}, SourceLocation{2, 21});
        const BinaryExpr& inner = checkBinaryAt(outer.left(), BinaryOperator::Power,
                                                SourceLocation{2, 13}, SourceLocation{2, 15});
        checkIntegerLiteralAt(inner.right(), 3, SourceLocation{2, 18});
        checkIntegerLiteralAt(outer.right(), 2, SourceLocation{2, 24});
    }
    SECTION("(b) ** 0.5 and (-8.0) ** 0.5") {
        const Program name = parseSource(inMain("return (b) ** 0.5"));
        const BinaryExpr& namePower = checkBinaryAt(returnedValue(name), BinaryOperator::Power,
                                                    SourceLocation{2, 13}, SourceLocation{2, 16});
        checkIdentifier(namePower.left(), "b");
        checkFloatLiteral(namePower.right(), 0.5, SourceLocation{2, 19});
        const Program literal = parseSource(inMain("return (-8.0) ** 0.5"));
        const BinaryExpr& literalPower = checkBinaryAt(
            returnedValue(literal), BinaryOperator::Power, SourceLocation{2, 13},
            SourceLocation{2, 19});
        checkFloatLiteral(literalPower.left(), -8.0, SourceLocation{2, 13});
    }
    SECTION("2 ** (!b) is Power(2, Not(b))") {
        const Program program = parseSource(inMain("return 2 ** (!b)"));
        const BinaryExpr& power = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        const auto& negated = nodeAs<UnaryExpr>(power.right(), NodeKind::UnaryExpr);
        CHECK(negated.op() == UnaryOperator::Not);
        CHECK(negated.location() == SourceLocation{2, 18});
    }
}

TEST_CASE("Plan 0004 ** parses in every operand context") {
    SECTION("let, assignment, call argument, and round argument") {
        const Program program = parseSource(inMain("let a: Integer = 2 ** 3\n    a = 2 ** k"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& let = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
        REQUIRE(let.initializer() != nullptr);
        checkBinaryAt(*let.initializer(), BinaryOperator::Power, SourceLocation{2, 22},
                      SourceLocation{2, 24});
        const auto& assignment = nodeAs<AssignStmt>(statements[1].get(), NodeKind::AssignStmt);
        checkBinaryAt(assignment.value(), BinaryOperator::Power, SourceLocation{3, 9},
                      SourceLocation{3, 11});
        const Program callProgram = parseSource(inMain("return f(2 ** 3)"));
        const auto& call = nodeAs<CallExpr>(returnedValue(callProgram), NodeKind::CallExpr);
        REQUIRE(call.arguments().size() == 1);
        checkBinaryAt(*call.arguments()[0], BinaryOperator::Power, SourceLocation{2, 14},
                      SourceLocation{2, 16});
        const Program roundProgram = parseSource(inMain("return round(2.5 ** 2)"));
        const NumericCall& round = checkOneArgumentNumericCall(
            returnedValue(roundProgram), NumericFunction::Round, SourceLocation{2, 12});
        checkBinaryAt(round.firstArgument(), BinaryOperator::Power, SourceLocation{2, 18},
                      SourceLocation{2, 22});
    }
    SECTION("module-level initializers") {
        const Program program = parseSource("const P: Integer = 2 ** 10\n"
                                            "const F: Float = 2.0 ** 0.5" +
                                            std::string(kGroupTrailingMain));
        REQUIRE(program.size() == 3);
        const auto& integerConstant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        REQUIRE(integerConstant.initializer() != nullptr);
        checkBinaryAt(*integerConstant.initializer(), BinaryOperator::Power,
                      SourceLocation{1, 20}, SourceLocation{1, 22});
        const auto& floatConstant = nodeAs<ConstDecl>(*program[1], NodeKind::ConstDecl);
        REQUIRE(floatConstant.initializer() != nullptr);
        checkBinaryAt(*floatConstant.initializer(), BinaryOperator::Power, SourceLocation{2, 18},
                      SourceLocation{2, 22});
    }
}

TEST_CASE("T4-OP-N-1 a ** chain of 255 is accepted in a function body and 256 fail") {
    SECTION("function body: the chain is right-nested") {
        const Program program = parseSource(inMain("return " + operatorChain(" ** ", 255)));
        const ASTNode* rightmost = nullptr;
        CHECK(rightChainLength(returnedValue(program), rightmost) == 255);
        REQUIRE(rightmost != nullptr);
        checkIntegerLiteralAt(*rightmost, 1, SourceLocation{2, 1287});
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIntegerLiteralAt(outer.left(), 1, SourceLocation{2, 12});
        checkSyntaxErrorWithMessage(inMain("return " + operatorChain(" ** ", 256)),
                                    TokenKind::StarStar, 256, kNestingLimitMessage);
    }
    SECTION("a module-level initializer accepts one more") {
        const std::string tail(kGroupTrailingMain);
        const Program program =
            parseSource("const C: Integer = " + operatorChain(" ** ", 256) + tail);
        REQUIRE(program.size() == 2);
        const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        REQUIRE(constant.initializer() != nullptr);
        const ASTNode* rightmost = nullptr;
        CHECK(rightChainLength(*constant.initializer(), rightmost) == 256);
        checkSyntaxErrorWithMessage("const C: Integer = " + operatorChain(" ** ", 257) + tail,
                                    TokenKind::StarStar, 257, kNestingLimitMessage);
    }
}

TEST_CASE("T4-OP-N-2 100,000 ** fail at the limit without a stack overflow") {
    constexpr std::size_t kOperators = 100'000;
    SECTION("function body") {
        checkSyntaxErrorWithMessage(inMain("return " + operatorChain(" ** ", kOperators)),
                                    TokenKind::StarStar, 256, kNestingLimitMessage);
    }
    SECTION("100,000 unspaced ** in a module-level initializer fail at the 257th **") {
        checkSyntaxErrorWithMessage("const C: Integer = 2" + repeated("**2", kOperators) +
                                        std::string(kGroupTrailingMain),
                                    TokenKind::StarStar, 257, kNestingLimitMessage);
    }
}

TEST_CASE("Plan 0004 section 4.8.7 the tree-height rule applies to ** nodes") {
    SECTION("a base of height 254 is accepted; a base of height 255 fails at the **") {
        const Program program = parseSource(inMain("return " + nestedCalls(254, "a") + " ** 2"));
        const BinaryExpr& power = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 12},
                                                SourceLocation{2, 12 + (254 * 3) + 2});
        CHECK(power.left().kind() == NodeKind::CallExpr);
        checkSyntaxErrorWithMessage(inMain("return " + nestedCalls(255, "a") + " ** 2"),
                                    TokenKind::StarStar, 1, kNestingLimitMessage);
    }
    SECTION("a grouped base of height 255 fails at the **") {
        checkSyntaxErrorWithMessage(
            inMain("return (" + nestedCalls(254, "a") + ") ** 2"), TokenKind::StarStar, 1,
            kNestingLimitMessage);
    }
    SECTION("an exponent of 254 calls is accepted; 255 fail at the 255th call's (") {
        // Token 1 of LeftParen is in the `function main():` header.
        const Program program = parseSource(inMain("return 2 ** " + nestedCalls(254, "a")));
        CHECK(returnedValue(program).kind() == NodeKind::BinaryExpr);
        checkSyntaxErrorWithMessage(inMain("return 2 ** " + nestedCalls(255, "a")),
                                    TokenKind::LeftParen, 256, kNestingLimitMessage);
    }
    SECTION("a deep base does not add to the height of the rest of the right-nested chain") {
        // 200 calls, then 255 **: the root has height 1 + max(200, 254) = 255.
        const std::string calls = nestedCalls(200, "a");
        const Program program = parseSource(inMain("return " + calls + repeated(" ** 1", 255)));
        const ASTNode* rightmost = nullptr;
        CHECK(rightChainLength(returnedValue(program), rightmost) == 255);
        CHECK(static_cast<const BinaryExpr&>(returnedValue(program)).left().kind() ==
              NodeKind::CallExpr);
        checkSyntaxErrorWithMessage(inMain("return " + calls + repeated(" ** 1", 256)),
                                    TokenKind::StarStar, 256, kNestingLimitMessage);
    }
    SECTION("! over a ** chain: 254 ** under ! are accepted; 255 fail at the 255th **") {
        [[maybe_unused]] const Program program =
            parseSource(inMain("return !" + operatorChain(" ** ", 254)));
        checkSyntaxErrorWithMessage(inMain("return !" + operatorChain(" ** ", 255)),
                                    TokenKind::StarStar, 255, kNestingLimitMessage);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 15 (sections 4.8.1, 4.8.2, 4.8.7, 4.8.9, 5.2, 6.1; P2-T3 parts): unary minus.
// A `Minus` token where an operand is expected is a UnaryExpr `Negate` located at its `-`, at
// level 5 with `!`. Each prefix operator enters one nesting level, and each node's height is one
// plus its operand's. A unary minus whose `primary` operand is directly followed by `**` fails at
// the last unary `-` before that `primary` (DQ-19); a MinusMinus token fails at itself (DQ-21);
// a missing operand fails where the operand is expected (PF-2).
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0004 section 5.2 (DQ-19, DQ-22): a unary minus before the base of an ungrouped `**`.
constexpr std::string_view kUnaryMinusBaseMessage =
    "unary minus cannot be applied to the base of **; use parentheses, as in -(x ** 2) or "
    "(-x) ** 2";

/// Plan 0004 section 5.2 (DQ-21, DQ-22): two adjacent `-` characters.
constexpr std::string_view kMinusMinusMessage =
    "-- is not an operator; put a space between the two - signs";

/// Requires that @p node is a UnaryExpr with operator @p op located at @p location, and returns
/// its operand.
const ASTNode& checkUnaryAt(const ASTNode& node, UnaryOperator op, SourceLocation location) {
    const auto& unary = nodeAs<UnaryExpr>(node, NodeKind::UnaryExpr);
    CHECK(unary.op() == op);
    CHECK(unary.location() == location);
    return unary.operand();
}

/// The number of UnaryExpr nodes on the operand spine of @p node; @p innermost receives the first
/// node on that spine that is not a UnaryExpr.
[[nodiscard]] std::size_t prefixChainLength(const ASTNode& node, const ASTNode*& innermost) {
    const ASTNode* current = &node;
    std::size_t length = 0;
    while (current->kind() == NodeKind::UnaryExpr) {
        current = &static_cast<const UnaryExpr&>(*current).operand();
        ++length;
    }
    innermost = current;
    return length;
}

/// @p count prefix operators alternating `-` and `!`, starting with `-`, each followed by one
/// space (`- ! - ! `).
[[nodiscard]] std::string alternatingPrefixes(std::size_t count) {
    std::string result;
    result.reserve(count * 2);
    for (std::size_t index = 0; index < count; ++index) {
        result += index % 2 == 0 ? "- " : "! ";
    }
    return result;
}

/// A source that must fail with a LexicalError at @p location.
struct LexicalErrorCase {
    std::string_view statement;
    SourceLocation location;
};

} // namespace

TEST_CASE("T4-NEG unary minus binds tighter than *, /, %, +, -, ==, and !=") {
    SECTION("-a <op> b is <op>(Negate(a), b)") {
        struct ShapeCase {
            std::string_view expression;
            BinaryOperator op;
        };
        const auto cases = std::to_array<ShapeCase>({
            {"-a * b", BinaryOperator::Multiply},
            {"-a / b", BinaryOperator::Divide},
            {"-a % b", BinaryOperator::Remainder},
            {"-a + b", BinaryOperator::Add},
            {"-a - b", BinaryOperator::Subtract},
            {"-a == b", BinaryOperator::Equal},
            {"-a != b", BinaryOperator::NotEqual},
        });
        for (const ShapeCase& shape : cases) {
            INFO("expression: " << shape.expression);
            const Program program = parseSource(inMain("return " + std::string(shape.expression)));
            const BinaryExpr& binary = checkBinaryAt(returnedValue(program), shape.op,
                                                     SourceLocation{2, 12}, SourceLocation{2, 15});
            checkIdentifier(checkUnaryAt(binary.left(), UnaryOperator::Negate,
                                         SourceLocation{2, 12}),
                            "a");
            checkIdentifier(binary.right(), "b");
        }
    }
    SECTION("a - -b is Subtract(a, Negate(b))") {
        const Program program = parseSource(inMain("return a - -b"));
        const BinaryExpr& subtract = checkBinaryAt(returnedValue(program),
                                                   BinaryOperator::Subtract,
                                                   SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIdentifier(subtract.left(), "a");
        const ASTNode& operand =
            checkUnaryAt(subtract.right(), UnaryOperator::Negate, SourceLocation{2, 16});
        checkIdentifier(operand, "b");
        CHECK(operand.location() == SourceLocation{2, 17});
    }
    SECTION("-(1 + 2) * 3 is Multiply(Negate(Add(1, 2)), 3)") {
        const Program program = parseSource(inMain("return -(1 + 2) * 3"));
        const BinaryExpr& multiply = checkBinaryAt(returnedValue(program),
                                                   BinaryOperator::Multiply,
                                                   SourceLocation{2, 12}, SourceLocation{2, 21});
        checkBinaryAt(checkUnaryAt(multiply.left(), UnaryOperator::Negate, SourceLocation{2, 12}),
                      BinaryOperator::Add, SourceLocation{2, 14}, SourceLocation{2, 16});
        checkIntegerLiteralAt(multiply.right(), 3, SourceLocation{2, 23});
    }
    SECTION("- - -x is Negate(Negate(Negate(x)))") {
        const Program program = parseSource(inMain("return - - -x"));
        const ASTNode& middle =
            checkUnaryAt(returnedValue(program), UnaryOperator::Negate, SourceLocation{2, 12});
        const ASTNode& inner = checkUnaryAt(middle, UnaryOperator::Negate, SourceLocation{2, 14});
        const ASTNode& operand = checkUnaryAt(inner, UnaryOperator::Negate, SourceLocation{2, 16});
        checkIdentifier(operand, "x");
    }
    SECTION("-!x and !-x nest in source order") {
        const Program negatedNot = parseSource(inMain("return -!x"));
        checkIdentifier(checkUnaryAt(checkUnaryAt(returnedValue(negatedNot),
                                                  UnaryOperator::Negate, SourceLocation{2, 12}),
                                     UnaryOperator::Not, SourceLocation{2, 13}),
                        "x");
        const Program notNegated = parseSource(inMain("return !-x"));
        checkIdentifier(checkUnaryAt(checkUnaryAt(returnedValue(notNegated), UnaryOperator::Not,
                                                  SourceLocation{2, 12}),
                                     UnaryOperator::Negate, SourceLocation{2, 13}),
                        "x");
    }
    SECTION("-!x ** 2 is Negate(Not(Power(x, 2))), not the DQ-19 error") {
        const Program program = parseSource(inMain("return -!x ** 2"));
        const ASTNode& notNode =
            checkUnaryAt(returnedValue(program), UnaryOperator::Negate, SourceLocation{2, 12});
        const BinaryExpr& power =
            checkBinaryAt(checkUnaryAt(notNode, UnaryOperator::Not, SourceLocation{2, 13}),
                          BinaryOperator::Power, SourceLocation{2, 14}, SourceLocation{2, 16});
        checkIdentifier(power.left(), "x");
        checkIntegerLiteralAt(power.right(), 2, SourceLocation{2, 19});
    }
    SECTION("-f(1) and -round(1.5) negate the call") {
        const Program call = parseSource(inMain("return -f(1)"));
        const ASTNode& callee =
            checkUnaryAt(returnedValue(call), UnaryOperator::Negate, SourceLocation{2, 12});
        CHECK(nodeAs<CallExpr>(callee, NodeKind::CallExpr).location() == SourceLocation{2, 13});
        const Program round = parseSource(inMain("return -round(1.5)"));
        checkOneArgumentNumericCall(
            checkUnaryAt(returnedValue(round), UnaryOperator::Negate, SourceLocation{2, 12}),
            NumericFunction::Round, SourceLocation{2, 13});
    }
}

TEST_CASE("T4-NEG unary minus in the exponent of ** applies to the exponent") {
    SECTION("2 ** -x is Power(2, Negate(x))") {
        const Program program = parseSource(inMain("return 2 ** -x"));
        const BinaryExpr& power = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIntegerLiteralAt(power.left(), 2, SourceLocation{2, 12});
        checkIdentifier(checkUnaryAt(power.right(), UnaryOperator::Negate, SourceLocation{2, 17}),
                        "x");
    }
    SECTION("2 ** - (1 + 1) is Power(2, Negate(Add(1, 1)))") {
        const Program program = parseSource(inMain("return 2 ** - (1 + 1)"));
        const BinaryExpr& power = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        checkBinaryAt(checkUnaryAt(power.right(), UnaryOperator::Negate, SourceLocation{2, 17}),
                      BinaryOperator::Add, SourceLocation{2, 20}, SourceLocation{2, 22});
    }
    SECTION("2 ** - -x is Power(2, Negate(Negate(x)))") {
        const Program program = parseSource(inMain("return 2 ** - -x"));
        const BinaryExpr& power = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        const ASTNode& inner =
            checkUnaryAt(power.right(), UnaryOperator::Negate, SourceLocation{2, 17});
        checkIdentifier(checkUnaryAt(inner, UnaryOperator::Negate, SourceLocation{2, 19}), "x");
    }
    SECTION("2 ** -(x ** 2) is Power(2, Negate(Power(x, 2)))") {
        const Program program = parseSource(inMain("return 2 ** -(x ** 2)"));
        const BinaryExpr& power = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        checkBinaryAt(checkUnaryAt(power.right(), UnaryOperator::Negate, SourceLocation{2, 17}),
                      BinaryOperator::Power, SourceLocation{2, 19}, SourceLocation{2, 21});
    }
    SECTION("2 ** (-x) ** 2 is Power(2, Power(Negate(x), 2))") {
        const Program program = parseSource(inMain("return 2 ** (-x) ** 2"));
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Power,
                                                SourceLocation{2, 12}, SourceLocation{2, 14});
        const BinaryExpr& inner = checkBinaryAt(outer.right(), BinaryOperator::Power,
                                                SourceLocation{2, 18}, SourceLocation{2, 22});
        checkIdentifier(checkUnaryAt(inner.left(), UnaryOperator::Negate, SourceLocation{2, 18}),
                        "x");
        checkIntegerLiteralAt(inner.right(), 2, SourceLocation{2, 25});
    }
    SECTION("(-x) ** 2 and -(x ** 2) are the valid spellings") {
        const Program grouped = parseSource(inMain("return (-x) ** 2"));
        const BinaryExpr& power = checkBinaryAt(returnedValue(grouped), BinaryOperator::Power,
                                                SourceLocation{2, 13}, SourceLocation{2, 17});
        checkIdentifier(checkUnaryAt(power.left(), UnaryOperator::Negate, SourceLocation{2, 13}),
                        "x");
        const Program negated = parseSource(inMain("return -(x ** 2)"));
        checkBinaryAt(
            checkUnaryAt(returnedValue(negated), UnaryOperator::Negate, SourceLocation{2, 12}),
            BinaryOperator::Power, SourceLocation{2, 14}, SourceLocation{2, 16});
    }
}

TEST_CASE("T4-NEG-8 a unary minus before the base of an ungrouped ** fails at that -") {
    SECTION("the plan cases, at the last unary - before the base") {
        const std::string tail(kGroupTrailingMain);
        const std::vector<PowerErrorCase> cases{
            {inMain("return -x ** 2"), TokenKind::Minus, 1},
            {inMain("return - 2 ** 2"), TokenKind::Minus, 1},
            {inMain("return -f() ** 2"), TokenKind::Minus, 1},
            {inMain("return -(x) ** 2"), TokenKind::Minus, 1},
            {inMain("return -/*c*/x ** 2"), TokenKind::Minus, 1},
            {inMain("return x * -y ** 2"), TokenKind::Minus, 1},
            {inMain("return x - - 2 ** 2"), TokenKind::Minus, 2},
            {inMain("return !-x ** 2"), TokenKind::Minus, 1},
            {inMain("return 2 ** -x ** 2"), TokenKind::Minus, 1},
            {inMain("return - -x ** 2"), TokenKind::Minus, 2},
            {inMain("return - - - x ** 2"), TokenKind::Minus, 3},
            {inMain("return 2 ** - -x ** 2"), TokenKind::Minus, 2},
            {inMain("return -round(1.5) ** 2"), TokenKind::Minus, 1},
            {inMain("return (-x ** 2)"), TokenKind::Minus, 1},
            {inMain("let a: Integer = -x ** 2"), TokenKind::Minus, 1},
            {inMain("x = -x ** 2"), TokenKind::Minus, 1},
            {inMain("f(-x ** 2)"), TokenKind::Minus, 1},
            {"const C: Integer = -N ** 2" + tail, TokenKind::Minus, 1},
        };
        for (const PowerErrorCase& errorCase : cases) {
            checkSyntaxErrorWithMessage(errorCase.source, errorCase.kind, errorCase.occurrence,
                                        kUnaryMinusBaseMessage);
        }
    }
    SECTION("locations of the plan cases") {
        CHECK(requireValue(syntaxFailure(inMain("return -x ** 2"))).location ==
              SourceLocation{2, 12});
        CHECK(requireValue(syntaxFailure(inMain("return x * -y ** 2"))).location ==
              SourceLocation{2, 16});
        CHECK(requireValue(syntaxFailure(inMain("return x - - 2 ** 2"))).location ==
              SourceLocation{2, 16});
        CHECK(requireValue(syntaxFailure(inMain("return !-x ** 2"))).location ==
              SourceLocation{2, 13});
        CHECK(requireValue(syntaxFailure(inMain("return 2 ** -x ** 2"))).location ==
              SourceLocation{2, 17});
        CHECK(requireValue(syntaxFailure(inMain("return - -x ** 2"))).location ==
              SourceLocation{2, 14});
    }
    SECTION("a negative literal base after a unary minus is the DQ-11 error at the literal") {
        checkSyntaxErrorWithMessage(inMain("return - -2 ** 2"), TokenKind::IntegerLiteral, 1,
                                    kNegativeBaseMessage);
        CHECK(requireValue(syntaxFailure(inMain("return - -2 ** 2"))).location ==
              SourceLocation{2, 14});
        checkSyntaxErrorWithMessage(inMain("return 2 ** - -2 ** 2"), TokenKind::IntegerLiteral,
                                    2, kNegativeBaseMessage);
        checkSyntaxErrorWithMessage(inMain("return -2 ** 2"), TokenKind::IntegerLiteral, 1,
                                    kNegativeBaseMessage);
    }
}

TEST_CASE("T4-NEG-10 a MinusMinus token is a syntax error at its first - in every position") {
    SECTION("the plan cases and more positions") {
        const std::string tail(kGroupTrailingMain);
        const std::vector<PowerErrorCase> cases{
            {inMain("return --x"), TokenKind::MinusMinus, 1},
            {inMain("return --1"), TokenKind::MinusMinus, 1},
            {inMain("return ---x"), TokenKind::MinusMinus, 1},
            {inMain("return 5--1"), TokenKind::MinusMinus, 1},
            {inMain("return 0--x"), TokenKind::MinusMinus, 1},
            {inMain("return 5---1"), TokenKind::MinusMinus, 1},
            {inMain("return x--"), TokenKind::MinusMinus, 1},
            {inMain("pass --1"), TokenKind::MinusMinus, 1},
            {inMain("--x"), TokenKind::MinusMinus, 1},
            {inMain("let a: Integer = 1--1"), TokenKind::MinusMinus, 1},
            {inMain("return (--x)"), TokenKind::MinusMinus, 1},
            {inMain("return !--x"), TokenKind::MinusMinus, 1},
            {inMain("return 2 ** --x"), TokenKind::MinusMinus, 1},
            {inMain("f(--1)"), TokenKind::MinusMinus, 1},
            {inMain("x = --1"), TokenKind::MinusMinus, 1},
            {"const C: Integer = --1" + tail, TokenKind::MinusMinus, 1},
        };
        for (const PowerErrorCase& errorCase : cases) {
            checkSyntaxErrorWithMessage(errorCase.source, errorCase.kind, errorCase.occurrence,
                                        kMinusMinusMessage);
        }
        CHECK(requireValue(syntaxFailure(inMain("return 5--1"))).location ==
              SourceLocation{2, 13});
        CHECK(requireValue(syntaxFailure(inMain("--x"))).location == SourceLocation{2, 5});
    }
    SECTION("after a complete argument, statement, declaration part, or header token") {
        const std::string tail(kGroupTrailingMain);
        const std::vector<PowerErrorCase> cases{
            {inMain("return f(1--2)"), TokenKind::MinusMinus, 1},
            {inMain("return f(1, 2--3)"), TokenKind::MinusMinus, 1},
            {inMain("f(1--2)"), TokenKind::MinusMinus, 1},
            {inMain("return echo(1--2)"), TokenKind::MinusMinus, 1},
            {inMain("echo(x--)"), TokenKind::MinusMinus, 1},
            {inMain("return typeof(x--)"), TokenKind::MinusMinus, 1},
            {inMain("return round(1--2)"), TokenKind::MinusMinus, 1},
            {inMain("return round_float(1.0--2)"), TokenKind::MinusMinus, 1},
            {inMain("return (1--2)"), TokenKind::MinusMinus, 1},
            {inMain("f(1)--"), TokenKind::MinusMinus, 1},
            {inMain("echo(x)--"), TokenKind::MinusMinus, 1},
            {inMain("round(1)--"), TokenKind::MinusMinus, 1},
            {inMain("x --1"), TokenKind::MinusMinus, 1},
            {inMain("let y: --"), TokenKind::MinusMinus, 1},
            {inMain("let y: ?--"), TokenKind::MinusMinus, 1},
            {inMain("let y--"), TokenKind::MinusMinus, 1},
            {inMain("symbol s--"), TokenKind::MinusMinus, 1},
            {inMain("symbol --"), TokenKind::MinusMinus, 1},
            {"--x" + tail, TokenKind::MinusMinus, 1},
            {"function f(--): Integer\n    pass\n", TokenKind::MinusMinus, 1},
            {"function f(a: Integer--): Integer\n    pass\n", TokenKind::MinusMinus, 1},
            {"function f()--\n    pass\n", TokenKind::MinusMinus, 1},
            {"function main(): Integer--\n    pass\n", TokenKind::MinusMinus, 1},
            {"function main():\n--\n", TokenKind::MinusMinus, 1},
            {"function main():\n    pass\n--\n", TokenKind::MinusMinus, 1},
        };
        for (const PowerErrorCase& errorCase : cases) {
            checkSyntaxErrorWithMessage(errorCase.source, errorCase.kind, errorCase.occurrence,
                                        kMinusMinusMessage);
        }
        CHECK(requireValue(syntaxFailure(inMain("return f(1--2)"))).location ==
              SourceLocation{2, 15});
        CHECK(requireValue(syntaxFailure(inMain("f(1)--"))).location == SourceLocation{2, 9});
    }
    SECTION("a line of 100,000 unspaced - before x fails at the first -") {
        const std::string source = inMain("return " + repeated("-", 100'000) + "x");
        checkSyntaxErrorWithMessage(source, TokenKind::MinusMinus, 1, kMinusMinusMessage);
        CHECK(requireValue(syntaxFailure(source)).location == SourceLocation{2, 12});
    }
    SECTION("separated by a space or a comment, two - are two tokens and stay valid") {
        const Program doubled = parseSource(inMain("return - -x"));
        checkIdentifier(
            checkUnaryAt(checkUnaryAt(returnedValue(doubled), UnaryOperator::Negate,
                                      SourceLocation{2, 12}),
                         UnaryOperator::Negate, SourceLocation{2, 14}),
            "x");
        const Program literal = parseSource(inMain("return 5 - -1"));
        const BinaryExpr& subtract = checkBinaryAt(returnedValue(literal),
                                                   BinaryOperator::Subtract,
                                                   SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIntegerLiteralAt(subtract.right(), -1, SourceLocation{2, 16});
        const Program name = parseSource(inMain("return 0 - -x"));
        const BinaryExpr& nameSubtract = checkBinaryAt(
            returnedValue(name), BinaryOperator::Subtract, SourceLocation{2, 12},
            SourceLocation{2, 14});
        checkIdentifier(
            checkUnaryAt(nameSubtract.right(), UnaryOperator::Negate, SourceLocation{2, 16}),
            "x");
        const Program commented = parseSource(inMain("return -/*c*/-x"));
        checkIdentifier(
            checkUnaryAt(checkUnaryAt(returnedValue(commented), UnaryOperator::Negate,
                                      SourceLocation{2, 12}),
                         UnaryOperator::Negate, SourceLocation{2, 18}),
            "x");
    }
}

TEST_CASE("T4-NEG-4 T4-OP-PARSE-2 other syntax errors around unary minus") {
    SECTION("-!!b is repeated ! is not allowed at the second !") {
        checkSyntaxErrorWithMessage(inMain("return -!!b"), TokenKind::Bang, 2,
                                    "repeated ! is not allowed");
        CHECK(requireValue(syntaxFailure(inMain("return -!!b"))).location ==
              SourceLocation{2, 14});
    }
    SECTION("return - +1 fails at the + (no unary plus)") {
        checkSyntaxErrorWithMessage(inMain("return - +1"), TokenKind::Plus, 1,
                                    "invalid expression");
        CHECK(requireValue(syntaxFailure(inMain("return - +1"))).location ==
              SourceLocation{2, 14});
    }
    SECTION("a token that can't start an operand is reported at that token") {
        // Token 1 of RightParen is in the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("return - )"), TokenKind::RightParen, 2,
                                    "invalid expression");
        checkSyntaxErrorWithMessage(inMain("return - * 2"), TokenKind::Star, 1,
                                    "invalid expression");
        checkSyntaxErrorWithMessage(inMain("return - ** 2"), TokenKind::StarStar, 1,
                                    "invalid expression");
    }
    SECTION("a statement that starts with a single - is still a syntax error at the -") {
        checkSyntaxErrorWithMessage(inMain("let x: Integer = 1\n    - 1"), TokenKind::Minus, 1,
                                    "invalid statement");
        checkSyntaxErrorWithMessage(inMain("let x: Integer = 1\n    -(1)"), TokenKind::Minus, 1,
                                    "invalid statement");
    }
    SECTION("echo(-1) is still the echo literal syntax error at the argument") {
        CHECK(requireValue(syntaxFailure(inMain("echo(-1)"))).location == SourceLocation{2, 10});
    }
}

TEST_CASE("T4-NEG-11 a unary minus with no operand fails where the operand is expected") {
    SECTION("return - at the end of a line fails at the newline, not at the -") {
        // Token 1 of Newline ends the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("return -"), TokenKind::Newline, 2,
                                    "invalid expression");
        CHECK(requireValue(syntaxFailure(inMain("return -"))).location == SourceLocation{2, 13});
    }
    SECTION("the plan cases and more positions") {
        const std::string tail(kGroupTrailingMain);
        const std::vector<PowerErrorCase> cases{
            {"function main():\n    return -", TokenKind::Newline, 2},
            {inMain("f(-)"), TokenKind::RightParen, 2},
            {inMain("x = -"), TokenKind::Newline, 2},
            {inMain("return 2 ** -"), TokenKind::Newline, 2},
            {inMain("let a: Integer = -"), TokenKind::Newline, 2},
            {inMain("return 1 + -"), TokenKind::Newline, 2},
            {inMain("return - -"), TokenKind::Newline, 2},
            {inMain("return !-"), TokenKind::Newline, 2},
            {inMain("return (-)"), TokenKind::RightParen, 2},
            {inMain("f(-, 1)"), TokenKind::Comma, 1},
            {"const C: Integer = -" + tail, TokenKind::Newline, 1},
        };
        for (const PowerErrorCase& errorCase : cases) {
            checkSyntaxErrorWithMessage(errorCase.source, errorCase.kind, errorCase.occurrence,
                                        "invalid expression");
        }
        CHECK(requireValue(syntaxFailure(inMain("f(-)"))).location == SourceLocation{2, 8});
    }
}

TEST_CASE("T4-NEG-9 T4-FLT-LEX-2 a separated or commented literal operand is negated") {
    SECTION("- 1, -/*c*/1, - -1, and - 0") {
        const Program spaced = parseSource(inMain("return - 1"));
        checkIntegerLiteralAt(
            checkUnaryAt(returnedValue(spaced), UnaryOperator::Negate, SourceLocation{2, 12}), 1,
            SourceLocation{2, 14});
        const Program commented = parseSource(inMain("return -/*c*/1"));
        checkIntegerLiteralAt(
            checkUnaryAt(returnedValue(commented), UnaryOperator::Negate, SourceLocation{2, 12}),
            1, SourceLocation{2, 18});
        const Program negative = parseSource(inMain("return - -1"));
        checkIntegerLiteralAt(
            checkUnaryAt(returnedValue(negative), UnaryOperator::Negate, SourceLocation{2, 12}),
            -1, SourceLocation{2, 14});
        const Program zero = parseSource(inMain("return - 0"));
        checkIntegerLiteralAt(
            checkUnaryAt(returnedValue(zero), UnaryOperator::Negate, SourceLocation{2, 12}), 0,
            SourceLocation{2, 14});
    }
    SECTION("let d: Float = - 4.0 and let z: Float = - 0.0") {
        const Program program =
            parseSource(inMain("let d: Float = - 4.0\n    let z: Float = - 0.0"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& four = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
        REQUIRE(four.initializer() != nullptr);
        checkFloatLiteral(
            checkUnaryAt(*four.initializer(), UnaryOperator::Negate, SourceLocation{2, 20}), 4.0,
            SourceLocation{2, 22});
        const auto& zero = nodeAs<LetDecl>(statements[1].get(), NodeKind::LetDecl);
        REQUIRE(zero.initializer() != nullptr);
        checkFloatLiteral(
            checkUnaryAt(*zero.initializer(), UnaryOperator::Negate, SourceLocation{3, 20}), 0.0,
            SourceLocation{3, 22});
    }
    SECTION("- x, -/*c*/x, - (1), and -(4.0)") {
        const Program spaced = parseSource(inMain("return - x"));
        checkIdentifier(
            checkUnaryAt(returnedValue(spaced), UnaryOperator::Negate, SourceLocation{2, 12}),
            "x");
        const Program commented = parseSource(inMain("return -/*c*/x"));
        checkIdentifier(
            checkUnaryAt(returnedValue(commented), UnaryOperator::Negate, SourceLocation{2, 12}),
            "x");
        const Program group = parseSource(inMain("return - (1)"));
        checkIntegerLiteralAt(
            checkUnaryAt(returnedValue(group), UnaryOperator::Negate, SourceLocation{2, 12}), 1,
            SourceLocation{2, 15});
        const Program floatGroup = parseSource(inMain("return -(4.0)"));
        checkFloatLiteral(
            checkUnaryAt(returnedValue(floatGroup), UnaryOperator::Negate, SourceLocation{2, 12}),
            4.0, SourceLocation{2, 14});
    }
    SECTION("const C: Float = - 4.0 at module level") {
        const Program program =
            parseSource("const C: Float = - 4.0" + std::string(kGroupTrailingMain));
        REQUIRE(program.size() == 2);
        const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        REQUIRE(constant.initializer() != nullptr);
        checkFloatLiteral(
            checkUnaryAt(*constant.initializer(), UnaryOperator::Negate, SourceLocation{1, 18}),
            4.0, SourceLocation{1, 20});
    }
}

TEST_CASE("T4-NEG-7 negative literal tokens parse unchanged next to unary minus") {
    SECTION("-(-9223372036854775808) negates the INT64_MIN literal token") {
        const Program program = parseSource(inMain("return -(-9223372036854775808)"));
        checkIntegerLiteralAt(
            checkUnaryAt(returnedValue(program), UnaryOperator::Negate, SourceLocation{2, 12}),
            std::numeric_limits<std::int64_t>::min(), SourceLocation{2, 14});
    }
    SECTION("return -9223372036854775808 is one literal, not a unary minus") {
        const Program program = parseSource(inMain("return -9223372036854775808"));
        checkIntegerLiteralAt(returnedValue(program), std::numeric_limits<std::int64_t>::min(),
                              SourceLocation{2, 12});
    }
    SECTION("2^63 after a unary minus is still integer literal out of range at the 9") {
        const auto cases = std::to_array<LexicalErrorCase>({
            {"return -(9223372036854775808)", SourceLocation{2, 14}},
            {"return - 9223372036854775808", SourceLocation{2, 14}},
            {"return -/*c*/9223372036854775808", SourceLocation{2, 18}},
        });
        for (const LexicalErrorCase& lexicalCase : cases) {
            INFO("statement: " << lexicalCase.statement);
            std::optional<SourceLocation> location;
            try {
                [[maybe_unused]] const Program program =
                    parseSource(inMain(lexicalCase.statement));
            } catch (const LexicalError& error) {
                location = error.location();
                CHECK(std::string_view(error.what()) == "integer literal out of range");
            }
            CHECK(requireValue(location) == lexicalCase.location);
        }
    }
}

TEST_CASE("T4-NEG unary minus parses in every operand context") {
    SECTION("let, assignment, call and round arguments, a group, and echo") {
        const Program program = parseSource(inMain("let a: Integer = -x\n    a = -x"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& let = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
        REQUIRE(let.initializer() != nullptr);
        checkIdentifier(
            checkUnaryAt(*let.initializer(), UnaryOperator::Negate, SourceLocation{2, 22}), "x");
        const auto& assignment = nodeAs<AssignStmt>(statements[1].get(), NodeKind::AssignStmt);
        checkIdentifier(
            checkUnaryAt(assignment.value(), UnaryOperator::Negate, SourceLocation{3, 9}), "x");

        const Program callProgram = parseSource(inMain("return f(1, -x)"));
        const auto& call = nodeAs<CallExpr>(returnedValue(callProgram), NodeKind::CallExpr);
        REQUIRE(call.arguments().size() == 2);
        checkIdentifier(
            checkUnaryAt(*call.arguments()[1], UnaryOperator::Negate, SourceLocation{2, 17}), "x");
        const Program roundProgram = parseSource(inMain("return round(-x)"));
        const NumericCall& round = checkOneArgumentNumericCall(
            returnedValue(roundProgram), NumericFunction::Round, SourceLocation{2, 12});
        checkUnaryAt(round.firstArgument(), UnaryOperator::Negate, SourceLocation{2, 18});
        const Program groupProgram = parseSource(inMain("return (-x)"));
        checkUnaryAt(returnedValue(groupProgram), UnaryOperator::Negate, SourceLocation{2, 13});
        [[maybe_unused]] const Program echoName = parseSource(inMain("echo(-x)"));
        [[maybe_unused]] const Program echoGroup = parseSource(inMain("echo(-(1))"));
        [[maybe_unused]] const Program echoSpaced = parseSource(inMain("echo(- 1)"));
    }
    SECTION("module-level initializers (T4-NEG-6)") {
        const Program program = parseSource("const N: Integer = 5\nconst NEG: Integer = -N\n"
                                            "const M: Integer = -(2 + 3)" +
                                            std::string(kGroupTrailingMain));
        REQUIRE(program.size() == 4);
        const auto& negated = nodeAs<ConstDecl>(*program[1], NodeKind::ConstDecl);
        REQUIRE(negated.initializer() != nullptr);
        checkIdentifier(
            checkUnaryAt(*negated.initializer(), UnaryOperator::Negate, SourceLocation{2, 22}),
            "N");
        const auto& grouped = nodeAs<ConstDecl>(*program[2], NodeKind::ConstDecl);
        REQUIRE(grouped.initializer() != nullptr);
        checkBinaryAt(
            checkUnaryAt(*grouped.initializer(), UnaryOperator::Negate, SourceLocation{3, 20}),
            BinaryOperator::Add, SourceLocation{3, 22}, SourceLocation{3, 24});
    }
}

TEST_CASE("T4-NEG-N-1 255 unary minus are accepted in a function body and 256 fail") {
    SECTION("function body") {
        const Program program = parseSource(inMain("return " + repeated("- ", 255) + "x"));
        const ASTNode* innermost = nullptr;
        CHECK(prefixChainLength(returnedValue(program), innermost) == 255);
        REQUIRE(innermost != nullptr);
        checkIdentifier(*innermost, "x");
        CHECK(innermost->location() == SourceLocation{2, 522});
        checkUnaryAt(returnedValue(program), UnaryOperator::Negate, SourceLocation{2, 12});
        const std::string rejected = inMain("return " + repeated("- ", 256) + "x");
        checkSyntaxErrorWithMessage(rejected, TokenKind::Minus, 256, kNestingLimitMessage);
        CHECK(requireValue(syntaxFailure(rejected)).location == SourceLocation{2, 522});
    }
    SECTION("a module-level initializer accepts 256 and rejects the 257th") {
        const std::string tail(kGroupTrailingMain);
        const Program program =
            parseSource("const C: Integer = " + repeated("- ", 256) + "1" + tail);
        REQUIRE(program.size() == 2);
        const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        REQUIRE(constant.initializer() != nullptr);
        const ASTNode* innermost = nullptr;
        CHECK(prefixChainLength(*constant.initializer(), innermost) == 256);
        checkSyntaxErrorWithMessage("const C: Integer = " + repeated("- ", 257) + "1" + tail,
                                    TokenKind::Minus, 257, kNestingLimitMessage);
    }
    SECTION("alternating - and ! count one level each") {
        const Program program = parseSource(inMain("return " + alternatingPrefixes(255) + "x"));
        const ASTNode* innermost = nullptr;
        CHECK(prefixChainLength(returnedValue(program), innermost) == 255);
        // The 256th prefix operator is the 128th `!`.
        checkSyntaxErrorWithMessage(inMain("return " + alternatingPrefixes(256) + "x"),
                                    TokenKind::Bang, 128, kNestingLimitMessage);
    }
    SECTION("in the exponent of **, 254 unary minus are accepted and the 255th fails") {
        [[maybe_unused]] const Program program =
            parseSource(inMain("return 2 ** " + repeated("- ", 254) + "x"));
        checkSyntaxErrorWithMessage(inMain("return 2 ** " + repeated("- ", 255) + "x"),
                                    TokenKind::Minus, 255, kNestingLimitMessage);
    }
}

TEST_CASE("T4-NEG-N-2 100,000 unary minus fail at the limit without a stack overflow") {
    constexpr std::size_t kOperators = 100'000;
    SECTION("function body") {
        checkSyntaxErrorWithMessage(inMain("return " + repeated("- ", kOperators) + "x"),
                                    TokenKind::Minus, 256, kNestingLimitMessage);
    }
    SECTION("module-level initializer") {
        checkSyntaxErrorWithMessage("const C: Integer = " + repeated("- ", kOperators) + "1" +
                                        std::string(kGroupTrailingMain),
                                    TokenKind::Minus, 257, kNestingLimitMessage);
    }
    SECTION("alternating - and !") {
        checkSyntaxErrorWithMessage(inMain("return " + alternatingPrefixes(kOperators) + "x"),
                                    TokenKind::Bang, 128, kNestingLimitMessage);
    }
}

TEST_CASE("T4-NEG-N-3 a unary minus over a deep call is bounded by tree height") {
    SECTION("-(200 calls) + 54 x 1 is accepted; with 55 the 55th + fails") {
        // Block level 1 + unary minus 1 + 200 calls + 54 `+` = 256.
        const std::string calls = nestedCalls(200, "a");
        const Program program = parseSource(inMain("return -" + calls + repeated(" + 1", 54)));
        CHECK(returnedValue(program).kind() == NodeKind::BinaryExpr);
        checkSyntaxErrorWithMessage(inMain("return -" + calls + repeated(" + 1", 55)),
                                    TokenKind::Plus, 55, kNestingLimitMessage);
    }
    SECTION("a unary minus over 254 calls is accepted; 255 fail at the 255th call's (") {
        // Token 1 of LeftParen is in the `function main():` header.
        const Program program = parseSource(inMain("return -" + nestedCalls(254, "a")));
        checkUnaryAt(returnedValue(program), UnaryOperator::Negate, SourceLocation{2, 12});
        checkSyntaxErrorWithMessage(inMain("return -" + nestedCalls(255, "a")),
                                    TokenKind::LeftParen, 256, kNestingLimitMessage);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 17: `floor` and `ceil` pseudo-calls (sections 4.7.1, 4.9, 4.11, 5.2; P3-T1; the
// parser parts of T4-FC-1 and T4-FC-3). Each parses to a NumericCall located at its keyword, as
// an expression and as a statement, and takes exactly one argument. Wrong arity is a syntax
// error at the keyword with `pseudo-call requires exactly one argument`; any use other than a
// call is a syntax error at the word. `ciel` is an ordinary identifier (DQ-6).
// ---------------------------------------------------------------------------------------------

namespace {

/// The two numeric pseudo-function keywords of plan 0004 section 4.9.
constexpr std::array<NumericKeywordCase, 2> kFloorCeilKeywords{{
    {"floor", TokenKind::KeywordFloor, NumericFunction::Floor},
    {"ceil", TokenKind::KeywordCeil, NumericFunction::Ceil},
}};

/// The plan 0004 section 5.2 arity message for one-argument pseudo-calls.
constexpr std::string_view kExactlyOneArgumentMessage = "pseudo-call requires exactly one argument";

} // namespace

TEST_CASE("Plan 0004 floor(2.7) and ceil(2.1) parse to NumericCall at the keyword") {
    SECTION("floor(2.7)") {
        const Program program = parseSource(inMain("return floor(2.7)"));
        const NumericCall& call = checkOneArgumentNumericCall(
            returnedValue(program), NumericFunction::Floor, SourceLocation{2, 12});
        checkFloatLiteral(call.firstArgument(), 2.7, SourceLocation{2, 18});
    }
    SECTION("ceil(2.1)") {
        const Program program = parseSource(inMain("return ceil(2.1)"));
        const NumericCall& call = checkOneArgumentNumericCall(
            returnedValue(program), NumericFunction::Ceil, SourceLocation{2, 12});
        checkFloatLiteral(call.firstArgument(), 2.1, SourceLocation{2, 17});
    }
    SECTION("a negative literal argument is one literal at its -") {
        const Program program = parseSource(inMain("return floor(-2.1)"));
        const NumericCall& call = checkOneArgumentNumericCall(
            returnedValue(program), NumericFunction::Floor, SourceLocation{2, 12});
        checkFloatLiteral(call.firstArgument(), -2.1, SourceLocation{2, 18});
    }
    SECTION("floor(10 / 3) has a Divide argument (T4-FC-1)") {
        const Program program = parseSource(inMain("return floor(10 / 3)"));
        const NumericCall& call = checkOneArgumentNumericCall(
            returnedValue(program), NumericFunction::Floor, SourceLocation{2, 12});
        const BinaryExpr& divide = checkBinaryAt(call.firstArgument(), BinaryOperator::Divide,
                                                 SourceLocation{2, 18}, SourceLocation{2, 21});
        checkIntegerLiteralAt(divide.left(), 10, SourceLocation{2, 18});
        checkIntegerLiteralAt(divide.right(), 3, SourceLocation{2, 23});
    }
    SECTION("arguments of any kind parse; their types are checked at runtime (DQ-5 b)") {
        for (const std::string_view argument :
             {"10", "null", "\"a\"", "true", "x", "f()", "-x", "(1.5)", "round(1.5)"}) {
            for (const NumericKeywordCase& keyword : kFloorCeilKeywords) {
                const std::string statement =
                    "return " + std::string(keyword.word) + "(" + std::string(argument) + ")";
                INFO("statement: " << statement);
                const Program program = parseSource(inMain(statement));
                const NumericCall& call = checkOneArgumentNumericCall(
                    returnedValue(program), keyword.function, SourceLocation{2, 12});
                const std::size_t argumentColumn =
                    argument == "(1.5)" ? 12 + keyword.word.size() + 2
                                        : 12 + keyword.word.size() + 1;
                CHECK(call.firstArgument().location() == SourceLocation{2, argumentColumn});
            }
        }
    }
}

TEST_CASE("Plan 0004 floor and ceil parse as statements and inside expressions") {
    SECTION("floor(1.5) and ceil(x) alone on a line are ExprStmt") {
        const Program program = parseSource("function main():\n    floor(1.5)\n    ceil(x)\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& first = nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt);
        const NumericCall& floor = checkOneArgumentNumericCall(
            first.expression(), NumericFunction::Floor, SourceLocation{2, 5});
        checkFloatLiteral(floor.firstArgument(), 1.5, SourceLocation{2, 11});
        const auto& second = nodeAs<ExprStmt>(statements[1].get(), NodeKind::ExprStmt);
        const NumericCall& ceil = checkOneArgumentNumericCall(
            second.expression(), NumericFunction::Ceil, SourceLocation{3, 5});
        checkIdentifier(ceil.firstArgument(), "x");
    }
    SECTION("inside typeof, echo, a let initializer, equality, and arithmetic") {
        const Program program = parseSource("function main():\n"
                                            "    echo(typeof(ceil(1.5)))\n"
                                            "    let i: Integer = floor(-2.5)\n"
                                            "    let b: Boolean = floor(x) == ceil(y)\n"
                                            "    i = ceil(z) + 1\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 4);

        const auto& echo = nodeAs<EchoCall>(
            nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt).expression(),
            NodeKind::EchoCall);
        const auto& typeOf = nodeAs<TypeofCall>(echo.argument(), NodeKind::TypeofCall);
        [[maybe_unused]] const NumericCall& inTypeof = checkOneArgumentNumericCall(
            typeOf.argument(), NumericFunction::Ceil, SourceLocation{2, 17});

        const auto& let = nodeAs<LetDecl>(statements[1].get(), NodeKind::LetDecl);
        REQUIRE(let.initializer() != nullptr);
        const NumericCall& initializer = checkOneArgumentNumericCall(
            *let.initializer(), NumericFunction::Floor, SourceLocation{3, 22});
        checkFloatLiteral(initializer.firstArgument(), -2.5, SourceLocation{3, 28});

        const auto& equality = nodeAs<BinaryExpr>(
            nodeAs<LetDecl>(statements[2].get(), NodeKind::LetDecl).initializer(),
            NodeKind::BinaryExpr);
        CHECK(equality.op() == BinaryOperator::Equal);
        [[maybe_unused]] const NumericCall& left = checkOneArgumentNumericCall(
            equality.left(), NumericFunction::Floor, SourceLocation{4, 22});
        [[maybe_unused]] const NumericCall& right = checkOneArgumentNumericCall(
            equality.right(), NumericFunction::Ceil, SourceLocation{4, 34});

        const auto& add = nodeAs<BinaryExpr>(
            nodeAs<AssignStmt>(statements[3].get(), NodeKind::AssignStmt).value(),
            NodeKind::BinaryExpr);
        CHECK(add.op() == BinaryOperator::Add);
        [[maybe_unused]] const NumericCall& operand = checkOneArgumentNumericCall(
            add.left(), NumericFunction::Ceil, SourceLocation{5, 9});
    }
    SECTION("nested numeric pseudo-calls") {
        const Program program = parseSource(inMain("return floor(ceil(round(1.5)))"));
        const NumericCall& outer = checkOneArgumentNumericCall(
            returnedValue(program), NumericFunction::Floor, SourceLocation{2, 12});
        const NumericCall& middle = checkOneArgumentNumericCall(
            outer.firstArgument(), NumericFunction::Ceil, SourceLocation{2, 18});
        [[maybe_unused]] const NumericCall& inner = checkOneArgumentNumericCall(
            middle.firstArgument(), NumericFunction::Round, SourceLocation{2, 23});
    }
    SECTION("a module-level initializer parses (the validator rejects it, DQ-12)") {
        const Program program =
            parseSource("const F: Integer = floor(1.5)\nfunction main():\n    pass\n");
        REQUIRE(program.size() == 2);
        const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        REQUIRE(constant.initializer() != nullptr);
        [[maybe_unused]] const NumericCall& call = checkOneArgumentNumericCall(
            *constant.initializer(), NumericFunction::Floor, SourceLocation{1, 20});
    }
}

TEST_CASE("T4-FC-3 floor and ceil without exactly one argument fail at the keyword") {
    for (const NumericKeywordCase& keyword : kFloorCeilKeywords) {
        const std::string word(keyword.word);
        for (const std::string& arguments :
             {std::string("()"), std::string("(1.5, 2)"), std::string("(1.5, 2.5)"),
              std::string("(1.5, 2, 3)"), std::string("(x, y)")}) {
            checkSyntaxErrorWithMessage(inMain(word + arguments), keyword.kind, 1,
                                        kExactlyOneArgumentMessage);
            checkSyntaxErrorWithMessage(inMain("return " + word + arguments), keyword.kind, 1,
                                        kExactlyOneArgumentMessage);
            checkSyntaxErrorWithMessage(inMain("return typeof(" + word + arguments + ")"),
                                        keyword.kind, 1, kExactlyOneArgumentMessage);
        }
    }
    SECTION("floor(), floor(1.5, 2), and ceil() as return values are at 2:12") {
        for (const std::string_view statement :
             {"return floor()", "return floor(1.5, 2)", "return ceil()"}) {
            INFO("statement: " << statement);
            const SyntaxFailure failure = requireValue(syntaxFailure(inMain(statement)));
            CHECK(failure.location == SourceLocation{2, 12});
            CHECK(failure.message == kExactlyOneArgumentMessage);
        }
    }
    SECTION("a trailing comma is the existing error at the )") {
        [[maybe_unused]] const SyntaxFailure floorFailure =
            checkSyntaxErrorAtToken(inMain("return floor(1.5,)"), TokenKind::RightParen, 2);
        [[maybe_unused]] const SyntaxFailure ceilFailure =
            checkSyntaxErrorAtToken(inMain("return ceil(1.5,)"), TokenKind::RightParen, 2);
    }
}

TEST_CASE("T4-FC-3 floor and ceil are syntax errors at the word except in a call") {
    SECTION("as a function, parameter, let, const, or symbol name") {
        for (const NumericKeywordCase& keyword : kFloorCeilKeywords) {
            const std::string w(keyword.word);
            struct PositionCase {
                std::string source;
                SourceLocation expected;
            };
            const std::array<PositionCase, 7> positions{{
                {"function " + w + "():\n    pass\n", SourceLocation{1, 10}},
                {"function f(" + w + ": Float):\n    pass\n", SourceLocation{1, 12}},
                {inMain("let " + w + ": Integer = 1"), SourceLocation{2, 9}},
                {inMain("const " + w + ": Integer = 1"), SourceLocation{2, 11}},
                {inMain("symbol " + w), SourceLocation{2, 12}},
                {"const " + w + ": Integer = 1\nfunction main():\n    pass\n",
                 SourceLocation{1, 7}},
                {"symbol " + w + "\nfunction main():\n    pass\n", SourceLocation{1, 8}},
            }};
            for (const PositionCase& position : positions) {
                INFO("source: " << position.source);
                const SyntaxFailure failure = requireValue(syntaxFailure(position.source));
                CHECK(failure.location == position.expected);
                CHECK(tokenLocation(position.source, keyword.kind, 1) == position.expected);
            }
        }
    }
    SECTION("not followed by (") {
        for (const NumericKeywordCase& keyword : kFloorCeilKeywords) {
            const std::string w(keyword.word);
            for (const std::string& statement :
                 {"return " + w, "typeof(" + w + ")", "return f(" + w + ")", w, w + " = 1",
                  "let x: Object = " + w, "return " + w + " == 1", "return !" + w,
                  "echo(" + w + ")", "return " + w + " + 1", "return -" + w,
                  "return round(" + w + ")"}) {
                [[maybe_unused]] const SyntaxFailure failure =
                    checkSyntaxErrorAtToken(inMain(statement), keyword.kind, 1);
            }
        }
    }
    SECTION("return floor and return ceil fail at 2:12") {
        for (const std::string_view statement : {"return floor", "return ceil"}) {
            INFO("statement: " << statement);
            const SyntaxFailure failure = requireValue(syntaxFailure(inMain(statement)));
            CHECK(failure.location == SourceLocation{2, 12});
        }
    }
    SECTION("ciel and other near words are valid names") {
        for (const std::string_view name : {"ciel", "Floor", "ceiling", "floor_", "_ceil"}) {
            INFO("name " << name);
            const std::string n(name);
            const Program program = parseSource("function " + n + "(" + n +
                                                ": Integer): Integer:\n    let x: Integer = " + n +
                                                "\n    return " + n + "(x)\n");
            REQUIRE(program.size() == 1);
            const std::shared_ptr<const FunctionDecl> declaration = asFunctionDecl(program[0]);
            REQUIRE(declaration != nullptr);
            CHECK(declaration->name() == name);
        }
    }
    SECTION("ciel(1.5) is an ordinary call (DQ-6)") {
        const Program program = parseSource(inMain("return ciel(1.5)"));
        const auto& call = nodeAs<CallExpr>(returnedValue(program), NodeKind::CallExpr);
        CHECK(call.location() == SourceLocation{2, 12});
        REQUIRE(call.arguments().size() == 1);
        checkFloatLiteral(*call.arguments()[0], 1.5, SourceLocation{2, 17});
    }
}

TEST_CASE("Plan 0004 floor and ceil argument lists count toward the nesting limit") {
    // The body is level 1; each argument list adds a level, so list 255 opens level 256 and
    // list 256 opens level 257. Token 1 of LeftParen is in the `function main():` header.
    SECTION("accepted: 255 nested floor and ceil lists") {
        const Program program = parseSource(
            inMain("return " + repeated("floor(ceil(", 127) + "floor(1.5" + repeated(")", 255)));
        const ASTNode* node = &returnedValue(program);
        std::size_t depth = 0;
        while (node->kind() == NodeKind::NumericCall) {
            const auto& call = static_cast<const NumericCall&>(*node);
            CHECK(call.function() ==
                  (depth % 2 == 0 ? NumericFunction::Floor : NumericFunction::Ceil));
            node = &call.firstArgument();
            ++depth;
        }
        CHECK(depth == 255);
    }
    SECTION("rejected at the ceil ( that opens level 257") {
        checkSyntaxErrorWithMessage(
            inMain("return " + repeated("floor(ceil(", 128) + "1.5" + repeated(")", 256)),
            TokenKind::LeftParen, 257, kNestingLimitMessage);
    }
    SECTION("rejected inside a statement-level floor") {
        checkSyntaxErrorWithMessage(inMain(repeated("floor(", 256) + "1.5" + repeated(")", 256)),
                                    TokenKind::LeftParen, 257, kNestingLimitMessage);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 18: the `intdiv` pseudo-call (sections 4.7.1, 4.10, 4.11, 5.2; P4-T1; the
// parser parts of T4-IDIV-4). It parses to a NumericCall located at its keyword whose first
// argument is the dividend and whose second argument is the divisor, as an expression and as a
// statement. Any argument count other than two is a syntax error at the keyword with
// `pseudo-call requires exactly two arguments`; any use other than a call is a syntax error at
// the word.
// ---------------------------------------------------------------------------------------------

namespace {

/// The plan 0004 section 5.2 arity message for `intdiv`.
constexpr std::string_view kExactlyTwoArgumentsMessage =
    "pseudo-call requires exactly two arguments";

/// Checks that @p node is an IntDiv NumericCall at @p location, and returns it.
const NumericCall& checkIntDivCall(const ASTNode& node, SourceLocation location) {
    return checkTwoArgumentNumericCall(node, NumericFunction::IntDiv, location);
}

} // namespace

TEST_CASE("Plan 0004 intdiv(10, 3) parses to NumericCall with dividend and divisor") {
    SECTION("intdiv(10, 3)") {
        const Program program = parseSource(inMain("return intdiv(10, 3)"));
        const NumericCall& call = checkIntDivCall(returnedValue(program), SourceLocation{2, 12});
        checkIntegerLiteralAt(call.firstArgument(), 10, SourceLocation{2, 19});
        REQUIRE(call.secondArgument() != nullptr);
        checkIntegerLiteralAt(*call.secondArgument(), 3, SourceLocation{2, 23});
    }
    SECTION("negative literal arguments are one literal each at their -") {
        const Program program = parseSource(inMain("return intdiv(-7, -2)"));
        const NumericCall& call = checkIntDivCall(returnedValue(program), SourceLocation{2, 12});
        checkIntegerLiteralAt(call.firstArgument(), -7, SourceLocation{2, 19});
        REQUIRE(call.secondArgument() != nullptr);
        checkIntegerLiteralAt(*call.secondArgument(), -2, SourceLocation{2, 23});
    }
    SECTION("INT64_MIN as the dividend is one literal") {
        const Program program = parseSource(inMain("return intdiv(-9223372036854775808, -1)"));
        const NumericCall& call = checkIntDivCall(returnedValue(program), SourceLocation{2, 12});
        checkIntegerLiteralAt(call.firstArgument(), std::numeric_limits<std::int64_t>::min(),
                              SourceLocation{2, 19});
        REQUIRE(call.secondArgument() != nullptr);
        checkIntegerLiteralAt(*call.secondArgument(), -1, SourceLocation{2, 41});
    }
    SECTION("arguments of any kind parse; their types are checked at runtime (DQ-5 b)") {
        for (const std::string_view arguments :
             {"10.0, 3", "10, 3.0", "10, null", "\"a\", 1", "true, x", "f(), g()", "-x, (y)",
              "1 + 2, 3 * 4", "round(1.5), floor(2.5)"}) {
            const std::string statement = "return intdiv(" + std::string(arguments) + ")";
            INFO("statement: " << statement);
            const Program program = parseSource(inMain(statement));
            const NumericCall& call =
                checkIntDivCall(returnedValue(program), SourceLocation{2, 12});
            CHECK(call.firstArgument().location().line == 2);
            REQUIRE(call.secondArgument() != nullptr);
            CHECK(call.secondArgument()->location().line == 2);
        }
    }
}

TEST_CASE("T4-IDIV-4 intdiv(7, 2) parses as a pseudo-call, not a name and a group") {
    SECTION("as a return value") {
        const Program program = parseSource(inMain("return intdiv(7, 2)"));
        const NumericCall& call = checkIntDivCall(returnedValue(program), SourceLocation{2, 12});
        checkIntegerLiteralAt(call.firstArgument(), 7, SourceLocation{2, 19});
        REQUIRE(call.secondArgument() != nullptr);
        checkIntegerLiteralAt(*call.secondArgument(), 2, SourceLocation{2, 22});
    }
    SECTION("as a statement") {
        const Program program = parseSource(inMain("intdiv(7, 2)"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const auto& statement = nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt);
        const NumericCall& call = checkIntDivCall(statement.expression(), SourceLocation{2, 5});
        checkIntegerLiteralAt(call.firstArgument(), 7, SourceLocation{2, 12});
    }
    SECTION("a grouped call is the same pseudo-call") {
        const Program program = parseSource(inMain("return (intdiv(7, 2))"));
        [[maybe_unused]] const NumericCall& call =
            checkIntDivCall(returnedValue(program), SourceLocation{2, 13});
    }
}

TEST_CASE("Plan 0004 intdiv parses as a statement and inside expressions") {
    SECTION("inside typeof, echo, a let initializer, equality, and arithmetic") {
        const Program program = parseSource("function main():\n"
                                            "    echo(typeof(intdiv(7, 2)))\n"
                                            "    let i: Integer = intdiv(a, b)\n"
                                            "    let e: Boolean = intdiv(a, b) == floor(c)\n"
                                            "    i = intdiv(x, y) + 1\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 4);

        const auto& echo = nodeAs<EchoCall>(
            nodeAs<ExprStmt>(statements[0].get(), NodeKind::ExprStmt).expression(),
            NodeKind::EchoCall);
        const auto& typeOf = nodeAs<TypeofCall>(echo.argument(), NodeKind::TypeofCall);
        [[maybe_unused]] const NumericCall& inTypeof =
            checkIntDivCall(typeOf.argument(), SourceLocation{2, 17});

        const auto& let = nodeAs<LetDecl>(statements[1].get(), NodeKind::LetDecl);
        REQUIRE(let.initializer() != nullptr);
        const NumericCall& initializer =
            checkIntDivCall(*let.initializer(), SourceLocation{3, 22});
        checkIdentifier(initializer.firstArgument(), "a");
        REQUIRE(initializer.secondArgument() != nullptr);
        checkIdentifier(*initializer.secondArgument(), "b");

        const auto& equality = nodeAs<BinaryExpr>(
            nodeAs<LetDecl>(statements[2].get(), NodeKind::LetDecl).initializer(),
            NodeKind::BinaryExpr);
        CHECK(equality.op() == BinaryOperator::Equal);
        [[maybe_unused]] const NumericCall& left =
            checkIntDivCall(equality.left(), SourceLocation{4, 22});
        [[maybe_unused]] const NumericCall& right = checkOneArgumentNumericCall(
            equality.right(), NumericFunction::Floor, SourceLocation{4, 38});

        const auto& add = nodeAs<BinaryExpr>(
            nodeAs<AssignStmt>(statements[3].get(), NodeKind::AssignStmt).value(),
            NodeKind::BinaryExpr);
        CHECK(add.op() == BinaryOperator::Add);
        [[maybe_unused]] const NumericCall& operand =
            checkIntDivCall(add.left(), SourceLocation{5, 9});
    }
    SECTION("nested numeric pseudo-calls") {
        const Program program = parseSource(inMain("return intdiv(intdiv(8, 2), round(1.5))"));
        const NumericCall& outer = checkIntDivCall(returnedValue(program), SourceLocation{2, 12});
        [[maybe_unused]] const NumericCall& inner =
            checkIntDivCall(outer.firstArgument(), SourceLocation{2, 19});
        REQUIRE(outer.secondArgument() != nullptr);
        [[maybe_unused]] const NumericCall& divisor = checkOneArgumentNumericCall(
            *outer.secondArgument(), NumericFunction::Round, SourceLocation{2, 33});
    }
    SECTION("a module-level initializer parses (the validator rejects it, DQ-12)") {
        const Program program =
            parseSource("const D: Integer = intdiv(1, 2)\nfunction main():\n    pass\n");
        REQUIRE(program.size() == 2);
        const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        REQUIRE(constant.initializer() != nullptr);
        [[maybe_unused]] const NumericCall& call =
            checkIntDivCall(*constant.initializer(), SourceLocation{1, 20});
    }
}

TEST_CASE("T4-IDIV-4 intdiv without exactly two arguments fails at the keyword") {
    for (const std::string_view arguments :
         {"()", "(1)", "(x)", "(10.0)", "(1, 2, 3)", "(1, 2, 3, 4)", "(f(1, 2))"}) {
        const std::string call = "intdiv" + std::string(arguments);
        INFO("call: " << call);
        checkSyntaxErrorWithMessage(inMain(call), TokenKind::KeywordIntdiv, 1,
                                    kExactlyTwoArgumentsMessage);
        checkSyntaxErrorWithMessage(inMain("return " + call), TokenKind::KeywordIntdiv, 1,
                                    kExactlyTwoArgumentsMessage);
        checkSyntaxErrorWithMessage(inMain("return typeof(" + call + ")"),
                                    TokenKind::KeywordIntdiv, 1, kExactlyTwoArgumentsMessage);
    }
    SECTION("intdiv(1) and intdiv(1, 2, 3) as return values are at 2:12") {
        for (const std::string_view statement :
             {"return intdiv(1)", "return intdiv(1, 2, 3)", "return intdiv()"}) {
            INFO("statement: " << statement);
            const SyntaxFailure failure = requireValue(syntaxFailure(inMain(statement)));
            CHECK(failure.location == SourceLocation{2, 12});
            CHECK(failure.message == kExactlyTwoArgumentsMessage);
        }
    }
    SECTION("a trailing comma is the existing error at the )") {
        [[maybe_unused]] const SyntaxFailure oneFailure =
            checkSyntaxErrorAtToken(inMain("return intdiv(1,)"), TokenKind::RightParen, 2);
        [[maybe_unused]] const SyntaxFailure twoFailure =
            checkSyntaxErrorAtToken(inMain("return intdiv(1, 2,)"), TokenKind::RightParen, 2);
    }
}

TEST_CASE("T4-IDIV-4 intdiv is a syntax error at the word except in a call") {
    SECTION("as a function, parameter, let, const, or symbol name") {
        const std::string w = "intdiv";
        struct PositionCase {
            std::string source;
            SourceLocation expected;
        };
        const std::array<PositionCase, 7> positions{{
            {"function " + w + "():\n    pass\n", SourceLocation{1, 10}},
            {"function f(" + w + ": Integer):\n    pass\n", SourceLocation{1, 12}},
            {inMain("let " + w + ": Integer = 1"), SourceLocation{2, 9}},
            {inMain("const " + w + ": Integer = 1"), SourceLocation{2, 11}},
            {inMain("symbol " + w), SourceLocation{2, 12}},
            {"const " + w + ": Integer = 1\nfunction main():\n    pass\n", SourceLocation{1, 7}},
            {"symbol " + w + "\nfunction main():\n    pass\n", SourceLocation{1, 8}},
        }};
        for (const PositionCase& position : positions) {
            INFO("source: " << position.source);
            const SyntaxFailure failure = requireValue(syntaxFailure(position.source));
            CHECK(failure.location == position.expected);
            CHECK(tokenLocation(position.source, TokenKind::KeywordIntdiv, 1) ==
                  position.expected);
        }
    }
    SECTION("not followed by (") {
        const std::string w = "intdiv";
        for (const std::string& statement :
             {"return " + w, "typeof(" + w + ")", "return f(" + w + ")", w, w + " = 1",
              "let x: Object = " + w, "return " + w + " == 1", "return !" + w,
              "echo(" + w + ")", "return " + w + " + 1", "return -" + w}) {
            [[maybe_unused]] const SyntaxFailure failure =
                checkSyntaxErrorAtToken(inMain(statement), TokenKind::KeywordIntdiv, 1);
        }
        for (const std::string& statement :
             {"return intdiv(" + w + ", 1)", "return intdiv(1, " + w + ")"}) {
            [[maybe_unused]] const SyntaxFailure failure =
                checkSyntaxErrorAtToken(inMain(statement), TokenKind::KeywordIntdiv, 2);
        }
    }
    SECTION("return intdiv fails at 2:12") {
        const SyntaxFailure failure =
            requireValue(syntaxFailure(inMain("return intdiv")));
        CHECK(failure.location == SourceLocation{2, 12});
    }
    SECTION("near words are valid names") {
        for (const std::string_view name :
             {"IntDiv", "int_div", "intdivide", "intdiv_", "_intdiv"}) {
            INFO("name " << name);
            const std::string n(name);
            const Program program = parseSource("function " + n + "(" + n +
                                                ": Integer): Integer:\n    let x: Integer = " + n +
                                                "\n    return " + n + "(x)\n");
            REQUIRE(program.size() == 1);
            const std::shared_ptr<const FunctionDecl> declaration = asFunctionDecl(program[0]);
            REQUIRE(declaration != nullptr);
            CHECK(declaration->name() == name);
        }
    }
}

TEST_CASE("Plan 0004 intdiv argument lists count toward the nesting limit") {
    // The body is level 1; each argument list adds a level, so list 255 opens level 256 and
    // list 256 opens level 257. Token 1 of LeftParen is in the `function main():` header.
    SECTION("accepted: 255 nested intdiv lists in the dividend") {
        const Program program =
            parseSource(inMain("return " + repeated("intdiv(", 255) + "1" + repeated(", 1)", 255)));
        const ASTNode* node = &returnedValue(program);
        std::size_t depth = 0;
        while (node->kind() == NodeKind::NumericCall) {
            const auto& call = static_cast<const NumericCall&>(*node);
            CHECK(call.function() == NumericFunction::IntDiv);
            CHECK(call.secondArgument() != nullptr);
            node = &call.firstArgument();
            ++depth;
        }
        CHECK(depth == 255);
    }
    SECTION("rejected at the ( that opens level 257") {
        checkSyntaxErrorWithMessage(
            inMain("return " + repeated("intdiv(", 256) + "1" + repeated(", 1)", 256)),
            TokenKind::LeftParen, 257, kNestingLimitMessage);
    }
    SECTION("rejected inside the divisor of a statement-level intdiv") {
        checkSyntaxErrorWithMessage(
            inMain(repeated("intdiv(1, ", 256) + "1" + repeated(")", 256)), TokenKind::LeftParen,
            257, kNestingLimitMessage);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 3: `bound` statements and suites (sections 4.3, 4.4, 4.8, 5.2; T5-PARSE-2,
// T5-PARSE-3, and T5-NEST-1 `bound` parts).
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0005 section 5.2 M3.
constexpr std::string_view kExpectedColonAfterBound = "expected : after bound";

/// Plan 0005 section 5.2 M4.
constexpr std::string_view kExpectedNewlineAfterColon = "expected newline after :";

/// `main` whose body is @p count `bound` suites, each nested in the one before it, with `pass`
/// as the innermost statement. The function body is nesting level 1, and suite k opens level
/// k + 1 at its `Indent` (token occurrence k + 1).
[[nodiscard]] std::string nestedBoundSuites(std::size_t count) {
    std::string source = "function main():\n";
    for (std::size_t level = 1; level != count + 1; ++level) {
        source += std::string(4 * level, ' ') + "bound:\n";
    }
    source += std::string(4 * (count + 1), ' ') + "pass\n";
    return source;
}

} // namespace

TEST_CASE("T5-PARSE-2 bound: produces a BoundStmt at bound holding its suite") {
    SECTION("a suite of two statements") {
        const Program program =
            parseSource("function main():\n    bound:\n        pass\n        pass\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const auto& bound = nodeAs<BoundStmt>(statements[0].get(), NodeKind::BoundStmt);
        CHECK(bound.location() == SourceLocation{2, 5});
        REQUIRE(bound.block().statements().size() == 2);
        CHECK(bound.block().statements()[0]->kind() == NodeKind::PassStmt);
        CHECK(bound.block().statements()[0]->location() == SourceLocation{3, 9});
        CHECK(bound.block().statements()[1]->location() == SourceLocation{4, 9});
    }
    SECTION("a statement after the suite belongs to the enclosing block") {
        const Program program = parseSource(
            "function main():\n    bound:\n        let a: Integer = 1\n    pass\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& bound = nodeAs<BoundStmt>(statements[0].get(), NodeKind::BoundStmt);
        REQUIRE(bound.block().statements().size() == 1);
        CHECK(bound.block().statements()[0]->kind() == NodeKind::LetDecl);
        CHECK(statements[1]->kind() == NodeKind::PassStmt);
        CHECK(statements[1]->location() == SourceLocation{4, 5});
    }
    SECTION("nested and sibling suites, with blank and comment-only lines") {
        const Program program = parseSource("function main():\n"
                                            "    bound:\n"
                                            "        bound:\n"
                                            "\n"
                                            "            // inner\n"
                                            "            pass\n"
                                            "    bound:\n"
                                            "        pass\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& outer = nodeAs<BoundStmt>(statements[0].get(), NodeKind::BoundStmt);
        REQUIRE(outer.block().statements().size() == 1);
        const auto& inner =
            nodeAs<BoundStmt>(outer.block().statements()[0].get(), NodeKind::BoundStmt);
        CHECK(inner.location() == SourceLocation{3, 9});
        REQUIRE(inner.block().statements().size() == 1);
        CHECK(inner.block().statements()[0]->location() == SourceLocation{6, 13});
        const auto& sibling = nodeAs<BoundStmt>(statements[1].get(), NodeKind::BoundStmt);
        CHECK(sibling.location() == SourceLocation{7, 5});
    }
}

TEST_CASE("T5-PARSE-3 malformed bound statements report the section 5.2 errors") {
    SECTION("bound with no : is M3 at the token after bound") {
        // Newline 1 ends the `function main():` header; Newline 2 ends the `bound` line.
        checkSyntaxErrorWithMessage(inMain("bound"), TokenKind::Newline, 2,
                                    kExpectedColonAfterBound);
        checkSyntaxErrorWithMessage("function main():\n    bound\n        pass\n",
                                    TokenKind::Newline, 2, kExpectedColonAfterBound);
        checkSyntaxErrorWithMessage(inMain("bound pass"), TokenKind::KeywordPass, 1,
                                    kExpectedColonAfterBound);
        checkSyntaxErrorWithMessage(inMain("bound = 1"), TokenKind::Assign, 1,
                                    kExpectedColonAfterBound);
    }
    SECTION("bound: pass is M4 at pass") {
        checkSyntaxErrorWithMessage(inMain("bound: pass"), TokenKind::KeywordPass, 1,
                                    kExpectedNewlineAfterColon);
    }
    SECTION("bound: with no indented block is expected indented block") {
        checkSyntaxErrorWithMessage("function main():\n    bound:\n    pass\n",
                                    TokenKind::KeywordPass, 1, "expected indented block");
    }
    SECTION("module-level bound: is the existing module-level error at bound") {
        checkSyntaxErrorWithMessage("bound:\n    pass\n" + std::string(kGroupTrailingMain),
                                    TokenKind::KeywordBound, 1, "invalid module item");
    }
}

TEST_CASE("T5-NEST-1 bound part: 255 nested bound suites parse and 256 do not") {
    SECTION("accepted: 255 nested suites") {
        const Program program = parseSource(nestedBoundSuites(255));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const ASTNode* node = statements[0].get();
        std::size_t depth = 0;
        while (node->kind() == NodeKind::BoundStmt) {
            const auto& bound = static_cast<const BoundStmt&>(*node);
            REQUIRE(bound.block().statements().size() == 1);
            node = bound.block().statements()[0].get();
            ++depth;
        }
        CHECK(depth == 255);
        CHECK(node->kind() == NodeKind::PassStmt);
    }
    SECTION("rejected at the Indent of the suite that would open level 257") {
        checkSyntaxErrorWithMessage(nestedBoundSuites(256), TokenKind::Indent, 257,
                                    kNestingLimitMessage);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 4: `if`, `elseif`, and `else` (sections 4.3, 4.6, 5.2, 6.1; T5-PARSE-1,
// T5-PARSE-3 `if` rows, T5-NEST-1 `if` part, T5-NEST-4, T5-NEST-5, T5-NEST-9 Part A).
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0005 section 5.2 M1.
constexpr std::string_view kExpectedColonAfterCondition = "expected : after condition";

/// Plan 0005 section 5.2 M2.
constexpr std::string_view kExpectedColonAfterElse = "expected : after else";

/// Plan 0005 section 5.2 M5.
constexpr std::string_view kElseifWithoutIf = "elseif without if";

/// Plan 0005 section 5.2 M6.
constexpr std::string_view kElseWithoutIf = "else without if";

/// The existing message for a missing operand or condition.
constexpr std::string_view kInvalidExpression = "invalid expression";

/// One `elseif b:` clause with a `pass` suite, at the indentation of an `if` in `main`.
constexpr std::string_view kElseifClause = "    elseif b:\n        pass\n";

/// `main` whose body is @p count `if b:` suites, each nested in the one before it, with `pass`
/// as the innermost statement. The function body is nesting level 1, and suite k opens level
/// k + 1 at its `Indent` (token occurrence k + 1).
[[nodiscard]] std::string nestedIfSuites(std::size_t count) {
    std::string source = "function main():\n";
    for (std::size_t level = 1; level != count + 1; ++level) {
        source += std::string(4 * level, ' ') + "if b:\n";
    }
    source += std::string(4 * (count + 1), ' ') + "pass\n";
    return source;
}

/// `main` whose body is one `if b:` with a `pass` suite, followed by @p elseifCount
/// kElseifClause clauses and then @p tail (a complete line sequence, possibly empty).
[[nodiscard]] std::string ifWithElseifClauses(std::size_t elseifCount, std::string_view tail) {
    return "function main():\n    if b:\n        pass\n" + repeated(kElseifClause, elseifCount) +
           std::string(tail);
}

/// `b` followed by @p operators ` == true` operators: a condition of expression height
/// @p operators + 1 whose k-th `==` opens nesting level (block level) + k.
[[nodiscard]] std::string equalityChainCondition(std::size_t operators) {
    return "b" + repeated(" == true", operators);
}

/// The IfStmt that is the only statement of `main`, the only item of @p program.
[[nodiscard]] const IfStmt& onlyIfStatement(const Program& program) {
    const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
    REQUIRE(statements.size() == 1);
    return nodeAs<IfStmt>(statements[0].get(), NodeKind::IfStmt);
}

/// Checks that clause @p index of @p statement has an Identifier condition named @p name at
/// @p conditionLocation and a block of one `pass` at @p blockLocation.
void checkPassClause(const IfStmt& statement, std::size_t index, std::string_view name,
                     SourceLocation conditionLocation, SourceLocation blockLocation) {
    INFO("clause " << index);
    REQUIRE(index < statement.clauses().size());
    const IfClause& clause = statement.clauses()[index];
    REQUIRE(clause.condition != nullptr);
    REQUIRE(clause.block != nullptr);
    checkIdentifier(*clause.condition, name);
    CHECK(clause.condition->location() == conditionLocation);
    CHECK(clause.block->location() == blockLocation);
    REQUIRE(clause.block->statements().size() == 1);
    CHECK(clause.block->statements()[0]->kind() == NodeKind::PassStmt);
}

} // namespace

TEST_CASE("T5-PARSE-1 if, elseif, and else produce an IfStmt with its clauses and locations") {
    SECTION("if with no elseif and no else") {
        const Program program = parseSource("function main():\n    if a:\n        pass\n");
        const IfStmt& statement = onlyIfStatement(program);
        CHECK(statement.location() == SourceLocation{2, 5});
        REQUIRE(statement.clauses().size() == 1);
        checkPassClause(statement, 0, "a", SourceLocation{2, 8}, SourceLocation{3, 9});
        CHECK(statement.elseBlock() == nullptr);
    }
    SECTION("if with no elseif and an else") {
        const Program program = parseSource(
            "function main():\n    if a:\n        pass\n    else:\n        pass\n");
        const IfStmt& statement = onlyIfStatement(program);
        CHECK(statement.location() == SourceLocation{2, 5});
        REQUIRE(statement.clauses().size() == 1);
        checkPassClause(statement, 0, "a", SourceLocation{2, 8}, SourceLocation{3, 9});
        REQUIRE(statement.elseBlock() != nullptr);
        CHECK(statement.elseBlock()->location() == SourceLocation{5, 9});
        REQUIRE(statement.elseBlock()->statements().size() == 1);
        CHECK(statement.elseBlock()->statements()[0]->kind() == NodeKind::PassStmt);
    }
    SECTION("if with one elseif and no else") {
        const Program program = parseSource("function main():\n    if a:\n        pass\n"
                                            "    elseif b:\n        pass\n");
        const IfStmt& statement = onlyIfStatement(program);
        REQUIRE(statement.clauses().size() == 2);
        checkPassClause(statement, 0, "a", SourceLocation{2, 8}, SourceLocation{3, 9});
        checkPassClause(statement, 1, "b", SourceLocation{4, 12}, SourceLocation{5, 9});
        CHECK(statement.elseBlock() == nullptr);
    }
    SECTION("if with one elseif and an else") {
        const Program program = parseSource("function main():\n    if a:\n        pass\n"
                                            "    elseif b:\n        pass\n"
                                            "    else:\n        pass\n");
        const IfStmt& statement = onlyIfStatement(program);
        REQUIRE(statement.clauses().size() == 2);
        checkPassClause(statement, 0, "a", SourceLocation{2, 8}, SourceLocation{3, 9});
        checkPassClause(statement, 1, "b", SourceLocation{4, 12}, SourceLocation{5, 9});
        REQUIRE(statement.elseBlock() != nullptr);
        CHECK(statement.elseBlock()->location() == SourceLocation{7, 9});
    }
    SECTION("if with three elseif clauses, with and without else") {
        const std::string clauses = "function main():\n    if a:\n        pass\n"
                                    "    elseif b:\n        pass\n"
                                    "    elseif c:\n        pass\n"
                                    "    elseif d:\n        pass\n";
        for (const bool withElse : {false, true}) {
            INFO("with else: " << withElse);
            const Program program =
                parseSource(withElse ? clauses + "    else:\n        pass\n" : clauses);
            const IfStmt& statement = onlyIfStatement(program);
            CHECK(statement.location() == SourceLocation{2, 5});
            REQUIRE(statement.clauses().size() == 4);
            checkPassClause(statement, 0, "a", SourceLocation{2, 8}, SourceLocation{3, 9});
            checkPassClause(statement, 1, "b", SourceLocation{4, 12}, SourceLocation{5, 9});
            checkPassClause(statement, 2, "c", SourceLocation{6, 12}, SourceLocation{7, 9});
            checkPassClause(statement, 3, "d", SourceLocation{8, 12}, SourceLocation{9, 9});
            if (withElse) {
                REQUIRE(statement.elseBlock() != nullptr);
                CHECK(statement.elseBlock()->location() == SourceLocation{11, 9});
            } else {
                CHECK(statement.elseBlock() == nullptr);
            }
        }
    }
    SECTION("a suite of several statements, with blank and comment-only lines") {
        const Program program = parseSource("function main():\n"
                                            "    if a:\n"
                                            "        pass\n"
                                            "\n"
                                            "        // still the if suite\n"
                                            "        let x: Integer = 1\n"
                                            "    else:\n"
                                            "        pass\n");
        const IfStmt& statement = onlyIfStatement(program);
        REQUIRE(statement.clauses().size() == 1);
        const Block& block = *statement.clauses()[0].block;
        REQUIRE(block.statements().size() == 2);
        CHECK(block.statements()[1]->kind() == NodeKind::LetDecl);
        CHECK(block.statements()[1]->location() == SourceLocation{6, 9});
        REQUIRE(statement.elseBlock() != nullptr);
        CHECK(statement.elseBlock()->location() == SourceLocation{8, 9});
    }
    SECTION("an else at the outer indentation after a nested if belongs to the outer if") {
        const Program program = parseSource("function main():\n"
                                            "    if a:\n"
                                            "        if b:\n"
                                            "            pass\n"
                                            "    else:\n"
                                            "        pass\n");
        const IfStmt& outer = onlyIfStatement(program);
        REQUIRE(outer.clauses().size() == 1);
        REQUIRE(outer.elseBlock() != nullptr);
        CHECK(outer.elseBlock()->location() == SourceLocation{6, 9});
        const Block& outerBlock = *outer.clauses()[0].block;
        REQUIRE(outerBlock.statements().size() == 1);
        const auto& inner = nodeAs<IfStmt>(outerBlock.statements()[0].get(), NodeKind::IfStmt);
        CHECK(inner.location() == SourceLocation{3, 9});
        REQUIRE(inner.clauses().size() == 1);
        CHECK(inner.elseBlock() == nullptr);
    }
    SECTION("an else at the inner indentation belongs to the nested if") {
        const Program program = parseSource("function main():\n"
                                            "    if a:\n"
                                            "        if b:\n"
                                            "            pass\n"
                                            "        elseif c:\n"
                                            "            pass\n"
                                            "        else:\n"
                                            "            pass\n");
        const IfStmt& outer = onlyIfStatement(program);
        REQUIRE(outer.clauses().size() == 1);
        CHECK(outer.elseBlock() == nullptr);
        const Block& outerBlock = *outer.clauses()[0].block;
        REQUIRE(outerBlock.statements().size() == 1);
        const auto& inner = nodeAs<IfStmt>(outerBlock.statements()[0].get(), NodeKind::IfStmt);
        REQUIRE(inner.clauses().size() == 2);
        checkPassClause(inner, 1, "c", SourceLocation{5, 16}, SourceLocation{6, 13});
        REQUIRE(inner.elseBlock() != nullptr);
        CHECK(inner.elseBlock()->location() == SourceLocation{8, 13});
    }
    SECTION("a statement after the if statement belongs to the enclosing block") {
        const Program program = parseSource("function main():\n"
                                            "    if a:\n"
                                            "        pass\n"
                                            "    else:\n"
                                            "        pass\n"
                                            "    if b:\n"
                                            "        pass\n"
                                            "    pass\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 3);
        const auto& first = nodeAs<IfStmt>(statements[0].get(), NodeKind::IfStmt);
        CHECK(first.elseBlock() != nullptr);
        const auto& second = nodeAs<IfStmt>(statements[1].get(), NodeKind::IfStmt);
        CHECK(second.location() == SourceLocation{6, 5});
        CHECK(second.elseBlock() == nullptr);
        CHECK(statements[2]->kind() == NodeKind::PassStmt);
        CHECK(statements[2]->location() == SourceLocation{8, 5});
    }
    SECTION("the condition may be any expression, located at its first byte") {
        const Program program =
            parseSource("function main():\n    if !a:\n        pass\n"
                        "    elseif n == 1:\n        pass\n");
        const IfStmt& statement = onlyIfStatement(program);
        REQUIRE(statement.clauses().size() == 2);
        const ASTNode& first = *statement.clauses()[0].condition;
        CHECK(first.kind() == NodeKind::UnaryExpr);
        CHECK(first.location() == SourceLocation{2, 8});
        const ASTNode& second = *statement.clauses()[1].condition;
        CHECK(second.kind() == NodeKind::BinaryExpr);
        CHECK(second.location() == SourceLocation{4, 12});
    }
}

TEST_CASE("T5-PARSE-3 malformed if statements report the section 5.2 errors") {
    SECTION("if: with no condition is invalid expression at the :") {
        // Colon 1 ends the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("if:"), TokenKind::Colon, 2, kInvalidExpression);
    }
    SECTION("a condition not followed by : is M1 at the token where : is expected") {
        // Newline 1 ends the `function main():` header; Newline 2 ends the `if c` line.
        checkSyntaxErrorWithMessage(inMain("if c"), TokenKind::Newline, 2,
                                    kExpectedColonAfterCondition);
        checkSyntaxErrorWithMessage("function main():\n    if c\n        pass\n",
                                    TokenKind::Newline, 2, kExpectedColonAfterCondition);
        checkSyntaxErrorWithMessage(inMain("if c pass"), TokenKind::KeywordPass, 1,
                                    kExpectedColonAfterCondition);
    }
    SECTION("if c: pass is M4 at pass") {
        checkSyntaxErrorWithMessage(inMain("if c: pass"), TokenKind::KeywordPass, 1,
                                    "expected newline after :");
    }
    SECTION("if c: with no indented block is expected indented block") {
        checkSyntaxErrorWithMessage("function main():\n    if c:\n    pass\n",
                                    TokenKind::KeywordPass, 1, "expected indented block");
    }
    SECTION("else: with no if before it is M6 at else") {
        checkSyntaxErrorWithMessage(inMain("else:\n        pass"), TokenKind::KeywordElse, 1,
                                    kElseWithoutIf);
        checkSyntaxErrorWithMessage("function main():\n    pass\n    else:\n        pass\n",
                                    TokenKind::KeywordElse, 1, kElseWithoutIf);
        checkSyntaxErrorWithMessage(
            "function main():\n    bound:\n        pass\n    else:\n        pass\n",
            TokenKind::KeywordElse, 1, kElseWithoutIf);
    }
    SECTION("an else or elseif inside the suite it would continue is M6 or M5") {
        checkSyntaxErrorWithMessage(
            "function main():\n    if a:\n        pass\n        else:\n            pass\n",
            TokenKind::KeywordElse, 1, kElseWithoutIf);
        checkSyntaxErrorWithMessage(
            "function main():\n    if a:\n        pass\n        elseif b:\n            pass\n",
            TokenKind::KeywordElseif, 1, kElseifWithoutIf);
    }
    SECTION("elseif with no if before it is M5 at elseif") {
        checkSyntaxErrorWithMessage(inMain("elseif c:\n        pass"), TokenKind::KeywordElseif,
                                    1, kElseifWithoutIf);
    }
    SECTION("elseif c: after an else suite is M5 at elseif") {
        checkSyntaxErrorWithMessage("function main():\n    if a:\n        pass\n"
                                    "    else:\n        pass\n"
                                    "    elseif c:\n        pass\n",
                                    TokenKind::KeywordElseif, 1, kElseifWithoutIf);
    }
    SECTION("a second else after an else suite is M6 at the second else") {
        checkSyntaxErrorWithMessage("function main():\n    if a:\n        pass\n"
                                    "    else:\n        pass\n"
                                    "    else:\n        pass\n",
                                    TokenKind::KeywordElse, 2, kElseWithoutIf);
    }
    SECTION("else if c: is M2 at the if") {
        checkSyntaxErrorWithMessage("function main():\n    if a:\n        pass\n"
                                    "    else if c:\n        pass\n",
                                    TokenKind::KeywordIf, 2, kExpectedColonAfterElse);
    }
    SECTION("else at end of line is M2 at the newline") {
        // Newlines: 1 header, 2 `if a:`, 3 `pass`, 4 `else`.
        checkSyntaxErrorWithMessage("function main():\n    if a:\n        pass\n"
                                    "    else\n        pass\n",
                                    TokenKind::Newline, 4, kExpectedColonAfterElse);
    }
    SECTION("else: pass is M4 at pass") {
        checkSyntaxErrorWithMessage("function main():\n    if a:\n        pass\n    else: pass\n",
                                    TokenKind::KeywordPass, 2, "expected newline after :");
    }
    SECTION("elseif with no condition or no : reports invalid expression or M1") {
        // Colons: 1 header, 2 `if a:`, 3 `elseif:`.
        checkSyntaxErrorWithMessage(
            "function main():\n    if a:\n        pass\n    elseif:\n        pass\n",
            TokenKind::Colon, 3, kInvalidExpression);
        // Newlines: 1 header, 2 `if a:`, 3 `pass`, 4 `elseif c`.
        checkSyntaxErrorWithMessage(
            "function main():\n    if a:\n        pass\n    elseif c\n        pass\n",
            TokenKind::Newline, 4, kExpectedColonAfterCondition);
    }
    SECTION("module-level if, elseif, and else are the existing module-level error") {
        checkSyntaxErrorWithMessage("if a:\n    pass\n" + std::string(kGroupTrailingMain),
                                    TokenKind::KeywordIf, 1, "invalid module item");
        checkSyntaxErrorWithMessage("elseif a:\n    pass\n" + std::string(kGroupTrailingMain),
                                    TokenKind::KeywordElseif, 1, "invalid module item");
        checkSyntaxErrorWithMessage("else:\n    pass\n" + std::string(kGroupTrailingMain),
                                    TokenKind::KeywordElse, 1, "invalid module item");
    }
}

TEST_CASE("T5-NEST-1 if part: 255 nested if suites parse and 256 do not") {
    SECTION("accepted: 255 nested suites") {
        const Program program = parseSource(nestedIfSuites(255));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const ASTNode* node = statements[0].get();
        std::size_t depth = 0;
        while (node->kind() == NodeKind::IfStmt) {
            const auto& statement = static_cast<const IfStmt&>(*node);
            REQUIRE(statement.clauses().size() == 1);
            REQUIRE(statement.clauses()[0].block->statements().size() == 1);
            node = statement.clauses()[0].block->statements()[0].get();
            ++depth;
        }
        CHECK(depth == 255);
        CHECK(node->kind() == NodeKind::PassStmt);
    }
    SECTION("rejected at the Indent of the suite that would open level 257") {
        checkSyntaxErrorWithMessage(nestedIfSuites(256), TokenKind::Indent, 257,
                                    kNestingLimitMessage);
    }
}

TEST_CASE("T5-NEST-4 if and elseif conditions count with the block level of the if statement") {
    SECTION("an if condition at block level 1: height 256 is accepted, 257 is not") {
        [[maybe_unused]] const Program program = parseSource(
            "function main():\n    if " + equalityChainCondition(255) + ":\n        pass\n");
        checkSyntaxErrorWithMessage(
            "function main():\n    if " + equalityChainCondition(256) + ":\n        pass\n",
            TokenKind::EqualEqual, 256, kNestingLimitMessage);
    }
    SECTION("an elseif condition after an if suite at block level 1: the same limit") {
        [[maybe_unused]] const Program program = parseSource(
            ifWithElseifClauses(0, "    elseif " + equalityChainCondition(255) +
                                       ":\n        pass\n"));
        checkSyntaxErrorWithMessage(
            ifWithElseifClauses(0, "    elseif " + equalityChainCondition(256) +
                                       ":\n        pass\n"),
            TokenKind::EqualEqual, 256, kNestingLimitMessage);
    }
    SECTION("conditions at block level 3 (inside two bound suites): height 254 is accepted") {
        const std::string prefix = "function main():\n    bound:\n        bound:\n";
        [[maybe_unused]] const Program ifProgram =
            parseSource(prefix + "            if " + equalityChainCondition(253) +
                        ":\n                pass\n");
        checkSyntaxErrorWithMessage(prefix + "            if " + equalityChainCondition(254) +
                                        ":\n                pass\n",
                                    TokenKind::EqualEqual, 254, kNestingLimitMessage);
        const std::string ifSuite = prefix + "            if b:\n                pass\n";
        [[maybe_unused]] const Program elseifProgram =
            parseSource(ifSuite + "            elseif " + equalityChainCondition(253) +
                        ":\n                pass\n");
        checkSyntaxErrorWithMessage(ifSuite + "            elseif " +
                                        equalityChainCondition(254) + ":\n                pass\n",
                                    TokenKind::EqualEqual, 254, kNestingLimitMessage);
    }
}

TEST_CASE("T5-NEST-5 parse: an if with 100,000 elseif clauses and an else") {
    constexpr std::size_t kElseifCount = 100'000;
    const Program program =
        parseSource(ifWithElseifClauses(kElseifCount, "    else:\n        pass\n"));
    const IfStmt& statement = onlyIfStatement(program);
    REQUIRE(statement.clauses().size() == kElseifCount + 1);
    const IfClause& last = statement.clauses().back();
    REQUIRE(last.condition != nullptr);
    checkIdentifier(*last.condition, "b");
    CHECK(last.condition->location() == SourceLocation{2 * (kElseifCount + 1), 12});
    REQUIRE(statement.elseBlock() != nullptr);
    CHECK(statement.elseBlock()->location() == SourceLocation{2 * (kElseifCount + 2) + 1, 9});
}

TEST_CASE("T5-NEST-9 Part A: 100,000 elseif clauses ending elseif : report invalid expression") {
    // Colons: 1 header, 2 `if b:`, 3 to 100,001 the 99,999 `elseif b:`, 100,002 `elseif :`.
    checkSyntaxErrorWithMessage(ifWithElseifClauses(99'999, "    elseif :\n        pass\n"),
                                TokenKind::Colon, 100'002, kInvalidExpression);
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 5: `while` (sections 4.3, 4.7, 4.14, 5.2, 6.1; T5-PARSE-2 and T5-PARSE-3
// `while` parts, T5-NEST-1 `while` part and the mix, T5-NEST-4 `while` part, T5-NEST-9 Part A).
// ---------------------------------------------------------------------------------------------

namespace {

/// `main` whose body is @p count `while b:` suites, each nested in the one before it, with
/// `pass` as the innermost statement. The function body is nesting level 1, and suite k opens
/// level k + 1 at its `Indent` (token occurrence k + 1).
[[nodiscard]] std::string nestedWhileSuites(std::size_t count) {
    std::string source = "function main():\n";
    for (std::size_t level = 1; level != count + 1; ++level) {
        source += std::string(4 * level, ' ') + "while b:\n";
    }
    source += std::string(4 * (count + 1), ' ') + "pass\n";
    return source;
}

/// The header of suite @p level (1-based) of a chain that cycles `if b:`, `while b:`, and
/// `bound:` from the outermost suite inward.
[[nodiscard]] std::string_view cyclingSuiteHeader(std::size_t level) {
    if (level % 3 == 1) {
        return "if b:";
    }
    if (level % 3 == 2) {
        return "while b:";
    }
    return "bound:";
}

/// `main` whose body is @p count suites that cycle `if b:`, `while b:`, and `bound:`, each
/// nested in the one before it, with @p innermost as the only line of the innermost suite. The
/// function body is nesting level 1, suite k opens level k + 1 at its `Indent` (token
/// occurrence k + 1), and suite k's header ends with Newline occurrence k + 1.
[[nodiscard]] std::string nestedCyclingSuites(std::size_t count, std::string_view innermost) {
    std::string source = "function main():\n";
    for (std::size_t level = 1; level != count + 1; ++level) {
        source += std::string(4 * level, ' ') + std::string(cyclingSuiteHeader(level)) + "\n";
    }
    source += std::string(4 * (count + 1), ' ') + std::string(innermost) + "\n";
    return source;
}

/// The WhileStmt that is the only statement of `main`, the only item of @p program.
[[nodiscard]] const WhileStmt& onlyWhileStatement(const Program& program) {
    const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
    REQUIRE(statements.size() == 1);
    return nodeAs<WhileStmt>(statements[0].get(), NodeKind::WhileStmt);
}

} // namespace

TEST_CASE("T5-PARSE-2 while c: and while (c): produce the same WhileStmt apart from locations") {
    const Program bare =
        parseSource("function main():\n    while c:\n        pass\n        pass\n");
    const Program grouped =
        parseSource("function main():\n    while (c):\n        pass\n        pass\n");
    const WhileStmt& bareStatement = onlyWhileStatement(bare);
    const WhileStmt& groupedStatement = onlyWhileStatement(grouped);

    CHECK(bareStatement.location() == SourceLocation{2, 5});
    CHECK(groupedStatement.location() == SourceLocation{2, 5});
    checkIdentifier(bareStatement.condition(), "c");
    checkIdentifier(groupedStatement.condition(), "c");
    CHECK(bareStatement.condition().location() == SourceLocation{2, 11});
    CHECK(groupedStatement.condition().location() == SourceLocation{2, 12});

    for (const WhileStmt* statement : {&bareStatement, &groupedStatement}) {
        CHECK(statement->block().location() == SourceLocation{3, 9});
        REQUIRE(statement->block().statements().size() == 2);
        CHECK(statement->block().statements()[0]->kind() == NodeKind::PassStmt);
        CHECK(statement->block().statements()[0]->location() == SourceLocation{3, 9});
        CHECK(statement->block().statements()[1]->kind() == NodeKind::PassStmt);
        CHECK(statement->block().statements()[1]->location() == SourceLocation{4, 9});
    }

    SECTION("a statement after the suite belongs to the enclosing block") {
        const Program program = parseSource(
            "function main():\n    while c:\n        let a: Integer = 1\n    pass\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& statement = nodeAs<WhileStmt>(statements[0].get(), NodeKind::WhileStmt);
        REQUIRE(statement.block().statements().size() == 1);
        CHECK(statement.block().statements()[0]->kind() == NodeKind::LetDecl);
        CHECK(statements[1]->kind() == NodeKind::PassStmt);
        CHECK(statements[1]->location() == SourceLocation{4, 5});
    }
    SECTION("a compound condition is located at its first byte") {
        const Program program =
            parseSource("function main():\n    while c != d:\n        pass\n");
        const WhileStmt& statement = onlyWhileStatement(program);
        CHECK(statement.condition().kind() == NodeKind::BinaryExpr);
        CHECK(statement.condition().location() == SourceLocation{2, 11});
    }
}

TEST_CASE("T5-PARSE-3 malformed while statements report the section 5.2 errors") {
    SECTION("while at end of line is invalid expression at the newline") {
        // Newline 1 ends the `function main():` header; Newline 2 ends the `while` line.
        checkSyntaxErrorWithMessage(inMain("while"), TokenKind::Newline, 2, kInvalidExpression);
        checkSyntaxErrorWithMessage("function main():\n    while\n        pass\n",
                                    TokenKind::Newline, 2, kInvalidExpression);
    }
    SECTION("while: with no condition is invalid expression at the :") {
        // Colon 1 ends the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("while:"), TokenKind::Colon, 2, kInvalidExpression);
    }
    SECTION("a condition not followed by : is M1 at the token where : is expected") {
        checkSyntaxErrorWithMessage(inMain("while c"), TokenKind::Newline, 2,
                                    kExpectedColonAfterCondition);
        checkSyntaxErrorWithMessage("function main():\n    while c\n        pass\n",
                                    TokenKind::Newline, 2, kExpectedColonAfterCondition);
        checkSyntaxErrorWithMessage(inMain("while c pass"), TokenKind::KeywordPass, 1,
                                    kExpectedColonAfterCondition);
    }
    SECTION("while c: pass is M4 at pass") {
        checkSyntaxErrorWithMessage(inMain("while c: pass"), TokenKind::KeywordPass, 1,
                                    "expected newline after :");
    }
    SECTION("while c: with no indented block is expected indented block") {
        checkSyntaxErrorWithMessage("function main():\n    while c:\n    pass\n",
                                    TokenKind::KeywordPass, 1, "expected indented block");
    }
    SECTION("module-level while is the existing module-level error at while") {
        checkSyntaxErrorWithMessage("while a:\n    pass\n" + std::string(kGroupTrailingMain),
                                    TokenKind::KeywordWhile, 1, "invalid module item");
        checkSyntaxErrorWithMessage("while\n" + std::string(kGroupTrailingMain),
                                    TokenKind::KeywordWhile, 1, "invalid module item");
    }
}

TEST_CASE("T5-NEST-1 while part: 255 nested while suites parse and 256 do not") {
    SECTION("accepted: 255 nested suites") {
        const Program program = parseSource(nestedWhileSuites(255));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const ASTNode* node = statements[0].get();
        std::size_t depth = 0;
        while (node->kind() == NodeKind::WhileStmt) {
            const auto& statement = static_cast<const WhileStmt&>(*node);
            REQUIRE(statement.block().statements().size() == 1);
            node = statement.block().statements()[0].get();
            ++depth;
        }
        CHECK(depth == 255);
        CHECK(node->kind() == NodeKind::PassStmt);
    }
    SECTION("rejected at the Indent of the suite that would open level 257") {
        checkSyntaxErrorWithMessage(nestedWhileSuites(256), TokenKind::Indent, 257,
                                    kNestingLimitMessage);
    }
}

TEST_CASE("T5-NEST-1 mix: 255 nested suites cycling if, while, and bound parse and 256 do not") {
    SECTION("accepted: 255 nested suites in the cycling order") {
        const Program program = parseSource(nestedCyclingSuites(255, "pass"));
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 1);
        const ASTNode* node = statements[0].get();
        std::size_t depth = 0;
        while (node->kind() != NodeKind::PassStmt) {
            ++depth;
            INFO("suite " << depth);
            const Block* block = nullptr;
            if (depth % 3 == 1) {
                REQUIRE(node->kind() == NodeKind::IfStmt);
                const auto& statement = static_cast<const IfStmt&>(*node);
                REQUIRE(statement.clauses().size() == 1);
                CHECK(statement.elseBlock() == nullptr);
                block = statement.clauses()[0].block.get();
            } else if (depth % 3 == 2) {
                REQUIRE(node->kind() == NodeKind::WhileStmt);
                block = &static_cast<const WhileStmt&>(*node).block();
            } else {
                REQUIRE(node->kind() == NodeKind::BoundStmt);
                block = &static_cast<const BoundStmt&>(*node).block();
            }
            REQUIRE(block != nullptr);
            REQUIRE(block->statements().size() == 1);
            node = block->statements()[0].get();
        }
        CHECK(depth == 255);
    }
    SECTION("rejected at the Indent of the suite that would open level 257") {
        checkSyntaxErrorWithMessage(nestedCyclingSuites(256, "pass"), TokenKind::Indent, 257,
                                    kNestingLimitMessage);
    }
}

TEST_CASE("T5-NEST-4 while conditions count with the block level of the while statement") {
    SECTION("a while condition at block level 1: height 256 is accepted, 257 is not") {
        [[maybe_unused]] const Program program = parseSource(
            "function main():\n    while " + equalityChainCondition(255) + ":\n        pass\n");
        checkSyntaxErrorWithMessage(
            "function main():\n    while " + equalityChainCondition(256) + ":\n        pass\n",
            TokenKind::EqualEqual, 256, kNestingLimitMessage);
    }
    SECTION("a while condition at block level 3 (inside two while suites): height 254") {
        const std::string prefix = "function main():\n    while b:\n        while b:\n";
        [[maybe_unused]] const Program program =
            parseSource(prefix + "            while " + equalityChainCondition(253) +
                        ":\n                pass\n");
        checkSyntaxErrorWithMessage(prefix + "            while " + equalityChainCondition(254) +
                                        ":\n                pass\n",
                                    TokenKind::EqualEqual, 254, kNestingLimitMessage);
    }
}

TEST_CASE("T5-NEST-9 Part A: 255 nested cycling suites with the innermost line if c report M1") {
    // Newlines: 1 header, 2 to 256 the 255 suite headers, 257 the innermost `if c` line.
    checkSyntaxErrorWithMessage(nestedCyclingSuites(255, "if c"), TokenKind::Newline, 257,
                                kExpectedColonAfterCondition);
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 7: the ternary expression (sections 4.3, 4.9, 4.14, 5.2).
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0005 section 5.0 M7.
constexpr std::string_view kExpectedThen = "expected then in conditional expression";

/// Plan 0005 section 5.0 M8.
constexpr std::string_view kExpectedElse = "expected else in conditional expression";

/// `return` followed by @p count right-nested ternaries `if c then 1 else ...` and then
/// @p innermost, as the only statement of `main`.
[[nodiscard]] std::string nestedTernaryReturn(std::size_t count, std::string_view innermost) {
    return inMain("return " + repeated("if c then 1 else ", count) + std::string(innermost));
}

/// The number of ConditionalExpr nodes on the `else` spine of @p node; @p innermost receives the
/// first node on that spine that is not a ConditionalExpr.
[[nodiscard]] std::size_t elseChainLength(const ASTNode& node, const ASTNode*& innermost) {
    const ASTNode* current = &node;
    std::size_t length = 0;
    while (current->kind() == NodeKind::ConditionalExpr) {
        current = &static_cast<const ConditionalExpr&>(*current).elseBranch();
        ++length;
    }
    innermost = current;
    return length;
}

} // namespace

TEST_CASE("T5-PARSE-4 a ternary parses to a ConditionalExpr located at if") {
    SECTION("if a then 1 else 2") {
        const Program program = parseSource(inMain("return if a then 1 else 2"));
        const auto& ternary =
            nodeAs<ConditionalExpr>(returnedValue(program), NodeKind::ConditionalExpr);
        CHECK(ternary.location() == SourceLocation{2, 12});
        checkIdentifier(ternary.condition(), "a");
        CHECK(ternary.condition().location() == SourceLocation{2, 15});
        checkIntegerLiteralAt(ternary.thenBranch(), 1, SourceLocation{2, 22});
        checkIntegerLiteralAt(ternary.elseBranch(), 2, SourceLocation{2, 29});
    }
    SECTION("if a then x else if b then y else z nests in the else branch") {
        const Program program = parseSource(inMain("return if a then x else if b then y else z"));
        const auto& outer =
            nodeAs<ConditionalExpr>(returnedValue(program), NodeKind::ConditionalExpr);
        checkIdentifier(outer.condition(), "a");
        checkIdentifier(outer.thenBranch(), "x");
        const auto& inner = nodeAs<ConditionalExpr>(outer.elseBranch(), NodeKind::ConditionalExpr);
        CHECK(inner.location() == SourceLocation{2, 29});
        checkIdentifier(inner.condition(), "b");
        checkIdentifier(inner.thenBranch(), "y");
        checkIdentifier(inner.elseBranch(), "z");
    }
    SECTION("if a then if b then 1 else 2 else 3 nests in the then branch") {
        const Program program =
            parseSource(inMain("return if a then if b then 1 else 2 else 3"));
        const auto& outer =
            nodeAs<ConditionalExpr>(returnedValue(program), NodeKind::ConditionalExpr);
        checkIdentifier(outer.condition(), "a");
        const auto& inner = nodeAs<ConditionalExpr>(outer.thenBranch(), NodeKind::ConditionalExpr);
        CHECK(inner.location() == SourceLocation{2, 22});
        checkIdentifier(inner.condition(), "b");
        checkIntegerLiteralAt(inner.thenBranch(), 1, SourceLocation{2, 32});
        checkIntegerLiteralAt(inner.elseBranch(), 2, SourceLocation{2, 39});
        checkIntegerLiteralAt(outer.elseBranch(), 3, SourceLocation{2, 46});
    }
    SECTION("a ternary may be the condition of a ternary") {
        const Program program =
            parseSource(inMain("return if if a then b else c then 1 else 2"));
        const auto& outer =
            nodeAs<ConditionalExpr>(returnedValue(program), NodeKind::ConditionalExpr);
        const auto& inner = nodeAs<ConditionalExpr>(outer.condition(), NodeKind::ConditionalExpr);
        CHECK(inner.location() == SourceLocation{2, 15});
        checkIdentifier(inner.condition(), "a");
        checkIntegerLiteralAt(outer.thenBranch(), 1, SourceLocation{2, 39});
        checkIntegerLiteralAt(outer.elseBranch(), 2, SourceLocation{2, 46});
    }
    SECTION("if c then 1 else 2 + 3 has the else branch 2 + 3") {
        const Program program = parseSource(inMain("return if c then 1 else 2 + 3"));
        const auto& ternary =
            nodeAs<ConditionalExpr>(returnedValue(program), NodeKind::ConditionalExpr);
        checkIntegerLiteralAt(ternary.thenBranch(), 1, SourceLocation{2, 22});
        const auto& sum = nodeAs<BinaryExpr>(ternary.elseBranch(), NodeKind::BinaryExpr);
        CHECK(sum.op() == BinaryOperator::Add);
        checkIntegerLiteralAt(sum.left(), 2, SourceLocation{2, 29});
        checkIntegerLiteralAt(sum.right(), 3, SourceLocation{2, 33});
    }
    SECTION("if c then a else b == d has the else branch b == d") {
        const Program program = parseSource(inMain("return if c then a else b == d"));
        const auto& ternary =
            nodeAs<ConditionalExpr>(returnedValue(program), NodeKind::ConditionalExpr);
        const auto& equality = nodeAs<BinaryExpr>(ternary.elseBranch(), NodeKind::BinaryExpr);
        CHECK(equality.op() == BinaryOperator::Equal);
        checkIdentifier(equality.left(), "b");
        checkIdentifier(equality.right(), "d");
    }
    SECTION("(if c then 1 else 2) + 3 is a BinaryExpr whose left operand is the ternary") {
        const Program program = parseSource(inMain("return (if c then 1 else 2) + 3"));
        const auto& sum = nodeAs<BinaryExpr>(returnedValue(program), NodeKind::BinaryExpr);
        CHECK(sum.op() == BinaryOperator::Add);
        const auto& ternary = nodeAs<ConditionalExpr>(sum.left(), NodeKind::ConditionalExpr);
        CHECK(ternary.location() == SourceLocation{2, 13});
        checkIntegerLiteralAt(ternary.elseBranch(), 2, SourceLocation{2, 30});
        checkIntegerLiteralAt(sum.right(), 3, SourceLocation{2, 35});
    }
    SECTION("1 + (if c then 2 else 3) is a BinaryExpr whose right operand is the ternary") {
        const Program program = parseSource(inMain("return 1 + (if c then 2 else 3)"));
        const auto& sum = nodeAs<BinaryExpr>(returnedValue(program), NodeKind::BinaryExpr);
        checkIntegerLiteralAt(sum.left(), 1, SourceLocation{2, 12});
        CHECK(sum.right().kind() == NodeKind::ConditionalExpr);
    }
}

TEST_CASE("T5-PARSE-4 a ternary is accepted wherever an expression is expected") {
    SECTION("a let initializer, an assignment, a call argument, and a pseudo-call argument") {
        const Program program = parseSource("function main():\n"
                                            "    let x: Integer = if c then 1 else 2\n"
                                            "    x = if c then 3 else 4\n"
                                            "    f(if c then 5 else 6)\n"
                                            "    echo(if c then \"a\" else \"b\")\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 4);
        const auto& let = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
        const auto& initializer =
            nodeAs<ConditionalExpr>(let.initializer(), NodeKind::ConditionalExpr);
        CHECK(initializer.location() == SourceLocation{2, 22});
        const auto& assign = nodeAs<AssignStmt>(statements[1].get(), NodeKind::AssignStmt);
        CHECK(nodeAs<ConditionalExpr>(assign.value(), NodeKind::ConditionalExpr).location() ==
              SourceLocation{3, 9});
        const auto& callStatement = nodeAs<ExprStmt>(statements[2].get(), NodeKind::ExprStmt);
        const auto& call = nodeAs<CallExpr>(callStatement.expression(), NodeKind::CallExpr);
        REQUIRE(call.arguments().size() == 1);
        CHECK(nodeAs<ConditionalExpr>(call.arguments()[0].get(), NodeKind::ConditionalExpr)
                  .location() == SourceLocation{4, 7});
        const auto& echoStatement = nodeAs<ExprStmt>(statements[3].get(), NodeKind::ExprStmt);
        const auto& echo = nodeAs<EchoCall>(echoStatement.expression(), NodeKind::EchoCall);
        CHECK(nodeAs<ConditionalExpr>(echo.argument(), NodeKind::ConditionalExpr).location() ==
              SourceLocation{5, 10});
    }
    SECTION("the condition of an if statement, grouped or not") {
        const Program program = parseSource("function main():\n"
                                            "    if (if b then true else false):\n"
                                            "        pass\n"
                                            "    if if b then true else false:\n"
                                            "        pass\n");
        const std::vector<std::unique_ptr<ASTNode>>& statements = mainStatements(program);
        REQUIRE(statements.size() == 2);
        const auto& grouped = nodeAs<IfStmt>(statements[0].get(), NodeKind::IfStmt);
        REQUIRE(grouped.clauses().size() == 1);
        CHECK(nodeAs<ConditionalExpr>(grouped.clauses()[0].condition.get(),
                                      NodeKind::ConditionalExpr)
                  .location() == SourceLocation{2, 9});
        const auto& ungrouped = nodeAs<IfStmt>(statements[1].get(), NodeKind::IfStmt);
        REQUIRE(ungrouped.clauses().size() == 1);
        CHECK(nodeAs<ConditionalExpr>(ungrouped.clauses()[0].condition.get(),
                                      NodeKind::ConditionalExpr)
                  .location() == SourceLocation{4, 8});
    }
    SECTION("a module-level constant initializer") {
        const Program program = parseSource("const FLAG: Boolean = true\n"
                                            "const N: Integer = if FLAG then 1 else 2\n" +
                                            std::string(kGroupTrailingMain));
        REQUIRE(program.size() == 3);
        const auto& constant = nodeAs<ConstDecl>(*program[1], NodeKind::ConstDecl);
        const auto& ternary =
            nodeAs<ConditionalExpr>(constant.initializer(), NodeKind::ConditionalExpr);
        CHECK(ternary.location() == SourceLocation{2, 20});
        checkIdentifier(ternary.condition(), "FLAG");
    }
}

TEST_CASE("T5-PARSE-5 malformed ternaries report the section 5.2 errors") {
    SECTION("return if c 1 else 2 is M7 at the 1") {
        checkSyntaxErrorWithMessage(inMain("return if c 1 else 2"), TokenKind::IntegerLiteral, 1,
                                    kExpectedThen);
    }
    SECTION("return if c then 1 is M8 at the newline that ends the line") {
        // Newline 1 ends the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("return if c then 1"), TokenKind::Newline, 2,
                                    kExpectedElse);
    }
    SECTION("if a then 1 elseif b then 2 else 3 as a value is M8 at elseif") {
        checkSyntaxErrorWithMessage(inMain("return if a then 1 elseif b then 2 else 3"),
                                    TokenKind::KeywordElseif, 1, kExpectedElse);
        checkSyntaxErrorWithMessage(inMain("let x: Integer = if a then 1 elseif b then 2 else 3"),
                                    TokenKind::KeywordElseif, 1, kExpectedElse);
    }
    SECTION("a missing part is invalid expression where the part is expected") {
        checkSyntaxErrorWithMessage(inMain("return if c then else 2"), TokenKind::KeywordElse, 1,
                                    kInvalidExpression);
        checkSyntaxErrorWithMessage(inMain("return if c then 1 else"), TokenKind::Newline, 2,
                                    kInvalidExpression);
        checkSyntaxErrorWithMessage(inMain("return if then 1 else 2"), TokenKind::KeywordThen, 1,
                                    kInvalidExpression);
        checkSyntaxErrorWithMessage(inMain("return if"), TokenKind::Newline, 2,
                                    kInvalidExpression);
    }
    SECTION("an ungrouped ternary as an operand is invalid expression at the if") {
        constexpr std::array<std::string_view, 6> kOperandTernaries{
            "return 1 + if c then 2 else 3", "return !if c then true else false",
            "return -if c then 1 else 2",    "return 2 ** if c then 1 else 2",
            "return 1 == if c then 1 else 2", "return a != if c then 1 else 2"};
        for (const std::string_view statement : kOperandTernaries) {
            DYNAMIC_SECTION(statement) {
                checkSyntaxErrorWithMessage(inMain(statement), TokenKind::KeywordIf, 1,
                                            kInvalidExpression);
            }
        }
    }
    SECTION("a statement if c then f() else g() is M1 at then") {
        checkSyntaxErrorWithMessage(inMain("if c then f() else g()"), TokenKind::KeywordThen, 1,
                                    kExpectedColonAfterCondition);
    }
    SECTION("a stray then gets the enclosing rule's existing message") {
        checkSyntaxErrorWithMessage(inMain("then"), TokenKind::KeywordThen, 1,
                                    "invalid statement");
        checkSyntaxErrorWithMessage(inMain("return then"), TokenKind::KeywordThen, 1,
                                    kInvalidExpression);
        checkSyntaxErrorWithMessage(inMain("return 1 then 2"), TokenKind::KeywordThen, 1,
                                    "expected newline after return");
        checkSyntaxErrorWithMessage(inMain("f() then"), TokenKind::KeywordThen, 1,
                                    "expected newline after expression statement");
        checkSyntaxErrorWithMessage("then\n" + std::string(kGroupTrailingMain),
                                    TokenKind::KeywordThen, 1, "invalid module item");
    }
}

TEST_CASE("T5-NEST-2 parse: 255 right-nested ternaries parse and 256 do not") {
    SECTION("accepted: 255 nested ternaries in a return in main") {
        const Program program = parseSource(nestedTernaryReturn(255, "0"));
        const ASTNode* innermost = nullptr;
        CHECK(elseChainLength(returnedValue(program), innermost) == 255);
        REQUIRE(innermost != nullptr);
        // `    return ` is 11 bytes and each `if c then 1 else ` is 17: 12 + 255 * 17 = 4347.
        checkIntegerLiteralAt(*innermost, 0, SourceLocation{2, 4347});
    }
    SECTION("rejected at the if that would open level 257") {
        checkSyntaxErrorWithMessage(nestedTernaryReturn(256, "0"), TokenKind::KeywordIf, 256,
                                    kNestingLimitMessage);
    }
    SECTION("a line of 100,000 nested ternaries fails the same way") {
        checkSyntaxErrorWithMessage(nestedTernaryReturn(100'000, "0"), TokenKind::KeywordIf, 256,
                                    kNestingLimitMessage);
    }
}

TEST_CASE("T5-NEST-9 Part B: malformed deep ternaries are discarded and report their error") {
    SECTION("100,000 nested ternaries with the innermost else missing fail at level 257") {
        checkSyntaxErrorWithMessage(nestedTernaryReturn(99'999, "if c then 1"),
                                    TokenKind::KeywordIf, 256, kNestingLimitMessage);
    }
    SECTION("255 nested ternaries with the innermost then missing report M7") {
        // IntegerLiterals 1 to 254 are the `then` branches of the 254 outer ternaries; 255 is
        // the token where the innermost ternary's `then` is expected.
        checkSyntaxErrorWithMessage(nestedTernaryReturn(254, "if c 7 else 0"),
                                    TokenKind::IntegerLiteral, 255, kExpectedThen);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 12: casts (sections 4.3, 4.10, 5.2, 6.1).
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0005 section 5.0 M9.
constexpr std::string_view kInvalidCastType = "invalid cast type";

/// Plan 0005 section 5.0 M10.
constexpr std::string_view kExpectedCastClose = "expected ) after cast type";

/// Requires that @p node is a CastExpr to @p type located at @p location, and returns its
/// operand.
const ASTNode& checkCastAt(const ASTNode& node, TypeName type, SourceLocation location) {
    const auto& cast = nodeAs<CastExpr>(node, NodeKind::CastExpr);
    CHECK(cast.targetType() == type);
    CHECK(cast.location() == location);
    return cast.operand();
}

/// Requires that parsing @p source fails at @p location with the message @p message.
void checkSyntaxErrorAt(std::string_view source, SourceLocation location,
                        std::string_view message) {
    INFO("source: " << describeSource(source));
    const SyntaxFailure failure = requireValue(syntaxFailure(source));
    CHECK(failure.location == location);
    CHECK(failure.message == message);
}

/// The number of CastExpr nodes on the operand spine of @p node; @p innermost receives the first
/// node on that spine that is not a CastExpr.
[[nodiscard]] std::size_t castChainLength(const ASTNode& node, const ASTNode*& innermost) {
    const ASTNode* current = &node;
    std::size_t length = 0;
    while (current->kind() == NodeKind::CastExpr) {
        current = &static_cast<const CastExpr&>(*current).operand();
        ++length;
    }
    innermost = current;
    return length;
}

/// The first @p count prefix operators of the repeating space-separated pattern
/// `! (Boolean) - (Integer) ` (plan 0005 T5-NEST-10).
[[nodiscard]] std::string mixedPrefixRun(std::size_t count) {
    constexpr std::array<std::string_view, 4> kPattern{"! ", "(Boolean) ", "- ", "(Integer) "};
    std::string result;
    result.reserve(count * 10);
    for (std::size_t index = 0; index != count; ++index) {
        result += kPattern.at(index % kPattern.size());
    }
    return result;
}

/// The number of prefix nodes (CastExpr or UnaryExpr) on the operand spine of @p node;
/// @p innermost receives the first node on that spine that is neither.
[[nodiscard]] std::size_t mixedPrefixChainLength(const ASTNode& node, const ASTNode*& innermost) {
    const ASTNode* current = &node;
    std::size_t length = 0;
    while (true) {
        if (current->kind() == NodeKind::CastExpr) {
            current = &static_cast<const CastExpr&>(*current).operand();
        } else if (current->kind() == NodeKind::UnaryExpr) {
            current = &static_cast<const UnaryExpr&>(*current).operand();
        } else {
            break;
        }
        ++length;
    }
    innermost = current;
    return length;
}

} // namespace

TEST_CASE("T5-PARSE-6 a cast parses to a CastExpr located at its (") {
    SECTION("(String) i, (String)i, and ( String ) /*c*/ i are the same cast") {
        const Program spaced = parseSource(inMain("return (String) i"));
        checkIdentifier(checkCastAt(returnedValue(spaced), TypeName::String, SourceLocation{2, 12}),
                        "i");
        const Program tight = parseSource(inMain("return (String)i"));
        const ASTNode& tightOperand =
            checkCastAt(returnedValue(tight), TypeName::String, SourceLocation{2, 12});
        checkIdentifier(tightOperand, "i");
        CHECK(tightOperand.location() == SourceLocation{2, 20});
        const Program commented = parseSource(inMain("return ( String ) /*c*/ i"));
        const ASTNode& commentedOperand =
            checkCastAt(returnedValue(commented), TypeName::String, SourceLocation{2, 12});
        checkIdentifier(commentedOperand, "i");
        CHECK(commentedOperand.location() == SourceLocation{2, 29});
    }
    SECTION("every cast type") {
        constexpr std::array<std::pair<std::string_view, TypeName>, 6> kCastTypeWords{{
            {"Integer", TypeName::Integer},
            {"Float", TypeName::Float},
            {"String", TypeName::String},
            {"Boolean", TypeName::Boolean},
            {"Symbol", TypeName::Symbol},
            {"Function", TypeName::Function},
        }};
        for (const auto& [word, type] : kCastTypeWords) {
            DYNAMIC_SECTION("(" << word << ") x") {
                const Program program =
                    parseSource(inMain("return (" + std::string(word) + ") x"));
                checkIdentifier(checkCastAt(returnedValue(program), type, SourceLocation{2, 12}),
                                "x");
            }
        }
    }
    SECTION("(String) (Float) i casts twice") {
        const Program program = parseSource(inMain("return (String) (Float) i"));
        const ASTNode& inner =
            checkCastAt(returnedValue(program), TypeName::String, SourceLocation{2, 12});
        checkIdentifier(checkCastAt(inner, TypeName::Float, SourceLocation{2, 21}), "i");
    }
    SECTION("(Float) -x casts the negation, and -(Float) x negates the cast") {
        const Program castOfNegation = parseSource(inMain("return (Float) -x"));
        const ASTNode& negation =
            checkCastAt(returnedValue(castOfNegation), TypeName::Float, SourceLocation{2, 12});
        checkIdentifier(checkUnaryAt(negation, UnaryOperator::Negate, SourceLocation{2, 20}), "x");
        const Program negationOfCast = parseSource(inMain("return -(Float) x"));
        const ASTNode& cast = checkUnaryAt(returnedValue(negationOfCast), UnaryOperator::Negate,
                                           SourceLocation{2, 12});
        checkIdentifier(checkCastAt(cast, TypeName::Float, SourceLocation{2, 13}), "x");
    }
    SECTION("(Boolean) !b and !(Boolean) b are valid") {
        const Program castOfNot = parseSource(inMain("return (Boolean) !b"));
        const ASTNode& notExpression =
            checkCastAt(returnedValue(castOfNot), TypeName::Boolean, SourceLocation{2, 12});
        checkIdentifier(checkUnaryAt(notExpression, UnaryOperator::Not, SourceLocation{2, 22}),
                        "b");
        const Program notOfCast = parseSource(inMain("return !(Boolean) b"));
        const ASTNode& cast =
            checkUnaryAt(returnedValue(notOfCast), UnaryOperator::Not, SourceLocation{2, 12});
        checkIdentifier(checkCastAt(cast, TypeName::Boolean, SourceLocation{2, 13}), "b");
    }
    SECTION("(Float) x ** 2 is a cast of x ** 2") {
        const Program program = parseSource(inMain("return (Float) x ** 2"));
        const ASTNode& power =
            checkCastAt(returnedValue(program), TypeName::Float, SourceLocation{2, 12});
        const BinaryExpr& binary =
            checkBinaryAt(power, BinaryOperator::Power, SourceLocation{2, 20},
                          SourceLocation{2, 22});
        checkIdentifier(binary.left(), "x");
        checkIntegerLiteralAt(binary.right(), 2, SourceLocation{2, 25});
    }
    SECTION("(String) i + 1 is a BinaryExpr whose left operand is the cast") {
        const Program program = parseSource(inMain("return (String) i + 1"));
        const BinaryExpr& sum = checkBinaryAt(returnedValue(program), BinaryOperator::Add,
                                              SourceLocation{2, 12}, SourceLocation{2, 23});
        checkIdentifier(checkCastAt(sum.left(), TypeName::String, SourceLocation{2, 12}), "i");
        checkIntegerLiteralAt(sum.right(), 1, SourceLocation{2, 25});
    }
    SECTION("(Integer) -5 is a cast of unary minus applied to 5") {
        // `)` is not a negative-literal position, so `-5` is a `-` token and the literal 5.
        const Program program = parseSource(inMain("return (Integer) -5"));
        const ASTNode& negation =
            checkCastAt(returnedValue(program), TypeName::Integer, SourceLocation{2, 12});
        checkIntegerLiteralAt(checkUnaryAt(negation, UnaryOperator::Negate, SourceLocation{2, 22}),
                              5, SourceLocation{2, 23});
    }
    SECTION("(String) (i + 1) casts the group's sum") {
        const Program program = parseSource(inMain("return (String) (i + 1)"));
        const ASTNode& sum =
            checkCastAt(returnedValue(program), TypeName::String, SourceLocation{2, 12});
        CHECK(nodeAs<BinaryExpr>(sum, NodeKind::BinaryExpr).op() == BinaryOperator::Add);
    }
    SECTION("2 ** ((Float) x) is valid: the cast is inside a group") {
        const Program program = parseSource(inMain("return 2 ** ((Float) x)"));
        const auto& power = nodeAs<BinaryExpr>(returnedValue(program), NodeKind::BinaryExpr);
        CHECK(power.op() == BinaryOperator::Power);
        checkIdentifier(checkCastAt(power.right(), TypeName::Float, SourceLocation{2, 18}), "x");
    }
    SECTION("a cast as an initializer, a call argument, an echo argument, and a constant") {
        const Program program = parseSource("const LABEL: String = (String) 42\n"
                                            "function main():\n"
                                            "    let s: String = (String) n\n"
                                            "    f((Integer) x)\n"
                                            "    echo((String) 42)\n");
        REQUIRE(program.size() == 2);
        const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        REQUIRE(constant.initializer() != nullptr);
        checkIntegerLiteralAt(
            checkCastAt(*constant.initializer(), TypeName::String, SourceLocation{1, 23}), 42,
            SourceLocation{1, 32});
        const std::shared_ptr<const FunctionDecl> main = asFunctionDecl(program[1]);
        REQUIRE(main != nullptr);
        const std::vector<std::unique_ptr<ASTNode>>& statements = main->body().statements();
        REQUIRE(statements.size() == 3);
        const auto& let = nodeAs<LetDecl>(statements[0].get(), NodeKind::LetDecl);
        REQUIRE(let.initializer() != nullptr);
        checkIdentifier(checkCastAt(*let.initializer(), TypeName::String, SourceLocation{3, 21}),
                        "n");
        const auto& callStatement = nodeAs<ExprStmt>(statements[1].get(), NodeKind::ExprStmt);
        const auto& call = nodeAs<CallExpr>(callStatement.expression(), NodeKind::CallExpr);
        REQUIRE(call.arguments().size() == 1);
        checkIdentifier(checkCastAt(*call.arguments()[0], TypeName::Integer, SourceLocation{4, 7}),
                        "x");
        const auto& echoStatement = nodeAs<ExprStmt>(statements[2].get(), NodeKind::ExprStmt);
        const auto& echo = nodeAs<EchoCall>(echoStatement.expression(), NodeKind::EchoCall);
        checkCastAt(echo.argument(), TypeName::String, SourceLocation{5, 10});
    }
}

TEST_CASE("T5-PARSE-7 malformed casts report the section 5.2 errors") {
    SECTION("return (Integer) at the end of the line is invalid expression at the newline") {
        // Newline 1 ends the `function main():` header.
        checkSyntaxErrorWithMessage(inMain("return (Integer)"), TokenKind::Newline, 2,
                                    kInvalidExpression);
    }
    SECTION("f((Integer)) is invalid expression at the ) where the operand is expected") {
        // RightParen 1 is in `main()`, and RightParen 2 closes the cast type.
        checkSyntaxErrorWithMessage(inMain("f((Integer))"), TokenKind::RightParen, 3,
                                    kInvalidExpression);
    }
    SECTION("(Integer x is M10 at x") {
        checkSyntaxErrorAt(inMain("return (Integer x"), SourceLocation{2, 21},
                           kExpectedCastClose);
    }
    SECTION("2 ** (Float) x is invalid expression at the (") {
        checkSyntaxErrorAt(inMain("return 2 ** (Float) x"), SourceLocation{2, 17},
                           kInvalidExpression);
    }
    SECTION("(String) x alone on a line is invalid statement at the (") {
        checkSyntaxErrorAt(inMain("(String) x"), SourceLocation{2, 5}, "invalid statement");
    }
    SECTION("(?Integer) x is M9 at the ?") {
        checkSyntaxErrorAt(inMain("return (?Integer) x"), SourceLocation{2, 13},
                           kInvalidCastType);
    }
    SECTION("(Object) x is M9 at Object") {
        checkSyntaxErrorAt(inMain("return (Object) x"), SourceLocation{2, 13}, kInvalidCastType);
    }
    SECTION("(ImmutableObject) x is M9 at ImmutableObject (Task 12 developer decision)") {
        checkSyntaxErrorAt(inMain("return (ImmutableObject) x"), SourceLocation{2, 13},
                           kInvalidCastType);
    }
    SECTION("(UnsignedInteger) x is M9 at UnsignedInteger (Task 12 developer decision)") {
        checkSyntaxErrorAt(inMain("return (UnsignedInteger) x"), SourceLocation{2, 13},
                           kInvalidCastType);
    }
    SECTION("an ungrouped ternary as the operand of a cast is invalid expression at the if") {
        checkSyntaxErrorWithMessage(inMain("return (String) if c then 1 else 2"),
                                    TokenKind::KeywordIf, 1, kInvalidExpression);
    }
    SECTION("return (null) is still a valid group, and return (1) is unchanged") {
        const Program nullGroup = parseSource(inMain("return (null)"));
        const ASTNode& nullValue = returnedValue(nullGroup);
        CHECK(nullValue.kind() == NodeKind::NullLiteral);
        CHECK(nullValue.location() == SourceLocation{2, 13});
        const Program integerGroup = parseSource(inMain("return (1)"));
        checkIntegerLiteralAt(returnedValue(integerGroup), 1, SourceLocation{2, 13});
    }
}

TEST_CASE("T5-CAST-10 parse: (NullObject) is a cast to the null type (developer decision)") {
    SECTION("(NullObject) x, (NullObject)x, and ( NullObject ) /*c*/ x are the same cast") {
        const Program spaced = parseSource(inMain("return (NullObject) x"));
        const ASTNode& spacedOperand =
            checkCastAt(returnedValue(spaced), TypeName::Null, SourceLocation{2, 12});
        checkIdentifier(spacedOperand, "x");
        CHECK(spacedOperand.location() == SourceLocation{2, 25});
        const Program tight = parseSource(inMain("return (NullObject)x"));
        checkIdentifier(checkCastAt(returnedValue(tight), TypeName::Null, SourceLocation{2, 12}),
                        "x");
        const Program commented = parseSource(inMain("return ( NullObject ) /*c*/ x"));
        checkIdentifier(
            checkCastAt(returnedValue(commented), TypeName::Null, SourceLocation{2, 12}), "x");
    }
    SECTION("the operand may be any castOperand") {
        const Program literal = parseSource(inMain("return (NullObject) 1"));
        checkIntegerLiteralAt(
            checkCastAt(returnedValue(literal), TypeName::Null, SourceLocation{2, 12}), 1,
            SourceLocation{2, 25});
        const Program twice = parseSource(inMain("return (NullObject) (String) x"));
        const ASTNode& inner =
            checkCastAt(returnedValue(twice), TypeName::Null, SourceLocation{2, 12});
        checkIdentifier(checkCastAt(inner, TypeName::String, SourceLocation{2, 25}), "x");
        const Program negation = parseSource(inMain("return (NullObject) -x"));
        checkIdentifier(
            checkUnaryAt(
                checkCastAt(returnedValue(negation), TypeName::Null, SourceLocation{2, 12}),
                UnaryOperator::Negate, SourceLocation{2, 25}),
            "x");
        const Program nullOperand = parseSource(inMain("return (NullObject) null"));
        CHECK(checkCastAt(returnedValue(nullOperand), TypeName::Null, SourceLocation{2, 12})
                  .kind() == NodeKind::NullLiteral);
    }
    SECTION("(NullObject) x + 1 is a BinaryExpr whose left operand is the cast (OQ-2)") {
        const Program program = parseSource(inMain("return (NullObject) x + 1"));
        const BinaryExpr& sum = checkBinaryAt(returnedValue(program), BinaryOperator::Add,
                                              SourceLocation{2, 12}, SourceLocation{2, 27});
        checkIdentifier(checkCastAt(sum.left(), TypeName::Null, SourceLocation{2, 12}), "x");
    }
    SECTION("the existing cast syntax errors apply") {
        checkSyntaxErrorWithMessage(inMain("return (NullObject)"), TokenKind::Newline, 2,
                                    kInvalidExpression);
        checkSyntaxErrorAt(inMain("return (NullObject x"), SourceLocation{2, 24},
                           kExpectedCastClose);
        checkSyntaxErrorAt(inMain("return 2 ** (NullObject) x"), SourceLocation{2, 17},
                           kInvalidExpression);
        checkSyntaxErrorAt(inMain("(NullObject) x"), SourceLocation{2, 5}, "invalid statement");
    }
    SECTION("ImmutableObject and UnsignedInteger stay invalid cast type at the type word") {
        checkSyntaxErrorAt(inMain("return (ImmutableObject) x"), SourceLocation{2, 13},
                           kInvalidCastType);
        checkSyntaxErrorAt(inMain("return (UnsignedInteger) x"), SourceLocation{2, 13},
                           kInvalidCastType);
    }
    SECTION("NullObject casts nest one level each: 255 parse and 256 do not") {
        const Program program =
            parseSource(inMain("return " + repeated("(NullObject) ", 255) + "x"));
        const ASTNode* innermost = nullptr;
        CHECK(castChainLength(returnedValue(program), innermost) == 255);
        REQUIRE(innermost != nullptr);
        checkIdentifier(*innermost, "x");
        // LeftParen 1 is in `main()`, so the 256th cast's `(` is LeftParen 257.
        checkSyntaxErrorWithMessage(inMain("return " + repeated("(NullObject) ", 256) + "x"),
                                    TokenKind::LeftParen, 257, kNestingLimitMessage);
    }
}

TEST_CASE("T5-NEST-3 parse: 255 casts before an operand parse and 256 do not") {
    SECTION("accepted: 255 casts in a return in main") {
        const Program program = parseSource(inMain("return " + repeated("(Integer) ", 255) + "x"));
        const ASTNode* innermost = nullptr;
        CHECK(castChainLength(returnedValue(program), innermost) == 255);
        REQUIRE(innermost != nullptr);
        checkIdentifier(*innermost, "x");
        // `    return ` is 11 bytes and each `(Integer) ` is 10: 12 + 255 * 10 = 2562.
        CHECK(innermost->location() == SourceLocation{2, 2562});
    }
    SECTION("rejected at the ( of the cast that would open level 257") {
        // LeftParen 1 is in `main()`, so the 256th cast's `(` is LeftParen 257.
        checkSyntaxErrorWithMessage(inMain("return " + repeated("(Integer) ", 256) + "x"),
                                    TokenKind::LeftParen, 257, kNestingLimitMessage);
    }
    SECTION("a line of 100,000 casts fails the same way") {
        checkSyntaxErrorWithMessage(inMain("return " + repeated("(Integer) ", 100'000) + "x"),
                                    TokenKind::LeftParen, 257, kNestingLimitMessage);
    }
}

TEST_CASE("T5-NEST-10 parse: mixed runs of !, casts, and unary - count one level per operator") {
    SECTION("in a function body, 255 operators parse") {
        const Program program = parseSource(inMain("return " + mixedPrefixRun(255) + "x"));
        const ASTNode* innermost = nullptr;
        CHECK(mixedPrefixChainLength(returnedValue(program), innermost) == 255);
        REQUIRE(innermost != nullptr);
        checkIdentifier(*innermost, "x");
        // The outermost operators are `!`, `(Boolean)`, `-`, and `(Integer)`, in that order.
        const ASTNode& afterNot =
            checkUnaryAt(returnedValue(program), UnaryOperator::Not, SourceLocation{2, 12});
        const ASTNode& afterBoolean =
            checkCastAt(afterNot, TypeName::Boolean, SourceLocation{2, 14});
        const ASTNode& afterMinus =
            checkUnaryAt(afterBoolean, UnaryOperator::Negate, SourceLocation{2, 24});
        CHECK(checkCastAt(afterMinus, TypeName::Integer, SourceLocation{2, 26}).kind() ==
              NodeKind::UnaryExpr);
    }
    SECTION("in a function body, 256 operators fail at the 256th operator") {
        // The 256th operator is the 64th `(Integer)`: the 128th cast, whose `(` is LeftParen 129
        // (LeftParen 1 is in `main()`).
        checkSyntaxErrorWithMessage(inMain("return " + mixedPrefixRun(256) + "x"),
                                    TokenKind::LeftParen, 129, kNestingLimitMessage);
    }
    SECTION("the 256th operator is also reported when it is a ! or a -") {
        // Runs that start one or three operators later put a `-` or a `!` in 256th place.
        checkSyntaxErrorWithMessage(inMain("return (Boolean) " + mixedPrefixRun(258) + "x"),
                                    TokenKind::Minus, 64, kNestingLimitMessage);
        checkSyntaxErrorWithMessage(
            inMain("return (Boolean) - (Integer) " + mixedPrefixRun(256) + "x"),
            TokenKind::Bang, 64, kNestingLimitMessage);
    }
    SECTION("in a module-level initializer, 256 operators parse and the 257th is rejected") {
        const Program program = parseSource("const N: Integer = " + mixedPrefixRun(256) + "x" +
                                            std::string(kGroupTrailingMain));
        REQUIRE(program.size() == 2);
        const auto& constant = nodeAs<ConstDecl>(*program[0], NodeKind::ConstDecl);
        const ASTNode* innermost = nullptr;
        REQUIRE(constant.initializer() != nullptr);
        CHECK(mixedPrefixChainLength(*constant.initializer(), innermost) == 256);
        REQUIRE(innermost != nullptr);
        checkIdentifier(*innermost, "x");
        // The 257th operator is the 65th `!`.
        checkSyntaxErrorWithMessage("const N: Integer = " + mixedPrefixRun(257) + "x" +
                                        std::string(kGroupTrailingMain),
                                    TokenKind::Bang, 65, kNestingLimitMessage);
    }
    SECTION("a line of 100,000 tokens of the pattern fails at the 256th operator") {
        // Each `! (Boolean) - (Integer) ` is 8 tokens, so 12,500 repetitions are 100,000 tokens.
        checkSyntaxErrorWithMessage(
            inMain("return " + repeated("! (Boolean) - (Integer) ", 12'500) + "x"),
            TokenKind::LeftParen, 129, kNestingLimitMessage);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 13: comparison operators (sections 4.3, 5.0 M14, 5.2). Comparison binds
// tighter than equality and looser than additive, and is non-associative.
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0005 section 5.0 M14.
constexpr std::string_view kComparisonChained = "comparison operators cannot be chained";

/// One comparison operator: its spelling, its token kind, and its BinaryOperator.
struct ComparisonOperatorCase {
    std::string_view spelling;
    TokenKind kind;
    BinaryOperator op;
};

/// The four comparison operators of plan 0005 section 4.17.
constexpr std::array<ComparisonOperatorCase, 4> kComparisonOperatorCases{{
    {"<", TokenKind::Less, BinaryOperator::Less},
    {"<=", TokenKind::LessEqual, BinaryOperator::LessEqual},
    {">", TokenKind::Greater, BinaryOperator::Greater},
    {">=", TokenKind::GreaterEqual, BinaryOperator::GreaterEqual},
}};

} // namespace

TEST_CASE("T5-PARSE-8 comparison shapes: precedence between additive and equality") {
    SECTION("each operator gives its BinaryExpr at the left operand") {
        for (const ComparisonOperatorCase& operatorCase : kComparisonOperatorCases) {
            INFO(operatorCase.spelling);
            const Program program =
                parseSource(inMain("return a " + std::string(operatorCase.spelling) + " b"));
            const BinaryExpr& comparison =
                checkBinaryAt(returnedValue(program), operatorCase.op, SourceLocation{2, 12},
                              SourceLocation{2, 14});
            checkIdentifier(comparison.left(), "a");
            checkIdentifier(comparison.right(), "b");
        }
    }
    SECTION("i + 1 < n * 2 is (i + 1) < (n * 2)") {
        const Program program = parseSource(inMain("return i + 1 < n * 2"));
        const BinaryExpr& comparison = checkBinaryAt(returnedValue(program), BinaryOperator::Less,
                                                     SourceLocation{2, 12}, SourceLocation{2, 18});
        const BinaryExpr& sum = checkBinaryAt(comparison.left(), BinaryOperator::Add,
                                              SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIdentifier(sum.left(), "i");
        const BinaryExpr& product = checkBinaryAt(comparison.right(), BinaryOperator::Multiply,
                                                  SourceLocation{2, 20}, SourceLocation{2, 22});
        checkIdentifier(product.left(), "n");
    }
    SECTION("a < b == c is (a < b) == c") {
        const Program program = parseSource(inMain("return a < b == c"));
        const BinaryExpr& equality = checkBinaryAt(returnedValue(program), BinaryOperator::Equal,
                                                   SourceLocation{2, 12}, SourceLocation{2, 18});
        const BinaryExpr& comparison = checkBinaryAt(equality.left(), BinaryOperator::Less,
                                                     SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIdentifier(comparison.left(), "a");
        checkIdentifier(comparison.right(), "b");
        checkIdentifier(equality.right(), "c");
    }
    SECTION("a == b >= c is a == (b >= c)") {
        const Program program = parseSource(inMain("return a == b >= c"));
        const BinaryExpr& equality = checkBinaryAt(returnedValue(program), BinaryOperator::Equal,
                                                   SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIdentifier(equality.left(), "a");
        const BinaryExpr& comparison =
            checkBinaryAt(equality.right(), BinaryOperator::GreaterEqual, SourceLocation{2, 17},
                          SourceLocation{2, 19});
        checkIdentifier(comparison.left(), "b");
        checkIdentifier(comparison.right(), "c");
    }
    SECTION("a < b != c > d compares two comparisons") {
        const Program program = parseSource(inMain("return a < b != c > d"));
        const BinaryExpr& equality =
            checkBinaryAt(returnedValue(program), BinaryOperator::NotEqual, SourceLocation{2, 12},
                          SourceLocation{2, 18});
        [[maybe_unused]] const BinaryExpr& left = checkBinaryAt(
            equality.left(), BinaryOperator::Less, SourceLocation{2, 12}, SourceLocation{2, 14});
        [[maybe_unused]] const BinaryExpr& right =
            checkBinaryAt(equality.right(), BinaryOperator::Greater, SourceLocation{2, 21},
                          SourceLocation{2, 23});
    }
    SECTION("(a < b) < c parses; the left operand is the grouped comparison") {
        const Program program = parseSource(inMain("return (a < b) < c"));
        const BinaryExpr& outer = checkBinaryAt(returnedValue(program), BinaryOperator::Less,
                                                SourceLocation{2, 13}, SourceLocation{2, 20});
        const BinaryExpr& inner = checkBinaryAt(outer.left(), BinaryOperator::Less,
                                                SourceLocation{2, 13}, SourceLocation{2, 15});
        checkIdentifier(inner.left(), "a");
        checkIdentifier(inner.right(), "b");
        checkIdentifier(outer.right(), "c");
    }
    SECTION("a < -1 compares with a negative literal") {
        const Program program = parseSource(inMain("return a < -1"));
        const BinaryExpr& comparison = checkBinaryAt(returnedValue(program), BinaryOperator::Less,
                                                     SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIntegerLiteralAt(comparison.right(), -1, SourceLocation{2, 16});
    }
}

TEST_CASE("T5-PARSE-9 comparison errors: chaining, a missing operand, an ungrouped ternary") {
    SECTION("a < b < c is M14 at the second <") {
        checkSyntaxErrorWithMessage(inMain("return a < b < c"), TokenKind::Less, 2,
                                    kComparisonChained);
    }
    SECTION("a <= b > c is M14 at the >") {
        checkSyntaxErrorWithMessage(inMain("return a <= b > c"), TokenKind::Greater, 1,
                                    kComparisonChained);
    }
    SECTION("every pair of comparison operators is M14 at the second operator") {
        for (const ComparisonOperatorCase& first : kComparisonOperatorCases) {
            for (const ComparisonOperatorCase& second : kComparisonOperatorCases) {
                const std::string source = inMain("return a " + std::string(first.spelling) +
                                                  " b " + std::string(second.spelling) + " c");
                const std::size_t occurrence = first.kind == second.kind ? 2 : 1;
                checkSyntaxErrorWithMessage(source, second.kind, occurrence, kComparisonChained);
            }
        }
    }
    SECTION("a chained comparison in a condition is M14 at the second operator") {
        checkSyntaxErrorWithMessage("function main():\n    if a < b < c:\n        pass\n",
                                    TokenKind::Less, 2, kComparisonChained);
    }
    SECTION("return 1 < is invalid expression at the newline") {
        checkSyntaxErrorWithMessage(inMain("return 1 <"), TokenKind::Newline, 2,
                                    kInvalidExpression);
    }
    SECTION("return (1 >=) is invalid expression at the )") {
        checkSyntaxErrorWithMessage(inMain("return (1 >=)"), TokenKind::RightParen, 2,
                                    kInvalidExpression);
    }
    SECTION("an ungrouped ternary after < is invalid expression at the if") {
        checkSyntaxErrorWithMessage(inMain("return a < if c then 1 else 2"), TokenKind::KeywordIf,
                                    1, kInvalidExpression);
    }
    SECTION("a grouped ternary after < parses") {
        const Program program = parseSource(inMain("return a < (if c then 1 else 2)"));
        const BinaryExpr& comparison = checkBinaryAt(returnedValue(program), BinaryOperator::Less,
                                                     SourceLocation{2, 12}, SourceLocation{2, 14});
        CHECK(comparison.right().kind() == NodeKind::ConditionalExpr);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 14: concatenation `.` (sections 4.3, 4.18, 5.2, 6.1).
// ---------------------------------------------------------------------------------------------

namespace {

/// A condition for a suite header at block level @p blockLevel whose nesting and tree height are
/// both at the limit of plan 0005 T5-NEST-4: `256 - blockLevel` operators, made of right-nested
/// ternaries `if c then b else ...`, then `s < s . `, then a run of `(String) ` casts before the
/// final `s`. Requires at least two operators.
[[nodiscard]] std::string mixedConditionAtLimit(std::size_t blockLevel) {
    REQUIRE(blockLevel < 255);
    const std::size_t operators = 256 - blockLevel;
    const std::size_t casts = (operators - 2) / 2;
    const std::size_t ternaries = operators - 2 - casts;
    return repeated("if c then b else ", ternaries) + "s < s . " + repeated("(String) ", casts) +
           "s";
}

/// `main` whose body is @p count suites that cycle `if <condition>:`, `while <condition>:`, and
/// `bound:` from the outermost suite inward, each nested in the one before it, where each
/// condition is mixedConditionAtLimit for its block level, with @p innermost as the only line of
/// the innermost suite. The function body is block level 1, so suite k's header is at block
/// level k.
[[nodiscard]] std::string nestedMixedConditionSuites(std::size_t count,
                                                     std::string_view innermost) {
    std::string source = "function main():\n";
    for (std::size_t level = 1; level != count + 1; ++level) {
        std::string header;
        if (level % 3 == 1) {
            header = "if " + mixedConditionAtLimit(level) + ":";
        } else if (level % 3 == 2) {
            header = "while " + mixedConditionAtLimit(level) + ":";
        } else {
            header = "bound:";
        }
        source += std::string(4 * level, ' ') + header + "\n";
    }
    source += std::string(4 * (count + 1), ' ') + std::string(innermost) + "\n";
    return source;
}

/// `return "a"` followed by @p count copies of ` . "a"`, as the only statement of `main`.
[[nodiscard]] std::string concatenationChainReturn(std::size_t count) {
    return inMain("return \"a\"" + repeated(" . \"a\"", count));
}

} // namespace

TEST_CASE("T5-PARSE-8 . shapes: left-associative at the level of + and -") {
    SECTION("\"a\" . \"b\" . \"c\" is left-nested") {
        const Program program = parseSource(inMain("return \"a\" . \"b\" . \"c\""));
        const BinaryExpr& outer =
            checkBinaryAt(returnedValue(program), BinaryOperator::Concatenate,
                          SourceLocation{2, 12}, SourceLocation{2, 22});
        const BinaryExpr& inner = checkBinaryAt(outer.left(), BinaryOperator::Concatenate,
                                                SourceLocation{2, 12}, SourceLocation{2, 16});
        CHECK(nodeAs<StringLiteral>(inner.left(), NodeKind::StringLiteral).value() == "a");
        CHECK(nodeAs<StringLiteral>(inner.right(), NodeKind::StringLiteral).value() == "b");
        CHECK(nodeAs<StringLiteral>(outer.right(), NodeKind::StringLiteral).value() == "c");
    }
    SECTION("(String) (i + 1) . \"\\n\" is a . whose left operand is the cast") {
        const Program program = parseSource(inMain("return (String) (i + 1) . \"\\n\""));
        const BinaryExpr& concatenation =
            checkBinaryAt(returnedValue(program), BinaryOperator::Concatenate,
                          SourceLocation{2, 12}, SourceLocation{2, 29});
        const auto& cast = nodeAs<CastExpr>(concatenation.left(), NodeKind::CastExpr);
        CHECK(cast.location() == SourceLocation{2, 12});
        CHECK(cast.targetType() == TypeName::String);
        [[maybe_unused]] const BinaryExpr& sum = checkBinaryAt(
            cast.operand(), BinaryOperator::Add, SourceLocation{2, 22}, SourceLocation{2, 24});
        CHECK(nodeAs<StringLiteral>(concatenation.right(), NodeKind::StringLiteral).value() ==
              "\n");
    }
    SECTION("\"a\" . \"b\" + 1 is (\"a\" . \"b\") + 1") {
        const Program program = parseSource(inMain("return \"a\" . \"b\" + 1"));
        const BinaryExpr& sum = checkBinaryAt(returnedValue(program), BinaryOperator::Add,
                                              SourceLocation{2, 12}, SourceLocation{2, 22});
        [[maybe_unused]] const BinaryExpr& concatenation =
            checkBinaryAt(sum.left(), BinaryOperator::Concatenate, SourceLocation{2, 12},
                          SourceLocation{2, 16});
        checkIntegerLiteralAt(sum.right(), 1, SourceLocation{2, 24});
    }
    SECTION("a - b . c is (a - b) . c") {
        const Program program = parseSource(inMain("return a - b . c"));
        const BinaryExpr& concatenation =
            checkBinaryAt(returnedValue(program), BinaryOperator::Concatenate,
                          SourceLocation{2, 12}, SourceLocation{2, 18});
        [[maybe_unused]] const BinaryExpr& difference =
            checkBinaryAt(concatenation.left(), BinaryOperator::Subtract, SourceLocation{2, 12},
                          SourceLocation{2, 14});
        checkIdentifier(concatenation.right(), "c");
    }
    SECTION("s . t < u is (s . t) < u") {
        const Program program = parseSource(inMain("return s . t < u"));
        const BinaryExpr& comparison = checkBinaryAt(returnedValue(program), BinaryOperator::Less,
                                                     SourceLocation{2, 12}, SourceLocation{2, 18});
        const BinaryExpr& concatenation =
            checkBinaryAt(comparison.left(), BinaryOperator::Concatenate, SourceLocation{2, 12},
                          SourceLocation{2, 14});
        checkIdentifier(concatenation.left(), "s");
        checkIdentifier(concatenation.right(), "t");
        checkIdentifier(comparison.right(), "u");
    }
    SECTION("a . -1 concatenates with a negative literal") {
        const Program program = parseSource(inMain("return a . -1"));
        const BinaryExpr& concatenation =
            checkBinaryAt(returnedValue(program), BinaryOperator::Concatenate,
                          SourceLocation{2, 12}, SourceLocation{2, 14});
        checkIntegerLiteralAt(concatenation.right(), -1, SourceLocation{2, 16});
    }
}

TEST_CASE("T5-PARSE-9 . errors: a missing operand, an ungrouped ternary") {
    SECTION("return . \"a\" is invalid expression at the .") {
        checkSyntaxErrorWithMessage(inMain("return . \"a\""), TokenKind::Dot, 1,
                                    kInvalidExpression);
    }
    SECTION("return .5 is invalid expression at the .") {
        checkSyntaxErrorWithMessage(inMain("return .5"), TokenKind::Dot, 1, kInvalidExpression);
    }
    SECTION("return \"a\" . is invalid expression at the newline") {
        checkSyntaxErrorWithMessage(inMain("return \"a\" ."), TokenKind::Newline, 2,
                                    kInvalidExpression);
    }
    SECTION("return (\"a\" .) is invalid expression at the )") {
        checkSyntaxErrorWithMessage(inMain("return (\"a\" .)"), TokenKind::RightParen, 2,
                                    kInvalidExpression);
    }
    SECTION("\"a\" . . \"b\" is invalid expression at the second .") {
        checkSyntaxErrorWithMessage(inMain("return \"a\" . . \"b\""), TokenKind::Dot, 2,
                                    kInvalidExpression);
    }
    SECTION("an ungrouped ternary after . is invalid expression at the if") {
        checkSyntaxErrorWithMessage(inMain("return a . if c then \"x\" else \"y\""),
                                    TokenKind::KeywordIf, 1, kInvalidExpression);
    }
    SECTION("a grouped ternary after . parses") {
        const Program program = parseSource(inMain("return a . (if c then \"x\" else \"y\")"));
        const BinaryExpr& concatenation =
            checkBinaryAt(returnedValue(program), BinaryOperator::Concatenate,
                          SourceLocation{2, 12}, SourceLocation{2, 14});
        CHECK(concatenation.right().kind() == NodeKind::ConditionalExpr);
    }
}

TEST_CASE("T5-NEST-7 parse: 255 . operators in main parse; 256 and 100,000 fail at the 256th") {
    SECTION("255 operators parse to a left-nested chain") {
        const Program program = parseSource(concatenationChainReturn(255));
        const ASTNode* leftmost = nullptr;
        CHECK(leftChainLength(returnedValue(program), leftmost) == 255);
        REQUIRE(leftmost != nullptr);
        CHECK(leftmost->kind() == NodeKind::StringLiteral);
        CHECK(leftmost->location() == SourceLocation{2, 12});
    }
    SECTION("256 operators fail at the 256th .") {
        checkSyntaxErrorWithMessage(concatenationChainReturn(256), TokenKind::Dot, 256,
                                    kNestingLimitMessage);
    }
    SECTION("100,000 operators fail at the 256th . with no stack overflow") {
        checkSyntaxErrorWithMessage(concatenationChainReturn(100'000), TokenKind::Dot, 256,
                                    kNestingLimitMessage);
    }
}

TEST_CASE("T5-NEST-9 Part C: the deepest mixed program ending bound: pass reports M4 at pass") {
    SECTION("with the innermost line pass, the deepest mixed program parses") {
        [[maybe_unused]] const Program program =
            parseSource(nestedMixedConditionSuites(255, "pass"));
    }
    SECTION("with the innermost line bound: pass, the error is at the pass") {
        // The only `pass` token is the innermost one.
        checkSyntaxErrorWithMessage(nestedMixedConditionSuites(255, "bound: pass"),
                                    TokenKind::KeywordPass, 1, kExpectedNewlineAfterColon);
    }
}

} // namespace philios::test
