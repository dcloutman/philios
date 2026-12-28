// Unit tests for AST destruction in src/frontend/ast/ast.hpp (plan 0001 §3.9, CERT DCL57;
// T-OWN-4 and the AST part of T-OWN-5, tasks 6-7; plan 0002 T2-OWN-2 and the EchoCall,
// TypeofCall, and ExprStmt shapes of §3.3 and §3.8, task 5).
//
// Plan 0003 task 2: owned node names (T3-ARCH-9, §4.14.2 "Name storage"), asFunctionDecl and
// module items (§4.14.2), the new node shapes (§4.12), and the AST destruction part of T3-NEST-5
// (§6.1).
//
// Plan 0004 task 3 (sections 4.4, 6.1; P1-T2): the FloatLiteral node's construction, value
// (bit-exact), location, kind(), and nothrow destruction.
//
// Plan 0004 task 6 (sections 4.11, 6.1; P1-T2): the NumericCall node (`Round`, `RoundBanker`),
// its accessors with and without a second argument, ExprStmt holding it, and iterative
// destruction of deep chains through its arguments.
//
// Plan 0004 task 8 (sections 4.7.4, 4.11; P1-T2): NumericCall with `RoundFloat` and
// `RoundFloatBanker`, with and without a second (`precision`) argument.
//
// Plan 0004 task 12 (sections 4.8.1, 6.1; P2-T2): BinaryExpr with the arithmetic operators
// `Add`, `Subtract`, `Multiply`, `Divide`, and `Remainder` keeps its operator, operator location,
// and operands, and deep arithmetic chains are destroyed without recursion per node.
//
// Plan 0004 task 14 (sections 4.8.1, 6.1; P2-T2): BinaryExpr with `Power` keeps its operator,
// operator location, and operands, and deep right-nested `**` chains are destroyed without
// recursion per node.
//
// Plan 0004 task 15 (sections 4.8.1, 4.8.9, 6.1; P2-T2): UnaryExpr with `Negate` keeps its
// operator, location, and operand, may hold another UnaryExpr or a BinaryExpr as its operand, and
// deep `Negate` chains (alone, alternating with `Not`, and under arithmetic) are destroyed
// without recursion per node.
//
// Plan 0004 task 18 (sections 4.10, 4.11, 6.1; P4-T1): NumericCall with `IntDiv` keeps its
// keyword location, dividend, and divisor, and deep chains through both arguments are destroyed
// without recursion per node.
//
// Plan 0005 task 3 (sections 4.8, 4.16, 6.1; T5-NEST-8 Part A): the BoundStmt node keeps its
// location, kind, and block, rejects a null block, and a BoundStmt nested 200,000 deep through
// its block is destroyed without recursion per node, as a root and through a parent.
//
// Plan 0005 task 4 (sections 4.6, 4.16, 6.1; T5-NEST-8 Part A): the IfStmt node keeps its
// location, kind, clauses, and optional `else` block, and rejects an empty clause list or a null
// condition or block. An IfStmt nested 200,000 deep through the block of its first clause,
// through the block of its last clause, and through its `else` block, and one IfStmt with
// 200,000 clauses and an `else` block, are destroyed without recursion per node, as a root and
// through a parent.
//
// Plan 0005 task 5 (sections 4.7, 4.16, 6.1; T5-NEST-8 Part A): the WhileStmt node keeps its
// location, kind, condition, and block, and rejects a null condition or block. A WhileStmt
// nested 200,000 deep through its block, and a 200,000-deep chain that cycles IfStmt,
// WhileStmt, and BoundStmt, are destroyed without recursion per node, as a root and through a
// parent.
//
// Plan 0005 task 7 (sections 4.9, 4.16, 6.1; T5-NEST-8 Part B): the ConditionalExpr node keeps
// its location, kind, condition, and branches, and rejects a null part. A ConditionalExpr nested
// 200,000 deep through its condition, through its `then` branch, and through its `else` branch,
// and an IfStmt whose condition is such a tree, are destroyed without recursion per node, as a
// root and through a parent.
//
// Plan 0005 task 12 (sections 4.10, 4.16, 6.1; T5-NEST-8 Part C, T5-NEST-6): the CastExpr node
// keeps its location, kind, cast type, and operand, and rejects a null operand or a type that is
// not a cast type; TypeName::Null, the `NullObject` cast's target, is accepted. A CastExpr nested
// 200,000 deep through its operand is destroyed without
// recursion per node, as a root and through a parent. The T5-NEST-1 deepest accepted shape (255
// nested `if` suites in `main`) and a nested `if` holding ternaries and casts are destroyed the
// same way.
//
// Plan 0005 task 14 (sections 4.12, 4.16, 4.18, 6.1; T5-NEST-8 Part C): a BinaryExpr for `.`
// keeps its operator, operator location, and operands; the Part C chain cycling CastExpr,
// UnaryExpr, ConditionalExpr, and BinaryExpr (`.` and `<`, each through its left operand), as a
// root, through a parent, and as a WhileStmt condition, is destroyed without recursion per node.
//
// The structures below are built directly, far deeper and wider than the parser limit, so a
// destructor that recursed per node, or a worklist node destroyed with its link still set (§3.9
// unlink invariant), would overflow the default 8 MiB stack under ASan.

#include "frontend/ast/ast.hpp"
#include "common/errors.hpp"
#include "runtime/evaluator/completion.hpp"
#include "runtime/evaluator/execution_context.hpp"
#include "support/ast_builders.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace philios::test {
namespace {

constexpr std::size_t kLargeCount = 200'000;

/// A test-only node with no children (T-OWN-5). Never passed to the validator.
class ChildlessNode final : public ASTNode {
public:
    ChildlessNode() noexcept : ASTNode(SourceLocation{}) {}

    [[nodiscard]] NodeKind kind() const noexcept override { return NodeKind::NullLiteral; }

    [[nodiscard]] Completion evaluate(ExecutionContext& /*context*/,
                                      const std::shared_ptr<Environment>& /*environment*/)
        const override {
        throw InternalError("ChildlessNode is not evaluated in this test");
    }

    void detachChildren(std::unique_ptr<ASTNode>& /*worklistHead*/) noexcept override {}
};

// T-OWN-5: every destructor is nothrow and the detach member is noexcept.
static_assert(std::is_nothrow_destructible_v<ASTNode>);
static_assert(std::is_nothrow_destructible_v<FunctionDecl>);
static_assert(std::is_nothrow_destructible_v<Param>);
static_assert(std::is_nothrow_destructible_v<Block>);
static_assert(std::is_nothrow_destructible_v<ReturnStmt>);
static_assert(std::is_nothrow_destructible_v<PassStmt>);
static_assert(std::is_nothrow_destructible_v<ExprStmt>);
static_assert(std::is_nothrow_destructible_v<CallExpr>);
static_assert(std::is_nothrow_destructible_v<IntegerLiteral>);
static_assert(std::is_nothrow_destructible_v<StringLiteral>);
static_assert(std::is_nothrow_destructible_v<NullLiteral>);
static_assert(std::is_nothrow_destructible_v<Identifier>);
static_assert(noexcept(std::declval<ASTNode&>().detachChildren(
    std::declval<std::unique_ptr<ASTNode>&>())));

// Plan 0002 T2-OWN-2: the pseudo-call nodes are nothrow destructible like every other node.
static_assert(std::is_nothrow_destructible_v<EchoCall>);
static_assert(std::is_nothrow_destructible_v<TypeofCall>);

/// A chain of @p depth nested pseudo-calls `typeof(typeof(...typeof("x")...))`, built
/// iteratively (plan 0002 T2-OWN-2).
[[nodiscard]] std::unique_ptr<ASTNode> makeNestedTypeofCalls(std::size_t depth) {
    std::unique_ptr<ASTNode> node = std::make_unique<StringLiteral>(SourceLocation{}, "x");
    for (std::size_t level = 0; level < depth; ++level) {
        node = std::make_unique<TypeofCall>(SourceLocation{}, std::move(node));
    }
    return node;
}

/// A chain of @p depth nested calls `f(f(...f()...))`, built iteratively.
[[nodiscard]] std::unique_ptr<ASTNode> makeNestedCalls(std::size_t depth) {
    std::unique_ptr<ASTNode> node = makeCall("f", {});
    for (std::size_t level = 0; level < depth; ++level) {
        node = makeCall("f", argumentList(std::move(node)));
    }
    return node;
}

/// `function f(): Integer:` whose body is `return <expression>`.
[[nodiscard]] std::shared_ptr<const FunctionDecl>
makeFunctionReturning(std::unique_ptr<ASTNode> expression) {
    std::vector<std::unique_ptr<ASTNode>> statements;
    statements.push_back(std::make_unique<ReturnStmt>(SourceLocation{2, 5}, std::move(expression)));
    auto body = std::make_unique<Block>(SourceLocation{2, 5}, std::move(statements));
    return std::make_shared<const FunctionDecl>(SourceLocation{1, 10}, "f",
                                                std::vector<std::unique_ptr<Param>>{},
                                                DeclaredType{TypeName::Integer, false},
                                                std::move(body));
}

} // namespace

TEST_CASE("T-OWN-4 a call with 200,000 arguments is destroyed without recursion") {
    std::vector<std::unique_ptr<ASTNode>> arguments;
    arguments.reserve(kLargeCount);
    for (std::size_t index = 0; index < kLargeCount; ++index) {
        arguments.push_back(makeIntegerLiteral(static_cast<std::int64_t>(index)));
    }
    std::unique_ptr<CallExpr> call = makeCall("f", std::move(arguments));
    CHECK(call->arguments().size() == kLargeCount);
    call.reset();
    CHECK(call == nullptr);
}

TEST_CASE("T-OWN-4 a chain of 200,000 nested calls is destroyed without recursion") {
    std::unique_ptr<ASTNode> chain = makeNestedCalls(kLargeCount);
    chain.reset();
    CHECK(chain == nullptr);
}

TEST_CASE("T-OWN-4 a FunctionDecl owning a deep AST is destroyed without recursion") {
    std::shared_ptr<const FunctionDecl> declaration =
        makeFunctionReturning(makeNestedCalls(kLargeCount));
    declaration.reset();
    CHECK(declaration == nullptr);
}

TEST_CASE("T-OWN-5 an AST nested to the parser limit and a childless test node are destroyed") {
    std::shared_ptr<const FunctionDecl> declaration =
        makeFunctionReturning(makeNestedCalls(ExecutionContext::kMaxParseNesting));
    declaration.reset();

    std::unique_ptr<CallExpr> call =
        makeCall("f", argumentList(std::make_unique<ChildlessNode>(), makeIntegerLiteral(1)));
    call.reset();
    CHECK(call == nullptr);
}

TEST_CASE("T2-OWN-2 a chain of 200,000 nested TypeofCall nodes is destroyed without recursion") {
    SECTION("the bare chain") {
        std::unique_ptr<ASTNode> chain = makeNestedTypeofCalls(kLargeCount);
        CHECK(chain->kind() == NodeKind::TypeofCall);
        chain.reset();
        CHECK(chain == nullptr);
    }
    SECTION("the chain as an echo argument in a statement owned by a FunctionDecl") {
        auto echo =
            std::make_unique<EchoCall>(SourceLocation{}, makeNestedTypeofCalls(kLargeCount));
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(std::make_unique<ExprStmt>(std::move(echo)));
        auto body = std::make_unique<Block>(SourceLocation{2, 5}, std::move(statements));
        auto declaration = std::make_shared<const FunctionDecl>(
            SourceLocation{1, 10}, "f", std::vector<std::unique_ptr<Param>>{},
            DeclaredType{TypeName::Null, false}, std::move(body));
        declaration.reset();
        CHECK(declaration == nullptr);
    }
    SECTION("alternating EchoCall and TypeofCall nodes inside a call argument") {
        std::unique_ptr<ASTNode> node = makeIntegerLiteral(1);
        for (std::size_t level = 0; level < kLargeCount; ++level) {
            if (level % 2 == 0) {
                node = std::make_unique<TypeofCall>(SourceLocation{}, std::move(node));
            } else {
                node = std::make_unique<EchoCall>(SourceLocation{}, std::move(node));
            }
        }
        std::unique_ptr<CallExpr> call = makeCall("f", argumentList(std::move(node)));
        call.reset();
        CHECK(call == nullptr);
    }
}

TEST_CASE("Plan 0002 pseudo-call nodes keep the keyword location and own their argument") {
    SECTION("EchoCall") {
        const EchoCall echo(SourceLocation{2, 5},
                            std::make_unique<StringLiteral>(SourceLocation{2, 10}, "x"));
        CHECK(echo.kind() == NodeKind::EchoCall);
        CHECK(echo.location() == SourceLocation{2, 5});
        CHECK(echo.argument().kind() == NodeKind::StringLiteral);
        CHECK(echo.argument().location() == SourceLocation{2, 10});
    }
    SECTION("TypeofCall") {
        const TypeofCall typeOf(SourceLocation{2, 10},
                                makeIntegerLiteral(1, SourceLocation{2, 17}));
        CHECK(typeOf.kind() == NodeKind::TypeofCall);
        CHECK(typeOf.location() == SourceLocation{2, 10});
        CHECK(typeOf.argument().kind() == NodeKind::IntegerLiteral);
        CHECK(typeOf.argument().location() == SourceLocation{2, 17});
    }
    SECTION("a null argument is an internal error") {
        CHECK_THROWS_AS(EchoCall(SourceLocation{}, nullptr), InternalError);
        CHECK_THROWS_AS(TypeofCall(SourceLocation{}, nullptr), InternalError);
    }
    SECTION("ExprStmt accepts a call or pseudo-call and rejects any other expression") {
        const ExprStmt echoStatement(
            std::make_unique<EchoCall>(SourceLocation{2, 5}, makeIntegerLiteral(1)));
        CHECK(echoStatement.location() == SourceLocation{2, 5});
        CHECK(echoStatement.expression().kind() == NodeKind::EchoCall);
        const ExprStmt typeofStatement(
            std::make_unique<TypeofCall>(SourceLocation{3, 5}, makeIntegerLiteral(1)));
        CHECK(typeofStatement.expression().kind() == NodeKind::TypeofCall);
        const ExprStmt callStatement(makeCall("f", {}, SourceLocation{4, 5}));
        CHECK(callStatement.expression().kind() == NodeKind::CallExpr);
        CHECK_THROWS_AS(ExprStmt(makeIntegerLiteral(1)), InternalError);
        CHECK_THROWS_AS(ExprStmt(nullptr), InternalError);
    }
}

namespace {

// Plan 0003 §4.14.2: destructors stay nothrow, and the Identifier and Param constructors are no
// longer noexcept because they copy their name (std::bad_alloc).
static_assert(std::is_nothrow_destructible_v<BooleanLiteral>);
static_assert(std::is_nothrow_destructible_v<UnaryExpr>);
static_assert(std::is_nothrow_destructible_v<BinaryExpr>);
static_assert(std::is_nothrow_destructible_v<LetDecl>);
static_assert(std::is_nothrow_destructible_v<ConstDecl>);
static_assert(std::is_nothrow_destructible_v<SymbolDecl>);
static_assert(std::is_nothrow_destructible_v<AssignStmt>);
static_assert(!std::is_nothrow_constructible_v<Identifier, SourceLocation, std::string_view>);
static_assert(
    !std::is_nothrow_constructible_v<Param, SourceLocation, std::string_view, DeclaredType>);

/// More than 22 bytes: longer than the small-string buffer of both libstdc++ and libc++, so a
/// `std::string` holding it owns a heap allocation (T3-ARCH-9).
constexpr std::string_view kLongName = "a_node_name_longer_than_any_small_string_buffer";
static_assert(kLongName.size() > 22);

/// 10,000 declarations and 10,000 assignments (T3-NEST-5).
constexpr std::size_t kStatementCount = 10'000;

/// T3-ARCH-9 for one node class. @p makeNode builds a node (owned by any smart pointer) whose
/// name is the given view.
///
/// First the source string is overwritten in place: its heap buffer stays allocated, so a node
/// that still viewed it would read the new bytes (a clean check failure), never freed memory.
/// Only if that passes is a second source string destroyed before name() is read, so no
/// heap-use-after-free is reached under ASan while a node still holds a view.
template <typename MakeNode>
void checkNodeOwnsName(MakeNode makeNode) {
    {
        std::string text(kLongName);
        const auto node = makeNode(std::string_view{text});
        std::fill(text.begin(), text.end(), '#');
        REQUIRE(node->name() == kLongName);
    }
    {
        auto text = std::make_unique<std::string>(kLongName);
        const auto node = makeNode(std::string_view{*text});
        text.reset();
        CHECK(node->name() == kLongName);
    }
}

/// `function <name>(): Integer:` whose body is `return 1`.
[[nodiscard]] std::shared_ptr<const FunctionDecl> makeFunctionNamed(std::string_view name) {
    std::vector<std::unique_ptr<ASTNode>> statements;
    statements.push_back(std::make_unique<ReturnStmt>(SourceLocation{2, 5}, makeIntegerLiteral(1)));
    auto body = std::make_unique<Block>(SourceLocation{2, 5}, std::move(statements));
    return std::make_shared<const FunctionDecl>(SourceLocation{1, 10}, name,
                                                std::vector<std::unique_ptr<Param>>{},
                                                DeclaredType{TypeName::Integer, false},
                                                std::move(body));
}

/// A left-associative chain of @p depth `==`/`!=` operators, `((1 == 1) != 1) == ...`, built
/// iteratively; each operator's left operand is the previous chain.
[[nodiscard]] std::unique_ptr<ASTNode> makeLeftEqualityChain(std::size_t depth) {
    std::unique_ptr<ASTNode> node = makeIntegerLiteral(1);
    for (std::size_t level = 0; level < depth; ++level) {
        const BinaryOperator op = (level % 2 == 0) ? BinaryOperator::Equal : BinaryOperator::NotEqual;
        node = std::make_unique<BinaryExpr>(op, SourceLocation{}, std::move(node),
                                            makeIntegerLiteral(1));
    }
    return node;
}

/// A chain of @p depth `==` operators nested through the right operand, `1 == (1 == (...))`,
/// built iteratively (not parser output; checks the right child's destruction path).
[[nodiscard]] std::unique_ptr<ASTNode> makeRightEqualityChain(std::size_t depth) {
    std::unique_ptr<ASTNode> node = std::make_unique<BooleanLiteral>(SourceLocation{}, true);
    for (std::size_t level = 0; level < depth; ++level) {
        node = std::make_unique<BinaryExpr>(BinaryOperator::Equal, SourceLocation{},
                                            makeIntegerLiteral(1), std::move(node));
    }
    return node;
}

/// @p depth levels alternating UnaryExpr (`!`) and BinaryExpr (`!=`), built iteratively.
[[nodiscard]] std::unique_ptr<ASTNode> makeMixedOperatorNesting(std::size_t depth) {
    std::unique_ptr<ASTNode> node = std::make_unique<BooleanLiteral>(SourceLocation{}, false);
    for (std::size_t level = 0; level < depth; ++level) {
        if (level % 2 == 0) {
            node = std::make_unique<UnaryExpr>(SourceLocation{}, UnaryOperator::Not,
                                               std::move(node));
        } else {
            node = std::make_unique<BinaryExpr>(BinaryOperator::NotEqual, SourceLocation{},
                                                std::move(node),
                                                std::make_unique<BooleanLiteral>(SourceLocation{},
                                                                                 true));
        }
    }
    return node;
}

/// A FunctionDecl `main` whose body holds @p statements.
[[nodiscard]] std::shared_ptr<const FunctionDecl>
makeMainWithBody(std::vector<std::unique_ptr<ASTNode>> statements) {
    auto body = std::make_unique<Block>(SourceLocation{2, 5}, std::move(statements));
    return std::make_shared<const FunctionDecl>(SourceLocation{1, 10}, "main",
                                                std::vector<std::unique_ptr<Param>>{},
                                                std::nullopt, std::move(body));
}

} // namespace

TEST_CASE("T3-ARCH-9 every named node owns its name text") {
    SECTION("Identifier") {
        checkNodeOwnsName([](std::string_view name) {
            return std::make_unique<Identifier>(SourceLocation{2, 5}, name);
        });
    }
    SECTION("Param") {
        checkNodeOwnsName([](std::string_view name) {
            return std::make_unique<Param>(SourceLocation{1, 12}, name,
                                           DeclaredType{TypeName::Integer, false});
        });
    }
    SECTION("FunctionDecl") {
        checkNodeOwnsName([](std::string_view name) { return makeFunctionNamed(name); });
    }
    SECTION("LetDecl") {
        checkNodeOwnsName([](std::string_view name) {
            return std::make_unique<LetDecl>(SourceLocation{2, 5}, name, SourceLocation{2, 9},
                                             DeclaredType{TypeName::Integer, true}, nullptr);
        });
    }
    SECTION("ConstDecl") {
        checkNodeOwnsName([](std::string_view name) {
            return std::make_unique<ConstDecl>(SourceLocation{1, 1}, name, SourceLocation{1, 7},
                                               DeclaredType{TypeName::Integer, false},
                                               makeIntegerLiteral(1));
        });
    }
    SECTION("SymbolDecl") {
        checkNodeOwnsName([](std::string_view name) {
            return std::make_unique<SymbolDecl>(SourceLocation{1, 8}, name);
        });
    }
    SECTION("AssignStmt") {
        checkNodeOwnsName([](std::string_view name) {
            return std::make_unique<AssignStmt>(SourceLocation{3, 5}, name,
                                                makeIntegerLiteral(2));
        });
    }
}

TEST_CASE("Plan 0003 asFunctionDecl shares FunctionDecl items and rejects other items") {
    SECTION("a FunctionDecl item shares the item's control block") {
        ModuleItem item = makeFunctionNamed("f");
        const std::weak_ptr<const ASTNode> observer = item;
        std::shared_ptr<const FunctionDecl> declaration = asFunctionDecl(item);
        REQUIRE(declaration != nullptr);
        CHECK(static_cast<const ASTNode*>(declaration.get()) == item.get());
        CHECK(item.use_count() == 2);
        CHECK_FALSE(declaration.owner_before(item));
        CHECK_FALSE(item.owner_before(declaration));

        item.reset();
        CHECK_FALSE(observer.expired());
        CHECK(declaration->name() == "f");
        declaration.reset();
        CHECK(observer.expired());
    }
    SECTION("ConstDecl and SymbolDecl items give null and take no ownership") {
        const ModuleItem constant = std::make_shared<const ConstDecl>(
            SourceLocation{1, 1}, "limit", SourceLocation{1, 7},
            DeclaredType{TypeName::Integer, false}, makeIntegerLiteral(3));
        const ModuleItem symbol = std::make_shared<const SymbolDecl>(SourceLocation{2, 8}, "red");
        CHECK(asFunctionDecl(constant) == nullptr);
        CHECK(asFunctionDecl(symbol) == nullptr);
        CHECK(constant.use_count() == 1);
        CHECK(symbol.use_count() == 1);
    }
    SECTION("an item of any other kind gives null") {
        const ModuleItem other = std::make_shared<const Identifier>(SourceLocation{1, 1}, "x");
        CHECK(asFunctionDecl(other) == nullptr);
    }
    SECTION("a null item is an internal error") {
        CHECK_THROWS_AS(asFunctionDecl(ModuleItem{}), InternalError);
        CHECK_THROWS_AS(asFunctionDecl(nullptr), InternalError);
    }
    SECTION("a Program holds FunctionDecl, ConstDecl, and SymbolDecl items in order") {
        Program program;
        program.push_back(std::make_shared<const ConstDecl>(
            SourceLocation{1, 1}, "limit", SourceLocation{1, 7},
            DeclaredType{TypeName::Integer, false}, makeIntegerLiteral(3)));
        program.push_back(std::make_shared<const SymbolDecl>(SourceLocation{2, 8}, "red"));
        program.push_back(makeFunctionNamed("main"));
        REQUIRE(program.size() == 3);
        CHECK(program[0]->kind() == NodeKind::ConstDecl);
        CHECK(program[1]->kind() == NodeKind::SymbolDecl);
        CHECK(program[2]->kind() == NodeKind::FunctionDecl);
        REQUIRE(asFunctionDecl(program[2]) != nullptr);
        CHECK(asFunctionDecl(program[2])->name() == "main");
    }
}

TEST_CASE("Plan 0003 declaration, assignment, and operator nodes keep their parts") {
    SECTION("BooleanLiteral") {
        const BooleanLiteral literal(SourceLocation{2, 12}, true);
        CHECK(literal.kind() == NodeKind::BooleanLiteral);
        CHECK(literal.location() == SourceLocation{2, 12});
        CHECK(literal.value());
        CHECK_FALSE(BooleanLiteral(SourceLocation{}, false).value());
    }
    SECTION("UnaryExpr") {
        const UnaryExpr negation(SourceLocation{2, 12}, UnaryOperator::Not,
                                 makeIdentifier("flag", SourceLocation{2, 13}));
        CHECK(negation.kind() == NodeKind::UnaryExpr);
        CHECK(negation.location() == SourceLocation{2, 12});
        CHECK(negation.op() == UnaryOperator::Not);
        CHECK(negation.operand().location() == SourceLocation{2, 13});
        CHECK_THROWS_AS(UnaryExpr(SourceLocation{}, UnaryOperator::Not, nullptr), InternalError);
    }
    SECTION("BinaryExpr") {
        const BinaryExpr equality(BinaryOperator::NotEqual, SourceLocation{2, 14},
                                  makeIdentifier("a", SourceLocation{2, 12}),
                                  makeIntegerLiteral(1, SourceLocation{2, 17}));
        CHECK(equality.kind() == NodeKind::BinaryExpr);
        CHECK(equality.location() == SourceLocation{2, 12});
        CHECK(equality.operatorLocation() == SourceLocation{2, 14});
        CHECK(equality.op() == BinaryOperator::NotEqual);
        CHECK(equality.left().kind() == NodeKind::Identifier);
        CHECK(equality.right().location() == SourceLocation{2, 17});
        CHECK_THROWS_AS(BinaryExpr(BinaryOperator::Equal, SourceLocation{}, nullptr,
                                   makeIntegerLiteral(1)),
                        InternalError);
        CHECK_THROWS_AS(BinaryExpr(BinaryOperator::Equal, SourceLocation{},
                                   makeIntegerLiteral(1), nullptr),
                        InternalError);
    }
    SECTION("LetDecl with and without an initializer") {
        const LetDecl initialized(SourceLocation{2, 5}, "count", SourceLocation{2, 9},
                                  DeclaredType{TypeName::Integer, false},
                                  makeIntegerLiteral(0, SourceLocation{2, 25}));
        CHECK(initialized.kind() == NodeKind::LetDecl);
        CHECK(initialized.location() == SourceLocation{2, 5});
        CHECK(initialized.nameLocation() == SourceLocation{2, 9});
        CHECK(initialized.type() == DeclaredType{TypeName::Integer, false});
        REQUIRE(initialized.initializer() != nullptr);
        CHECK(initialized.initializer()->location() == SourceLocation{2, 25});

        const LetDecl uninitialized(SourceLocation{3, 5}, "flag", SourceLocation{3, 9},
                                    DeclaredType{TypeName::Boolean, true}, nullptr);
        CHECK(uninitialized.type() == DeclaredType{TypeName::Boolean, true});
        CHECK(uninitialized.initializer() == nullptr);
    }
    SECTION("ConstDecl with and without an initializer") {
        const ConstDecl initialized(SourceLocation{1, 1}, "limit", SourceLocation{1, 7},
                                    DeclaredType{TypeName::Symbol, false},
                                    makeIdentifier("red", SourceLocation{1, 22}));
        CHECK(initialized.kind() == NodeKind::ConstDecl);
        CHECK(initialized.location() == SourceLocation{1, 1});
        CHECK(initialized.nameLocation() == SourceLocation{1, 7});
        CHECK(initialized.type() == DeclaredType{TypeName::Symbol, false});
        REQUIRE(initialized.initializer() != nullptr);
        CHECK(initialized.initializer()->kind() == NodeKind::Identifier);

        const ConstDecl uninitialized(SourceLocation{2, 5}, "later", SourceLocation{2, 11},
                                      DeclaredType{TypeName::String, true}, nullptr);
        CHECK(uninitialized.initializer() == nullptr);
    }
    SECTION("SymbolDecl") {
        const SymbolDecl symbol(SourceLocation{1, 8}, "red");
        CHECK(symbol.kind() == NodeKind::SymbolDecl);
        CHECK(symbol.location() == SourceLocation{1, 8});
        CHECK(symbol.name() == "red");
    }
    SECTION("AssignStmt") {
        const AssignStmt assignment(SourceLocation{3, 5}, "count",
                                    makeIntegerLiteral(2, SourceLocation{3, 13}));
        CHECK(assignment.kind() == NodeKind::AssignStmt);
        CHECK(assignment.location() == SourceLocation{3, 5});
        CHECK(assignment.name() == "count");
        CHECK(assignment.value().location() == SourceLocation{3, 13});
        CHECK_THROWS_AS(AssignStmt(SourceLocation{}, "count", nullptr), InternalError);
    }
}

TEST_CASE("T3-NEST-5 a body with 10,000 let declarations and 10,000 assignments is destroyed") {
    std::vector<std::unique_ptr<ASTNode>> statements;
    statements.reserve(2 * kStatementCount);
    for (std::size_t index = 0; index < kStatementCount; ++index) {
        const std::string name = "value_" + std::to_string(index);
        statements.push_back(std::make_unique<LetDecl>(
            SourceLocation{}, name, SourceLocation{}, DeclaredType{TypeName::Integer, false},
            makeIntegerLiteral(static_cast<std::int64_t>(index))));
    }
    for (std::size_t index = 0; index < kStatementCount; ++index) {
        const std::string name = "value_" + std::to_string(index);
        statements.push_back(std::make_unique<AssignStmt>(
            SourceLocation{}, name, makeIntegerLiteral(static_cast<std::int64_t>(index) + 1)));
    }
    std::shared_ptr<const FunctionDecl> declaration = makeMainWithBody(std::move(statements));
    REQUIRE(declaration->body().statements().size() == 2 * kStatementCount);
    CHECK(declaration->body().statements().front()->kind() == NodeKind::LetDecl);
    CHECK(declaration->body().statements().back()->kind() == NodeKind::AssignStmt);
    declaration.reset();
    CHECK(declaration == nullptr);
}

TEST_CASE("T3-NEST-5 operator expressions are destroyed without recursion per node") {
    SECTION("an equality chain at the parser nesting limit, returned from a function") {
        std::shared_ptr<const FunctionDecl> declaration =
            makeFunctionReturning(makeLeftEqualityChain(ExecutionContext::kMaxParseNesting));
        declaration.reset();
        CHECK(declaration == nullptr);
    }
    SECTION("alternating ! and != at the parser nesting limit") {
        std::unique_ptr<ASTNode> expression =
            makeMixedOperatorNesting(ExecutionContext::kMaxParseNesting);
        CHECK(expression->kind() == NodeKind::BinaryExpr); // 256 levels: the last is a `!=`.
        expression.reset();
        CHECK(expression == nullptr);
    }
    SECTION("a left-associative chain of 200,000 operators") {
        std::unique_ptr<ASTNode> chain = makeLeftEqualityChain(kLargeCount);
        CHECK(chain->kind() == NodeKind::BinaryExpr);
        chain.reset();
        CHECK(chain == nullptr);
    }
    SECTION("a chain of 200,000 operators nested through the right operand") {
        std::unique_ptr<ASTNode> chain = makeRightEqualityChain(kLargeCount);
        chain.reset();
        CHECK(chain == nullptr);
    }
    SECTION("200,000 mixed levels as let, assignment, and module-level const initializers") {
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(std::make_unique<LetDecl>(
            SourceLocation{}, "flag", SourceLocation{}, DeclaredType{TypeName::Boolean, false},
            makeMixedOperatorNesting(kLargeCount)));
        statements.push_back(
            std::make_unique<AssignStmt>(SourceLocation{}, "flag",
                                         makeMixedOperatorNesting(kLargeCount)));
        std::shared_ptr<const FunctionDecl> declaration = makeMainWithBody(std::move(statements));
        declaration.reset();
        CHECK(declaration == nullptr);

        ModuleItem constant = std::make_shared<const ConstDecl>(
            SourceLocation{}, "flag", SourceLocation{}, DeclaredType{TypeName::Boolean, false},
            makeMixedOperatorNesting(kLargeCount));
        constant.reset();
        CHECK(constant == nullptr);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 3: the FloatLiteral node (sections 4.4, 6.1; P1-T2).
// ---------------------------------------------------------------------------------------------

namespace {

static_assert(std::is_nothrow_destructible_v<FloatLiteral>);
static_assert(std::is_nothrow_constructible_v<FloatLiteral, SourceLocation, double>);

/// The bit pattern of @p value, for bit-exact comparison (plan 0004 section 9 "Observability
/// note").
[[nodiscard]] std::uint64_t floatBits(double value) noexcept {
    return std::bit_cast<std::uint64_t>(value);
}

} // namespace

TEST_CASE("Plan 0004 FloatLiteral keeps its value, location, and kind") {
    SECTION("1.5 at 2:12") {
        const FloatLiteral literal(SourceLocation{2, 12}, 1.5);
        CHECK(literal.kind() == NodeKind::FloatLiteral);
        CHECK(literal.location() == SourceLocation{2, 12});
        CHECK(floatBits(literal.value()) == floatBits(1.5));
    }
    SECTION("a negative literal holds the negative value") {
        const FloatLiteral literal(SourceLocation{3, 20}, -0.5);
        CHECK(literal.location() == SourceLocation{3, 20});
        CHECK(floatBits(literal.value()) == floatBits(-0.5));
    }
    SECTION("boundary values are stored bit-exactly") {
        for (const double value :
             {0.0, std::numeric_limits<double>::max(), -std::numeric_limits<double>::max(),
              std::numeric_limits<double>::denorm_min(), 0.1}) {
            CAPTURE(value);
            const FloatLiteral literal(SourceLocation{}, value);
            CHECK(floatBits(literal.value()) == floatBits(value));
        }
    }
    SECTION("FloatLiteral is distinct from every other literal kind") {
        const FloatLiteral literal(SourceLocation{}, 1.0);
        CHECK(literal.kind() != NodeKind::IntegerLiteral);
        CHECK(literal.kind() != NodeKind::StringLiteral);
        CHECK(literal.kind() != NodeKind::NullLiteral);
        CHECK(literal.kind() != NodeKind::BooleanLiteral);
    }
}

TEST_CASE("Plan 0004 FloatLiteral has no children and is destroyed without recursion") {
    SECTION("detachChildren pushes nothing") {
        FloatLiteral literal(SourceLocation{}, 2.5);
        std::unique_ptr<ASTNode> worklist;
        literal.detachChildren(worklist);
        CHECK(worklist == nullptr);
    }
    SECTION("a call with 200,000 Float literal arguments") {
        std::vector<std::unique_ptr<ASTNode>> arguments;
        arguments.reserve(kLargeCount);
        for (std::size_t index = 0; index < kLargeCount; ++index) {
            arguments.push_back(std::make_unique<FloatLiteral>(SourceLocation{}, 0.5));
        }
        auto call = makeCall("f", std::move(arguments));
        REQUIRE(call->arguments().size() == kLargeCount);
        CHECK(call->arguments().back()->kind() == NodeKind::FloatLiteral);
        call.reset();
        CHECK(call == nullptr);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 6: the NumericCall node (sections 4.11, 6.1; P1-T2) with the `Round` and
// `RoundBanker` functions: construction, accessors with and without a second argument, kind(),
// detachChildren, and destruction of deep chains through its arguments without recursion.
// ---------------------------------------------------------------------------------------------

namespace {

static_assert(std::is_nothrow_destructible_v<NumericCall>);
static_assert(noexcept(std::declval<const NumericCall&>().function()));
static_assert(noexcept(std::declval<const NumericCall&>().firstArgument()));
static_assert(noexcept(std::declval<const NumericCall&>().secondArgument()));

/// A chain of @p depth nested `round(round(...round(1.5)...))` calls through the first argument,
/// alternating Round and RoundBanker, built iteratively.
[[nodiscard]] std::unique_ptr<ASTNode> makeNestedNumericCalls(std::size_t depth) {
    std::unique_ptr<ASTNode> node = std::make_unique<FloatLiteral>(SourceLocation{}, 1.5);
    for (std::size_t level = 0; level < depth; ++level) {
        const NumericFunction function =
            level % 2 == 0 ? NumericFunction::Round : NumericFunction::RoundBanker;
        node = std::make_unique<NumericCall>(SourceLocation{}, function, std::move(node), nullptr);
    }
    return node;
}

} // namespace

TEST_CASE("Plan 0004 NumericCall keeps its function, keyword location, and arguments") {
    SECTION("round(1.5) without a second argument") {
        const NumericCall call(SourceLocation{2, 12}, NumericFunction::Round,
                               std::make_unique<FloatLiteral>(SourceLocation{2, 18}, 1.5),
                               nullptr);
        CHECK(call.kind() == NodeKind::NumericCall);
        CHECK(call.function() == NumericFunction::Round);
        CHECK(call.location() == SourceLocation{2, 12});
        CHECK(call.firstArgument().kind() == NodeKind::FloatLiteral);
        CHECK(call.firstArgument().location() == SourceLocation{2, 18});
        CHECK(call.secondArgument() == nullptr);
    }
    SECTION("round_banker(x) without a second argument") {
        const NumericCall call(SourceLocation{3, 5}, NumericFunction::RoundBanker,
                               makeIdentifier("x", SourceLocation{3, 18}), nullptr);
        CHECK(call.kind() == NodeKind::NumericCall);
        CHECK(call.function() == NumericFunction::RoundBanker);
        CHECK(call.location() == SourceLocation{3, 5});
        CHECK(call.firstArgument().kind() == NodeKind::Identifier);
        CHECK(call.firstArgument().location() == SourceLocation{3, 18});
        CHECK(call.secondArgument() == nullptr);
    }
    SECTION("with a second argument (the node does not check arity; the parser does)") {
        const NumericCall call(SourceLocation{4, 12}, NumericFunction::Round,
                               std::make_unique<FloatLiteral>(SourceLocation{4, 18}, 1.5),
                               makeIntegerLiteral(2, SourceLocation{4, 23}));
        CHECK(call.function() == NumericFunction::Round);
        CHECK(call.firstArgument().location() == SourceLocation{4, 18});
        REQUIRE(call.secondArgument() != nullptr);
        CHECK(call.secondArgument()->kind() == NodeKind::IntegerLiteral);
        CHECK(call.secondArgument()->location() == SourceLocation{4, 23});
    }
    SECTION("NumericCall is distinct from the other pseudo-call kinds") {
        const NumericCall call(SourceLocation{}, NumericFunction::Round, makeIntegerLiteral(1),
                               nullptr);
        CHECK(call.kind() != NodeKind::EchoCall);
        CHECK(call.kind() != NodeKind::TypeofCall);
        CHECK(call.kind() != NodeKind::CallExpr);
        CHECK(NumericFunction::Round != NumericFunction::RoundBanker);
    }
    SECTION("a null first argument is an internal error") {
        CHECK_THROWS_AS(NumericCall(SourceLocation{}, NumericFunction::Round, nullptr, nullptr),
                        InternalError);
        CHECK_THROWS_AS(NumericCall(SourceLocation{}, NumericFunction::RoundBanker, nullptr,
                                    makeIntegerLiteral(1)),
                        InternalError);
    }
    SECTION("ExprStmt accepts a NumericCall (a pseudo-call may be a statement)") {
        const ExprStmt statement(std::make_unique<NumericCall>(
            SourceLocation{2, 5}, NumericFunction::Round,
            std::make_unique<FloatLiteral>(SourceLocation{2, 11}, 1.5), nullptr));
        CHECK(statement.location() == SourceLocation{2, 5});
        CHECK(statement.expression().kind() == NodeKind::NumericCall);
    }
}

TEST_CASE("Plan 0004 NumericCall detaches its arguments and is destroyed without recursion") {
    SECTION("a call holding both arguments is destroyed") {
        // The worklist then holds two linked nodes; only the destruction helper may unlink them,
        // so this section hands both arguments to the destructor instead of to detachChildren.
        auto call = std::make_unique<NumericCall>(
            SourceLocation{}, NumericFunction::Round,
            std::make_unique<FloatLiteral>(SourceLocation{}, 1.5), makeIntegerLiteral(2));
        REQUIRE(call->secondArgument() != nullptr);
        call.reset();
        CHECK(call == nullptr);
    }
    SECTION("detachChildren without a second argument pushes only the first") {
        NumericCall call(SourceLocation{}, NumericFunction::RoundBanker, makeIntegerLiteral(1),
                         nullptr);
        std::unique_ptr<ASTNode> worklist;
        call.detachChildren(worklist);
        REQUIRE(worklist != nullptr);
        CHECK(worklist->kind() == NodeKind::IntegerLiteral);
    }
    SECTION("a chain of 200,000 nested NumericCall nodes") {
        std::unique_ptr<ASTNode> chain = makeNestedNumericCalls(kLargeCount);
        CHECK(chain->kind() == NodeKind::NumericCall);
        chain.reset();
        CHECK(chain == nullptr);
    }
    SECTION("deep chains in both arguments, returned from a function") {
        auto call = std::make_unique<NumericCall>(SourceLocation{}, NumericFunction::Round,
                                                  makeNestedNumericCalls(kLargeCount),
                                                  makeNestedCalls(kLargeCount));
        std::shared_ptr<const FunctionDecl> declaration = makeFunctionReturning(std::move(call));
        declaration.reset();
        CHECK(declaration == nullptr);
    }
    SECTION("alternating NumericCall and TypeofCall nodes as a statement") {
        std::unique_ptr<ASTNode> node = makeIntegerLiteral(1);
        for (std::size_t level = 0; level < kLargeCount; ++level) {
            if (level % 2 == 0) {
                node = std::make_unique<NumericCall>(SourceLocation{}, NumericFunction::Round,
                                                     std::move(node), nullptr);
            } else {
                node = std::make_unique<TypeofCall>(SourceLocation{}, std::move(node));
            }
        }
        node = std::make_unique<NumericCall>(SourceLocation{}, NumericFunction::RoundBanker,
                                             std::move(node), nullptr);
        auto statement = std::make_unique<ExprStmt>(std::move(node));
        statement.reset();
        CHECK(statement == nullptr);
    }
}

TEST_CASE("Plan 0004 NumericCall holds RoundFloat and RoundFloatBanker with or without precision") {
    struct FunctionCase {
        NumericFunction function;
        std::size_t keywordLength;
    };
    constexpr std::array<FunctionCase, 2> functions{{
        {NumericFunction::RoundFloat, 11},
        {NumericFunction::RoundFloatBanker, 18},
    }};
    // Sections are not nested in the loop (Catch2 runs each SECTION once per test run); every
    // enumerator is checked in each section instead.
    SECTION("without a second argument") {
        for (const FunctionCase& functionCase : functions) {
            CAPTURE(functionCase.keywordLength);
            const std::size_t firstColumn = 12 + functionCase.keywordLength + 1;
            const NumericCall call(
                SourceLocation{2, 12}, functionCase.function,
                std::make_unique<FloatLiteral>(SourceLocation{2, firstColumn}, 3.6), nullptr);
            CHECK(call.kind() == NodeKind::NumericCall);
            CHECK(call.function() == functionCase.function);
            CHECK(call.location() == SourceLocation{2, 12});
            CHECK(call.firstArgument().kind() == NodeKind::FloatLiteral);
            CHECK(call.firstArgument().location() == SourceLocation{2, firstColumn});
            CHECK(call.secondArgument() == nullptr);
        }
    }
    SECTION("with a precision argument") {
        for (const FunctionCase& functionCase : functions) {
            CAPTURE(functionCase.keywordLength);
            const std::size_t firstColumn = 12 + functionCase.keywordLength + 1;
            const NumericCall call(
                SourceLocation{2, 12}, functionCase.function,
                std::make_unique<FloatLiteral>(SourceLocation{2, firstColumn}, 1.5),
                makeIntegerLiteral(2, SourceLocation{2, firstColumn + 5}));
            CHECK(call.function() == functionCase.function);
            CHECK(call.firstArgument().location() == SourceLocation{2, firstColumn});
            REQUIRE(call.secondArgument() != nullptr);
            CHECK(call.secondArgument()->kind() == NodeKind::IntegerLiteral);
            CHECK(call.secondArgument()->location() == SourceLocation{2, firstColumn + 5});
        }
    }
    SECTION("a call holding value and precision is destroyed") {
        for (const FunctionCase& functionCase : functions) {
            auto call = std::make_unique<NumericCall>(
                SourceLocation{}, functionCase.function,
                std::make_unique<FloatLiteral>(SourceLocation{}, 1.5), makeIntegerLiteral(2));
            call.reset();
            CHECK(call == nullptr);
        }
    }
    SECTION("a null first argument is an internal error") {
        for (const FunctionCase& functionCase : functions) {
            CHECK_THROWS_AS(NumericCall(SourceLocation{}, functionCase.function, nullptr,
                                        makeIntegerLiteral(2)),
                            InternalError);
        }
    }
    SECTION("the four rounding enumerators are distinct") {
        const std::array<NumericFunction, 4> all{
            NumericFunction::Round, NumericFunction::RoundBanker, NumericFunction::RoundFloat,
            NumericFunction::RoundFloatBanker};
        for (std::size_t left = 0; left < all.size(); ++left) {
            for (std::size_t right = left + 1; right < all.size(); ++right) {
                CHECK(all.at(left) != all.at(right));
            }
        }
    }
    SECTION("deep chains through both arguments of RoundFloatBanker are destroyed") {
        auto call = std::make_unique<NumericCall>(SourceLocation{},
                                                  NumericFunction::RoundFloatBanker,
                                                  makeNestedNumericCalls(kLargeCount),
                                                  makeNestedCalls(kLargeCount));
        std::shared_ptr<const FunctionDecl> declaration = makeFunctionReturning(std::move(call));
        declaration.reset();
        CHECK(declaration == nullptr);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 12: BinaryExpr with the arithmetic operators (sections 4.8.1, 6.1; P2-T2).
// ---------------------------------------------------------------------------------------------

namespace {

/// The five arithmetic operators of plan 0004 section 4.8.4, in source-text order.
constexpr std::array<BinaryOperator, 5> kArithmeticOperators{
    BinaryOperator::Add, BinaryOperator::Subtract, BinaryOperator::Multiply,
    BinaryOperator::Divide, BinaryOperator::Remainder};

/// A left-associative chain of @p depth arithmetic operators, `((1 + 1) - 1) * ...`, cycling
/// through the five operators, built iteratively.
[[nodiscard]] std::unique_ptr<ASTNode> makeLeftArithmeticChain(std::size_t depth) {
    std::unique_ptr<ASTNode> node = makeIntegerLiteral(1);
    for (std::size_t level = 0; level < depth; ++level) {
        const BinaryOperator op = kArithmeticOperators[level % kArithmeticOperators.size()];
        node = std::make_unique<BinaryExpr>(op, SourceLocation{}, std::move(node),
                                            makeIntegerLiteral(1));
    }
    return node;
}

/// A chain of @p depth arithmetic operators nested through the right operand,
/// `1 + (1 - (1 * ...))`, built iteratively.
[[nodiscard]] std::unique_ptr<ASTNode> makeRightArithmeticChain(std::size_t depth) {
    std::unique_ptr<ASTNode> node = std::make_unique<FloatLiteral>(SourceLocation{}, 1.5);
    for (std::size_t level = 0; level < depth; ++level) {
        const BinaryOperator op = kArithmeticOperators[level % kArithmeticOperators.size()];
        node = std::make_unique<BinaryExpr>(op, SourceLocation{}, makeIntegerLiteral(1),
                                            std::move(node));
    }
    return node;
}

} // namespace

TEST_CASE("Plan 0004 BinaryExpr keeps each arithmetic operator, its location, and its operands") {
    for (const BinaryOperator op : kArithmeticOperators) {
        CAPTURE(static_cast<int>(op));
        // `    return a + 1.5`: the left operand at 2:12, the operator at 2:14, the right at 2:16.
        const BinaryExpr binary(op, SourceLocation{2, 14},
                                makeIdentifier("a", SourceLocation{2, 12}),
                                std::make_unique<FloatLiteral>(SourceLocation{2, 16}, 1.5));
        CHECK(binary.kind() == NodeKind::BinaryExpr);
        CHECK(binary.op() == op);
        CHECK(binary.location() == SourceLocation{2, 12});
        CHECK(binary.operatorLocation() == SourceLocation{2, 14});
        CHECK(binary.left().kind() == NodeKind::Identifier);
        CHECK(binary.left().location() == SourceLocation{2, 12});
        CHECK(binary.right().kind() == NodeKind::FloatLiteral);
        CHECK(binary.right().location() == SourceLocation{2, 16});
        CHECK_THROWS_AS(BinaryExpr(op, SourceLocation{}, nullptr, makeIntegerLiteral(1)),
                        InternalError);
        CHECK_THROWS_AS(BinaryExpr(op, SourceLocation{}, makeIntegerLiteral(1), nullptr),
                        InternalError);
    }
    SECTION("the five operators are distinct from each other and from == and !=") {
        for (std::size_t first = 0; first < kArithmeticOperators.size(); ++first) {
            CHECK(kArithmeticOperators[first] != BinaryOperator::Equal);
            CHECK(kArithmeticOperators[first] != BinaryOperator::NotEqual);
            for (std::size_t second = first + 1; second < kArithmeticOperators.size(); ++second) {
                CHECK(kArithmeticOperators[first] != kArithmeticOperators[second]);
            }
        }
    }
    SECTION("an arithmetic node as an operand of an equality node") {
        // `(a * 2) == 6`: the outer node is located at its left operand, the inner node's `a`.
        auto product = std::make_unique<BinaryExpr>(BinaryOperator::Multiply,
                                                    SourceLocation{2, 14},
                                                    makeIdentifier("a", SourceLocation{2, 12}),
                                                    makeIntegerLiteral(2, SourceLocation{2, 16}));
        const BinaryExpr equality(BinaryOperator::Equal, SourceLocation{2, 18},
                                  std::move(product), makeIntegerLiteral(6, SourceLocation{2, 21}));
        CHECK(equality.location() == SourceLocation{2, 12});
        REQUIRE(equality.left().kind() == NodeKind::BinaryExpr);
        const auto& inner = static_cast<const BinaryExpr&>(equality.left());
        CHECK(inner.op() == BinaryOperator::Multiply);
        CHECK(inner.operatorLocation() == SourceLocation{2, 14});
    }
}

TEST_CASE("Plan 0004 arithmetic chains are destroyed without recursion per node") {
    SECTION("a chain at the parser nesting limit, returned from a function") {
        std::shared_ptr<const FunctionDecl> declaration =
            makeFunctionReturning(makeLeftArithmeticChain(ExecutionContext::kMaxParseNesting));
        declaration.reset();
        CHECK(declaration == nullptr);
    }
    SECTION("a left-associative chain of 200,000 operators") {
        std::unique_ptr<ASTNode> chain = makeLeftArithmeticChain(kLargeCount);
        CHECK(chain->kind() == NodeKind::BinaryExpr);
        chain.reset();
        CHECK(chain == nullptr);
    }
    SECTION("a chain of 200,000 operators nested through the right operand") {
        std::unique_ptr<ASTNode> chain = makeRightArithmeticChain(kLargeCount);
        chain.reset();
        CHECK(chain == nullptr);
    }
    SECTION("arithmetic chains of 200,000 operators mixed with == and ! as initializers") {
        std::unique_ptr<ASTNode> mixed = makeLeftArithmeticChain(kLargeCount);
        mixed = std::make_unique<BinaryExpr>(BinaryOperator::NotEqual, SourceLocation{},
                                             std::move(mixed),
                                             makeRightArithmeticChain(kLargeCount));
        mixed = std::make_unique<UnaryExpr>(SourceLocation{}, UnaryOperator::Not,
                                            std::move(mixed));
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(std::make_unique<LetDecl>(
            SourceLocation{}, "flag", SourceLocation{}, DeclaredType{TypeName::Boolean, false},
            std::move(mixed)));
        statements.push_back(std::make_unique<AssignStmt>(SourceLocation{}, "flag",
                                                          makeLeftArithmeticChain(kLargeCount)));
        std::shared_ptr<const FunctionDecl> declaration = makeMainWithBody(std::move(statements));
        declaration.reset();
        CHECK(declaration == nullptr);

        ModuleItem constant = std::make_shared<const ConstDecl>(
            SourceLocation{}, "total", SourceLocation{}, DeclaredType{TypeName::Integer, false},
            makeRightArithmeticChain(kLargeCount));
        constant.reset();
        CHECK(constant == nullptr);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 14: BinaryExpr with `Power` (sections 4.8.1, 6.1; P2-T2).
// ---------------------------------------------------------------------------------------------

namespace {

/// A right-nested `**` chain of @p depth operators, `2 ** (2 ** (2 ** ...))`, as the parser
/// builds `2 ** 2 ** 2 ...`, built iteratively.
[[nodiscard]] std::unique_ptr<ASTNode> makeRightPowerChain(std::size_t depth) {
    std::unique_ptr<ASTNode> node = makeIntegerLiteral(2);
    for (std::size_t level = 0; level < depth; ++level) {
        node = std::make_unique<BinaryExpr>(BinaryOperator::Power, SourceLocation{},
                                            makeIntegerLiteral(2), std::move(node));
    }
    return node;
}

} // namespace

TEST_CASE("Plan 0004 BinaryExpr keeps the ** operator, its location, and its operands") {
    // `    return a ** 0.5`: the left operand at 2:12, the `**` at 2:14, the right at 2:17.
    const BinaryExpr binary(BinaryOperator::Power, SourceLocation{2, 14},
                            makeIdentifier("a", SourceLocation{2, 12}),
                            std::make_unique<FloatLiteral>(SourceLocation{2, 17}, 0.5));
    CHECK(binary.kind() == NodeKind::BinaryExpr);
    CHECK(binary.op() == BinaryOperator::Power);
    CHECK(binary.location() == SourceLocation{2, 12});
    CHECK(binary.operatorLocation() == SourceLocation{2, 14});
    CHECK(binary.left().kind() == NodeKind::Identifier);
    CHECK(binary.left().location() == SourceLocation{2, 12});
    CHECK(binary.right().kind() == NodeKind::FloatLiteral);
    CHECK(binary.right().location() == SourceLocation{2, 17});
    CHECK_THROWS_AS(
        BinaryExpr(BinaryOperator::Power, SourceLocation{}, nullptr, makeIntegerLiteral(1)),
        InternalError);
    CHECK_THROWS_AS(
        BinaryExpr(BinaryOperator::Power, SourceLocation{}, makeIntegerLiteral(1), nullptr),
        InternalError);

    SECTION("Power is distinct from every other binary operator") {
        CHECK(BinaryOperator::Power != BinaryOperator::Equal);
        CHECK(BinaryOperator::Power != BinaryOperator::NotEqual);
        for (const BinaryOperator op : kArithmeticOperators) {
            CHECK(BinaryOperator::Power != op);
        }
    }
    SECTION("a right-nested chain keeps the inner ** as the right operand") {
        // `2 ** 3 ** 2`: the outer node at the first `2`, its right operand `3 ** 2`.
        auto inner = std::make_unique<BinaryExpr>(BinaryOperator::Power, SourceLocation{2, 19},
                                                  makeIntegerLiteral(3, SourceLocation{2, 17}),
                                                  makeIntegerLiteral(2, SourceLocation{2, 22}));
        const BinaryExpr outer(BinaryOperator::Power, SourceLocation{2, 14},
                               makeIntegerLiteral(2, SourceLocation{2, 12}), std::move(inner));
        CHECK(outer.location() == SourceLocation{2, 12});
        CHECK(outer.left().kind() == NodeKind::IntegerLiteral);
        REQUIRE(outer.right().kind() == NodeKind::BinaryExpr);
        const auto& right = static_cast<const BinaryExpr&>(outer.right());
        CHECK(right.op() == BinaryOperator::Power);
        CHECK(right.location() == SourceLocation{2, 17});
        CHECK(right.operatorLocation() == SourceLocation{2, 19});
    }
}

TEST_CASE("Plan 0004 ** chains are destroyed without recursion per node") {
    SECTION("a chain at the parser nesting limit, returned from a function") {
        std::shared_ptr<const FunctionDecl> declaration =
            makeFunctionReturning(makeRightPowerChain(ExecutionContext::kMaxParseNesting));
        declaration.reset();
        CHECK(declaration == nullptr);
    }
    SECTION("a right-nested chain of 200,000 operators") {
        std::unique_ptr<ASTNode> chain = makeRightPowerChain(kLargeCount);
        CHECK(chain->kind() == NodeKind::BinaryExpr);
        chain.reset();
        CHECK(chain == nullptr);
    }
    SECTION("a chain of 200,000 ** under ! and mixed with arithmetic, in let and const") {
        std::unique_ptr<ASTNode> mixed = std::make_unique<BinaryExpr>(
            BinaryOperator::Equal, SourceLocation{}, makeRightPowerChain(kLargeCount),
            makeLeftArithmeticChain(kLargeCount));
        mixed = std::make_unique<UnaryExpr>(SourceLocation{}, UnaryOperator::Not,
                                            std::move(mixed));
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(std::make_unique<LetDecl>(
            SourceLocation{}, "flag", SourceLocation{}, DeclaredType{TypeName::Boolean, false},
            std::move(mixed)));
        std::shared_ptr<const FunctionDecl> declaration = makeMainWithBody(std::move(statements));
        declaration.reset();
        CHECK(declaration == nullptr);

        ModuleItem constant = std::make_shared<const ConstDecl>(
            SourceLocation{}, "power", SourceLocation{}, DeclaredType{TypeName::Object, false},
            makeRightPowerChain(kLargeCount));
        constant.reset();
        CHECK(constant == nullptr);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 15: UnaryExpr with `Negate` (sections 4.8.1, 4.8.9, 6.1; P2-T2).
// ---------------------------------------------------------------------------------------------

namespace {

/// A chain of @p depth unary minus nodes, `-(-(-...x))`, as the parser builds `- - - x`, built
/// iteratively.
[[nodiscard]] std::unique_ptr<ASTNode> makeNegateChain(std::size_t depth) {
    std::unique_ptr<ASTNode> node = makeIdentifier("x", SourceLocation{});
    for (std::size_t level = 0; level < depth; ++level) {
        node = std::make_unique<UnaryExpr>(SourceLocation{}, UnaryOperator::Negate,
                                           std::move(node));
    }
    return node;
}

/// A chain of @p depth prefix operators alternating unary minus and `!`, `-!-!...x`, built
/// iteratively.
[[nodiscard]] std::unique_ptr<ASTNode> makeAlternatingPrefixChain(std::size_t depth) {
    std::unique_ptr<ASTNode> node = makeIdentifier("x", SourceLocation{});
    for (std::size_t level = 0; level < depth; ++level) {
        const UnaryOperator op = level % 2 == 0 ? UnaryOperator::Not : UnaryOperator::Negate;
        node = std::make_unique<UnaryExpr>(SourceLocation{}, op, std::move(node));
    }
    return node;
}

} // namespace

TEST_CASE("Plan 0004 UnaryExpr keeps the Negate operator, its location, and its operand") {
    // `    return -x`: the `-` at 2:12, the operand at 2:13.
    const UnaryExpr negation(SourceLocation{2, 12}, UnaryOperator::Negate,
                             makeIdentifier("x", SourceLocation{2, 13}));
    CHECK(negation.kind() == NodeKind::UnaryExpr);
    CHECK(negation.op() == UnaryOperator::Negate);
    CHECK(negation.location() == SourceLocation{2, 12});
    CHECK(negation.operand().kind() == NodeKind::Identifier);
    CHECK(negation.operand().location() == SourceLocation{2, 13});
    CHECK_THROWS_AS(UnaryExpr(SourceLocation{}, UnaryOperator::Negate, nullptr), InternalError);

    SECTION("Negate is distinct from Not") {
        CHECK(UnaryOperator::Negate != UnaryOperator::Not);
    }
    SECTION("a Float literal operand keeps its value bit-exactly") {
        // `    return -(1.5)`: the `-` at 2:12, the literal at 2:14.
        const UnaryExpr floatNegation(SourceLocation{2, 12}, UnaryOperator::Negate,
                                      std::make_unique<FloatLiteral>(SourceLocation{2, 14}, 1.5));
        REQUIRE(floatNegation.operand().kind() == NodeKind::FloatLiteral);
        const auto& literal = static_cast<const FloatLiteral&>(floatNegation.operand());
        CHECK(std::bit_cast<std::uint64_t>(literal.value()) ==
              std::bit_cast<std::uint64_t>(1.5));
    }
    SECTION("a Negate operand may be another Negate node, a Not node, or a BinaryExpr") {
        // `- -x`: the outer `-` at 2:12, the inner at 2:14.
        auto inner = std::make_unique<UnaryExpr>(SourceLocation{2, 14}, UnaryOperator::Negate,
                                                 makeIdentifier("x", SourceLocation{2, 15}));
        const UnaryExpr outer(SourceLocation{2, 12}, UnaryOperator::Negate, std::move(inner));
        REQUIRE(outer.operand().kind() == NodeKind::UnaryExpr);
        const auto& innerNegation = static_cast<const UnaryExpr&>(outer.operand());
        CHECK(innerNegation.op() == UnaryOperator::Negate);
        CHECK(innerNegation.location() == SourceLocation{2, 14});

        // `-!x`: the `-` at 2:12, the `!` at 2:13.
        const UnaryExpr negatedNot(
            SourceLocation{2, 12}, UnaryOperator::Negate,
            std::make_unique<UnaryExpr>(SourceLocation{2, 13}, UnaryOperator::Not,
                                        makeIdentifier("x", SourceLocation{2, 14})));
        REQUIRE(negatedNot.operand().kind() == NodeKind::UnaryExpr);
        CHECK(static_cast<const UnaryExpr&>(negatedNot.operand()).op() == UnaryOperator::Not);

        // `-(2 ** 2)`: the `-` at 2:12, the group's inner expression at 2:14.
        const UnaryExpr negatedPower(
            SourceLocation{2, 12}, UnaryOperator::Negate,
            std::make_unique<BinaryExpr>(BinaryOperator::Power, SourceLocation{2, 16},
                                         makeIntegerLiteral(2, SourceLocation{2, 14}),
                                         makeIntegerLiteral(2, SourceLocation{2, 19})));
        REQUIRE(negatedPower.operand().kind() == NodeKind::BinaryExpr);
        CHECK(static_cast<const BinaryExpr&>(negatedPower.operand()).op() ==
              BinaryOperator::Power);
        CHECK(negatedPower.operand().location() == SourceLocation{2, 14});
    }
    SECTION("a Negate node as the left operand of a BinaryExpr locates the BinaryExpr at its -") {
        // `-a * b`: the product is located at the `-` (2:12).
        const BinaryExpr product(
            BinaryOperator::Multiply, SourceLocation{2, 15},
            std::make_unique<UnaryExpr>(SourceLocation{2, 12}, UnaryOperator::Negate,
                                        makeIdentifier("a", SourceLocation{2, 13})),
            makeIdentifier("b", SourceLocation{2, 17}));
        CHECK(product.location() == SourceLocation{2, 12});
        REQUIRE(product.left().kind() == NodeKind::UnaryExpr);
        CHECK(static_cast<const UnaryExpr&>(product.left()).op() == UnaryOperator::Negate);
    }
}

TEST_CASE("Plan 0004 Negate chains are destroyed without recursion per node") {
    SECTION("a chain at the parser nesting limit, returned from a function") {
        std::shared_ptr<const FunctionDecl> declaration =
            makeFunctionReturning(makeNegateChain(ExecutionContext::kMaxParseNesting));
        declaration.reset();
        CHECK(declaration == nullptr);
    }
    SECTION("a chain of 200,000 Negate nodes") {
        std::unique_ptr<ASTNode> chain = makeNegateChain(kLargeCount);
        CHECK(chain->kind() == NodeKind::UnaryExpr);
        chain.reset();
        CHECK(chain == nullptr);
    }
    SECTION("a chain of 200,000 prefix operators alternating Negate and Not") {
        std::unique_ptr<ASTNode> chain = makeAlternatingPrefixChain(kLargeCount);
        CHECK(chain->kind() == NodeKind::UnaryExpr);
        chain.reset();
        CHECK(chain == nullptr);
    }
    SECTION("Negate chains of 200,000 under arithmetic and ** in let, assignment, and const") {
        std::unique_ptr<ASTNode> mixed = std::make_unique<BinaryExpr>(
            BinaryOperator::Add, SourceLocation{}, makeNegateChain(kLargeCount),
            makeRightPowerChain(kLargeCount));
        mixed = std::make_unique<UnaryExpr>(SourceLocation{}, UnaryOperator::Negate,
                                            std::move(mixed));
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(std::make_unique<LetDecl>(
            SourceLocation{}, "value", SourceLocation{}, DeclaredType{TypeName::Object, false},
            std::move(mixed)));
        statements.push_back(std::make_unique<AssignStmt>(SourceLocation{}, "value",
                                                          makeAlternatingPrefixChain(kLargeCount)));
        std::shared_ptr<const FunctionDecl> declaration = makeMainWithBody(std::move(statements));
        declaration.reset();
        CHECK(declaration == nullptr);

        ModuleItem constant = std::make_shared<const ConstDecl>(
            SourceLocation{}, "negated", SourceLocation{}, DeclaredType{TypeName::Integer, false},
            makeNegateChain(kLargeCount));
        constant.reset();
        CHECK(constant == nullptr);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 18: NumericCall with `IntDiv` (sections 4.10, 4.11, 6.1; P4-T1).
// ---------------------------------------------------------------------------------------------

TEST_CASE("Plan 0004 NumericCall holds IntDiv with a dividend and a divisor") {
    SECTION("intdiv(10, 3) keeps its keyword location and both arguments") {
        const NumericCall call(SourceLocation{2, 12}, NumericFunction::IntDiv,
                               makeIntegerLiteral(10, SourceLocation{2, 19}),
                               makeIntegerLiteral(3, SourceLocation{2, 23}));
        CHECK(call.kind() == NodeKind::NumericCall);
        CHECK(call.function() == NumericFunction::IntDiv);
        CHECK(call.location() == SourceLocation{2, 12});
        CHECK(call.firstArgument().kind() == NodeKind::IntegerLiteral);
        CHECK(call.firstArgument().location() == SourceLocation{2, 19});
        REQUIRE(call.secondArgument() != nullptr);
        CHECK(call.secondArgument()->kind() == NodeKind::IntegerLiteral);
        CHECK(call.secondArgument()->location() == SourceLocation{2, 23});
    }
    SECTION("a null dividend is an internal error") {
        CHECK_THROWS_AS(NumericCall(SourceLocation{}, NumericFunction::IntDiv, nullptr,
                                    makeIntegerLiteral(2)),
                        InternalError);
    }
    SECTION("IntDiv is distinct from every other numeric function") {
        for (const NumericFunction other :
             {NumericFunction::Round, NumericFunction::RoundBanker, NumericFunction::RoundFloat,
              NumericFunction::RoundFloatBanker, NumericFunction::Floor, NumericFunction::Ceil}) {
            CHECK(other != NumericFunction::IntDiv);
        }
    }
    SECTION("an ExprStmt holding intdiv is destroyed") {
        auto statement = std::make_unique<ExprStmt>(std::make_unique<NumericCall>(
            SourceLocation{}, NumericFunction::IntDiv, makeIntegerLiteral(7),
            makeIntegerLiteral(2)));
        statement.reset();
        CHECK(statement == nullptr);
    }
    SECTION("deep chains through both arguments of IntDiv are destroyed") {
        auto call = std::make_unique<NumericCall>(SourceLocation{}, NumericFunction::IntDiv,
                                                  makeNestedNumericCalls(kLargeCount),
                                                  makeNestedCalls(kLargeCount));
        std::shared_ptr<const FunctionDecl> declaration = makeFunctionReturning(std::move(call));
        declaration.reset();
        CHECK(declaration == nullptr);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 3: BoundStmt (sections 4.8, 4.16, 6.1; T5-NEST-8 Part A).
// ---------------------------------------------------------------------------------------------

namespace {

/// A Block at @p location holding the one statement @p statement.
[[nodiscard]] std::unique_ptr<Block> makeSingleStatementBlock(std::unique_ptr<ASTNode> statement,
                                                              SourceLocation location = {}) {
    std::vector<std::unique_ptr<ASTNode>> statements;
    statements.push_back(std::move(statement));
    return std::make_unique<Block>(location, std::move(statements));
}

/// @p depth BoundStmt nodes, each nested through the block of the one above it, with a
/// PassStmt as the innermost statement. Built iteratively, from the innermost node outward.
[[nodiscard]] std::unique_ptr<BoundStmt> makeNestedBoundStmts(std::size_t depth) {
    REQUIRE(depth > 0);
    std::unique_ptr<BoundStmt> bound = std::make_unique<BoundStmt>(
        SourceLocation{}, makeSingleStatementBlock(std::make_unique<PassStmt>(SourceLocation{})));
    for (std::size_t level = 1; level != depth; ++level) {
        bound = std::make_unique<BoundStmt>(SourceLocation{},
                                            makeSingleStatementBlock(std::move(bound)));
    }
    return bound;
}

} // namespace

static_assert(std::is_nothrow_destructible_v<BoundStmt>);
static_assert(!std::is_copy_constructible_v<BoundStmt>);
static_assert(!std::is_move_constructible_v<BoundStmt>);

TEST_CASE("Plan 0005 BoundStmt keeps its location, kind, and block") {
    SECTION("bound: with two statements") {
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(std::make_unique<PassStmt>(SourceLocation{3, 9}));
        statements.push_back(std::make_unique<PassStmt>(SourceLocation{4, 9}));
        const BoundStmt bound(SourceLocation{2, 5},
                              std::make_unique<Block>(SourceLocation{3, 9}, std::move(statements)));
        CHECK(bound.kind() == NodeKind::BoundStmt);
        CHECK(bound.location() == SourceLocation{2, 5});
        CHECK(bound.block().location() == SourceLocation{3, 9});
        REQUIRE(bound.block().statements().size() == 2);
        CHECK(bound.block().statements()[0]->location() == SourceLocation{3, 9});
        CHECK(bound.block().statements()[1]->location() == SourceLocation{4, 9});
    }
    SECTION("a null block is an internal error") {
        CHECK_THROWS_AS(BoundStmt(SourceLocation{2, 5}, nullptr), InternalError);
    }
    SECTION("a BoundStmt may hold another BoundStmt") {
        auto inner = std::make_unique<BoundStmt>(
            SourceLocation{3, 9},
            makeSingleStatementBlock(std::make_unique<PassStmt>(SourceLocation{4, 13}),
                                     SourceLocation{4, 13}));
        const BoundStmt outer(SourceLocation{2, 5},
                              makeSingleStatementBlock(std::move(inner), SourceLocation{3, 9}));
        REQUIRE(outer.block().statements().size() == 1);
        const ASTNode& nested = *outer.block().statements().front();
        CHECK(nested.kind() == NodeKind::BoundStmt);
        CHECK(nested.location() == SourceLocation{3, 9});
    }
}

TEST_CASE("T5-NEST-8 Part A BoundStmt nested through its block is destroyed without recursion") {
    SECTION("destroyed directly as the root") {
        std::unique_ptr<BoundStmt> root = makeNestedBoundStmts(kLargeCount);
        root.reset();
        CHECK(root == nullptr);
    }
    SECTION("destroyed as the root through an ASTNode pointer") {
        std::unique_ptr<ASTNode> root = makeNestedBoundStmts(kLargeCount);
        root.reset();
        CHECK(root == nullptr);
    }
    SECTION("destroyed through a parent's worklist (a function body)") {
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(makeNestedBoundStmts(kLargeCount));
        std::shared_ptr<const FunctionDecl> declaration = makeMainWithBody(std::move(statements));
        declaration.reset();
        CHECK(declaration == nullptr);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 4: IfStmt (sections 4.6, 4.16, 6.1; T5-NEST-8 Part A).
// ---------------------------------------------------------------------------------------------

namespace {

/// Where makeNestedIfStmts places each IfStmt inside the one above it.
enum class IfNestingPosition {
    FirstClause, ///< The block of the first (`if`) clause.
    LastClause,  ///< The block of the last (`elseif`) clause.
    ElseBlock,   ///< The `else` block.
};

/// A Block holding one PassStmt.
[[nodiscard]] std::unique_ptr<Block> makePassBlock() {
    return makeSingleStatementBlock(std::make_unique<PassStmt>(SourceLocation{}));
}

/// A clause whose condition is `true` and whose block is @p block.
[[nodiscard]] IfClause makeTrueClause(std::unique_ptr<Block> block) {
    return IfClause{std::make_unique<BooleanLiteral>(SourceLocation{}, true), std::move(block)};
}

/// An IfStmt with two clauses and an `else` block, where the block at @p position holds
/// @p inner (or a PassStmt if @p inner is null) and every other block holds a PassStmt.
[[nodiscard]] std::unique_ptr<IfStmt> makeTwoClauseIfStmt(std::unique_ptr<IfStmt> inner,
                                                          IfNestingPosition position) {
    std::unique_ptr<Block> nested =
        inner != nullptr ? makeSingleStatementBlock(std::move(inner)) : makePassBlock();
    std::unique_ptr<Block> firstBlock;
    std::unique_ptr<Block> lastBlock;
    std::unique_ptr<Block> elseBlock;
    switch (position) {
    case IfNestingPosition::FirstClause:
        firstBlock = std::move(nested);
        break;
    case IfNestingPosition::LastClause:
        lastBlock = std::move(nested);
        break;
    case IfNestingPosition::ElseBlock:
        elseBlock = std::move(nested);
        break;
    }
    std::vector<IfClause> clauses;
    clauses.push_back(makeTrueClause(firstBlock != nullptr ? std::move(firstBlock)
                                                           : makePassBlock()));
    clauses.push_back(makeTrueClause(lastBlock != nullptr ? std::move(lastBlock)
                                                          : makePassBlock()));
    if (elseBlock == nullptr) {
        elseBlock = makePassBlock();
    }
    return std::make_unique<IfStmt>(SourceLocation{}, std::move(clauses), std::move(elseBlock));
}

/// @p depth IfStmt nodes, each nested at @p position in the one above it. Built iteratively,
/// from the innermost node outward.
[[nodiscard]] std::unique_ptr<IfStmt> makeNestedIfStmts(std::size_t depth,
                                                        IfNestingPosition position) {
    REQUIRE(depth > 0);
    std::unique_ptr<IfStmt> statement = makeTwoClauseIfStmt(nullptr, position);
    for (std::size_t level = 1; level != depth; ++level) {
        statement = makeTwoClauseIfStmt(std::move(statement), position);
    }
    return statement;
}

/// One IfStmt with @p clauseCount clauses, each with a PassStmt block, and an `else` block.
[[nodiscard]] std::unique_ptr<IfStmt> makeWideIfStmt(std::size_t clauseCount) {
    std::vector<IfClause> clauses;
    clauses.reserve(clauseCount);
    for (std::size_t index = 0; index != clauseCount; ++index) {
        clauses.push_back(makeTrueClause(makePassBlock()));
    }
    return std::make_unique<IfStmt>(SourceLocation{}, std::move(clauses), makePassBlock());
}

/// Destroys the tree built by @p make directly as the root, as the root through an ASTNode
/// pointer, and through a parent's worklist (a function body).
template <typename Make>
void checkIfTreeDestroyedWithoutRecursion(const Make& make) {
    SECTION("destroyed directly as the root") {
        std::unique_ptr<IfStmt> root = make();
        root.reset();
        CHECK(root == nullptr);
    }
    SECTION("destroyed as the root through an ASTNode pointer") {
        std::unique_ptr<ASTNode> root = make();
        root.reset();
        CHECK(root == nullptr);
    }
    SECTION("destroyed through a parent's worklist (a function body)") {
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(make());
        std::shared_ptr<const FunctionDecl> declaration = makeMainWithBody(std::move(statements));
        declaration.reset();
        CHECK(declaration == nullptr);
    }
}

} // namespace

static_assert(std::is_nothrow_destructible_v<IfStmt>);
static_assert(!std::is_copy_constructible_v<IfStmt>);
static_assert(!std::is_move_constructible_v<IfStmt>);

TEST_CASE("Plan 0005 IfStmt keeps its location, kind, clauses, and else block") {
    SECTION("an if clause, an elseif clause, and an else block") {
        std::vector<IfClause> clauses;
        clauses.push_back(IfClause{std::make_unique<Identifier>(SourceLocation{2, 8}, "a"),
                                   makeSingleStatementBlock(
                                       std::make_unique<PassStmt>(SourceLocation{3, 9}),
                                       SourceLocation{3, 9})});
        clauses.push_back(IfClause{std::make_unique<Identifier>(SourceLocation{4, 12}, "b"),
                                   makeSingleStatementBlock(
                                       std::make_unique<PassStmt>(SourceLocation{5, 9}),
                                       SourceLocation{5, 9})});
        const IfStmt statement(
            SourceLocation{2, 5}, std::move(clauses),
            makeSingleStatementBlock(std::make_unique<PassStmt>(SourceLocation{7, 9}),
                                     SourceLocation{7, 9}));
        CHECK(statement.kind() == NodeKind::IfStmt);
        CHECK(statement.location() == SourceLocation{2, 5});
        REQUIRE(statement.clauses().size() == 2);
        REQUIRE(statement.clauses()[0].condition != nullptr);
        CHECK(statement.clauses()[0].condition->kind() == NodeKind::Identifier);
        CHECK(statement.clauses()[0].condition->location() == SourceLocation{2, 8});
        REQUIRE(statement.clauses()[0].block != nullptr);
        CHECK(statement.clauses()[0].block->location() == SourceLocation{3, 9});
        REQUIRE(statement.clauses()[1].condition != nullptr);
        CHECK(statement.clauses()[1].condition->location() == SourceLocation{4, 12});
        REQUIRE(statement.clauses()[1].block != nullptr);
        CHECK(statement.clauses()[1].block->location() == SourceLocation{5, 9});
        REQUIRE(statement.elseBlock() != nullptr);
        CHECK(statement.elseBlock()->location() == SourceLocation{7, 9});
    }
    SECTION("a single clause and no else block") {
        std::vector<IfClause> clauses;
        clauses.push_back(makeTrueClause(makePassBlock()));
        const IfStmt statement(SourceLocation{2, 5}, std::move(clauses), nullptr);
        CHECK(statement.clauses().size() == 1);
        CHECK(statement.elseBlock() == nullptr);
    }
    SECTION("an empty clause list is an internal error") {
        CHECK_THROWS_AS(IfStmt(SourceLocation{2, 5}, std::vector<IfClause>{}, makePassBlock()),
                        InternalError);
    }
    SECTION("a null condition is an internal error") {
        std::vector<IfClause> clauses;
        clauses.push_back(makeTrueClause(makePassBlock()));
        clauses.push_back(IfClause{nullptr, makePassBlock()});
        CHECK_THROWS_AS(IfStmt(SourceLocation{2, 5}, std::move(clauses), nullptr), InternalError);
    }
    SECTION("a null block is an internal error") {
        std::vector<IfClause> clauses;
        clauses.push_back(IfClause{std::make_unique<BooleanLiteral>(SourceLocation{}, true),
                                   nullptr});
        CHECK_THROWS_AS(IfStmt(SourceLocation{2, 5}, std::move(clauses), makePassBlock()),
                        InternalError);
    }
    SECTION("an IfStmt may hold another IfStmt in a clause block and in its else block") {
        std::unique_ptr<IfStmt> outer =
            makeTwoClauseIfStmt(makeTwoClauseIfStmt(nullptr, IfNestingPosition::ElseBlock),
                                IfNestingPosition::LastClause);
        REQUIRE(outer->clauses().size() == 2);
        const Block& lastBlock = *outer->clauses()[1].block;
        REQUIRE(lastBlock.statements().size() == 1);
        CHECK(lastBlock.statements()[0]->kind() == NodeKind::IfStmt);
        REQUIRE(outer->elseBlock() != nullptr);
        REQUIRE(outer->elseBlock()->statements().size() == 1);
        CHECK(outer->elseBlock()->statements()[0]->kind() == NodeKind::PassStmt);
    }
}

TEST_CASE(
    "T5-NEST-8 Part A IfStmt nested through its first clause is destroyed without recursion") {
    checkIfTreeDestroyedWithoutRecursion(
        [] { return makeNestedIfStmts(kLargeCount, IfNestingPosition::FirstClause); });
}

TEST_CASE("T5-NEST-8 Part A IfStmt nested through its last clause is destroyed without recursion") {
    checkIfTreeDestroyedWithoutRecursion(
        [] { return makeNestedIfStmts(kLargeCount, IfNestingPosition::LastClause); });
}

TEST_CASE("T5-NEST-8 Part A IfStmt nested through its else block is destroyed without recursion") {
    checkIfTreeDestroyedWithoutRecursion(
        [] { return makeNestedIfStmts(kLargeCount, IfNestingPosition::ElseBlock); });
}

TEST_CASE("T5-NEST-8 Part A IfStmt with 200,000 clauses and an else is destroyed") {
    SECTION("the clause list holds every clause") {
        const std::unique_ptr<IfStmt> statement = makeWideIfStmt(kLargeCount);
        CHECK(statement->clauses().size() == kLargeCount);
        CHECK(statement->elseBlock() != nullptr);
    }
    checkIfTreeDestroyedWithoutRecursion([] { return makeWideIfStmt(kLargeCount); });
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 5: WhileStmt (sections 4.7, 4.16, 6.1; T5-NEST-8 Part A).
// ---------------------------------------------------------------------------------------------

namespace {

/// A WhileStmt whose condition is `true` and whose block holds @p inner, or a PassStmt if
/// @p inner is null.
[[nodiscard]] std::unique_ptr<WhileStmt> makeTrueWhileStmt(std::unique_ptr<ASTNode> inner) {
    std::unique_ptr<Block> block =
        inner != nullptr ? makeSingleStatementBlock(std::move(inner)) : makePassBlock();
    return std::make_unique<WhileStmt>(SourceLocation{},
                                       std::make_unique<BooleanLiteral>(SourceLocation{}, true),
                                       std::move(block));
}

/// @p depth WhileStmt nodes, each nested through the block of the one above it. Built
/// iteratively, from the innermost node outward.
[[nodiscard]] std::unique_ptr<WhileStmt> makeNestedWhileStmts(std::size_t depth) {
    REQUIRE(depth > 0);
    std::unique_ptr<WhileStmt> statement = makeTrueWhileStmt(nullptr);
    for (std::size_t level = 1; level != depth; ++level) {
        statement = makeTrueWhileStmt(std::move(statement));
    }
    return statement;
}

/// @p depth statements, each nested through a block of the one above it, cycling IfStmt (in
/// the block of its only clause), WhileStmt, and BoundStmt from the outermost statement inward,
/// with a PassStmt as the innermost statement. Built iteratively, from the innermost node
/// outward.
[[nodiscard]] std::unique_ptr<ASTNode> makeCyclingSuiteChain(std::size_t depth) {
    REQUIRE(depth > 0);
    std::unique_ptr<ASTNode> statement = std::make_unique<PassStmt>(SourceLocation{});
    for (std::size_t remaining = depth; remaining != 0; --remaining) {
        const std::size_t level = remaining - 1;
        std::unique_ptr<Block> block = makeSingleStatementBlock(std::move(statement));
        if (level % 3 == 0) {
            std::vector<IfClause> clauses;
            clauses.push_back(makeTrueClause(std::move(block)));
            statement = std::make_unique<IfStmt>(SourceLocation{}, std::move(clauses), nullptr);
        } else if (level % 3 == 1) {
            statement = std::make_unique<WhileStmt>(
                SourceLocation{}, std::make_unique<BooleanLiteral>(SourceLocation{}, true),
                std::move(block));
        } else {
            statement = std::make_unique<BoundStmt>(SourceLocation{}, std::move(block));
        }
    }
    return statement;
}

/// Destroys the tree built by @p make directly as the root and through a parent's worklist (a
/// function body).
template <typename Make>
void checkStatementTreeDestroyedWithoutRecursion(const Make& make) {
    SECTION("destroyed directly as the root") {
        auto root = make();
        root.reset();
        CHECK(root == nullptr);
    }
    SECTION("destroyed as the root through an ASTNode pointer") {
        std::unique_ptr<ASTNode> root = make();
        root.reset();
        CHECK(root == nullptr);
    }
    SECTION("destroyed through a parent's worklist (a function body)") {
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(make());
        std::shared_ptr<const FunctionDecl> declaration = makeMainWithBody(std::move(statements));
        declaration.reset();
        CHECK(declaration == nullptr);
    }
}

} // namespace

static_assert(std::is_nothrow_destructible_v<WhileStmt>);
static_assert(!std::is_copy_constructible_v<WhileStmt>);
static_assert(!std::is_move_constructible_v<WhileStmt>);

TEST_CASE("Plan 0005 WhileStmt keeps its location, kind, condition, and block") {
    SECTION("while with a condition and a suite of two statements") {
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(std::make_unique<PassStmt>(SourceLocation{3, 9}));
        statements.push_back(std::make_unique<PassStmt>(SourceLocation{4, 9}));
        const WhileStmt statement(
            SourceLocation{2, 5}, std::make_unique<Identifier>(SourceLocation{2, 11}, "c"),
            std::make_unique<Block>(SourceLocation{3, 9}, std::move(statements)));
        CHECK(statement.kind() == NodeKind::WhileStmt);
        CHECK(statement.location() == SourceLocation{2, 5});
        CHECK(statement.condition().kind() == NodeKind::Identifier);
        CHECK(statement.condition().location() == SourceLocation{2, 11});
        CHECK(statement.block().location() == SourceLocation{3, 9});
        REQUIRE(statement.block().statements().size() == 2);
        CHECK(statement.block().statements()[1]->location() == SourceLocation{4, 9});
    }
    SECTION("a null condition is an internal error") {
        CHECK_THROWS_AS(WhileStmt(SourceLocation{2, 5}, nullptr, makePassBlock()),
                        InternalError);
    }
    SECTION("a null block is an internal error") {
        CHECK_THROWS_AS(
            WhileStmt(SourceLocation{2, 5},
                      std::make_unique<BooleanLiteral>(SourceLocation{2, 11}, true), nullptr),
            InternalError);
    }
    SECTION("a WhileStmt may hold another WhileStmt") {
        const std::unique_ptr<WhileStmt> outer = makeTrueWhileStmt(makeTrueWhileStmt(nullptr));
        REQUIRE(outer->block().statements().size() == 1);
        CHECK(outer->block().statements().front()->kind() == NodeKind::WhileStmt);
    }
}

TEST_CASE("T5-NEST-8 Part A WhileStmt nested through its block is destroyed without recursion") {
    checkStatementTreeDestroyedWithoutRecursion([] { return makeNestedWhileStmts(kLargeCount); });
}

TEST_CASE("T5-NEST-8 Part A chain cycling IfStmt, WhileStmt, and BoundStmt is destroyed") {
    SECTION("the chain cycles the three statement kinds") {
        const std::unique_ptr<ASTNode> root = makeCyclingSuiteChain(4);
        REQUIRE(root->kind() == NodeKind::IfStmt);
        const auto& ifStatement = static_cast<const IfStmt&>(*root);
        const ASTNode& second = *ifStatement.clauses()[0].block->statements().front();
        REQUIRE(second.kind() == NodeKind::WhileStmt);
        const ASTNode& third =
            *static_cast<const WhileStmt&>(second).block().statements().front();
        REQUIRE(third.kind() == NodeKind::BoundStmt);
        const ASTNode& fourth =
            *static_cast<const BoundStmt&>(third).block().statements().front();
        CHECK(fourth.kind() == NodeKind::IfStmt);
    }
    checkStatementTreeDestroyedWithoutRecursion([] { return makeCyclingSuiteChain(kLargeCount); });
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 7: ConditionalExpr (sections 4.9, 4.16, 6.1; T5-NEST-8 Part B).
// ---------------------------------------------------------------------------------------------

namespace {

/// Which part of a ConditionalExpr makeNestedConditionals nests the next ConditionalExpr in.
enum class ConditionalNestingPosition {
    Condition,  ///< The condition.
    ThenBranch, ///< The `then` branch.
    ElseBranch, ///< The `else` branch.
};

/// The three nesting positions, for tests that cover each of them.
constexpr std::array<ConditionalNestingPosition, 3> kConditionalNestingPositions{
    ConditionalNestingPosition::Condition, ConditionalNestingPosition::ThenBranch,
    ConditionalNestingPosition::ElseBranch};

/// A name for @p position, for section names.
[[nodiscard]] std::string_view conditionalNestingPositionName(
    ConditionalNestingPosition position) {
    switch (position) {
    case ConditionalNestingPosition::Condition:
        return "condition";
    case ConditionalNestingPosition::ThenBranch:
        return "then branch";
    case ConditionalNestingPosition::ElseBranch:
        return "else branch";
    }
    return "unknown";
}

/// A ConditionalExpr whose part at @p position is @p inner (or a literal if @p inner is null);
/// its condition is otherwise `true` and its branches are otherwise the Integer literals 1 and 2.
[[nodiscard]] std::unique_ptr<ConditionalExpr>
makeConditional(std::unique_ptr<ConditionalExpr> inner, ConditionalNestingPosition position) {
    std::unique_ptr<ASTNode> condition;
    std::unique_ptr<ASTNode> thenBranch;
    std::unique_ptr<ASTNode> elseBranch;
    switch (position) {
    case ConditionalNestingPosition::Condition:
        condition = std::move(inner);
        break;
    case ConditionalNestingPosition::ThenBranch:
        thenBranch = std::move(inner);
        break;
    case ConditionalNestingPosition::ElseBranch:
        elseBranch = std::move(inner);
        break;
    }
    if (condition == nullptr) {
        condition = std::make_unique<BooleanLiteral>(SourceLocation{}, true);
    }
    if (thenBranch == nullptr) {
        thenBranch = std::make_unique<IntegerLiteral>(SourceLocation{}, 1);
    }
    if (elseBranch == nullptr) {
        elseBranch = std::make_unique<IntegerLiteral>(SourceLocation{}, 2);
    }
    return std::make_unique<ConditionalExpr>(SourceLocation{}, std::move(condition),
                                             std::move(thenBranch), std::move(elseBranch));
}

/// @p depth ConditionalExpr nodes, each nested through the part at @p position of the one above
/// it. Built iteratively, from the innermost node outward.
[[nodiscard]] std::unique_ptr<ConditionalExpr>
makeNestedConditionals(std::size_t depth, ConditionalNestingPosition position) {
    REQUIRE(depth > 0);
    std::unique_ptr<ConditionalExpr> expression = makeConditional(nullptr, position);
    for (std::size_t level = 1; level != depth; ++level) {
        expression = makeConditional(std::move(expression), position);
    }
    return expression;
}

/// Destroys the expression tree built by @p make directly as the root and through a parent's
/// worklist (the value of a `return` in a function body).
template <typename Make>
void checkExpressionTreeDestroyedWithoutRecursion(const Make& make) {
    SECTION("destroyed directly as the root") {
        auto root = make();
        root.reset();
        CHECK(root == nullptr);
    }
    SECTION("destroyed as the root through an ASTNode pointer") {
        std::unique_ptr<ASTNode> root = make();
        root.reset();
        CHECK(root == nullptr);
    }
    SECTION("destroyed through a parent's worklist (a return value in a function body)") {
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(std::make_unique<ReturnStmt>(SourceLocation{}, make()));
        std::shared_ptr<const FunctionDecl> declaration = makeMainWithBody(std::move(statements));
        declaration.reset();
        CHECK(declaration == nullptr);
    }
}

} // namespace

static_assert(std::is_nothrow_destructible_v<ConditionalExpr>);
static_assert(!std::is_copy_constructible_v<ConditionalExpr>);
static_assert(!std::is_move_constructible_v<ConditionalExpr>);

TEST_CASE("Plan 0005 ConditionalExpr keeps its location, kind, condition, and branches") {
    SECTION("if c then 1 else \"a\"") {
        const ConditionalExpr expression(
            SourceLocation{2, 12}, std::make_unique<Identifier>(SourceLocation{2, 15}, "c"),
            std::make_unique<IntegerLiteral>(SourceLocation{2, 22}, 1),
            std::make_unique<StringLiteral>(SourceLocation{2, 29}, "a"));
        CHECK(expression.kind() == NodeKind::ConditionalExpr);
        CHECK(expression.location() == SourceLocation{2, 12});
        CHECK(expression.condition().kind() == NodeKind::Identifier);
        CHECK(expression.condition().location() == SourceLocation{2, 15});
        CHECK(expression.thenBranch().kind() == NodeKind::IntegerLiteral);
        CHECK(expression.thenBranch().location() == SourceLocation{2, 22});
        CHECK(expression.elseBranch().kind() == NodeKind::StringLiteral);
        CHECK(expression.elseBranch().location() == SourceLocation{2, 29});
    }
    SECTION("a null condition is an internal error") {
        CHECK_THROWS_AS(ConditionalExpr(SourceLocation{2, 12}, nullptr,
                                        std::make_unique<IntegerLiteral>(SourceLocation{}, 1),
                                        std::make_unique<IntegerLiteral>(SourceLocation{}, 2)),
                        InternalError);
    }
    SECTION("a null then branch is an internal error") {
        CHECK_THROWS_AS(ConditionalExpr(SourceLocation{2, 12},
                                        std::make_unique<BooleanLiteral>(SourceLocation{}, true),
                                        nullptr,
                                        std::make_unique<IntegerLiteral>(SourceLocation{}, 2)),
                        InternalError);
    }
    SECTION("a null else branch is an internal error") {
        CHECK_THROWS_AS(ConditionalExpr(SourceLocation{2, 12},
                                        std::make_unique<BooleanLiteral>(SourceLocation{}, true),
                                        std::make_unique<IntegerLiteral>(SourceLocation{}, 1),
                                        nullptr),
                        InternalError);
    }
    SECTION("each part may hold another ConditionalExpr") {
        for (const ConditionalNestingPosition position : kConditionalNestingPositions) {
            DYNAMIC_SECTION("nested in the " << conditionalNestingPositionName(position)) {
                const std::unique_ptr<ConditionalExpr> outer =
                    makeConditional(makeConditional(nullptr, position), position);
                const ASTNode* nested = nullptr;
                switch (position) {
                case ConditionalNestingPosition::Condition:
                    nested = &outer->condition();
                    break;
                case ConditionalNestingPosition::ThenBranch:
                    nested = &outer->thenBranch();
                    break;
                case ConditionalNestingPosition::ElseBranch:
                    nested = &outer->elseBranch();
                    break;
                }
                REQUIRE(nested != nullptr);
                CHECK(nested->kind() == NodeKind::ConditionalExpr);
            }
        }
    }
}

TEST_CASE("T5-NEST-8 Part B ConditionalExpr nested through its condition is destroyed") {
    checkExpressionTreeDestroyedWithoutRecursion([] {
        return makeNestedConditionals(kLargeCount, ConditionalNestingPosition::Condition);
    });
}

TEST_CASE("T5-NEST-8 Part B ConditionalExpr nested through its then branch is destroyed") {
    checkExpressionTreeDestroyedWithoutRecursion([] {
        return makeNestedConditionals(kLargeCount, ConditionalNestingPosition::ThenBranch);
    });
}

TEST_CASE("T5-NEST-8 Part B ConditionalExpr nested through its else branch is destroyed") {
    checkExpressionTreeDestroyedWithoutRecursion([] {
        return makeNestedConditionals(kLargeCount, ConditionalNestingPosition::ElseBranch);
    });
}

TEST_CASE("T5-NEST-8 Part B an IfStmt whose condition is the deepest ConditionalExpr tree") {
    // Every nesting position gives a tree of the same depth, so each is used in turn.
    for (const ConditionalNestingPosition position : kConditionalNestingPositions) {
        DYNAMIC_SECTION("nested through the " << conditionalNestingPositionName(position)) {
            checkStatementTreeDestroyedWithoutRecursion([position] {
                std::vector<IfClause> clauses;
                clauses.push_back(
                    IfClause{makeNestedConditionals(kLargeCount, position), makePassBlock()});
                return std::make_unique<IfStmt>(SourceLocation{}, std::move(clauses), nullptr);
            });
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 12: CastExpr (sections 4.10, 4.16, 6.1; T5-NEST-8 Part C, T5-NEST-6).
// ---------------------------------------------------------------------------------------------

namespace {

/// The six cast types (plan 0005 section 4.10).
constexpr std::array<TypeName, 6> kCastTypes{TypeName::Integer, TypeName::Float,
                                             TypeName::String,  TypeName::Boolean,
                                             TypeName::Symbol,  TypeName::Function};

/// @p depth CastExpr nodes to `Integer`, each nested through the operand of the one above it,
/// around the Integer literal 1. Built iteratively, from the innermost node outward.
[[nodiscard]] std::unique_ptr<CastExpr> makeNestedCasts(std::size_t depth) {
    REQUIRE(depth > 0);
    auto expression = std::make_unique<CastExpr>(
        SourceLocation{}, TypeName::Integer, std::make_unique<IntegerLiteral>(SourceLocation{}, 1));
    for (std::size_t level = 1; level != depth; ++level) {
        expression =
            std::make_unique<CastExpr>(SourceLocation{}, TypeName::Integer, std::move(expression));
    }
    return expression;
}

/// @p depth expression nodes, each nested in the one above it, cycling from the outermost node
/// inward: a CastExpr to `Integer` (through its operand), a `Negate` UnaryExpr, a ConditionalExpr
/// (through its `then` branch), and a `Not` UnaryExpr; the innermost operand is the Integer
/// literal 1. The tree is not type-correct and is never validated. Built iteratively, from the
/// innermost node outward.
[[nodiscard]] std::unique_ptr<ASTNode> makeMixedPrefixChain(std::size_t depth) {
    std::unique_ptr<ASTNode> expression = std::make_unique<IntegerLiteral>(SourceLocation{}, 1);
    for (std::size_t remaining = depth; remaining != 0; --remaining) {
        const std::size_t level = remaining - 1;
        switch (level % 4) {
        case 0:
            expression = std::make_unique<CastExpr>(SourceLocation{}, TypeName::Integer,
                                                     std::move(expression));
            break;
        case 1:
            expression = std::make_unique<UnaryExpr>(SourceLocation{}, UnaryOperator::Negate,
                                                      std::move(expression));
            break;
        case 2:
            expression = std::make_unique<ConditionalExpr>(
                SourceLocation{}, std::make_unique<BooleanLiteral>(SourceLocation{}, true),
                std::move(expression), std::make_unique<IntegerLiteral>(SourceLocation{}, 2));
            break;
        default:
            expression = std::make_unique<UnaryExpr>(SourceLocation{}, UnaryOperator::Not,
                                                      std::move(expression));
            break;
        }
    }
    return expression;
}

/// @p depth IfStmt nodes, each with one clause whose condition is built by @p makeCondition and
/// whose block holds the next IfStmt; the innermost block holds @p innermost. Built iteratively,
/// from the innermost node outward.
template <typename MakeCondition>
[[nodiscard]] std::unique_ptr<IfStmt> makeNestedSingleClauseIfs(std::size_t depth,
                                                               std::unique_ptr<ASTNode> innermost,
                                                               const MakeCondition& makeCondition) {
    REQUIRE(depth > 0);
    std::unique_ptr<ASTNode> statement = std::move(innermost);
    for (std::size_t level = 0; level != depth; ++level) {
        std::vector<IfClause> clauses;
        clauses.push_back(
            IfClause{makeCondition(level), makeSingleStatementBlock(std::move(statement))});
        statement = std::make_unique<IfStmt>(SourceLocation{}, std::move(clauses), nullptr);
    }
    return std::unique_ptr<IfStmt>(static_cast<IfStmt*>(statement.release()));
}

} // namespace

static_assert(std::is_nothrow_destructible_v<CastExpr>);
static_assert(!std::is_copy_constructible_v<CastExpr>);
static_assert(!std::is_move_constructible_v<CastExpr>);

TEST_CASE("Plan 0005 CastExpr keeps its location, kind, cast type, and operand") {
    SECTION("(String) i") {
        const CastExpr expression(SourceLocation{2, 12}, TypeName::String,
                                  std::make_unique<Identifier>(SourceLocation{2, 21}, "i"));
        CHECK(expression.kind() == NodeKind::CastExpr);
        CHECK(expression.location() == SourceLocation{2, 12});
        CHECK(expression.targetType() == TypeName::String);
        CHECK(expression.operand().kind() == NodeKind::Identifier);
        CHECK(expression.operand().location() == SourceLocation{2, 21});
    }
    SECTION("every cast type is accepted and kept") {
        for (const TypeName type : kCastTypes) {
            const CastExpr expression(SourceLocation{1, 1}, type,
                                      std::make_unique<IntegerLiteral>(SourceLocation{1, 11}, 1));
            CHECK(expression.targetType() == type);
        }
    }
    SECTION("a null operand is an internal error") {
        CHECK_THROWS_AS(CastExpr(SourceLocation{2, 12}, TypeName::Integer, nullptr),
                        InternalError);
    }
    SECTION("Object is not a cast type and is an internal error") {
        CHECK_THROWS_AS(CastExpr(SourceLocation{2, 12}, TypeName::Object,
                                 std::make_unique<IntegerLiteral>(SourceLocation{}, 1)),
                        InternalError);
    }
    SECTION("Null is the NullObject cast's target and is accepted (plan 0005 section 4.10)") {
        const CastExpr expression(SourceLocation{2, 12}, TypeName::Null,
                                  std::make_unique<IntegerLiteral>(SourceLocation{}, 1));
        CHECK(expression.targetType() == TypeName::Null);
    }
    SECTION("the operand may be another CastExpr, a UnaryExpr, or a ConditionalExpr") {
        const CastExpr twice(SourceLocation{2, 12}, TypeName::String,
                             std::make_unique<CastExpr>(
                                 SourceLocation{2, 21}, TypeName::Float,
                                 std::make_unique<Identifier>(SourceLocation{2, 29}, "i")));
        CHECK(twice.operand().kind() == NodeKind::CastExpr);
        CHECK(twice.operand().location() == SourceLocation{2, 21});
        CHECK(static_cast<const CastExpr&>(twice.operand()).targetType() == TypeName::Float);

        const CastExpr negation(
            SourceLocation{2, 12}, TypeName::Float,
            std::make_unique<UnaryExpr>(SourceLocation{2, 20}, UnaryOperator::Negate,
                                        std::make_unique<Identifier>(SourceLocation{2, 21}, "x")));
        CHECK(negation.operand().kind() == NodeKind::UnaryExpr);

        const std::unique_ptr<ASTNode> mixed = makeMixedPrefixChain(3);
        REQUIRE(mixed->kind() == NodeKind::CastExpr);
        CHECK(static_cast<const CastExpr&>(*mixed).operand().kind() == NodeKind::UnaryExpr);
    }
}

TEST_CASE("T5-NEST-8 Part C CastExpr nested through its operand is destroyed") {
    checkExpressionTreeDestroyedWithoutRecursion([] { return makeNestedCasts(kLargeCount); });
}

TEST_CASE("T5-NEST-8 Part C chain cycling CastExpr, UnaryExpr, and ConditionalExpr is destroyed") {
    // The full Part C chain, with the `.` and `<` BinaryExpr parts, is checked below.
    checkExpressionTreeDestroyedWithoutRecursion([] { return makeMixedPrefixChain(kLargeCount); });
}

TEST_CASE("T5-NEST-8 Part C a WhileStmt whose condition is the mixed chain is destroyed") {
    checkStatementTreeDestroyedWithoutRecursion([] {
        return std::make_unique<WhileStmt>(SourceLocation{}, makeMixedPrefixChain(kLargeCount),
                                           makePassBlock());
    });
}

TEST_CASE("T5-NEST-6 the deepest T5-NEST-1 program's AST is destroyed without recursion") {
    // `main` holding 255 nested `if true:` suites around `return 7`.
    std::vector<std::unique_ptr<ASTNode>> statements;
    statements.push_back(makeNestedSingleClauseIfs(
        255,
        std::make_unique<ReturnStmt>(SourceLocation{},
                                     std::make_unique<IntegerLiteral>(SourceLocation{}, 7)),
        [](std::size_t /*level*/) -> std::unique_ptr<ASTNode> {
            return std::make_unique<BooleanLiteral>(SourceLocation{}, true);
        }));
    std::shared_ptr<const FunctionDecl> declaration = makeMainWithBody(std::move(statements));
    declaration.reset();
    CHECK(declaration == nullptr);
}

TEST_CASE("T5-NEST-6 a deeply nested if holding ternaries and casts is destroyed") {
    // 255 nested `if` suites; every condition is a short mixed chain of casts, prefix operators,
    // and ternaries, except the innermost one, which is a 200,000-node mixed chain; the
    // innermost suite returns another 200,000-node mixed chain.
    checkStatementTreeDestroyedWithoutRecursion([] {
        return makeNestedSingleClauseIfs(
            255, std::make_unique<ReturnStmt>(SourceLocation{}, makeMixedPrefixChain(kLargeCount)),
            [](std::size_t level) {
                return makeMixedPrefixChain(level == 0 ? kLargeCount : 8);
            });
    });
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 14: BinaryExpr `.` (sections 4.12, 4.16, 4.18, 6.1; T5-NEST-8 Part C).
// ---------------------------------------------------------------------------------------------

namespace {

/// @p depth expression nodes, each nested in the one above it, cycling from the outermost node
/// inward: a CastExpr to `String` (through its operand), a `Negate` UnaryExpr, a ConditionalExpr
/// (through its `then` branch), a `Not` UnaryExpr, a `Concatenate` BinaryExpr (through its left
/// operand), and a `Less` BinaryExpr (through its left operand); the innermost operand is the
/// String literal "s". The tree is not type-correct and is never validated. Built iteratively,
/// from the innermost node outward.
[[nodiscard]] std::unique_ptr<ASTNode> makeConcatenationPartCChain(std::size_t depth) {
    std::unique_ptr<ASTNode> expression = std::make_unique<StringLiteral>(SourceLocation{}, "s");
    for (std::size_t remaining = depth; remaining != 0; --remaining) {
        const std::size_t level = remaining - 1;
        switch (level % 6) {
        case 0:
            expression = std::make_unique<CastExpr>(SourceLocation{}, TypeName::String,
                                                     std::move(expression));
            break;
        case 1:
            expression = std::make_unique<UnaryExpr>(SourceLocation{}, UnaryOperator::Negate,
                                                      std::move(expression));
            break;
        case 2:
            expression = std::make_unique<ConditionalExpr>(
                SourceLocation{}, std::make_unique<BooleanLiteral>(SourceLocation{}, true),
                std::move(expression), std::make_unique<StringLiteral>(SourceLocation{}, "e"));
            break;
        case 3:
            expression = std::make_unique<UnaryExpr>(SourceLocation{}, UnaryOperator::Not,
                                                      std::move(expression));
            break;
        case 4:
            expression = std::make_unique<BinaryExpr>(
                BinaryOperator::Concatenate, SourceLocation{}, std::move(expression),
                std::make_unique<StringLiteral>(SourceLocation{}, "t"));
            break;
        default:
            expression = std::make_unique<BinaryExpr>(
                BinaryOperator::Less, SourceLocation{}, std::move(expression),
                std::make_unique<IntegerLiteral>(SourceLocation{}, 1));
            break;
        }
    }
    return expression;
}

} // namespace

TEST_CASE("Plan 0005 BinaryExpr for . keeps its operator, operator location, and operands") {
    const BinaryExpr expression(BinaryOperator::Concatenate, SourceLocation{2, 16},
                                std::make_unique<StringLiteral>(SourceLocation{2, 12}, "a"),
                                std::make_unique<StringLiteral>(SourceLocation{2, 18}, "b"));
    CHECK(expression.kind() == NodeKind::BinaryExpr);
    CHECK(expression.op() == BinaryOperator::Concatenate);
    CHECK(expression.location() == SourceLocation{2, 12});
    CHECK(expression.operatorLocation() == SourceLocation{2, 16});
    CHECK(expression.left().kind() == NodeKind::StringLiteral);
    CHECK(expression.right().location() == SourceLocation{2, 18});
    SECTION("a null operand is an internal error") {
        CHECK_THROWS_AS(BinaryExpr(BinaryOperator::Concatenate, SourceLocation{2, 16}, nullptr,
                                   std::make_unique<StringLiteral>(SourceLocation{}, "b")),
                        InternalError);
        CHECK_THROWS_AS(BinaryExpr(BinaryOperator::Concatenate, SourceLocation{2, 16},
                                   std::make_unique<StringLiteral>(SourceLocation{}, "a"),
                                   nullptr),
                        InternalError);
    }
}

TEST_CASE("T5-NEST-8 Part C chain cycling CastExpr, UnaryExpr, ConditionalExpr, and BinaryExpr "
          "(. and <) is destroyed") {
    checkExpressionTreeDestroyedWithoutRecursion(
        [] { return makeConcatenationPartCChain(kLargeCount); });
}

TEST_CASE("T5-NEST-8 Part C a WhileStmt whose condition is the chain with . and < is destroyed") {
    checkStatementTreeDestroyedWithoutRecursion([] {
        return std::make_unique<WhileStmt>(
            SourceLocation{}, makeConcatenationPartCChain(kLargeCount), makePassBlock());
    });
}

} // namespace philios::test
