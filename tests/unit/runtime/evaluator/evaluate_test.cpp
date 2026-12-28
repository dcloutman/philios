// Unit tests for evaluation (plan 0001 §3.6, §3.7, §3.9, D6, D14, D16, D18, D24, D31b; task 8):
// T-FN-1 (unit part), T-FN-4, T-FN-6, T-FN-8 (unit part), T-NULL-1, T-NULL-4 part (b), T-DECL-8,
// and T-SEC-6. ASTs are built directly or loaded with Module::load; nothing under src/ has a test
// hook (T-FN-6).
//
// Plan 0002 task 5 (§3.5, §3.6): T2-ECHO-8 (EchoCall evaluation with the capturing fake writer,
// and the evaluation-depth guard of both pseudo-calls) and T2-TYPEOF-8 (TypeofCall evaluation).
//
// Plan 0003 task 9 (§4.6–§4.9, §4.11, §4.14.1, §4.14.3, §5.4): T3-ARCH-6, T3-CONST-9 (first
// part), T3-ASSIGN-4, and the runtime and Boolean-result parts of T3-DECL, T3-CONST, T3-ASSIGN,
// T3-SYM, T3-OP, T3-EQ, T3-TYPE, T3-MOD, T3-SCOPE-7, and T3-NEST-5.
//
// Plan 0004 task 2 (sections 4.3, 5.4): runtime ArgumentType, ReturnType, and AssignmentType
// checks of `Float` and `?Float` declared types against values that are not Float
// (T4-FLT-TYPE-1, -2 parts without a Float value).
//
// Plan 0004 task 3 (sections 4.3, 4.5, 4.6; P1-T8): FloatLiteral evaluation through
// Float::create, literal values compared bit-exactly, `typeof` of a Float, `echo` of a Float
// value, and Float equality (T4-FLT-EQ-U-1 except the `round_float` case).
//
// Plan 0004 task 6 (sections 4.7.1 to 4.7.3, 5.4; P1-T8): NumericCall evaluation of `round` and
// `round_banker` (T4-RND-I-1 to -4 values and IntegerRange, T4-RND-A-1 ArgumentType at the
// argument, evaluation order, and the evaluation-depth guard).
//
// Plan 0004 task 8 (sections 4.6, 4.7.1, 4.7.4, 5.4; P1-T8): NumericCall evaluation of
// `round_float` and `round_float_banker` (T4-RND-F-1 to -6 and -9 values and NonFiniteResult,
// T4-RND-A-1 and T4-RND-A-2, and the `round_float` case of T4-FLT-EQ-U-1).
//
// Plan 0004 task 11 (sections 4.5, 4.8.8; DQ-8, DQ-15 to DQ-17): groups evaluate to the value
// inside them (T4-GRP-1), `echo((s))` writes `s` (T4-GRP-4), and `echo(typeof((1.5)))` writes
// `Float` (T4-GRP-3).
//
// Plan 0004 task 12 (sections 4.8.3, 4.8.4, 4.8.6, 4.8.7, 5.4, 6.2, 6.3; P2-T6 parts):
// evaluation of `+`, `-`, `*`, `/`, and `%` (T4-OP-INT-1, T4-OP-FLT-1, -2, T4-OP-DIV-1, -2,
// T4-OP-MOD-1, -2, T4-OP-EQ-1, the values of T4-OP-PARSE-1 without `**`), runtime operand checks
// and order (T4-OP-TYPE-2, -3, -4, -5, T4-OP-CTX-1 to -3), the arithmetic parts of T4-GRP-1 to
// -3, DivisionByZero and NonFiniteResult at the operator, and the evaluation-depth bound for the
// deepest accepted inputs of T4-OP-N-4 and T4-GRP-N-3.
//
// Plan 0004 task 14 (sections 4.8.3, 4.8.5, 4.8.6, 4.8.7, 5.4, 6.2, 6.3; P2-T6 parts): evaluation
// of `**` (T4-OP-POW-1 to -5, the `**` values of T4-OP-PARSE-1 and T4-OP-PARSE-3), the `**` parts
// of T4-OP-TYPE-3 and T4-OP-TYPE-4, the source order of T4-OP-CTX-2 for `**`, the `**` parts of
// T4-GRP-1, DivisionByZero and NonFiniteResult at the `**`, and the evaluation-depth bound for
// the deepest accepted `**` chain.
//
// Plan 0004 task 15 (sections 4.6, 4.8.3, 4.8.6, 4.8.7, 4.8.9, 5.4, 6.2, 6.3; P2-T6 parts):
// evaluation of unary minus (`Negate`): the values, Boolean results, and runtime errors of
// T4-NEG-1, -2, -3, -5, -6, -8, -9, and -10, the `INT64_MIN` cases of T4-NEG-7, OperandType at
// the operand, the `-g()` order and stdout, and the evaluation-depth bound for the deepest
// accepted unary-minus inputs.
//
// Plan 0004 task 17 (sections 4.7.1, 4.7.3, 4.9, 5.4; P3-T1): NumericCall evaluation of `floor`
// and `ceil` (T4-FC-1 and T4-FC-2 values and IntegerRange, the T4-FC-3 runtime ArgumentType and
// `typeof` cases, evaluation order, and the evaluation-depth guard).
// Plan 0004 task 18 (sections 4.7.1, 4.10, 5.4; P4-T1): NumericCall evaluation of `intdiv`
// (T4-IDIV-1 values, T4-IDIV-2, the T4-IDIV-3 DivisionByZero and IntegerRange errors at the
// keyword, the T4-IDIV-4 runtime ArgumentType cases and evaluation order, and the
// evaluation-depth guard).
//
// Plan 0005 task 3 (sections 4.4, 4.8, 4.16): BoundStmt evaluation on hand-built trees (a new
// enclosed scope, Return completions passed through unchanged, errors propagated, the null
// environment, and the evaluation-depth guard), T5-BOUND-1 (the suite runs once, and `return`
// inside it returns from the function), T5-SCOPE-7 (assigning an enclosing `let` and a parameter
// from nested suites), and T5-SCOPE-9 (an assigned value outlives the suite's scope).
//
// Plan 0005 task 4 (sections 4.5, 4.6, 4.16, 5.4, 6.1): IfStmt evaluation on hand-built trees
// (conditions in order, the first `true` suite in a new enclosed scope, `else`, nothing run with
// no `else`, Return completions passed through unchanged, errors in a condition, the null
// environment, and the evaluation-depth guard), T5-COND-4 (an `Integer` condition on an
// unvalidated tree is `ConditionType` at the condition), T5-NEST-5 (100,000 `elseif` clauses, the
// last one selected), T5-IF-1 (every combination of side-effecting conditions), T5-IF-2 (`return`
// in each kind of suite), and T5-IF-4 (`MissingReturn` only on the path that falls off the end).
//
// Plan 0005 task 5 (sections 4.4, 4.7, 4.14, 4.16, 6.2): WhileStmt evaluation on hand-built trees
// (the condition before every iteration and once more, a new scope per iteration, Return
// completions, errors, the null environment, and the evaluation-depth guard), T5-COND-4 (an
// `Integer` condition on the first and on a later check), T5-WHILE-1 (0 and n iterations, and
// `return` from the body), T5-WHILE-2 (1,000,000 iterations, each iteration's environment
// released before the next), and T5-NEST-11 (a return and a runtime error at the deepest of 255
// cycling suites leave only the environments that were live before; the returned String stays
// alive). Live environments are counted through weak observers that test-only probe nodes take.
//
// Plan 0005 task 7 (sections 4.5, 4.9, 4.16): ConditionalExpr evaluation on hand-built trees
// (only the selected branch is evaluated, its value is the same object, the condition is
// evaluated once and first, errors, the null environment, and the evaluation-depth guard),
// T5-COND-4 (an `Integer` condition), T5-TERN-2 (the unselected branch is never called and the
// condition is evaluated once, through the interpreter), and T5-NEST-2 (255 right-nested
// ternaries evaluate).
//
// Plan 0005 task 12 (sections 4.10, 4.13, 4.16, 5.4): CastExpr evaluation on hand-built trees
// (the operand evaluated once, before the conversion; a same-type cast returns the same object;
// `CastType` at the operand with `value cannot be cast to <T>`; errors, the null environment,
// and the evaluation-depth guard), and through the interpreter: T5-CAST-1 and T5-CAST-2 (the
// String texts), T5-CAST-3 (bit-exact `Integer` to `Float`), T5-CAST-4 (identity), T5-CAST-5
// (every invalid example of section 4.10, in a function and at module level), T5-CAST-7
// (precedence values), T5-CAST-8 (a side-effecting operand runs once), the `LABEL` constant of
// T5-MOD-1, and the deepest cast and mixed prefix runs of T5-NEST-3 and T5-NEST-10.
//
// Plan 0005 task 13 (sections 4.13, 4.17, 5.4, 6.3): comparison BinaryExpr evaluation on
// hand-built trees (the left operand checked before the right is evaluated, `OperandType` at the
// operand, a `Boolean` result, the null environment, and the evaluation-depth guard), and
// through the interpreter: T5-CMP-1 (every operator on `Integer`/`Integer`, `Float`/`Float`,
// and mixed operands in both orders, at the `Integer` and `Float` extremes), T5-CMP-2 (exact
// mixed comparison with every literal boundary case, swapped and mirrored), the T5-CMP-3 runtime
// case (`OperandType` for an `Object` operand holding a `String`), T5-CMP-4 (evaluation order
// with side-effecting calls), `while n < 5:`, and module-level comparisons of module constants.
// Plan 0005 task 14 (sections 4.13, 4.18, 5.4, 6.2): concatenation BinaryExpr evaluation on
// hand-built trees (the left operand checked before the right is evaluated, `OperandType` at the
// operand, a new `String` result, the null environment, and the evaluation-depth guard), and
// through the interpreter: T5-CAT-1 values, the T5-CAT-2 runtime case (`OperandType` for an
// `Object` operand holding an `Integer`), the evaluation order with side-effecting calls,
// T5-NEST-7 (the deepest accepted `.` chain evaluates), and module-level `.` (T5-MOD-2).

#include "common/errors.hpp"
#include "frontend/ast/ast.hpp"
#include "runtime/environment/environment.hpp"
#include "runtime/evaluator/completion.hpp"
#include "runtime/evaluator/execution_context.hpp"
#include "runtime/evaluator/interpreter.hpp"
#include "runtime/evaluator/module.hpp"
#include "runtime/object_model/boolean.hpp"
#include "runtime/object_model/float_object.hpp"
#include "runtime/object_model/integer.hpp"
#include "runtime/object_model/object.hpp"
#include "runtime/object_model/string_object.hpp"
#include "runtime/object_model/symbol.hpp"
#include "support/ast_builders.hpp"
#include "support/capturing_output.hpp"

#include "support/require_value.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <bit>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace philios::test {
namespace {

/// Evaluates @p node in @p module's environment.
[[nodiscard]] Completion evaluateIn(ExecutionContext& context, const Module& module,
                                    const ASTNode& node) {
    const std::shared_ptr<Environment> environment = module.environment();
    return node.evaluate(context, environment);
}

/// Evaluates @p node and discards the result (for throw checks).
void evaluateAndDiscard(ExecutionContext& context, const std::shared_ptr<Environment>& environment,
                        const ASTNode& node) {
    [[maybe_unused]] const Completion completion = node.evaluate(context, environment);
}

/// The RuntimeError raised by evaluating @p node, or no value if none is raised.
[[nodiscard]] std::optional<RuntimeError>
runtimeErrorFrom(ExecutionContext& context, const std::shared_ptr<Environment>& environment,
                 const ASTNode& node) {
    try {
        evaluateAndDiscard(context, environment, node);
    } catch (const RuntimeError& error) {
        return error;
    }
    return std::nullopt;
}

/// T-FN-6: a test-only node that records each evaluation in a log owned by the test and returns
/// an Integer, or throws a RuntimeError instead.
class RecordingNode final : public ASTNode {
public:
    RecordingNode(std::shared_ptr<std::vector<std::string>> log, std::string label, bool throws)
        : ASTNode(SourceLocation{}), log_(std::move(log)), label_(std::move(label)),
          throws_(throws) {}

    [[nodiscard]] NodeKind kind() const noexcept override { return NodeKind::IntegerLiteral; }

    [[nodiscard]] Completion evaluate(ExecutionContext& /*context*/,
                                      const std::shared_ptr<Environment>& /*environment*/)
        const override {
        log_->push_back(label_);
        if (throws_) {
            throw RuntimeError(RuntimeErrorKind::ArgumentType, location(), "recording node");
        }
        return Completion{CompletionKind::Normal, std::make_shared<Integer>(1)};
    }

    void detachChildren(std::unique_ptr<ASTNode>& /*worklistHead*/) noexcept override {}

private:
    std::shared_ptr<std::vector<std::string>> log_;
    std::string label_;
    bool throws_;
};

} // namespace

TEST_CASE("T-FN-1 a String helper returns the expected String content") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        Module::load(context, "function greet(s: String): String:\n    return s\n"
                              "function main():\n    pass\n");
    const auto call = makeCall(
        "greet", argumentList(std::make_unique<StringLiteral>(SourceLocation{}, "hi\tthere")));
    const Completion completion = evaluateIn(context, *module, *call);
    CHECK(completion.kind == CompletionKind::Normal);
    REQUIRE(completion.value != nullptr);
    REQUIRE(completion.value->objectType() == ObjectType::String);
    CHECK(static_cast<const String&>(*completion.value).contentEquals("hi\tthere"));
}

TEST_CASE("T-FN-4 two references to the same function name yield the same Function object") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        Module::load(context, "function id(x: Integer): Integer:\n    return x\n"
                              "function main():\n    pass\n");
    const auto first = makeIdentifier("id");
    const auto second = makeIdentifier("id");
    const Completion a = evaluateIn(context, *module, *first);
    const Completion b = evaluateIn(context, *module, *second);
    REQUIRE(a.value != nullptr);
    CHECK(a.value->objectType() == ObjectType::Function);
    CHECK(a.value == b.value);
}

TEST_CASE("T-FN-6 arguments are evaluated left to right and stop at the first failure") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = Module::load(
        context, "function f(a: Integer, b: Integer, c: Integer): Integer:\n    return a\n"
                 "function main():\n    pass\n");

    SECTION("all succeed") {
        const auto log = std::make_shared<std::vector<std::string>>();
        const auto call = makeCall("f", argumentList(std::make_unique<RecordingNode>(log, "a", false),
                                                     std::make_unique<RecordingNode>(log, "b", false),
                                                     std::make_unique<RecordingNode>(log, "c", false)));
        [[maybe_unused]] const Completion completion = evaluateIn(context, *module, *call);
        CHECK(*log == std::vector<std::string>{"a", "b", "c"});
    }
    SECTION("b throws, so c is not evaluated") {
        const auto log = std::make_shared<std::vector<std::string>>();
        const auto call = makeCall("f", argumentList(std::make_unique<RecordingNode>(log, "a", false),
                                                     std::make_unique<RecordingNode>(log, "b", true),
                                                     std::make_unique<RecordingNode>(log, "c", false)));
        CHECK_THROWS_AS(evaluateAndDiscard(context, module->environment(), *call), RuntimeError);
        CHECK(*log == std::vector<std::string>{"a", "b"});
    }
}

TEST_CASE("T-FN-8 a failing argument wins over the callee-kind and argument-count errors") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    SECTION("over a non-Function callee") {
        const std::unique_ptr<Module> module =
            Module::load(context, "function fail(): Integer:\n    pass\n"
                                  "function call(x: Integer): Integer:\n    return x(fail())\n"
                                  "function main():\n    return call(1)\n");
        const auto call = makeCall("call", argumentList(makeIntegerLiteral(1)));
        const RuntimeError error =
            requireValue(runtimeErrorFrom(context, module->environment(), *call));
        CHECK(error.kind() == RuntimeErrorKind::MissingReturn);
        CHECK(error.location() == SourceLocation{1, 10});
    }
    SECTION("over a wrong argument count") {
        const std::unique_ptr<Module> module =
            Module::load(context, "function fail(): Integer:\n    pass\n"
                                  "function one(x: Integer): Integer:\n    return x\n"
                                  "function main():\n    return one(1, fail())\n");
        const auto call =
            makeCall("one", argumentList(makeIntegerLiteral(1), makeCall("fail", {})));
        const RuntimeError error =
            requireValue(runtimeErrorFrom(context, module->environment(), *call));
        CHECK(error.kind() == RuntimeErrorKind::MissingReturn);
        CHECK(error.location() == SourceLocation{1, 10});
    }
}

TEST_CASE("T-RUN-5 a return-type mismatch is reported at the executed return, not the declaration") {
    // Code-review round 1 regression (§4 return-type row): the declaration of f is at 1:10; the
    // executed `return` is at 3:13, after a comment on its line.
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        Module::load(context, "function f(): Integer:\n    pass\n    /* x */ return \"s\"\n"
                              "function main():\n    pass\n");
    const auto call = makeCall("f", {});
    const RuntimeError error = requireValue(runtimeErrorFrom(context, module->environment(), *call));
    CHECK(error.kind() == RuntimeErrorKind::ReturnType);
    CHECK(error.errorClass() == ErrorClass::Runtime);
    CHECK(error.location() == SourceLocation{3, 13});
}

TEST_CASE("T-NULL-1 and T-NULL-4 (b) every null in one execution is the context's instance") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        Module::load(context, "function n(x: null): null:\n    return x\n"
                              "function bare(): null:\n    return\n"
                              "function explicitNull(): null:\n    return null\n"
                              "function falls(): null:\n    pass\n"
                              "function main():\n    pass\n");
    const std::shared_ptr<Object> expected = context.nullObject();

    SECTION("the null literal") {
        const NullLiteral literal(SourceLocation{});
        CHECK(evaluateIn(context, *module, literal).value == expected);
    }
    SECTION("n(null) returns null") {
        const auto call =
            makeCall("n", argumentList(std::make_unique<NullLiteral>(SourceLocation{})));
        const Completion completion = evaluateIn(context, *module, *call);
        REQUIRE(completion.value != nullptr);
        CHECK(completion.value->objectType() == ObjectType::Null);
        CHECK(completion.value == expected);
    }
    SECTION("bare return, return null, and falling off the end") {
        for (const std::string_view name : {"bare", "explicitNull", "falls"}) {
            const auto call = makeCall(name, {});
            const Completion completion = evaluateIn(context, *module, *call);
            REQUIRE(completion.value != nullptr);
            CHECK(completion.value->objectType() == ObjectType::Null);
            CHECK(completion.value == expected);
        }
    }
}

TEST_CASE("T-DECL-8 an unresolved identifier is a runtime error with no fallback") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto identifier = makeIdentifier("nowhere", SourceLocation{7, 3});

    SECTION("in an empty module environment") {
        const auto environment = std::make_shared<Environment>(nullptr);
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, *identifier));
        CHECK(error.kind() == RuntimeErrorKind::UndefinedIdentifier);
        CHECK(error.errorClass() == ErrorClass::Runtime);
        CHECK(error.location() == SourceLocation{7, 3});
    }
    SECTION("in a call environment enclosed by a loaded module") {
        const std::unique_ptr<Module> module =
            Module::load(context, "function main():\n    pass\n");
        const auto callEnvironment = std::make_shared<Environment>(module->environment());
        const RuntimeError error =
            requireValue(runtimeErrorFrom(context, callEnvironment, *identifier));
        CHECK(error.kind() == RuntimeErrorKind::UndefinedIdentifier);
        CHECK(error.location() == SourceLocation{7, 3});
    }
}

TEST_CASE("T-SEC-6 when both depth limits would trip, the call-depth error is reported") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        Module::load(context, "function f(): Integer:\n    return 1\n"
                              "function main():\n    pass\n");

    std::vector<std::unique_ptr<CallDepthGuard>> callGuards;
    callGuards.reserve(ExecutionContext::kMaxCallDepth);
    for (std::size_t depth = 0; depth < ExecutionContext::kMaxCallDepth; ++depth) {
        callGuards.push_back(std::make_unique<CallDepthGuard>(context, SourceLocation{1, 1}));
    }
    std::vector<std::unique_ptr<EvaluationDepthGuard>> evaluationGuards;
    evaluationGuards.reserve(ExecutionContext::kMaxEvalDepth);
    for (std::size_t depth = 0; depth < ExecutionContext::kMaxEvalDepth; ++depth) {
        evaluationGuards.push_back(
            std::make_unique<EvaluationDepthGuard>(context, SourceLocation{1, 1}));
    }

    const auto call = makeCall("f", {}, SourceLocation{9, 4});
    const RuntimeError error =
        requireValue(runtimeErrorFrom(context, module->environment(), *call));
    CHECK(error.kind() == RuntimeErrorKind::CallDepthExceeded);
    CHECK(error.location() == SourceLocation{9, 4});
}

// ---------------------------------------------------------------------------------------------
// Plan 0002 task 5: EchoCall and TypeofCall evaluation (§3.5, §3.6; T2-ECHO-8, T2-TYPEOF-8).
// ---------------------------------------------------------------------------------------------

namespace {

/// A module whose environment binds `id` to a Function, for Function-valued arguments.
constexpr std::string_view kIdModule = "function id(x: Integer): Integer:\n    return x\n"
                                       "function main():\n    pass\n";

/// Whether @p completion is Normal and holds a String equal to @p expected.
[[nodiscard]] bool holdsString(const Completion& completion, std::string_view expected) {
    return completion.kind == CompletionKind::Normal && completion.value != nullptr &&
           completion.value->objectType() == ObjectType::String &&
           static_cast<const String&>(*completion.value).contentEquals(expected);
}

/// Fills the evaluation depth to ExecutionContext::kMaxEvalDepth; the guards release it.
[[nodiscard]] std::vector<std::unique_ptr<EvaluationDepthGuard>>
fillEvaluationDepth(ExecutionContext& context) {
    std::vector<std::unique_ptr<EvaluationDepthGuard>> guards;
    guards.reserve(ExecutionContext::kMaxEvalDepth);
    for (std::size_t depth = 0; depth < ExecutionContext::kMaxEvalDepth; ++depth) {
        guards.push_back(std::make_unique<EvaluationDepthGuard>(context, SourceLocation{1, 1}));
    }
    return guards;
}

} // namespace

TEST_CASE("T2-ECHO-8 a String argument is written once with exact bytes and echo returns null") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);

    SECTION("bytes including a line break, a tab, a NUL, and UTF-8") {
        const std::string bytes("a\nb\t\\\"\0\xc3\xa9", 9);
        const EchoCall echo(SourceLocation{2, 5},
                            std::make_unique<StringLiteral>(SourceLocation{2, 10}, bytes));
        const Completion completion = echo.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(completion.value == context.nullObject());
        CHECK(output.writes() == std::vector<std::string>{bytes});
        CHECK(output.callCount() == 1);
    }
    SECTION("an empty String writes no bytes and returns null") {
        const EchoCall echo(SourceLocation{2, 5},
                            std::make_unique<StringLiteral>(SourceLocation{2, 10}, ""));
        const Completion completion = echo.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(completion.value == context.nullObject());
        CHECK(output.bytes().empty());
    }
    SECTION("two echoes write in order") {
        const EchoCall first(SourceLocation{2, 5},
                             std::make_unique<StringLiteral>(SourceLocation{2, 10}, "a"));
        const EchoCall second(SourceLocation{3, 5},
                              std::make_unique<StringLiteral>(SourceLocation{3, 10}, "b"));
        evaluateAndDiscard(context, environment, first);
        evaluateAndDiscard(context, environment, second);
        CHECK(output.writes() == std::vector<std::string>{"a", "b"});
    }
}

TEST_CASE("T2-ECHO-8 a non-String argument is an argument-type error at the argument") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = Module::load(context, std::string(kIdModule));
    const std::shared_ptr<Environment> environment = module->environment();

    /// Checks the ArgumentType error at @p argumentLocation and that nothing was written.
    const auto checkArgumentTypeError = [&](const EchoCall& echo, SourceLocation argumentLocation) {
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, echo));
        CHECK(error.kind() == RuntimeErrorKind::ArgumentType);
        CHECK(error.errorClass() == ErrorClass::Runtime);
        CHECK(error.location() == argumentLocation);
    };

    SECTION("an Integer") {
        const EchoCall echo(SourceLocation{2, 5}, makeIntegerLiteral(1, SourceLocation{2, 10}));
        checkArgumentTypeError(echo, SourceLocation{2, 10});
        CHECK(output.callCount() == 0);
    }
    SECTION("null") {
        const EchoCall echo(SourceLocation{2, 5},
                            std::make_unique<NullLiteral>(SourceLocation{2, 10}));
        checkArgumentTypeError(echo, SourceLocation{2, 10});
        CHECK(output.callCount() == 0);
    }
    SECTION("a Function") {
        const EchoCall echo(SourceLocation{4, 5}, makeIdentifier("id", SourceLocation{4, 10}));
        checkArgumentTypeError(echo, SourceLocation{4, 10});
        CHECK(output.callCount() == 0);
    }
    SECTION("the null result of an inner echo, after the inner echo has written") {
        auto inner = std::make_unique<EchoCall>(
            SourceLocation{2, 10}, std::make_unique<StringLiteral>(SourceLocation{2, 15}, "x"));
        const EchoCall outer(SourceLocation{2, 5}, std::move(inner));
        checkArgumentTypeError(outer, SourceLocation{2, 10});
        CHECK(output.writes() == std::vector<std::string>{"x"});
    }
    SECTION("an argument is evaluated exactly once before the check") {
        const auto log = std::make_shared<std::vector<std::string>>();
        const EchoCall echo(SourceLocation{2, 5},
                            std::make_unique<RecordingNode>(log, "argument", false));
        checkArgumentTypeError(echo, SourceLocation{});
        CHECK(*log == std::vector<std::string>{"argument"});
        CHECK(output.callCount() == 0);
    }
}

TEST_CASE("T2-ECHO-8 a failing writer is the output-write error at the echo keyword") {
    CapturingOutput output;
    output.setResult(std::make_error_code(std::errc::broken_pipe));
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const EchoCall echo(SourceLocation{2, 5},
                        std::make_unique<StringLiteral>(SourceLocation{2, 10}, "x"));

    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, echo));
    CHECK(error.kind() == RuntimeErrorKind::OutputWrite);
    CHECK(error.errorClass() == ErrorClass::Runtime);
    CHECK(error.location() == SourceLocation{2, 5});
    CHECK(output.writes() == std::vector<std::string>{"x"});

    // §3.6: the message contains `standard output`, followed by the code's reason text.
    const std::string message = error.what();
    const std::string reason = std::make_error_code(std::errc::broken_pipe).message();
    const std::size_t phraseAt = message.find("standard output");
    REQUIRE(phraseAt != std::string::npos);
    CHECK(message.find(reason, phraseAt) != std::string::npos);
}

TEST_CASE("T2-ECHO-8 the call depth seen by the writer equals the depth before the echo") {
    // The writer observes the context through a pointer set after construction, because the
    // context takes the writer in its constructor. Both locals outlive the context.
    const ExecutionContext* observed = nullptr;
    std::vector<std::size_t> seenCallDepths;
    ExecutionContext context(
        [&observed, &seenCallDepths](std::string_view /*bytes*/) -> std::error_code {
            seenCallDepths.push_back(observed == nullptr
                                         ? std::numeric_limits<std::size_t>::max()
                                         : observed->callDepth());
            return {};
        });
    observed = &context;

    // As inside `main`: one active Philios call.
    const CallDepthGuard mainCall(context, SourceLocation{1, 10});
    const std::size_t depthBefore = context.callDepth();
    const auto environment = std::make_shared<Environment>(nullptr);
    const EchoCall echo(SourceLocation{2, 5},
                        std::make_unique<StringLiteral>(SourceLocation{2, 10}, "x"));

    evaluateAndDiscard(context, environment, echo);
    CHECK(seenCallDepths == std::vector<std::size_t>{depthBefore});
    CHECK(context.callDepth() == depthBefore);
}

TEST_CASE("T2-ECHO-8 at the evaluation-depth limit a pseudo-call fails at its keyword") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const auto log = std::make_shared<std::vector<std::string>>();
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);

    SECTION("EchoCall") {
        const EchoCall echo(SourceLocation{3, 7},
                            std::make_unique<RecordingNode>(log, "argument", false));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, echo));
        CHECK(error.kind() == RuntimeErrorKind::EvaluationDepthExceeded);
        CHECK(error.location() == SourceLocation{3, 7});
    }
    SECTION("TypeofCall") {
        const TypeofCall typeOf(SourceLocation{3, 7},
                                std::make_unique<RecordingNode>(log, "argument", false));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, typeOf));
        CHECK(error.kind() == RuntimeErrorKind::EvaluationDepthExceeded);
        CHECK(error.location() == SourceLocation{3, 7});
    }
    CHECK(log->empty());
    CHECK(output.callCount() == 0);
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

TEST_CASE("T2-TYPEOF-8 each evaluation returns a new String holding the runtime type name") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = Module::load(context, std::string(kIdModule));
    const std::shared_ptr<Environment> environment = module->environment();

    /// Evaluates @p typeOf twice; both results hold @p expected and are distinct objects.
    const auto checkTypeName = [&](const TypeofCall& typeOf, std::string_view expected) {
        const Completion first = typeOf.evaluate(context, environment);
        const Completion second = typeOf.evaluate(context, environment);
        CHECK(holdsString(first, expected));
        CHECK(holdsString(second, expected));
        CHECK(first.value != second.value);
    };

    SECTION("Integer") {
        checkTypeName(TypeofCall(SourceLocation{}, makeIntegerLiteral(-1)), "Integer");
    }
    SECTION("String") {
        checkTypeName(
            TypeofCall(SourceLocation{}, std::make_unique<StringLiteral>(SourceLocation{}, "s")),
            "String");
    }
    SECTION("null") {
        checkTypeName(TypeofCall(SourceLocation{}, std::make_unique<NullLiteral>(SourceLocation{})),
                      "null");
    }
    SECTION("Function") {
        checkTypeName(TypeofCall(SourceLocation{}, makeIdentifier("id")), "Function");
    }
    SECTION("the runtime type of a call result") {
        checkTypeName(
            TypeofCall(SourceLocation{}, makeCall("id", argumentList(makeIntegerLiteral(1)))),
            "Integer");
    }
    SECTION("typeof of typeof is String") {
        checkTypeName(
            TypeofCall(SourceLocation{},
                       std::make_unique<TypeofCall>(SourceLocation{}, makeIntegerLiteral(1))),
            "String");
    }
    SECTION("no output is written") {
        checkTypeName(TypeofCall(SourceLocation{}, makeIntegerLiteral(1)), "Integer");
        CHECK(output.callCount() == 0);
    }
}

TEST_CASE("T2-TYPEOF-8 a recording argument is evaluated exactly once") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const auto log = std::make_shared<std::vector<std::string>>();
    const TypeofCall typeOf(SourceLocation{2, 10},
                            std::make_unique<RecordingNode>(log, "argument", false));

    const Completion completion = typeOf.evaluate(context, environment);
    CHECK(holdsString(completion, "Integer"));
    CHECK(*log == std::vector<std::string>{"argument"});
    CHECK(context.callDepth() == 0);
    CHECK(context.evaluationDepth() == 0);
}

// ---------------------------------------------------------------------------------------------
// Plan 0003 task 9: evaluation of BooleanLiteral, UnaryExpr, BinaryExpr, LetDecl, ConstDecl,
// SymbolDecl, and AssignStmt (§4.6–§4.9, §4.11, §4.14.1, §4.14.3, §5.4). Hand-built ASTs are
// evaluated without validation (AD1, T3-ARCH-6). Source programs go through Module::load, which
// lexes, parses, validates, and runs module-level initializers; their Boolean results are
// inspected by calling a helper function (plan §9 "Observability note"). Runtime-error tests
// check the kind, class, and location; the plan gives no message text for runtime errors.
// ---------------------------------------------------------------------------------------------

namespace {

/// The `main` that every plan 0003 test program needs to pass validation.
constexpr std::string_view kTrailingMain = "function main():\n    pass\n";

/// Loads @p source (lex, parse, validate, module-level initialization).
[[nodiscard]] std::unique_ptr<Module> loadSource(ExecutionContext& context,
                                                 std::string_view source) {
    return Module::load(context, std::string(source));
}

/// Calls the module function @p name with no arguments and returns its non-null result.
[[nodiscard]] std::shared_ptr<Object> callNoArguments(ExecutionContext& context,
                                                      const Module& module, std::string_view name) {
    const auto call = makeCall(name, {});
    const Completion completion = evaluateIn(context, module, *call);
    REQUIRE(completion.kind == CompletionKind::Normal);
    REQUIRE(completion.value != nullptr);
    return completion.value;
}

/// The RuntimeError raised by calling the module function @p name with no arguments.
[[nodiscard]] RuntimeError runtimeErrorOfCall(ExecutionContext& context, const Module& module,
                                              std::string_view name) {
    const auto call = makeCall(name, {});
    return requireValue(runtimeErrorFrom(context, module.environment(), *call));
}

/// The value of @p object, which must be a Boolean.
[[nodiscard]] bool requireBoolean(const std::shared_ptr<Object>& object) {
    REQUIRE(object != nullptr);
    REQUIRE(object->objectType() == ObjectType::Boolean);
    return static_cast<const Boolean&>(*object).value();
}

/// Whether @p object is an Integer equal to @p expected (Integer::equals, exact comparison).
[[nodiscard]] bool holdsInteger(const std::shared_ptr<Object>& object, std::int64_t expected) {
    return object != nullptr && object->objectType() == ObjectType::Integer &&
           static_cast<const Integer&>(*object).equals(Integer(expected));
}

/// Whether @p object is a String with exactly the bytes @p expected.
[[nodiscard]] bool holdsStringValue(const std::shared_ptr<Object>& object,
                                    std::string_view expected) {
    return object != nullptr && object->objectType() == ObjectType::String &&
           static_cast<const String&>(*object).contentEquals(expected);
}

/// A program loaded from source (lex, parse, validate, module-level initialization) together with
/// the context and capture that run it. Test code only.
class LoadedProgram final {
public:
    /// @param source The whole program; copied into the Module.
    explicit LoadedProgram(std::string_view source)
        : context_(output_.writer()), module_(loadSource(context_, source)) {}

    /// The Boolean returned by calling the module function @p functionName with no arguments.
    [[nodiscard]] bool booleanFrom(std::string_view functionName) {
        REQUIRE(module_ != nullptr);
        return requireBoolean(callNoArguments(context_, *module_, functionName));
    }

private:
    CapturingOutput output_;
    ExecutionContext context_;
    std::unique_ptr<Module> module_;
};

/// `function t(): Boolean:\n    return <expression>\n`.
[[nodiscard]] std::string returnsBoolean(std::string_view expression) {
    return "function t(): Boolean:\n    return " + std::string(expression) + "\n";
}

/// @p declarations followed by the trailing `main`.
[[nodiscard]] std::string withMain(std::string_view declarations) {
    return std::string(declarations) + std::string(kTrailingMain);
}

/// The Boolean returned by `t()` in returnsBoolean(@p expression) plus the trailing `main`.
[[nodiscard]] bool booleanOf(std::string_view expression) {
    return LoadedProgram(returnsBoolean(expression) + withMain({})).booleanFrom("t");
}

/// Checks that @p error is a runtime error of @p kind at @p location.
void checkRuntimeError(const RuntimeError& error, RuntimeErrorKind kind, SourceLocation location) {
    CHECK(error.kind() == kind);
    CHECK(error.errorClass() == ErrorClass::Runtime);
    CHECK(error.location() == location);
}

/// A Function value bound in @p module's environment under @p name.
[[nodiscard]] std::shared_ptr<Object> functionValue(const Module& module, std::string_view name) {
    std::shared_ptr<Object> value = requireValue(module.environment()->lookup(name));
    REQUIRE(value->objectType() == ObjectType::Function);
    return value;
}

} // namespace

TEST_CASE("T3-ARCH-6 let initializer runtime check without validation") {
    // `let i: Integer = "a"` (§4.14.1 LetDecl row): the value is checked, then bound (§4.6).
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const LetDecl declaration(SourceLocation{2, 5}, "i", SourceLocation{2, 9},
                              DeclaredType{TypeName::Integer, false},
                              std::make_unique<StringLiteral>(SourceLocation{2, 22}, "a"));

    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, declaration));
    checkRuntimeError(error, RuntimeErrorKind::AssignmentType, SourceLocation{2, 22});
    CHECK_FALSE(environment->lookup("i").has_value());
}

TEST_CASE("T3-ARCH-6 ! operand runtime check without validation") {
    // `!1` (§4.14.1 UnaryExpr row): OperandType at the operand's first byte.
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const UnaryExpr notOne(SourceLocation{3, 12}, UnaryOperator::Not,
                           makeIntegerLiteral(1, SourceLocation{3, 13}));

    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, notOne));
    checkRuntimeError(error, RuntimeErrorKind::OperandType, SourceLocation{3, 13});
}

TEST_CASE("T3-ARCH-6 nullable const initialized by a dynamic call that returns null") {
    // `const c: ?String = g()` where `g` is a Function binding returning null (§4.14.1 "any
    // other ConstDecl initializer" row, check 1).
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = loadSource(
        context, std::string("function nothing(): ?String:\n    return null\n") +
                     std::string(kTrailingMain));
    const auto callEnvironment = std::make_shared<Environment>(module->environment());
    callEnvironment->define("g", functionValue(*module, "nothing"), BindingKind::Parameter,
                            DeclaredType{TypeName::Function, false});
    const ConstDecl declaration(SourceLocation{3, 5}, "c", SourceLocation{3, 11},
                                DeclaredType{TypeName::String, true},
                                makeCall("g", {}, SourceLocation{3, 24}));

    const RuntimeError error =
        requireValue(runtimeErrorFrom(context, callEnvironment, declaration));
    checkRuntimeError(error, RuntimeErrorKind::ConstantNullWrite, SourceLocation{3, 24});
}

TEST_CASE("T3-ARCH-6 assignment runtime check without validation keeps the old value") {
    // `x = "a"` to an Integer `let` binding (§4.14.3 step 3).
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::shared_ptr<Object> oldValue = std::make_shared<Integer>(5);
    environment->define("x", oldValue, BindingKind::Variable,
                        DeclaredType{TypeName::Integer, false});
    const AssignStmt assignment(SourceLocation{5, 5}, "x",
                                std::make_unique<StringLiteral>(SourceLocation{5, 9}, "a"));

    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, assignment));
    checkRuntimeError(error, RuntimeErrorKind::AssignmentType, SourceLocation{5, 9});
    CHECK(requireValue(environment->lookup("x")) == oldValue);
}

TEST_CASE("Plan 0003 §4.14.1 ConstDecl runtime checks and unassigned constants") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);

    SECTION("a non-nullable constant whose value fails its type is AssignmentType") {
        const ConstDecl declaration(SourceLocation{2, 5}, "k", SourceLocation{2, 11},
                                    DeclaredType{TypeName::Integer, false},
                                    std::make_unique<StringLiteral>(SourceLocation{2, 24}, "a"));
        const RuntimeError error =
            requireValue(runtimeErrorFrom(context, environment, declaration));
        checkRuntimeError(error, RuntimeErrorKind::AssignmentType, SourceLocation{2, 24});
    }
    SECTION("a nullable constant without an initializer is bound to null as a Constant") {
        const ConstDecl declaration(SourceLocation{2, 5}, "n", SourceLocation{2, 11},
                                    DeclaredType{TypeName::String, true}, nullptr);
        const Completion completion = declaration.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(requireValue(environment->lookup("n")) == context.nullObject());
        const BindingInfo info = requireValue(environment->bindingInfo("n"));
        CHECK(info.kind == BindingKind::Constant);
        CHECK(info.declaredType == std::optional<DeclaredType>(DeclaredType{TypeName::String,
                                                                            true}));
    }
    SECTION("a nullable constant with a null literal initializer is unassigned") {
        const ConstDecl declaration(SourceLocation{2, 5}, "n", SourceLocation{2, 11},
                                    DeclaredType{TypeName::String, true},
                                    std::make_unique<NullLiteral>(SourceLocation{2, 24}));
        const Completion completion = declaration.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(requireValue(environment->lookup("n")) == context.nullObject());
        CHECK(requireValue(environment->bindingInfo("n")).kind == BindingKind::Constant);
    }
    SECTION("a non-nullable constant holding an accepted value") {
        const ConstDecl declaration(SourceLocation{2, 5}, "k", SourceLocation{2, 11},
                                    DeclaredType{TypeName::Object, false},
                                    makeIntegerLiteral(3, SourceLocation{2, 23}));
        const Completion completion = declaration.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(holdsInteger(requireValue(environment->lookup("k")), 3));
        const BindingInfo info = requireValue(environment->bindingInfo("k"));
        CHECK(info.kind == BindingKind::Constant);
        CHECK(info.declaredType == std::optional<DeclaredType>(DeclaredType{TypeName::Object,
                                                                            false}));
    }
}

TEST_CASE("Plan 0003 §4.6 LetDecl binds a Variable, with null when there is no initializer") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);

    SECTION("no initializer") {
        const LetDecl declaration(SourceLocation{2, 5}, "name", SourceLocation{2, 9},
                                  DeclaredType{TypeName::String, true}, nullptr);
        const Completion completion = declaration.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(requireValue(environment->lookup("name")) == context.nullObject());
        const BindingInfo info = requireValue(environment->bindingInfo("name"));
        CHECK(info.kind == BindingKind::Variable);
        CHECK(info.declaredType == std::optional<DeclaredType>(DeclaredType{TypeName::String,
                                                                            true}));
    }
    SECTION("an accepted initializer") {
        const LetDecl declaration(SourceLocation{2, 5}, "count", SourceLocation{2, 9},
                                  DeclaredType{TypeName::Integer, false},
                                  makeIntegerLiteral(0, SourceLocation{2, 26}));
        const Completion completion = declaration.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(holdsInteger(requireValue(environment->lookup("count")), 0));
        CHECK(requireValue(environment->bindingInfo("count")).kind == BindingKind::Variable);
    }
}

TEST_CASE("Plan 0003 §4.9 DA4 each SymbolDecl evaluation binds a new Symbol") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const SymbolDecl declaration(SourceLocation{2, 12}, "s");
    const auto first = std::make_shared<Environment>(nullptr);
    const auto second = std::make_shared<Environment>(nullptr);

    const Completion firstCompletion = declaration.evaluate(context, first);
    const Completion secondCompletion = declaration.evaluate(context, second);
    CHECK(firstCompletion.kind == CompletionKind::Normal);
    CHECK(secondCompletion.kind == CompletionKind::Normal);

    const std::shared_ptr<Object> firstSymbol = requireValue(first->lookup("s"));
    const std::shared_ptr<Object> secondSymbol = requireValue(second->lookup("s"));
    CHECK(firstSymbol->objectType() == ObjectType::Symbol);
    CHECK(secondSymbol->objectType() == ObjectType::Symbol);
    CHECK(firstSymbol != secondSymbol);
    const BindingInfo info = requireValue(first->bindingInfo("s"));
    CHECK(info.kind == BindingKind::Symbol);
    CHECK(info.declaredType ==
          std::optional<DeclaredType>(DeclaredType{TypeName::Symbol, false}));
}

TEST_CASE("Plan 0003 §4.11 BooleanLiteral, UnaryExpr, and BinaryExpr produce Booleans") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);

    SECTION("true and false") {
        const BooleanLiteral trueLiteral(SourceLocation{1, 1}, true);
        const BooleanLiteral falseLiteral(SourceLocation{1, 1}, false);
        CHECK(requireBoolean(trueLiteral.evaluate(context, environment).value));
        CHECK_FALSE(requireBoolean(falseLiteral.evaluate(context, environment).value));
    }
    SECTION("!true and !false") {
        const UnaryExpr notTrue(SourceLocation{1, 1}, UnaryOperator::Not,
                                std::make_unique<BooleanLiteral>(SourceLocation{1, 2}, true));
        const UnaryExpr notFalse(SourceLocation{1, 1}, UnaryOperator::Not,
                                 std::make_unique<BooleanLiteral>(SourceLocation{1, 2}, false));
        CHECK_FALSE(requireBoolean(notTrue.evaluate(context, environment).value));
        CHECK(requireBoolean(notFalse.evaluate(context, environment).value));
    }
    SECTION("== and != on Integers") {
        const BinaryExpr equal(BinaryOperator::Equal, SourceLocation{1, 3},
                               makeIntegerLiteral(1, SourceLocation{1, 1}),
                               makeIntegerLiteral(1, SourceLocation{1, 6}));
        const BinaryExpr notEqual(BinaryOperator::NotEqual, SourceLocation{1, 3},
                                  makeIntegerLiteral(1, SourceLocation{1, 1}),
                                  makeIntegerLiteral(1, SourceLocation{1, 6}));
        CHECK(requireBoolean(equal.evaluate(context, environment).value));
        CHECK_FALSE(requireBoolean(notEqual.evaluate(context, environment).value));
    }
}

TEST_CASE("Plan 0003 §4.11.4 D5 BinaryExpr evaluates left then right and stops on failure") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const auto log = std::make_shared<std::vector<std::string>>();

    SECTION("both operands, left first") {
        const BinaryExpr equal(BinaryOperator::Equal, SourceLocation{1, 3},
                               std::make_unique<RecordingNode>(log, "left", false),
                               std::make_unique<RecordingNode>(log, "right", false));
        CHECK(requireBoolean(equal.evaluate(context, environment).value));
        CHECK(*log == std::vector<std::string>{"left", "right"});
    }
    SECTION("a failing left operand: the right operand is not evaluated") {
        const BinaryExpr equal(BinaryOperator::Equal, SourceLocation{1, 3},
                               std::make_unique<RecordingNode>(log, "left", true),
                               std::make_unique<RecordingNode>(log, "right", false));
        CHECK_THROWS_AS(evaluateAndDiscard(context, environment, equal), RuntimeError);
        CHECK(*log == std::vector<std::string>{"left"});
    }
    SECTION("a chain ((a == b) == c) evaluates a, b, then c") {
        auto inner = std::make_unique<BinaryExpr>(
            BinaryOperator::Equal, SourceLocation{1, 3},
            std::make_unique<RecordingNode>(log, "a", false),
            std::make_unique<RecordingNode>(log, "b", false));
        const BinaryExpr outer(BinaryOperator::Equal, SourceLocation{1, 8}, std::move(inner),
                               std::make_unique<RecordingNode>(log, "c", false));
        // (1 == 1) is true; true == 1 is false (different runtime classes, D11).
        CHECK_FALSE(requireBoolean(outer.evaluate(context, environment).value));
        CHECK(*log == std::vector<std::string>{"a", "b", "c"});
    }
}

TEST_CASE("Plan 0003 §5.4 the new nodes are bounded by the evaluation-depth guard") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    environment->define("x", std::make_shared<Integer>(1), BindingKind::Variable,
                        DeclaredType{TypeName::Integer, false});
    const auto log = std::make_shared<std::vector<std::string>>();
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);

    /// Checks EvaluationDepthExceeded at @p node's location.
    const auto checkDepthError = [&](const ASTNode& node) {
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, node));
        checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, node.location());
    };

    SECTION("BooleanLiteral") {
        checkDepthError(BooleanLiteral(SourceLocation{4, 7}, true));
    }
    SECTION("UnaryExpr") {
        checkDepthError(UnaryExpr(SourceLocation{4, 7}, UnaryOperator::Not,
                                  std::make_unique<RecordingNode>(log, "operand", false)));
    }
    SECTION("BinaryExpr") {
        checkDepthError(BinaryExpr(BinaryOperator::Equal, SourceLocation{4, 9},
                                   std::make_unique<RecordingNode>(log, "left", false),
                                   std::make_unique<RecordingNode>(log, "right", false)));
    }
    SECTION("LetDecl") {
        checkDepthError(LetDecl(SourceLocation{4, 5}, "y", SourceLocation{4, 9},
                                DeclaredType{TypeName::Integer, false},
                                std::make_unique<RecordingNode>(log, "initializer", false)));
        CHECK_FALSE(environment->lookup("y").has_value());
    }
    SECTION("ConstDecl") {
        checkDepthError(ConstDecl(SourceLocation{4, 5}, "k", SourceLocation{4, 11},
                                  DeclaredType{TypeName::Integer, false},
                                  std::make_unique<RecordingNode>(log, "initializer", false)));
        CHECK_FALSE(environment->lookup("k").has_value());
    }
    SECTION("SymbolDecl") {
        checkDepthError(SymbolDecl(SourceLocation{4, 12}, "s"));
        CHECK_FALSE(environment->lookup("s").has_value());
    }
    SECTION("AssignStmt") {
        checkDepthError(AssignStmt(SourceLocation{4, 5}, "x",
                                   std::make_unique<RecordingNode>(log, "value", false)));
    }
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

TEST_CASE("Plan 0003 §4.14.3 AssignStmt steps 1-4 on hand-built bindings") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const auto log = std::make_shared<std::vector<std::string>>();

    SECTION("a Variable is replaced") {
        environment->define("x", std::make_shared<Integer>(1), BindingKind::Variable,
                            DeclaredType{TypeName::Integer, false});
        const AssignStmt assignment(SourceLocation{3, 5}, "x",
                                    makeIntegerLiteral(2, SourceLocation{3, 9}));
        const Completion completion = assignment.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(holdsInteger(requireValue(environment->lookup("x")), 2));
    }
    SECTION("a Parameter is replaced (DA2)") {
        environment->define("p", std::make_shared<String>("a"), BindingKind::Parameter,
                            DeclaredType{TypeName::String, false});
        const AssignStmt assignment(SourceLocation{3, 5}, "p",
                                    std::make_unique<StringLiteral>(SourceLocation{3, 9}, "b"));
        [[maybe_unused]] const Completion completion = assignment.evaluate(context, environment);
        CHECK(holdsStringValue(requireValue(environment->lookup("p")), "b"));
    }
    SECTION("step 1: a non-null constant fails before the right-hand side runs") {
        const std::shared_ptr<Object> oldValue = std::make_shared<Integer>(1);
        environment->define("k", oldValue, BindingKind::Constant,
                            DeclaredType{TypeName::Integer, false});
        const AssignStmt assignment(SourceLocation{3, 5}, "k",
                                    std::make_unique<RecordingNode>(log, "value", false));
        const RuntimeError error =
            requireValue(runtimeErrorFrom(context, environment, assignment));
        checkRuntimeError(error, RuntimeErrorKind::ConstantReassignment, SourceLocation{3, 5});
        CHECK(log->empty());
        CHECK(requireValue(environment->lookup("k")) == oldValue);
    }
    SECTION("step 3: null written to a nullable constant is ConstantNullWrite") {
        environment->define("n", context.nullObject(), BindingKind::Constant,
                            DeclaredType{TypeName::String, true});
        const AssignStmt assignment(SourceLocation{3, 5}, "n",
                                    std::make_unique<NullLiteral>(SourceLocation{3, 9}));
        const RuntimeError error =
            requireValue(runtimeErrorFrom(context, environment, assignment));
        checkRuntimeError(error, RuntimeErrorKind::ConstantNullWrite, SourceLocation{3, 9});
        CHECK(requireValue(environment->lookup("n")) == context.nullObject());
    }
    SECTION("step 3: a value that fails an unassigned constant's type is AssignmentType") {
        environment->define("n", context.nullObject(), BindingKind::Constant,
                            DeclaredType{TypeName::String, true});
        const AssignStmt assignment(SourceLocation{3, 5}, "n",
                                    makeIntegerLiteral(1, SourceLocation{3, 9}));
        const RuntimeError error =
            requireValue(runtimeErrorFrom(context, environment, assignment));
        checkRuntimeError(error, RuntimeErrorKind::AssignmentType, SourceLocation{3, 9});
        CHECK(requireValue(environment->lookup("n")) == context.nullObject());
    }
    SECTION("a Function, a Symbol, or an unbound target is an InternalError") {
        environment->define("f", std::make_shared<Integer>(0));
        environment->define("s", std::make_shared<Symbol>(), BindingKind::Symbol,
                            DeclaredType{TypeName::Symbol, false});
        for (const std::string_view target : {"f", "s", "nowhere"}) {
            const AssignStmt assignment(SourceLocation{3, 5}, target,
                                        makeIntegerLiteral(1, SourceLocation{3, 9}));
            CHECK_THROWS_AS(evaluateAndDiscard(context, environment, assignment), InternalError);
        }
    }
}

TEST_CASE("T3-CONST-9 a second write to a constant fails before its right-hand side runs") {
    // Hand-built, unvalidated: `const n: ?String`, `n = "a"`, then `n = echo("R")` (D5 step 1).
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const ConstDecl declaration(SourceLocation{2, 5}, "n", SourceLocation{2, 11},
                                DeclaredType{TypeName::String, true}, nullptr);
    const AssignStmt first(SourceLocation{3, 5}, "n",
                           std::make_unique<StringLiteral>(SourceLocation{3, 9}, "a"));
    const AssignStmt second(
        SourceLocation{4, 5}, "n",
        std::make_unique<EchoCall>(SourceLocation{4, 9},
                                   std::make_unique<StringLiteral>(SourceLocation{4, 14}, "R")));

    evaluateAndDiscard(context, environment, declaration);
    evaluateAndDiscard(context, environment, first);
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, second));
    checkRuntimeError(error, RuntimeErrorKind::ConstantReassignment, SourceLocation{4, 5});
    CHECK(output.bytes().find('R') == std::string::npos);
    CHECK(output.callCount() == 0);
    CHECK(holdsStringValue(requireValue(environment->lookup("n")), "a"));
}

TEST_CASE("T3-ASSIGN-4 a failed runtime-checked assignment keeps the old value") {
    SECTION("hand-built: x = p with p: Object holding \"a\"") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const auto environment = std::make_shared<Environment>(nullptr);
        const std::shared_ptr<Object> oldValue = std::make_shared<Integer>(1);
        environment->define("x", oldValue, BindingKind::Variable,
                            DeclaredType{TypeName::Integer, false});
        environment->define("p", std::make_shared<String>("a"), BindingKind::Parameter,
                            DeclaredType{TypeName::Object, false});
        const AssignStmt assignment(SourceLocation{3, 5}, "x",
                                    makeIdentifier("p", SourceLocation{3, 9}));
        const RuntimeError error =
            requireValue(runtimeErrorFrom(context, environment, assignment));
        checkRuntimeError(error, RuntimeErrorKind::AssignmentType, SourceLocation{3, 9});
        CHECK(requireValue(environment->lookup("x")) == oldValue);
    }
    SECTION("through a validated program") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, std::string("function t(p: Object): Integer:\n" // 1
                                            "    let x: Integer = 1\n"            // 2
                                            "    x = p\n"                         // 3
                                            "    return x\n"                      // 4
                                            "function u(): Integer:\n"            // 5
                                            "    return t(\"a\")\n") +            // 6
                                    std::string(kTrailingMain));
        checkRuntimeError(runtimeErrorOfCall(context, *module, "u"),
                          RuntimeErrorKind::AssignmentType, SourceLocation{3, 9});
    }
}

TEST_CASE("T3-EQ-1 equality by value") {
    CHECK(booleanOf("1 == 1"));
    CHECK_FALSE(booleanOf("1 == 2"));
    CHECK(booleanOf("\"a\" == \"a\""));
    CHECK(booleanOf("\"\" == \"\""));
    CHECK_FALSE(booleanOf("\"a\" == \"b\""));
    CHECK_FALSE(booleanOf("\"a\" == \"ab\""));
    CHECK(booleanOf("true == true"));
    CHECK_FALSE(booleanOf("true == false"));
    CHECK(booleanOf("null == null"));
    CHECK(booleanOf("-9223372036854775808 == -9223372036854775808"));
    CHECK(booleanOf("9223372036854775807 != -1"));
}

TEST_CASE("T3-EQ-2 operands of different runtime classes are unequal, not an error") {
    constexpr std::string_view kHelper = "function helper(): null:\n    pass\n";
    const auto booleanWithHelper = [&](std::string_view expression) {
        return LoadedProgram(returnsBoolean(expression) + withMain(kHelper)).booleanFrom("t");
    };
    for (const std::string_view pair :
         {"1 == \"1\"", "null == 0", "true == 1", "\"\" == null", "helper == 1"}) {
        CAPTURE(pair);
        CHECK_FALSE(booleanWithHelper(pair));
    }
    for (const std::string_view pair :
         {"1 != \"1\"", "null != 0", "true != 1", "\"\" != null", "helper != 1"}) {
        CAPTURE(pair);
        CHECK(booleanWithHelper(pair));
    }
}

TEST_CASE("T3-EQ-3 identity for functions and runtime values for the rest") {
    constexpr std::string_view kFunctions = "function helper(): null:\n    pass\n"
                                            "function other(): null:\n    pass\n"
                                            "function viaParameter(f: Function): Boolean:\n"
                                            "    return f == helper\n";
    const auto booleanWithFunctions = [&](std::string_view expression) {
        return LoadedProgram(returnsBoolean(expression) + withMain(kFunctions)).booleanFrom("t");
    };
    CHECK(booleanWithFunctions("helper == helper"));
    CHECK_FALSE(booleanWithFunctions("helper == other"));
    CHECK(booleanWithFunctions("viaParameter(helper)"));
    CHECK(LoadedProgram(withMain("function t(): Boolean:\n"
                                 "    let o: Object = 1\n"
                                 "    return o == 1\n"))
              .booleanFrom("t"));
    CHECK(LoadedProgram(withMain("function t(): Boolean:\n"
                                 "    let a: String = \"xy\"\n"
                                 "    let b: String = \"xy\"\n"
                                 "    return a == b\n"))
              .booleanFrom("t"));
}

TEST_CASE("T3-EQ-4 equality chains are left-associative") {
    CHECK(booleanOf("1 == 1 == true"));
    CHECK(booleanOf("1 == 2 == false"));
    CHECK_FALSE(booleanOf("true != false != true"));
    CHECK_FALSE(booleanOf("1 == 1 == 1"));
}

TEST_CASE("T3-EQ-5 operands are evaluated left to right (unit part)") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());

    SECTION("typeof(echo(\"L\") == echo(\"R\")) writes L then R") {
        const std::unique_ptr<Module> module = loadSource(
            context, std::string("function t(): null:\n"
                                 "    typeof(echo(\"L\") == echo(\"R\"))\n") +
                         std::string(kTrailingMain));
        [[maybe_unused]] const std::shared_ptr<Object> result =
            callNoArguments(context, *module, "t");
        CHECK(output.writes() == std::vector<std::string>{"L", "R"});
    }
    SECTION("a failing left operand: the right operand writes nothing") {
        const std::unique_ptr<Module> module =
            loadSource(context, std::string("function t(p: Object): Boolean:\n"  // 1
                                            "    return echo(p) == echo(\"R\")\n"  // 2
                                            "function u(): Boolean:\n"           // 3
                                            "    return t(1)\n") +                // 4
                                    std::string(kTrailingMain));
        checkRuntimeError(runtimeErrorOfCall(context, *module, "u"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{2, 17});
        CHECK(output.callCount() == 0);
    }
}

TEST_CASE("T3-EQ-6 and T3-OP-1 typeof of an operator result is Boolean") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function eq(): String:\n    return typeof(1 == 1)\n"
                                        "function ne(): String:\n    return typeof(1 != 1)\n"
                                        "function no(): String:\n    return typeof(!true)\n") +
                                std::string(kTrailingMain));
    for (const std::string_view name : {"eq", "ne", "no"}) {
        CAPTURE(name);
        CHECK(holdsStringValue(callNoArguments(context, *module, name), "Boolean"));
    }
}

TEST_CASE("T3-OP-1 ! negates a Boolean") {
    CHECK_FALSE(booleanOf("!true"));
    CHECK(booleanOf("!false"));
}

TEST_CASE("T3-OP-3 a runtime-checked ! operand that is not a Boolean is OperandType") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function neg(p: Object): Boolean:\n"      // 1
                                        "    return !p\n"                          // 2
                                        "function yes(): Boolean:\n"               // 3
                                        "    return neg(true)\n"                   // 4
                                        "function bad(): Boolean:\n"               // 5
                                        "    return neg(1)\n"                      // 6
                                        "function a(): String:\n"                  // 7
                                        "    return \"a\"\n"                       // 8
                                        "function viaCall(h: Function): Boolean:\n" // 9
                                        "    return !h()\n"                        // 10
                                        "function dynamic(): Boolean:\n"           // 11
                                        "    return viaCall(a)\n") +               // 12
                                std::string(kTrailingMain));

    CHECK_FALSE(requireBoolean(callNoArguments(context, *module, "yes")));
    checkRuntimeError(runtimeErrorOfCall(context, *module, "bad"), RuntimeErrorKind::OperandType,
                      SourceLocation{2, 13});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "dynamic"),
                      RuntimeErrorKind::OperandType, SourceLocation{10, 13});
}

TEST_CASE("T3-DECL-1 let declarations with and without initializers run") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function t(): null:\n"
                                        "    let count: Integer = 0\n"
                                        "    let name: ?String\n"
                                        "    let title: ?String = null\n"
                                        "    echo(typeof(name))\n") +
                                std::string(kTrailingMain));
    CHECK(callNoArguments(context, *module, "t") == context.nullObject());
    CHECK(output.writes() == std::vector<std::string>{"null"});
}

TEST_CASE("T3-DECL-7 accepted subtypes run") {
    CHECK_FALSE(LoadedProgram(withMain("function helper(): null:\n"
                                       "    pass\n"
                                       "function t(): Boolean:\n"
                                       "    let o: Object = 1\n"
                                       "    let n: ?Object = true\n"
                                       "    let f2: Function = helper\n"
                                       "    let b: Boolean = 1 == 2\n"
                                       "    return b\n"))
                    .booleanFrom("t"));
}

TEST_CASE("T3-DECL-8 a runtime-checked let initializer") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function u(p: Object): Integer:\n"            // 1
                                        "    let i: Integer = p\n"                     // 2
                                        "    return i\n"                               // 3
                                        "function one(): Integer:\n"                   // 4
                                        "    return u(1)\n"                            // 5
                                        "function text(): Integer:\n"                  // 6
                                        "    return u(\"a\")\n"                        // 7
                                        "function str(): String:\n"                    // 8
                                        "    return \"s\"\n"                           // 9
                                        "function viaCall(g: Function): Integer:\n"    // 10
                                        "    let i: Integer = g()\n"                   // 11
                                        "    return i\n"                               // 12
                                        "function dynamic(): Integer:\n"               // 13
                                        "    return viaCall(str)\n") +                 // 14
                                std::string(kTrailingMain));

    CHECK(holdsInteger(callNoArguments(context, *module, "one"), 1));
    checkRuntimeError(runtimeErrorOfCall(context, *module, "text"),
                      RuntimeErrorKind::AssignmentType, SourceLocation{2, 22});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "dynamic"),
                      RuntimeErrorKind::AssignmentType, SourceLocation{11, 22});
}

TEST_CASE("T3-DECL-9 nullable values for nullable targets run; a dynamic null is a runtime error") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function q(): ?Integer:\n"                    // 1
                                        "    return null\n"                            // 2
                                        "function ok(n: ?String): Boolean:\n"          // 3
                                        "    let j: ?Integer = q()\n"                  // 4
                                        "    let o: ?Object = n\n"                     // 5
                                        "    return j == o\n"                          // 6
                                        "function t(): Boolean:\n"                    // 7
                                        "    return ok(null)\n"                        // 8
                                        "function viaCall(g: Function): Integer:\n"    // 9
                                        "    let i: Integer = g()\n"                   // 10
                                        "    return i\n"                               // 11
                                        "function dynamic(): Integer:\n"               // 12
                                        "    return viaCall(q)\n") +                   // 13
                                std::string(kTrailingMain));

    CHECK(requireBoolean(callNoArguments(context, *module, "t")));
    checkRuntimeError(runtimeErrorOfCall(context, *module, "dynamic"),
                      RuntimeErrorKind::AssignmentType, SourceLocation{10, 22});
}

TEST_CASE("T3-CONST-2 and T3-CONST-3 a nullable constant takes one later write") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());

    SECTION("T3-CONST-2 without an initializer") {
        const std::unique_ptr<Module> module =
            loadSource(context, std::string("function t(): null:\n"
                                            "    const n: ?String\n"
                                            "    echo(typeof(n))\n"
                                            "    n = \"a\"\n"
                                            "    echo(n)\n") +
                                    std::string(kTrailingMain));
        [[maybe_unused]] const std::shared_ptr<Object> result =
            callNoArguments(context, *module, "t");
        CHECK(output.writes() == std::vector<std::string>{"null", "a"});
    }
    SECTION("T3-CONST-3 with a null initializer") {
        const std::unique_ptr<Module> module =
            loadSource(context, std::string("function t(): null:\n"
                                            "    const n: ?String = null\n"
                                            "    n = \"a\"\n"
                                            "    echo(n)\n") +
                                    std::string(kTrailingMain));
        [[maybe_unused]] const std::shared_ptr<Object> result =
            callNoArguments(context, *module, "t");
        CHECK(output.writes() == std::vector<std::string>{"a"});
    }
}

TEST_CASE("T3-CONST-6 and T3-CONST-7 a runtime-checked nullable-constant write") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function set(p: Object): ?String:\n" // 1
                                        "    const n: ?String\n"                // 2
                                        "    n = p\n"                           // 3
                                        "    return n\n"                        // 4
                                        "function text(): ?String:\n"           // 5
                                        "    return set(\"s\")\n"               // 6
                                        "function number(): ?String:\n"         // 7
                                        "    return set(1)\n") +                // 8
                                std::string(kTrailingMain));

    CHECK(holdsStringValue(callNoArguments(context, *module, "text"), "s"));
    checkRuntimeError(runtimeErrorOfCall(context, *module, "number"),
                      RuntimeErrorKind::AssignmentType, SourceLocation{3, 9});
}

TEST_CASE("T3-CONST-8 a dynamic null written to a nullable constant is ConstantNullWrite") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function nothing(): ?String:\n"      // 1
                                        "    return null\n"                    // 2
                                        "function set(g: Function): ?String:\n" // 3
                                        "    const n: ?String\n"               // 4
                                        "    n = g()\n"                        // 5
                                        "    return n\n"                       // 6
                                        "function t(): ?String:\n"             // 7
                                        "    return set(nothing)\n") +         // 8
                                std::string(kTrailingMain));

    checkRuntimeError(runtimeErrorOfCall(context, *module, "t"),
                      RuntimeErrorKind::ConstantNullWrite, SourceLocation{5, 9});
}

TEST_CASE("T3-CONST-10 each call has its own function-scope constant") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function once(): ?String:\n"
                                        "    const c: ?String\n"
                                        "    c = \"v\"\n"
                                        "    return c\n") +
                                std::string(kTrailingMain));
    CHECK(holdsStringValue(callNoArguments(context, *module, "once"), "v"));
    CHECK(holdsStringValue(callNoArguments(context, *module, "once"), "v"));
}

TEST_CASE("T3-CONST-11 a constant of type null runs") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function t(): null:\n"
                                        "    const z: null = null\n"
                                        "    return z\n") +
                                std::string(kTrailingMain));
    CHECK(callNoArguments(context, *module, "t") == context.nullObject());
}

TEST_CASE("T3-ASSIGN-1 and T3-ASSIGN-2 variables may be reassigned") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());

    SECTION("T3-ASSIGN-1") {
        const std::unique_ptr<Module> module =
            loadSource(context, std::string("function t(): null:\n"
                                            "    let s: String = \"a\"\n"
                                            "    s = \"b\"\n"
                                            "    s = \"c\"\n"
                                            "    echo(s)\n") +
                                    std::string(kTrailingMain));
        [[maybe_unused]] const std::shared_ptr<Object> result =
            callNoArguments(context, *module, "t");
        CHECK(output.writes() == std::vector<std::string>{"c"});
    }
    SECTION("T3-ASSIGN-2") {
        const std::unique_ptr<Module> module =
            loadSource(context, std::string("function t(): null:\n"
                                            "    let s: ?String\n"
                                            "    s = \"a\"\n"
                                            "    s = null\n"
                                            "    s = \"b\"\n"
                                            "    echo(s)\n") +
                                    std::string(kTrailingMain));
        [[maybe_unused]] const std::shared_ptr<Object> result =
            callNoArguments(context, *module, "t");
        CHECK(output.writes() == std::vector<std::string>{"b"});
    }
}

TEST_CASE("T3-ASSIGN-6 the right-hand side runs before its value is checked") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function side(): Object:\n" // 1
                                        "    echo(\"R\")\n"          // 2
                                        "    return 1\n"             // 3
                                        "function t(): String:\n"    // 4
                                        "    let x: String = \"a\"\n" // 5
                                        "    x = side()\n"           // 6
                                        "    return x\n") +          // 7
                                std::string(kTrailingMain));
    checkRuntimeError(runtimeErrorOfCall(context, *module, "t"), RuntimeErrorKind::AssignmentType,
                      SourceLocation{6, 9});
    CHECK(output.writes() == std::vector<std::string>{"R"});
}

TEST_CASE("T3-ASSIGN-7 parameters are assignable and local to the call (DA2)") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function f(p: String): String:\n"         // 1
                                        "    p = \"b\"\n"                          // 2
                                        "    return p\n"                           // 3
                                        "function caller(): String:\n"             // 4
                                        "    let s: String = \"a\"\n"              // 5
                                        "    let r: String = f(s)\n"               // 6
                                        "    return s\n"                           // 7
                                        "function callee(): String:\n"             // 8
                                        "    return f(\"a\")\n"                    // 9
                                        "function nullable(p: ?String): ?String:\n" // 10
                                        "    p = null\n"                           // 11
                                        "    return p\n"                           // 12
                                        "function cleared(): ?String:\n"           // 13
                                        "    return nullable(\"x\")\n"             // 14
                                        "function widen(p: String, o: Object): String:\n" // 15
                                        "    p = o\n"                              // 16
                                        "    return p\n"                           // 17
                                        "function bad(): String:\n"                // 18
                                        "    return widen(\"a\", 1)\n") +          // 19
                                std::string(kTrailingMain));

    CHECK(holdsStringValue(callNoArguments(context, *module, "callee"), "b"));
    CHECK(holdsStringValue(callNoArguments(context, *module, "caller"), "a"));
    CHECK(callNoArguments(context, *module, "cleared") == context.nullObject());
    checkRuntimeError(runtimeErrorOfCall(context, *module, "bad"),
                      RuntimeErrorKind::AssignmentType, SourceLocation{16, 9});
}

TEST_CASE("T3-SYM-1 a Symbol variable equals the symbol it holds") {
    constexpr std::string_view kSource = "symbol philiosIsRad\n"
                                         "function t(): Boolean:\n"
                                         "    let foo: Symbol = philiosIsRad\n"
                                         "    return foo == philiosIsRad\n"
                                         "function kind(): String:\n"
                                         "    let foo: Symbol = philiosIsRad\n"
                                         "    return typeof(foo)\n"
                                         "function main():\n    pass\n";
    CHECK(LoadedProgram(kSource).booleanFrom("t"));

    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = loadSource(context, kSource);
    CHECK(holdsStringValue(callNoArguments(context, *module, "kind"), "Symbol"));
}

TEST_CASE("T3-SYM-2 nullable Symbol variables and constants take a symbol") {
    constexpr std::string_view kSource = "symbol philiosIsRad\n"
                                         "function viaLet(): Boolean:\n"
                                         "    let s: ?Symbol\n"
                                         "    s = philiosIsRad\n"
                                         "    return s == philiosIsRad\n"
                                         "function viaConst(): Boolean:\n"
                                         "    const c: ?Symbol\n"
                                         "    c = philiosIsRad\n"
                                         "    return c == philiosIsRad\n"
                                         "function main():\n    pass\n";
    LoadedProgram program(kSource);
    CHECK(program.booleanFrom("viaLet"));
    CHECK(program.booleanFrom("viaConst"));
}

TEST_CASE("T3-SYM-3 a Symbol variable widens to Object") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("symbol philiosIsRad\n"
                                        "function t(): String:\n"
                                        "    let s: Symbol = philiosIsRad\n"
                                        "    let o: Object = s\n"
                                        "    return typeof(o)\n") +
                                std::string(kTrailingMain));
    CHECK(holdsStringValue(callNoArguments(context, *module, "t"), "Symbol"));
}

TEST_CASE("T3-SYM-6 symbols compare by identity") {
    constexpr std::string_view kSymbols = "symbol a\n"
                                          "symbol b\n"
                                          "function relay(s: Symbol): Symbol:\n"
                                          "    return s\n";
    const auto booleanWithSymbols = [&](std::string_view expression) {
        return LoadedProgram(returnsBoolean(expression) + withMain(kSymbols)).booleanFrom("t");
    };
    CHECK(booleanWithSymbols("a == a"));
    CHECK_FALSE(booleanWithSymbols("a == b"));
    CHECK(booleanWithSymbols("a != b"));
    CHECK_FALSE(booleanWithSymbols("a == 1"));
    CHECK_FALSE(booleanWithSymbols("a == null"));
    CHECK(LoadedProgram(std::string(kSymbols) + withMain("function t(): Boolean:\n"
                                                         "    let v: Symbol = a\n"
                                                         "    return relay(v) == a\n"))
              .booleanFrom("t"));
}

TEST_CASE("T3-SYM-7 and T3-MOD-7 function-scope symbols are new per call (DA4)") {
    constexpr std::string_view kSource = "symbol m\n"
                                         "function mk(): Symbol:\n"
                                         "    symbol s\n"
                                         "    let v: Symbol = s\n"
                                         "    return v\n"
                                         "function getM(): Symbol:\n"
                                         "    let v: Symbol = m\n"
                                         "    return v\n"
                                         "function twoCalls(): Boolean:\n"
                                         "    return mk() == mk()\n"
                                         "function sameResult(): Boolean:\n"
                                         "    let a: Symbol = mk()\n"
                                         "    return a == a\n"
                                         "function moduleSymbol(): Boolean:\n"
                                         "    return getM() == getM()\n"
                                         "function main():\n    pass\n";
    LoadedProgram program(kSource);
    CHECK_FALSE(program.booleanFrom("twoCalls"));
    CHECK(program.booleanFrom("sameResult"));
    CHECK(program.booleanFrom("moduleSymbol"));

    // T3-MOD-7: the module-level symbol is created once, so two calls return the same instance.
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = loadSource(context, kSource);
    const std::shared_ptr<Object> first = callNoArguments(context, *module, "getM");
    const std::shared_ptr<Object> second = callNoArguments(context, *module, "getM");
    CHECK(first->objectType() == ObjectType::Symbol);
    CHECK(first == second);
    CHECK(first == requireValue(module->environment()->lookup("m")));
}

TEST_CASE("T3-SYM-8 a function declared before module-level declarations sees them (DA1)") {
    constexpr std::string_view kSource = "function t(): Boolean:\n"
                                         "    return k == m\n"
                                         "function kind(): String:\n"
                                         "    return typeof(k)\n"
                                         "symbol m\n"
                                         "const k: Symbol = m\n"
                                         "function main():\n    pass\n";
    CHECK(LoadedProgram(kSource).booleanFrom("t"));

    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = loadSource(context, kSource);
    CHECK(holdsStringValue(callNoArguments(context, *module, "kind"), "Symbol"));
}

TEST_CASE("T3-TYPE-1 Boolean and Symbol parameters and returns") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("symbol m\n"                                  // 1
                                        "function b(x: Boolean): Boolean:\n"          // 2
                                        "    return x\n"                              // 3
                                        "function nb(x: ?Boolean): ?Boolean:\n"       // 4
                                        "    return x\n"                              // 5
                                        "function s(x: Symbol): Symbol:\n"            // 6
                                        "    return x\n"                              // 7
                                        "function ns(x: ?Symbol): ?Symbol:\n"         // 8
                                        "    return x\n"                              // 9
                                        "function i(x: Integer): Integer:\n"          // 10
                                        "    return x\n"                              // 11
                                        "function t1(): Boolean:\n"                   // 12
                                        "    return b(true)\n"                        // 13
                                        "function t2(): Boolean:\n"                   // 14
                                        "    let v: ?Boolean = nb(null)\n"            // 15
                                        "    return v == null\n"                      // 16
                                        "function t3(): Boolean:\n"                   // 17
                                        "    let v: Symbol = m\n"                     // 18
                                        "    return s(v) == m\n"                      // 19
                                        "function t4(): Boolean:\n"                   // 20
                                        "    let v: ?Symbol = ns(null)\n"             // 21
                                        "    return v == null\n"                      // 22
                                        "function t5(): Boolean:\n"                   // 23
                                        "    let v: ?Boolean = nb(false)\n"           // 24
                                        "    return v == false\n"                     // 25
                                        "function t6(): Integer:\n"                   // 26
                                        "    return i(true)\n") +                     // 27
                                std::string(kTrailingMain));

    for (const std::string_view name : {"t1", "t2", "t3", "t4", "t5"}) {
        CAPTURE(name);
        CHECK(requireBoolean(callNoArguments(context, *module, name)));
    }
    checkRuntimeError(runtimeErrorOfCall(context, *module, "t6"), RuntimeErrorKind::ArgumentType,
                      SourceLocation{27, 14});
}

TEST_CASE("T3-TYPE-2 Object parameters accept Boolean and Symbol-variable arguments") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("symbol m\n"
                                        "function ty(o: Object): String:\n"
                                        "    return typeof(o)\n"
                                        "function ofBoolean(): String:\n"
                                        "    return ty(true)\n"
                                        "function ofSymbol(): String:\n"
                                        "    let v: Symbol = m\n"
                                        "    return ty(v)\n") +
                                std::string(kTrailingMain));
    CHECK(holdsStringValue(callNoArguments(context, *module, "ofBoolean"), "Boolean"));
    CHECK(holdsStringValue(callNoArguments(context, *module, "ofSymbol"), "Symbol"));
}

TEST_CASE("T3-TYPE-3 existing runtime argument and return checks apply to Boolean") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());

    SECTION("echo(b) with b: Boolean") {
        const std::unique_ptr<Module> module =
            loadSource(context, std::string("function t(b: Boolean): null:\n" // 1
                                            "    echo(b)\n"                   // 2
                                            "function u(): null:\n"           // 3
                                            "    t(true)\n") +                // 4
                                    std::string(kTrailingMain));
        checkRuntimeError(runtimeErrorOfCall(context, *module, "u"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{2, 10});
        CHECK(output.callCount() == 0);
    }
    SECTION("main returning a Boolean through Object") {
        const std::unique_ptr<Module> module =
            loadSource(context, "function main():\n"         // 1
                                "    let o: Object = true\n" // 2
                                "    return o\n");           // 3
        try {
            [[maybe_unused]] const int status = runMain(context, *module);
            FAIL("expected a RuntimeError");
        } catch (const RuntimeError& error) {
            checkRuntimeError(error, RuntimeErrorKind::ReturnType, SourceLocation{3, 5});
        }
    }
}

TEST_CASE("T3-MOD-1 module-level constants and symbols are initialized in order") {
    constexpr std::string_view kSource = "const a: Integer = 1\n"
                                         "const b: Boolean = a == 1\n"
                                         "const c: Boolean = !b\n"
                                         "symbol s\n"
                                         "const t: Symbol = s\n"
                                         "function getB(): Boolean:\n"
                                         "    return b\n"
                                         "function getC(): Boolean:\n"
                                         "    return c\n"
                                         "function same(): Boolean:\n"
                                         "    return t == s\n"
                                         "function main():\n    pass\n";
    LoadedProgram program(kSource);
    CHECK(program.booleanFrom("getB"));
    CHECK_FALSE(program.booleanFrom("getC"));
    CHECK(program.booleanFrom("same"));
}

TEST_CASE("T3-MOD-2 and T3-MOD-8 functions see module-level constants") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function f(): String:\n"
                                        "    return typeof(k)\n"
                                        "function g(): String:\n"
                                        "    return typeof(c)\n"
                                        "const k: Integer = 1\n"
                                        "const c: ?String\n") +
                                std::string(kTrailingMain));
    CHECK(holdsStringValue(callNoArguments(context, *module, "f"), "Integer"));
    CHECK(holdsStringValue(callNoArguments(context, *module, "g"), "null"));
}

TEST_CASE("T3-SCOPE-7 functions reuse local names and see module-level names") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("const limit: Integer = 10\n"
                                        "function a(): Integer:\n"
                                        "    let n: Integer = 1\n"
                                        "    return n\n"
                                        "function b(n: Integer): Integer:\n"
                                        "    return n\n"
                                        "function callB(): Integer:\n"
                                        "    return b(2)\n"
                                        "function getLimit(): Integer:\n"
                                        "    return limit\n") +
                                std::string(kTrailingMain));
    CHECK(holdsInteger(callNoArguments(context, *module, "a"), 1));
    CHECK(holdsInteger(callNoArguments(context, *module, "callB"), 2));
    CHECK(holdsInteger(callNoArguments(context, *module, "getLimit"), 10));
}

TEST_CASE("T3-NEST-5 a body with 10,000 let declarations and 10,000 assignments runs") {
    constexpr int kCount = 10000;
    std::string source = "function t(): Integer:\n";
    for (int index = 0; index < kCount; ++index) {
        const std::string name = "v" + std::to_string(index);
        source += "    let " + name + ": Integer = " + std::to_string(index) + "\n";
        source += "    " + name + " = " + std::to_string(index + 1) + "\n";
    }
    source += "    return v" + std::to_string(kCount - 1) + "\n";
    source += kTrailingMain;

    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = loadSource(context, source);
    CHECK(holdsInteger(callNoArguments(context, *module, "t"), kCount));
}

// ---------------------------------------------------------------------------------------------
// Plan 0003 §6.3 reentrancy (task 9, code review round 1): a child evaluation may run script code
// or a host callback that resets the caller-owned environment handle aliased by the evaluator's
// `const std::shared_ptr<Environment>&` parameter. The evaluator must keep its own owning copy.
// ---------------------------------------------------------------------------------------------

namespace {

/// A test-only node that, when evaluated, resets the caller-owned environment handle it was given
/// (as reentrant script code or a host callback could) and returns @p value.
class HandleResettingNode final : public ASTNode {
public:
    HandleResettingNode(std::shared_ptr<Environment>& handle, std::shared_ptr<Object> value)
        : ASTNode(SourceLocation{}), handle_(&handle), value_(std::move(value)) {}

    [[nodiscard]] NodeKind kind() const noexcept override { return NodeKind::IntegerLiteral; }

    [[nodiscard]] Completion evaluate(ExecutionContext& /*context*/,
                                      const std::shared_ptr<Environment>& /*environment*/)
        const override {
        handle_->reset();
        return Completion{CompletionKind::Normal, value_};
    }

    void detachChildren(std::unique_ptr<ASTNode>& /*worklistHead*/) noexcept override {}

private:
    std::shared_ptr<Environment>* handle_;
    std::shared_ptr<Object> value_;
};

} // namespace

TEST_CASE("Plan 0003 §6.3 BinaryExpr keeps its environment when the left operand resets it") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    std::shared_ptr<Environment> handle = std::make_shared<Environment>(nullptr);
    handle->define("x", std::make_shared<Integer>(1), BindingKind::Variable,
                   DeclaredType{TypeName::Integer, false});
    const std::weak_ptr<Environment> observer = handle;
    const BinaryExpr equal(BinaryOperator::Equal, SourceLocation{1, 3},
                           std::make_unique<HandleResettingNode>(handle,
                                                                 std::make_shared<Integer>(1)),
                           makeIdentifier("x", SourceLocation{1, 6}));

    // The handle is the only owner, so the right operand needs the evaluator's owning copy.
    const Completion completion = equal.evaluate(context, handle);
    CHECK(completion.kind == CompletionKind::Normal);
    CHECK(requireBoolean(completion.value));
    CHECK(handle == nullptr);
    CHECK(observer.expired());
}

TEST_CASE("Plan 0003 §6.3 LetDecl and ConstDecl bind after the initializer resets the handle") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    std::shared_ptr<Environment> handle = std::make_shared<Environment>(nullptr);
    const std::weak_ptr<Environment> observer = handle;

    SECTION("LetDecl, with the binding observed through a second owner") {
        const std::shared_ptr<Environment> keeper = handle;
        const LetDecl declaration(SourceLocation{2, 5}, "i", SourceLocation{2, 9},
                                  DeclaredType{TypeName::Integer, false},
                                  std::make_unique<HandleResettingNode>(
                                      handle, std::make_shared<Integer>(4)));
        const Completion completion = declaration.evaluate(context, handle);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(handle == nullptr);
        CHECK(holdsInteger(requireValue(keeper->lookup("i")), 4));
        CHECK(requireValue(keeper->bindingInfo("i")).kind == BindingKind::Variable);
    }
    SECTION("LetDecl, with the handle as the only owner") {
        const LetDecl declaration(SourceLocation{2, 5}, "i", SourceLocation{2, 9},
                                  DeclaredType{TypeName::Integer, false},
                                  std::make_unique<HandleResettingNode>(
                                      handle, std::make_shared<Integer>(4)));
        const Completion completion = declaration.evaluate(context, handle);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(handle == nullptr);
        CHECK(observer.expired());
    }
    SECTION("ConstDecl, with the binding observed through a second owner") {
        const std::shared_ptr<Environment> keeper = handle;
        const ConstDecl declaration(SourceLocation{2, 5}, "k", SourceLocation{2, 11},
                                    DeclaredType{TypeName::Integer, false},
                                    std::make_unique<HandleResettingNode>(
                                        handle, std::make_shared<Integer>(5)));
        const Completion completion = declaration.evaluate(context, handle);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(handle == nullptr);
        CHECK(holdsInteger(requireValue(keeper->lookup("k")), 5));
        CHECK(requireValue(keeper->bindingInfo("k")).kind == BindingKind::Constant);
    }
    SECTION("ConstDecl, with the handle as the only owner") {
        const ConstDecl declaration(SourceLocation{2, 5}, "k", SourceLocation{2, 11},
                                    DeclaredType{TypeName::Integer, false},
                                    std::make_unique<HandleResettingNode>(
                                        handle, std::make_shared<Integer>(5)));
        const Completion completion = declaration.evaluate(context, handle);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(handle == nullptr);
        CHECK(observer.expired());
    }
}

TEST_CASE("Plan 0003 §6.3 AssignStmt stores after the right-hand side resets the handle") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    std::shared_ptr<Environment> handle = std::make_shared<Environment>(nullptr);
    const std::weak_ptr<Environment> observer = handle;

    SECTION("a Variable target, observed through a second owner") {
        const std::shared_ptr<Environment> keeper = handle;
        keeper->define("x", std::make_shared<Integer>(1), BindingKind::Variable,
                       DeclaredType{TypeName::Integer, false});
        const AssignStmt assignment(SourceLocation{3, 5}, "x",
                                    std::make_unique<HandleResettingNode>(
                                        handle, std::make_shared<Integer>(7)));
        const Completion completion = assignment.evaluate(context, handle);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(handle == nullptr);
        CHECK(holdsInteger(requireValue(keeper->lookup("x")), 7));
    }
    SECTION("an unassigned nullable Constant target, observed through a second owner") {
        const std::shared_ptr<Environment> keeper = handle;
        keeper->define("c", context.nullObject(), BindingKind::Constant,
                       DeclaredType{TypeName::Integer, true});
        const AssignStmt assignment(SourceLocation{3, 5}, "c",
                                    std::make_unique<HandleResettingNode>(
                                        handle, std::make_shared<Integer>(8)));
        const Completion completion = assignment.evaluate(context, handle);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(handle == nullptr);
        CHECK(holdsInteger(requireValue(keeper->lookup("c")), 8));
    }
    SECTION("a Variable target, with the handle as the only owner") {
        handle->define("x", std::make_shared<Integer>(1), BindingKind::Variable,
                       DeclaredType{TypeName::Integer, false});
        const AssignStmt assignment(SourceLocation{3, 5}, "x",
                                    std::make_unique<HandleResettingNode>(
                                        handle, std::make_shared<Integer>(7)));
        const Completion completion = assignment.evaluate(context, handle);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(handle == nullptr);
        CHECK(observer.expired());
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 2: runtime checks of `Float` and `?Float` declared types (sections 4.3, 5.4;
// CH1;
// T4-FLT-TYPE-1 and T4-FLT-TYPE-2 parts without a Float value). No implicit conversion: an
// Integer never satisfies `Float`. Each error is checked at its plan location.
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-FLT-TYPE-2 an Integer argument for a Float parameter is ArgumentType") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function g(x: Float): null:\n"   // 1
                                        "    pass\n"                      // 2
                                        "function u(): null:\n"           // 3
                                        "    g(1)\n"                      // 4
                                        "function n(x: ?Float): null:\n"  // 5
                                        "    pass\n"                      // 6
                                        "function v(): null:\n"           // 7
                                        "    n(2)\n"                      // 8
                                        "function w(): null:\n"           // 9
                                        "    let o: Object = 3\n"         // 10
                                        "    g(o)\n") +                   // 11
                                std::string(kTrailingMain));
    checkRuntimeError(runtimeErrorOfCall(context, *module, "u"), RuntimeErrorKind::ArgumentType,
                      SourceLocation{4, 7});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "v"), RuntimeErrorKind::ArgumentType,
                      SourceLocation{8, 7});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "w"), RuntimeErrorKind::ArgumentType,
                      SourceLocation{11, 7});
    CHECK(output.callCount() == 0);
}

TEST_CASE("T4-FLT-TYPE-2 a Float function returning an Integer is ReturnType") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function f(): Float:\n"     // 1
                                        "    return 1\n"             // 2
                                        "function n(): ?Float:\n"    // 3
                                        "    return 0\n"             // 4
                                        "function o(p: Object): Float:\n" // 5
                                        "    return p\n"             // 6
                                        "function t(): Float:\n"     // 7
                                        "    return o(1)\n") +       // 8
                                std::string(kTrailingMain));
    checkRuntimeError(runtimeErrorOfCall(context, *module, "f"), RuntimeErrorKind::ReturnType,
                      SourceLocation{2, 5});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "n"), RuntimeErrorKind::ReturnType,
                      SourceLocation{4, 5});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "t"), RuntimeErrorKind::ReturnType,
                      SourceLocation{6, 5});
}

TEST_CASE("T4-FLT-TYPE-2 let f: Float = o with o: Object holding 1 is AssignmentType") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function h(): null:\n"         // 1
                                        "    let o: Object = 1\n"       // 2
                                        "    let f: Float = o\n"        // 3
                                        "function k(p: Object): null:\n" // 4
                                        "    let f: ?Float = p\n"       // 5
                                        "function m(): null:\n"         // 6
                                        "    k(1)\n"                    // 7
                                        "function c(): null:\n"         // 8
                                        "    let o: Object = 1\n"       // 9
                                        "    const f: Float = o\n") +   // 10
                                std::string(kTrailingMain));
    checkRuntimeError(runtimeErrorOfCall(context, *module, "h"), RuntimeErrorKind::AssignmentType,
                      SourceLocation{3, 20});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "m"), RuntimeErrorKind::AssignmentType,
                      SourceLocation{5, 21});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "c"), RuntimeErrorKind::AssignmentType,
                      SourceLocation{10, 22});
}

TEST_CASE("T4-FLT-TYPE-1 ?Float declarations accept null at runtime") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function id(x: ?Float): ?Float:\n" // 1
                                        "    return x\n"                    // 2
                                        "function t(): Boolean:\n"          // 3
                                        "    let n: ?Float = null\n"        // 4
                                        "    let m: ?Float = id(n)\n"       // 5
                                        "    let unset: ?Float\n"           // 6
                                        "    echo(typeof(m))\n"             // 7
                                        "    return m == unset\n") +        // 8
                                std::string(kTrailingMain));
    CHECK(requireBoolean(callNoArguments(context, *module, "t")));
    CHECK(output.writes() == std::vector<std::string>{"null"});
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 3: `Float` literal evaluation (sections 4.3, 4.5, 4.6, 6.3; P1-T8; T4-FLT-LEX-1,
// -7, -8, -11 accepted values, T4-FLT-TYPE-1 `typeof`, T4-FLT-TYPE-4 `echo(f)`, and
// T4-FLT-EQ-U-1 except the `round_float` case). Values are read through Float::value() and
// compared bit-exactly (plan 0004 section 9 "Observability note"): every zero is `+0.0`.
// ---------------------------------------------------------------------------------------------

namespace {

/// The bit pattern of @p value, for bit-exact comparison.
[[nodiscard]] std::uint64_t floatBits(double value) noexcept {
    return std::bit_cast<std::uint64_t>(value);
}

/// The value of @p object, which must be a Float.
[[nodiscard]] double requireFloat(const std::shared_ptr<Object>& object) {
    REQUIRE(object != nullptr);
    REQUIRE(object->objectType() == ObjectType::Float);
    return static_cast<const Float&>(*object).value();
}

/// The Float returned by `function t(): Float: return <expression>` (plus the trailing `main`).
[[nodiscard]] double floatOf(std::string_view expression) {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = loadSource(
        context, "function t(): Float:\n    return " + std::string(expression) + "\n" +
                     std::string(kTrailingMain));
    return requireFloat(callNoArguments(context, *module, "t"));
}

/// The shortest fixed-notation decimal of @p value that converts back to it, followed by `.0`
/// when it has no fraction (a Float literal needs a `.` and a fraction digit, section 4.4).
[[nodiscard]] std::string shortestFixedLiteral(double value) {
    std::array<char, 1100> buffer{};
    const std::to_chars_result result =
        std::to_chars(buffer.data(), buffer.data() + buffer.size(), value,
                      std::chars_format::fixed);
    REQUIRE(result.ec == std::errc{});
    std::string text(buffer.data(), result.ptr);
    if (text.find('.') == std::string::npos) {
        text += ".0";
    }
    return text;
}

/// The exact decimal of the integral @p value followed by `.0`. For `DBL_MAX` this is the plan
/// 0004 section 9 `DBL_MAX` literal: its exact 309-digit decimal value and `.0`.
[[nodiscard]] std::string exactIntegralLiteral(double value) {
    std::array<char, 400> buffer{};
    const std::to_chars_result result = std::to_chars(
        buffer.data(), buffer.data() + buffer.size(), value, std::chars_format::fixed, 0);
    REQUIRE(result.ec == std::errc{});
    return std::string(buffer.data(), result.ptr) + ".0";
}

/// T4-FLT-LEX-7: one unit in the last fraction digit below the overflow midpoint
/// 2^1024 - 2^970 (whose exact decimal ends in `...497792`).
constexpr std::string_view kBelowOverflowMidpoint =
    "17976931348623158079372897140530341507993413271003782693617377898044496829276475"
    "09466490179775872070963302864166928879109465555478519404026306574886715058206819"
    "08902000708383676273854845817711531764475730270069855571366959622842914819860834"
    "936475292719074168444365510704342711559699508093042880177904174497791.9";

} // namespace

TEST_CASE("T4-FLT-LEX-1 each Float literal evaluates to a Float holding its value") {
    struct LiteralCase {
        std::string_view text;
        double value;
    };
    constexpr std::array<LiteralCase, 12> cases{{
        {"0.0", 0.0},
        {"1.0", 1.0},
        {"1.1", 1.1},
        {"3.14159", 3.14159},
        {"0.5", 0.5},
        {"1.000", 1.0},
        {"100.25", 100.25},
        {"-4.0", -4.0},
        {"-0.5", -0.5},
        {"0.1", 0.1},
        {"0.30000000000000004", 0.30000000000000004},
        {"9007199254740993.0", 9007199254740992.0},
    }};
    for (const LiteralCase& literalCase : cases) {
        CAPTURE(literalCase.text);
        CHECK(floatBits(floatOf(literalCase.text)) == floatBits(literalCase.value));
    }
    SECTION("0.0 and 0.000 are +0.0") {
        CHECK(floatBits(floatOf("0.0")) == floatBits(0.0));
        CHECK(floatBits(floatOf("0.000")) == floatBits(0.0));
    }
}

TEST_CASE("T4-FLT-LEX-7 T4-FLT-LEX-8 accepted boundary literals evaluate to their values") {
    constexpr double kMax = std::numeric_limits<double>::max();
    constexpr double kSmallestSubnormal = std::numeric_limits<double>::denorm_min();
    SECTION("DBL_MAX and -DBL_MAX") {
        const std::string literal = exactIntegralLiteral(kMax);
        REQUIRE(literal.size() == 311U); // 309 digits and ".0"
        CHECK(floatBits(floatOf(literal)) == floatBits(kMax));
        CHECK(floatBits(floatOf("-" + literal)) == floatBits(-kMax));
    }
    SECTION("one unit in the last fraction digit below the overflow midpoint is DBL_MAX") {
        const std::string literal(kBelowOverflowMidpoint);
        CHECK(floatBits(floatOf(literal)) == floatBits(kMax));
        CHECK(floatBits(floatOf("-" + literal)) == floatBits(-kMax));
    }
    SECTION("the smallest subnormal's shortest fixed decimal and its negation") {
        const std::string literal = "0." + std::string(323, '0') + "5";
        REQUIRE(literal == shortestFixedLiteral(kSmallestSubnormal));
        CHECK(floatBits(floatOf(literal)) == floatBits(kSmallestSubnormal));
        CHECK(floatBits(floatOf("-" + literal)) == floatBits(-kSmallestSubnormal));
    }
    SECTION("0. followed by 400 zeros is +0.0") {
        CHECK(floatBits(floatOf("0." + std::string(400, '0'))) == floatBits(0.0));
    }
}

TEST_CASE("T4-FLT-LEX-11 a 1 MiB fraction evaluates to its correctly rounded value") {
    constexpr std::size_t kMebibyte = std::size_t{1} << 20U;
    const std::string literal = "1." + std::string(kMebibyte, '5');
    // 1.555... (a million 5s) and 14/9 round to the same double.
    CHECK(floatBits(floatOf(literal)) == floatBits(14.0 / 9.0));
}

TEST_CASE("T4-FLT-LEX-1 a module-level Float constant holds its literal's value") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("const PI: Float = 3.14159\n"
                                        "const O: Object = -0.5\n"
                                        "function pi(): Float:\n    return PI\n"
                                        "function o(): Object:\n    return O\n") +
                                std::string(kTrailingMain));
    CHECK(floatBits(requireFloat(callNoArguments(context, *module, "pi"))) ==
          floatBits(3.14159));
    CHECK(floatBits(requireFloat(callNoArguments(context, *module, "o"))) == floatBits(-0.5));
}

TEST_CASE("T4-FLT-TYPE-1 typeof of a Float is Float") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function a(): String:\n    return typeof(1.5)\n"
                                        "function b(): String:\n    return typeof(-0.5)\n"
                                        "function c(): String:\n"
                                        "    let o: Object = 1.5\n"
                                        "    return typeof(o)\n"
                                        "function d(): String:\n"
                                        "    let f: Float = 1.0\n"
                                        "    return typeof(f)\n") +
                                std::string(kTrailingMain));
    for (const std::string_view name : {"a", "b", "c", "d"}) {
        CAPTURE(name);
        CHECK(holdsStringValue(callNoArguments(context, *module, name), "Float"));
    }
}

TEST_CASE("T4-FLT-TYPE-1 Float values pass Float, ?Float, Object, and ?Object runtime checks") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function id(x: Float): Float:\n"
                                        "    return x\n"
                                        "function t(): ?Float:\n"
                                        "    let o: Object = 2.5\n"
                                        "    let q: ?Object = o\n"
                                        "    let f: Float = o\n"
                                        "    let n: ?Float = q\n"
                                        "    f = id(n)\n"
                                        "    return f\n") +
                                std::string(kTrailingMain));
    CHECK(floatBits(requireFloat(callNoArguments(context, *module, "t"))) == floatBits(2.5));
}

TEST_CASE("T4-FLT-TYPE-2 a Float value for an Integer target is a runtime type error") {
    // Not statically known (an Object-held Float, an argument, a return value): the existing
    // runtime errors at their plan locations (section 4.3 "No implicit conversion").
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function h(): null:\n"            // 1
                                        "    let o: Object = 1.0\n"        // 2
                                        "    let i: Integer = o\n"         // 3
                                        "function g(x: Integer): null:\n"  // 4
                                        "    pass\n"                       // 5
                                        "function u(): null:\n"            // 6
                                        "    g(1.5)\n"                     // 7
                                        "function r(): Integer:\n"         // 8
                                        "    return 1.0\n") +              // 9
                                std::string(kTrailingMain));
    checkRuntimeError(runtimeErrorOfCall(context, *module, "h"), RuntimeErrorKind::AssignmentType,
                      SourceLocation{3, 22});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "u"), RuntimeErrorKind::ArgumentType,
                      SourceLocation{7, 7});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "r"), RuntimeErrorKind::ReturnType,
                      SourceLocation{9, 5});
}

TEST_CASE("T4-FLT-TYPE-4 echo of a Float value is the argument-type error at the argument") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, std::string("function e(): null:\n"      // 1
                                        "    let f: Float = 1.5\n"   // 2
                                        "    echo(f)\n"              // 3
                                        "function p(f: Float): null:\n" // 4
                                        "    echo(f)\n"              // 5
                                        "function q(): null:\n"      // 6
                                        "    p(-2.5)\n"              // 7
                                        "function w(): null:\n"      // 8
                                        "    let o: Object = 0.5\n"  // 9
                                        "    echo(o)\n") +           // 10
                                std::string(kTrailingMain));
    checkRuntimeError(runtimeErrorOfCall(context, *module, "e"), RuntimeErrorKind::ArgumentType,
                      SourceLocation{3, 10});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "q"), RuntimeErrorKind::ArgumentType,
                      SourceLocation{5, 10});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "w"), RuntimeErrorKind::ArgumentType,
                      SourceLocation{10, 10});
    CHECK(output.callCount() == 0);
}

TEST_CASE("T4-FLT-EQ-U-1 Float equality by IEEE-754 == within the runtime-class rule") {
    CHECK(booleanOf("1.5 == 1.5"));
    CHECK(booleanOf("1.5 != 2.5"));
    CHECK_FALSE(booleanOf("1.5 == 2.5"));
    CHECK_FALSE(booleanOf("1.5 != 1.5"));
    CHECK(booleanOf("0.0 == 0.0"));
    CHECK(booleanOf("-0.5 == -0.5"));
    CHECK_FALSE(booleanOf("1 == 1.0"));
    CHECK_FALSE(booleanOf("1.0 == 1"));
    CHECK(booleanOf("1 != 1.0"));
    CHECK_FALSE(booleanOf("1.0 == \"1.0\""));
    CHECK_FALSE(booleanOf("1.0 == null"));
    CHECK_FALSE(booleanOf("0.0 == false"));
    CHECK(booleanOf("0.1 == 0.1000000000000000055511151231257827"));
    CHECK(LoadedProgram(withMain("function t(): Boolean:\n"
                                 "    let o: Object = 1.5\n"
                                 "    return o == 1.5\n"))
              .booleanFrom("t"));
}

TEST_CASE("Plan 0004 FloatLiteral evaluation creates a new Float through Float::create") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);

    SECTION("each evaluation returns a new object holding the value") {
        const FloatLiteral literal(SourceLocation{2, 12}, 1.5);
        const Completion first = literal.evaluate(context, environment);
        const Completion second = literal.evaluate(context, environment);
        CHECK(first.kind == CompletionKind::Normal);
        CHECK(second.kind == CompletionKind::Normal);
        CHECK(floatBits(requireFloat(first.value)) == floatBits(1.5));
        CHECK(floatBits(requireFloat(second.value)) == floatBits(1.5));
        CHECK(first.value != second.value);
    }
    SECTION("boundary values are kept bit-exactly") {
        for (const double value :
             {std::numeric_limits<double>::max(), -std::numeric_limits<double>::max(),
              std::numeric_limits<double>::denorm_min(), -0.5}) {
            CAPTURE(value);
            const FloatLiteral literal(SourceLocation{}, value);
            CHECK(floatBits(requireFloat(literal.evaluate(context, environment).value)) ==
                  floatBits(value));
        }
    }
    SECTION("a hand-built -0.0 evaluates to +0.0 (the factory normalizes zero)") {
        const FloatLiteral literal(SourceLocation{}, -0.0);
        const double value = requireFloat(literal.evaluate(context, environment).value);
        CHECK(floatBits(value) == floatBits(0.0));
        CHECK_FALSE(std::signbit(value));
    }
    SECTION("a hand-built non-finite value is an InternalError (the factory's check)") {
        for (const double value : {std::numeric_limits<double>::infinity(),
                                   -std::numeric_limits<double>::infinity(),
                                   std::numeric_limits<double>::quiet_NaN()}) {
            CAPTURE(value);
            const FloatLiteral literal(SourceLocation{}, value);
            CHECK_THROWS_AS(evaluateAndDiscard(context, environment, literal), InternalError);
        }
    }
    SECTION("a null environment is an InternalError") {
        const FloatLiteral literal(SourceLocation{}, 1.5);
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, literal), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0004 FloatLiteral is bounded by the evaluation-depth guard") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    const FloatLiteral literal(SourceLocation{4, 7}, 1.5);
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, literal));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{4, 7});
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 6: evaluation of `round` and `round_banker` (sections 4.7.1, 4.7.2, 4.7.3, 5.4,
// 6.2; P1-T8; T4-RND-I-1 to -4 and the T4-RND-A-1 cases for these two words). Each value runs
// through the whole pipeline as `function t(): Integer: return <call>` and is compared exactly.
// IntegerRange is raised at the keyword with the message `result out of Integer range`;
// ArgumentType at the argument's first byte. The build-asan run of these cases is the UBSan
// check that no out-of-range `double` to `std::int64_t` conversion happens (CERT FLP34).
// ---------------------------------------------------------------------------------------------

namespace {

/// The Integer value of `function t(): Integer: return <expression>` (plus the trailing `main`).
[[nodiscard]] std::shared_ptr<Object> integerResultOf(std::string_view expression) {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = loadSource(
        context, "function t(): Integer:\n    return " + std::string(expression) + "\n" +
                     std::string(kTrailingMain));
    return callNoArguments(context, *module, "t");
}

/// The RuntimeError raised by calling `t()` in @p declarations (plus the trailing `main`).
[[nodiscard]] RuntimeError runtimeErrorOfT(std::string_view declarations) {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = loadSource(context, withMain(declarations));
    return runtimeErrorOfCall(context, *module, "t");
}

/// One rounding case: the argument's literal text and the expected Integer.
struct RoundCase {
    std::string_view argument;
    std::int64_t expected;
};

/// T4-RND-I-1: `round` (half away from zero).
constexpr std::array<RoundCase, 13> kRoundCases{{
    {"2.5", 3},
    {"-2.5", -3},
    {"2.4", 2},
    {"2.6", 3},
    {"-2.6", -3},
    {"0.5", 1},
    {"-0.5", -1},
    {"0.49999999999999994", 0},
    {"0.0", 0},
    {"-0.4", 0},
    {"4503599627370497.0", 4503599627370497},
    {"1.5", 2},
    {"-1.5", -2},
}};

/// T4-RND-I-2: `round_banker` (ties to even).
constexpr std::array<RoundCase, 11> kRoundBankerCases{{
    {"2.5", 2},
    {"3.5", 4},
    {"-2.5", -2},
    {"-3.5", -4},
    {"0.5", 0},
    {"1.5", 2},
    {"2.6", 3},
    {"0.49999999999999994", 0},
    {"-0.5", 0},
    {"0.0", 0},
    {"4503599627370497.0", 4503599627370497},
}};

/// T4-RND-I-3: in-range boundaries, the same for both functions.
constexpr std::array<RoundCase, 3> kRoundBoundaryCases{{
    {"9223372036854774784.0", 9223372036854774784},             // largest double below 2^63
    {"-9223372036854775808.0", std::numeric_limits<std::int64_t>::min()},
    {"-9223372036854774784.0", -9223372036854774784},
}};

/// `1` followed by @p zeros zeros and `.0`, optionally negative (T4-RND-I-3 `1e300` scale).
[[nodiscard]] std::string powerOfTenLiteral(std::size_t zeros, bool negative) {
    return std::string(negative ? "-" : "") + "1" + std::string(zeros, '0') + ".0";
}

} // namespace

TEST_CASE("T4-RND-I-1 round rounds half away from zero") {
    for (const RoundCase& roundCase : kRoundCases) {
        CAPTURE(roundCase.argument);
        CHECK(holdsInteger(integerResultOf("round(" + std::string(roundCase.argument) + ")"),
                           roundCase.expected));
    }
}

TEST_CASE("T4-RND-I-2 round_banker rounds half to even") {
    for (const RoundCase& roundCase : kRoundBankerCases) {
        CAPTURE(roundCase.argument);
        CHECK(holdsInteger(
            integerResultOf("round_banker(" + std::string(roundCase.argument) + ")"),
            roundCase.expected));
    }
}

TEST_CASE("T4-RND-I-3 values at the Integer range boundaries") {
    for (const std::string_view word : {"round", "round_banker"}) {
        for (const RoundCase& roundCase : kRoundBoundaryCases) {
            CAPTURE(word, roundCase.argument);
            CHECK(holdsInteger(integerResultOf(std::string(word) + "(" +
                                               std::string(roundCase.argument) + ")"),
                               roundCase.expected));
        }
    }
}

TEST_CASE("T4-RND-I-3 a rounded value outside the Integer range is IntegerRange at the keyword") {
    const std::array<std::string, 6> arguments{
        "9223372036854775807.0",  // value 2^63
        "9223372036854775808.0",  // 2^63
        "-9223372036854777856.0", // next double below -2^63
        powerOfTenLiteral(300, false),
        powerOfTenLiteral(300, true),
        "18446744073709551616.0", // 2^64
    };
    for (const std::string_view word : {"round", "round_banker"}) {
        for (const std::string& argument : arguments) {
            CAPTURE(word, argument);
            const RuntimeError error =
                runtimeErrorOfT("function t(): Integer:\n    return " + std::string(word) + "(" +
                                argument + ")\n");
            checkRuntimeError(error, RuntimeErrorKind::IntegerRange, SourceLocation{2, 12});
            CHECK(std::string_view(error.what()) == "result out of Integer range");
        }
    }
    SECTION("the error is at the keyword in a nested position, after the argument ran") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module = loadSource(
            context, withMain("function big(): Float:\n"                   // 1
                              "    echo(\"big\")\n"                         // 2
                              "    return 9223372036854775807.0\n"          // 3
                              "function t(): String:\n"                     // 4
                              "    return typeof(round_banker(big()))\n")); // 5
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"),
                          RuntimeErrorKind::IntegerRange, SourceLocation{5, 19});
        CHECK(output.writes() == std::vector<std::string>{"big"});
    }
}

TEST_CASE("T4-RND-I-4 echo(typeof(round(1.5))) writes Integer and the result is an Integer") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, withMain("function e(): null:\n"
                                     "    echo(typeof(round(1.5)))\n"
                                     "    echo(typeof(round_banker(2.5)))\n"
                                     "function t(): Integer:\n"
                                     "    let i: Integer = round(1.5)\n"
                                     "    return i\n"));
    [[maybe_unused]] const std::shared_ptr<Object> none = callNoArguments(context, *module, "e");
    CHECK(output.writes() == std::vector<std::string>{"Integer", "Integer"});
    CHECK(holdsInteger(callNoArguments(context, *module, "t"), 2));
}

TEST_CASE("T4-RND-A-1 an argument that is not a Float is ArgumentType at the argument") {
    struct ArgumentCase {
        std::string_view call;
        std::size_t column;
    };
    // `    return ` puts the keyword at column 12.
    constexpr std::array<ArgumentCase, 8> cases{{
        {"round(1)", 18},
        {"round(null)", 18},
        {"round(\"a\")", 18},
        {"round_banker(true)", 25},
        {"round_banker(-7)", 25},
        {"round(o)", 18},
        {"round_banker(n)", 25},
        {"round(round(1.5))", 18},
    }};
    for (const ArgumentCase& argumentCase : cases) {
        CAPTURE(argumentCase.call);
        const RuntimeError error = runtimeErrorOfT("function t(): Integer:\n"
                                                   "    let o: Object = 1\n"
                                                   "    let n: ?Float = null\n"
                                                   "    return " +
                                                   std::string(argumentCase.call) + "\n");
        checkRuntimeError(error, RuntimeErrorKind::ArgumentType,
                          SourceLocation{4, argumentCase.column});
    }
}

TEST_CASE("Plan 0004 numeric pseudo-call evaluation order (plan 0003 D5)") {
    SECTION("the argument is evaluated once, completely, before the Float check") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function f(): Integer:\n"          // 1
                                         "    echo(\"f\")\n"                  // 2
                                         "    return 1\n"                     // 3
                                         "function t(): Integer:\n"           // 4
                                         "    return round(f())\n"));         // 5
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{5, 18});
        CHECK(output.writes() == std::vector<std::string>{"f"});
    }
    SECTION("an error raised by the argument propagates unchanged") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function g(): Float:\n"            // 1
                                         "    let o: Object = 1\n"           // 2
                                         "    return o\n"                    // 3
                                         "function t(): Integer:\n"          // 4
                                         "    return round_banker(g())\n")); // 5
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"), RuntimeErrorKind::ReturnType,
                          SourceLocation{3, 5});
    }
    SECTION("a numeric pseudo-call statement is evaluated and its result discarded") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function s(): null:\n"             // 1
                                         "    round(2.5)\n"                  // 2
                                         "    round_banker(1)\n"));          // 3
        checkRuntimeError(runtimeErrorOfCall(context, *module, "s"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{3, 18});
    }
}

TEST_CASE("Plan 0004 NumericCall evaluation creates a new Integer through the rounding core") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);

    SECTION("Round and RoundBanker on a hand-built Float argument") {
        const NumericCall round(SourceLocation{2, 12}, NumericFunction::Round,
                                std::make_unique<FloatLiteral>(SourceLocation{2, 18}, 2.5),
                                nullptr);
        const Completion first = round.evaluate(context, environment);
        const Completion second = round.evaluate(context, environment);
        CHECK(first.kind == CompletionKind::Normal);
        CHECK(holdsInteger(first.value, 3));
        CHECK(holdsInteger(second.value, 3));
        CHECK(first.value != second.value);

        const NumericCall banker(SourceLocation{2, 12}, NumericFunction::RoundBanker,
                                 std::make_unique<FloatLiteral>(SourceLocation{2, 25}, 2.5),
                                 nullptr);
        CHECK(holdsInteger(banker.evaluate(context, environment).value, 2));
    }
    SECTION("the argument is evaluated exactly once and checked after it completes") {
        auto log = std::make_shared<std::vector<std::string>>();
        const NumericCall round(SourceLocation{3, 5}, NumericFunction::Round,
                                std::make_unique<RecordingNode>(log, "value", false), nullptr);
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, round));
        checkRuntimeError(error, RuntimeErrorKind::ArgumentType, SourceLocation{});
        CHECK(*log == std::vector<std::string>{"value"});
    }
    SECTION("a second argument for a one-argument function is an InternalError") {
        for (const NumericFunction function :
             {NumericFunction::Round, NumericFunction::RoundBanker}) {
            const NumericCall call(SourceLocation{}, function,
                                   std::make_unique<FloatLiteral>(SourceLocation{}, 1.5),
                                   makeIntegerLiteral(2));
            CHECK_THROWS_AS(evaluateAndDiscard(context, environment, call), InternalError);
        }
    }
    SECTION("a null environment is an InternalError") {
        const NumericCall call(SourceLocation{}, NumericFunction::Round,
                               std::make_unique<FloatLiteral>(SourceLocation{}, 1.5), nullptr);
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, call), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0004 NumericCall is bounded by the evaluation-depth guard at the keyword") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    auto log = std::make_shared<std::vector<std::string>>();
    const NumericCall call(SourceLocation{4, 7}, NumericFunction::RoundBanker,
                           std::make_unique<RecordingNode>(log, "value", false), nullptr);
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, call));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{4, 7});
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 8: evaluation of `round_float` and `round_float_banker` (sections 4.6, 4.7.1,
// 4.7.2, 4.7.4, 5.4, 6.2, 6.3; P1-T8; T4-RND-F-1 to -6 and -9, the T4-RND-A-1 cases for these
// two words, T4-RND-A-2, and the `round_float` case of T4-FLT-EQ-U-1). Each value runs through
// the whole pipeline as `function t(): Float: return <call>` and is compared bit-exactly; every
// zero result is `+0.0`. NonFiniteResult is raised at the keyword with the message `result is
// not a finite number`; ArgumentType at the failing argument's first byte. The build-asan run
// of these cases is the UBSan check for the extreme precisions (`precision` is never negated).
// ---------------------------------------------------------------------------------------------

namespace {

/// One precision-rounding case: the call's source text and the expected Float.
struct RoundFloatCase {
    std::string_view call;
    double expected;
};

/// T4-RND-F-1, T4-RND-F-2, T4-RND-F-9, and the finite parts of T4-RND-F-3.
constexpr std::array<RoundFloatCase, 33> kRoundFloatCases{{
    // T4-RND-F-1
    {"round_float(3.6)", 4.0},
    {"round_float(3.6, 0)", 4.0},
    {"round_float(3.14159, 2)", 3.14},
    {"round_float(1234.5, -2)", 1200.0},
    {"round_float(2.5)", 3.0},
    {"round_float(-2.5)", -3.0},
    // T4-RND-F-2
    {"round_float(0.125, 2)", 0.13},
    {"round_float(-0.125, 2)", -0.13},
    {"round_float(1250.0, -2)", 1300.0},
    {"round_float_banker(2.5)", 2.0},
    {"round_float_banker(3.5)", 4.0},
    {"round_float_banker(0.125, 2)", 0.12},
    {"round_float_banker(0.375, 2)", 0.38},
    {"round_float_banker(-0.125, 2)", -0.12},
    {"round_float_banker(1250.0, -2)", 1200.0},
    {"round_float_banker(1350.0, -2)", 1400.0},
    // T4-RND-F-9 (shortest decimal form, DQ-1)
    {"round_float(2.675, 2)", 2.68},
    {"round_float_banker(2.675, 2)", 2.68},
    {"round_float(1.005, 2)", 1.01},
    {"round_float_banker(1.005, 2)", 1.0},
    {"round_float(2.665, 2)", 2.67},
    {"round_float_banker(2.665, 2)", 2.66},
    {"round_float(0.285, 2)", 0.29},
    {"round_float(1.45, 1)", 1.5},
    {"round_float_banker(1.45, 1)", 1.4},
    // T4-RND-F-3 (extreme precision, finite non-zero results)
    {"round_float(1.5, 400)", 1.5},
    {"round_float(1.5, 9223372036854775807)", 1.5},
    {"round_float_banker(1.5, 400)", 1.5},
    {"round_float_banker(1.5, 9223372036854775807)", 1.5},
    // Precision 0 and round agree on ties (section 4.7.4); a value with no fraction is kept.
    {"round_float(-0.5)", -1.0},
    {"round_float_banker(-1.5)", -2.0},
    {"round_float(100.0, 2)", 100.0},
    {"round_float_banker(0.30000000000000004, 17)", 0.30000000000000004},
}};

/// T4-RND-F-3, T4-RND-F-4, and T4-RND-F-6 calls whose result is zero; each must be `+0.0`.
constexpr std::array<std::string_view, 9> kZeroResultCalls{
    "round_float(1234.5, -400)",
    "round_float(1234.5, -9223372036854775808)",
    "round_float(-1234.5, -400)",
    "round_float_banker(-1234.5, -9223372036854775808)",
    "round_float(-0.4)",
    "round_float_banker(-0.5)",
    "round_float_banker(0.5)",
    "round_float(-0.001, 2)",
    "round_float(0.0, 3)",
};

} // namespace

TEST_CASE("T4-RND-F-1 T4-RND-F-2 T4-RND-F-9 round_float values") {
    for (const RoundFloatCase& roundCase : kRoundFloatCases) {
        CAPTURE(roundCase.call);
        CHECK(floatBits(floatOf(roundCase.call)) == floatBits(roundCase.expected));
    }
}

TEST_CASE("T4-RND-F-3 T4-RND-F-6 zero results are +0.0, never -0.0") {
    for (const std::string_view call : kZeroResultCalls) {
        CAPTURE(call);
        const double value = floatOf(call);
        CHECK(floatBits(value) == floatBits(0.0));
        CHECK_FALSE(std::signbit(value));
    }
}

TEST_CASE("T4-RND-F-4 DBL_MAX at precisions 0, -308, and -309") {
    constexpr double kMax = std::numeric_limits<double>::max();
    const std::string maxLiteral = exactIntegralLiteral(kMax);
    SECTION("round_float(DBL_MAX, 0) is DBL_MAX") {
        CHECK(floatBits(floatOf("round_float(" + maxLiteral + ", 0)")) == floatBits(kMax));
        CHECK(floatBits(floatOf("round_float_banker(" + maxLiteral + ")")) == floatBits(kMax));
    }
    SECTION("round_float(DBL_MAX, -309) is +0.0") {
        CHECK(floatBits(floatOf("round_float(" + maxLiteral + ", -309)")) == floatBits(0.0));
        CHECK(floatBits(floatOf("round_float_banker(-" + maxLiteral + ", -309)")) ==
              floatBits(0.0));
    }
    SECTION("an overflowing result is NonFiniteResult at the keyword") {
        for (const std::string_view word : {"round_float", "round_float_banker"}) {
            for (const std::string_view sign : {"", "-"}) {
                CAPTURE(word, sign);
                const RuntimeError error = runtimeErrorOfT(
                    "function t(): Float:\n    return " + std::string(word) + "(" +
                    std::string(sign) + maxLiteral + ", -308)\n");
                checkRuntimeError(error, RuntimeErrorKind::NonFiniteResult, SourceLocation{2, 12});
                CHECK(std::string_view(error.what()) == "result is not a finite number");
            }
        }
    }
    SECTION("the error is at the keyword in a nested position, after both arguments ran") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module = loadSource(
            context, withMain("function big(): Float:\n"                               // 1
                              "    echo(\"big\")\n"                                     // 2
                              "    return " + maxLiteral + "\n"                         // 3
                              "function t(): String:\n"                                 // 4
                              "    return typeof(round_float_banker(big(), -308))\n")); // 5
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"),
                          RuntimeErrorKind::NonFiniteResult, SourceLocation{5, 19});
        CHECK(output.writes() == std::vector<std::string>{"big"});
    }
}

TEST_CASE("T4-RND-F-5 echo(typeof(round_float(1.5, 1))) writes Float and the result is a Float") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, withMain("function e(): null:\n"
                                     "    echo(typeof(round_float(1.5, 1)))\n"
                                     "    echo(typeof(round_float_banker(2.5)))\n"
                                     "function t(): Float:\n"
                                     "    let f: Float = round_float(1.5)\n"
                                     "    return f\n"));
    [[maybe_unused]] const std::shared_ptr<Object> none = callNoArguments(context, *module, "e");
    CHECK(output.writes() == std::vector<std::string>{"Float", "Float"});
    CHECK(floatBits(requireFloat(callNoArguments(context, *module, "t"))) == floatBits(2.0));
}

TEST_CASE("Plan 0004 round_float precision may come from any Integer-valued expression") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, withMain("function two(): Integer:\n"
                                     "    return 2\n"
                                     "function a(): Float:\n"
                                     "    let p: Integer = 2\n"
                                     "    return round_float(0.125, p)\n"
                                     "function b(): Float:\n"
                                     "    let o: Object = 2\n"
                                     "    return round_float_banker(0.125, o)\n"
                                     "function c(): Float:\n"
                                     "    return round_float(0.125, two())\n"
                                     "function d(): Float:\n"
                                     "    let q: ?Integer = -2\n"
                                     "    return round_float_banker(1250.0, q)\n"
                                     "function e(): Float:\n"
                                     "    return round_float(1.25, round(0.5))\n"));
    CHECK(floatBits(requireFloat(callNoArguments(context, *module, "a"))) == floatBits(0.13));
    CHECK(floatBits(requireFloat(callNoArguments(context, *module, "b"))) == floatBits(0.12));
    CHECK(floatBits(requireFloat(callNoArguments(context, *module, "c"))) == floatBits(0.13));
    CHECK(floatBits(requireFloat(callNoArguments(context, *module, "d"))) == floatBits(1200.0));
    CHECK(floatBits(requireFloat(callNoArguments(context, *module, "e"))) == floatBits(1.3));
}

TEST_CASE("T4-FLT-EQ-U-1 round_float(-0.4) == 0.0 is true") {
    CHECK(booleanOf("round_float(-0.4) == 0.0"));
    CHECK(booleanOf("round_float_banker(-0.5) == 0.0"));
    CHECK(booleanOf("round_float(2.5) == 3.0"));
    CHECK_FALSE(booleanOf("round_float(2.5) == 3"));
}

TEST_CASE("T4-RND-A-1 a round_float argument of the wrong class is ArgumentType at it") {
    struct ArgumentCase {
        std::string_view call;
        std::size_t column;
    };
    // `    return ` puts the keyword at column 12; `round_float(` puts `value` at 24 and
    // `round_float_banker(` puts it at 31.
    constexpr std::array<ArgumentCase, 13> cases{{
        {"round_float(1, 2)", 24},
        {"round_float(1.5, 2.0)", 29},
        {"round_float(1.5, null)", 29},
        {"round_float(1)", 24},
        {"round_float(null, null)", 24},
        {"round_float_banker(\"a\", 2)", 31},
        {"round_float_banker(true)", 31},
        {"round_float_banker(1.5, \"2\")", 36},
        {"round_float_banker(1.5, false)", 36},
        {"round_float(o, 2)", 24},
        {"round_float(1.5, o)", 29},
        {"round_float(1.5, q)", 29},
        {"round_float_banker(n, 1)", 31},
    }};
    for (const ArgumentCase& argumentCase : cases) {
        CAPTURE(argumentCase.call);
        const std::string_view call = argumentCase.call;
        // `o` holds an Integer, so it fails as `value`; for `round_float(1.5, o)` it holds a
        // Float instead, so `value` passes and `o` fails as `precision`.
        const bool objectPrecision = call == "round_float(1.5, o)";
        const RuntimeError error = runtimeErrorOfT(
            std::string("function t(): Float:\n") +
            (objectPrecision ? "    let o: Object = 1.5\n" : "    let o: Object = 1\n") +
            "    let q: ?Integer = null\n"
            "    let n: ?Float = null\n"
            "    return " +
            std::string(call) + "\n");
        checkRuntimeError(error, RuntimeErrorKind::ArgumentType,
                          SourceLocation{5, argumentCase.column});
    }
}

TEST_CASE("T4-RND-A-2 value is evaluated and checked before precision (plan 0003 D5)") {
    SECTION("value fails its check: precision is not evaluated and stdout is empty") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function f(): Integer:\n"          // 1
                                         "    return 1\n"                     // 2
                                         "function g(): Integer:\n"           // 3
                                         "    echo(\"g\")\n"                  // 4
                                         "    return 2\n"                     // 5
                                         "function t(): Float:\n"             // 6
                                         "    return round_float(f(), g())\n")); // 7
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{7, 24});
        CHECK(output.writes().empty());
    }
    SECTION("value passes: both run in order and stdout is fg") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function f(): Float:\n"            // 1
                                         "    echo(\"f\")\n"                  // 2
                                         "    return 1.5\n"                   // 3
                                         "function g(): Integer:\n"           // 4
                                         "    echo(\"g\")\n"                  // 5
                                         "    return 0\n"                     // 6
                                         "function t(): Float:\n"             // 7
                                         "    return round_float(f(), g())\n")); // 8
        CHECK(floatBits(requireFloat(callNoArguments(context, *module, "t"))) == floatBits(2.0));
        CHECK(output.writes() == std::vector<std::string>{"f", "g"});
    }
    SECTION("precision fails its check after both ran: the error is at precision") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function f(): Float:\n"            // 1
                                         "    echo(\"f\")\n"                  // 2
                                         "    return 1.5\n"                   // 3
                                         "function g(): Float:\n"             // 4
                                         "    echo(\"g\")\n"                  // 5
                                         "    return 2.0\n"                   // 6
                                         "function t(): Float:\n"             // 7
                                         "    return round_float_banker(f(), g())\n")); // 8
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{8, 36});
        CHECK(output.writes() == std::vector<std::string>{"f", "g"});
    }
    SECTION("an error raised by precision propagates unchanged") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function g(): Integer:\n"          // 1
                                         "    let o: Object = 1.5\n"         // 2
                                         "    return o\n"                    // 3
                                         "function t(): Float:\n"            // 4
                                         "    return round_float(1.5, g())\n")); // 5
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"), RuntimeErrorKind::ReturnType,
                          SourceLocation{3, 5});
    }
    SECTION("a round_float statement is evaluated and its result discarded") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function s(): null:\n"             // 1
                                         "    round_float(2.5, 1)\n"         // 2
                                         "    round_float_banker(2.5, 1.0)\n")); // 3
        checkRuntimeError(runtimeErrorOfCall(context, *module, "s"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{3, 29});
    }
    SECTION("a Float result returned from an Integer function is ReturnType") {
        const RuntimeError error =
            runtimeErrorOfT("function t(): Integer:\n    return round_float_banker(1.5)\n");
        checkRuntimeError(error, RuntimeErrorKind::ReturnType, SourceLocation{2, 5});
    }
}

TEST_CASE("Plan 0004 NumericCall RoundFloat creates a new Float through roundToPrecision") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);

    SECTION("RoundFloat and RoundFloatBanker without precision on a hand-built Float") {
        const NumericCall roundFloat(SourceLocation{2, 12}, NumericFunction::RoundFloat,
                                     std::make_unique<FloatLiteral>(SourceLocation{2, 24}, 2.5),
                                     nullptr);
        const Completion first = roundFloat.evaluate(context, environment);
        const Completion second = roundFloat.evaluate(context, environment);
        CHECK(first.kind == CompletionKind::Normal);
        CHECK(floatBits(requireFloat(first.value)) == floatBits(3.0));
        CHECK(floatBits(requireFloat(second.value)) == floatBits(3.0));
        CHECK(first.value != second.value);

        const NumericCall banker(SourceLocation{2, 12}, NumericFunction::RoundFloatBanker,
                                 std::make_unique<FloatLiteral>(SourceLocation{2, 31}, 2.5),
                                 nullptr);
        CHECK(floatBits(requireFloat(banker.evaluate(context, environment).value)) ==
              floatBits(2.0));
    }
    SECTION("precision is evaluated exactly once, after value") {
        for (const NumericFunction function :
             {NumericFunction::RoundFloat, NumericFunction::RoundFloatBanker}) {
            auto log = std::make_shared<std::vector<std::string>>();
            const NumericCall call(SourceLocation{}, function,
                                   std::make_unique<FloatLiteral>(SourceLocation{}, 1.25),
                                   std::make_unique<RecordingNode>(log, "precision", false));
            const double expected = function == NumericFunction::RoundFloat ? 1.3 : 1.2;
            CHECK(floatBits(requireFloat(call.evaluate(context, environment).value)) ==
                  floatBits(expected));
            CHECK(*log == std::vector<std::string>{"precision"});
        }
    }
    SECTION("a value that is not a Float stops before precision is evaluated") {
        auto log = std::make_shared<std::vector<std::string>>();
        const NumericCall call(SourceLocation{3, 5}, NumericFunction::RoundFloat,
                               std::make_unique<RecordingNode>(log, "value", false),
                               std::make_unique<RecordingNode>(log, "precision", false));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, call));
        checkRuntimeError(error, RuntimeErrorKind::ArgumentType, SourceLocation{});
        CHECK(std::string_view(error.what()) != "recording node");
        CHECK(*log == std::vector<std::string>{"value"});
    }
    SECTION("an error raised by precision propagates unchanged") {
        auto log = std::make_shared<std::vector<std::string>>();
        const NumericCall call(SourceLocation{3, 5}, NumericFunction::RoundFloatBanker,
                               std::make_unique<FloatLiteral>(SourceLocation{}, 1.5),
                               std::make_unique<RecordingNode>(log, "precision", true));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, call));
        CHECK(std::string_view(error.what()) == "recording node");
        CHECK(*log == std::vector<std::string>{"precision"});
    }
    SECTION("an overflowing result is NonFiniteResult at the keyword") {
        const NumericCall call(
            SourceLocation{4, 7}, NumericFunction::RoundFloat,
            std::make_unique<FloatLiteral>(SourceLocation{4, 19},
                                           std::numeric_limits<double>::max()),
            makeIntegerLiteral(-308, SourceLocation{4, 330}));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, call));
        checkRuntimeError(error, RuntimeErrorKind::NonFiniteResult, SourceLocation{4, 7});
        CHECK(std::string_view(error.what()) == "result is not a finite number");
    }
    SECTION("a zero result is +0.0") {
        const NumericCall call(SourceLocation{}, NumericFunction::RoundFloat,
                               std::make_unique<FloatLiteral>(SourceLocation{}, -0.4), nullptr);
        const double value = requireFloat(call.evaluate(context, environment).value);
        CHECK(floatBits(value) == floatBits(0.0));
        CHECK_FALSE(std::signbit(value));
    }
    SECTION("a null environment is an InternalError") {
        const NumericCall call(SourceLocation{}, NumericFunction::RoundFloatBanker,
                               std::make_unique<FloatLiteral>(SourceLocation{}, 1.5),
                               makeIntegerLiteral(1));
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, call), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0004 RoundFloat is bounded by the evaluation-depth guard at the keyword") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    auto log = std::make_shared<std::vector<std::string>>();
    const NumericCall call(SourceLocation{4, 7}, NumericFunction::RoundFloat,
                           std::make_unique<RecordingNode>(log, "value", false),
                           std::make_unique<RecordingNode>(log, "precision", false));
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, call));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{4, 7});
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 11 (sections 4.8.8, 4.5; DQ-8, DQ-15, DQ-16, DQ-17; T4-GRP-1, T4-GRP-3,
// T4-GRP-4): a group's value is the value of the expression inside it. Groups make no node, so
// the evaluator is unchanged; these programs run through the whole pipeline.
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-GRP-1 groups evaluate to the value inside them") {
    CHECK(holdsInteger(integerResultOf("(1)"), 1));
    CHECK(holdsInteger(integerResultOf("((((1))))"), 1));
    CHECK(holdsInteger(integerResultOf("(-2)"), -2));
    CHECK(booleanOf("!(1 == 2)"));
    CHECK(booleanOf("!(!true)"));
    CHECK_FALSE(booleanOf("!(!false)"));
    CHECK(booleanOf("(1 == 1) == true"));
    CHECK_FALSE(booleanOf("true == (1 != 1)"));
}

TEST_CASE("T4-GRP-4 echo((s)) writes the value of s") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, withMain("function e(): null:\n"
                                     "    let s: String = \"hi\"\n"
                                     "    echo((s))\n"
                                     "    echo(((s)))\n"));
    [[maybe_unused]] const std::shared_ptr<Object> none = callNoArguments(context, *module, "e");
    CHECK(output.writes() == std::vector<std::string>{"hi", "hi"});
}

TEST_CASE("T4-GRP-3 echo(typeof((1.5))) writes Float; module-level groups initialize") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, withMain("const N: Integer = ((7))\n"
                                     "function e(): null:\n"
                                     "    echo(typeof((1.5)))\n"
                                     "function t(): Integer:\n"
                                     "    return f((N))\n"
                                     "function f(x: Integer): Integer:\n"
                                     "    return (x)\n"));
    [[maybe_unused]] const std::shared_ptr<Object> none = callNoArguments(context, *module, "e");
    CHECK(output.writes() == std::vector<std::string>{"Float"});
    CHECK(holdsInteger(callNoArguments(context, *module, "t"), 7));
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 12: evaluation of `+`, `-`, `*`, `/`, and `%` (sections 4.8.3, 4.8.4, 4.8.6,
// 4.8.7, 5.4, 6.2, 6.3; P2-T6 parts). Programs run through the whole pipeline; `Float` results
// are compared bit-exactly (every zero is `+0.0`), `Integer` results exactly. The left operand
// is evaluated and checked before the right operand is evaluated. OperandType is raised at the
// operand's first byte with the message `operand type does not match operator`;
// DivisionByZero (`division by zero`) and NonFiniteResult (`result is not a finite number`) at
// the operator token. The build-asan run of these cases is the UBSan check for wrapping and
// for `INT64_MIN / -1` and `INT64_MIN % -1`.
// ---------------------------------------------------------------------------------------------

namespace {

constexpr std::string_view kOperandTypeMessage = "operand type does not match operator";
constexpr std::string_view kDivisionByZeroMessage = "division by zero";
constexpr std::string_view kNonFiniteMessage = "result is not a finite number";

/// INT64_MIN and INT64_MAX as plan 0004 section 9 spells them.
constexpr std::string_view kInt64Min = "-9223372036854775808";
constexpr std::string_view kInt64Max = "9223372036854775807";

/// Checks that @p error is a runtime error of @p kind at @p location with @p message.
void checkRuntimeErrorWithMessage(const RuntimeError& error, RuntimeErrorKind kind,
                                  SourceLocation location, std::string_view message) {
    checkRuntimeError(error, kind, location);
    CHECK(std::string_view(error.what()) == message);
}

/// The RuntimeError raised by `function t(): <returnType>: return <expression>`.
[[nodiscard]] RuntimeError runtimeErrorOfReturn(std::string_view returnType,
                                                std::string_view expression) {
    return runtimeErrorOfT("function t(): " + std::string(returnType) + ":\n    return " +
                           std::string(expression) + "\n");
}

/// The value returned by `t()` in @p declarations (plus the trailing `main`), with the writes
/// that the call made appended to @p writes.
[[nodiscard]] std::shared_ptr<Object> resultOfT(std::string_view declarations,
                                                std::vector<std::string>& writes) {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = loadSource(context, withMain(declarations));
    std::shared_ptr<Object> result = callNoArguments(context, *module, "t");
    writes = output.writes();
    return result;
}

/// The RuntimeError raised while loading @p source (module-level initialization), or no value.
[[nodiscard]] std::optional<RuntimeError> loadRuntimeError(std::string_view source) {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    try {
        [[maybe_unused]] const std::unique_ptr<Module> module = loadSource(context, source);
    } catch (const RuntimeError& error) {
        return error;
    }
    return std::nullopt;
}

/// Holds all but @p freeLevels of the evaluation depth of @p context; the guards release it.
[[nodiscard]] std::vector<std::unique_ptr<EvaluationDepthGuard>>
fillEvaluationDepthExcept(ExecutionContext& context, std::size_t freeLevels) {
    REQUIRE(freeLevels <= ExecutionContext::kMaxEvalDepth);
    std::vector<std::unique_ptr<EvaluationDepthGuard>> guards;
    const std::size_t held = ExecutionContext::kMaxEvalDepth - freeLevels;
    guards.reserve(held);
    for (std::size_t depth = 0; depth < held; ++depth) {
        guards.push_back(std::make_unique<EvaluationDepthGuard>(context, SourceLocation{1, 1}));
    }
    return guards;
}

/// @p text repeated @p count times.
[[nodiscard]] std::string repeatedSource(std::string_view text, std::size_t count) {
    std::string result;
    for (std::size_t index = 0; index < count; ++index) {
        result += text;
    }
    return result;
}

/// The plan 0004 section 9 `DBL_MAX` literal.
[[nodiscard]] std::string dblMaxLiteral() {
    return exactIntegralLiteral(std::numeric_limits<double>::max());
}

} // namespace

TEST_CASE("T4-OP-PARSE-1 arithmetic precedence and associativity give the plan's values") {
    CHECK(holdsInteger(integerResultOf("1 + 2 * 3"), 7));
    CHECK(holdsInteger(integerResultOf("10 - 4 - 3"), 3));
    CHECK(holdsInteger(integerResultOf("7 % 4 % 2"), 1));
    CHECK(holdsInteger(integerResultOf("2 + 3 % 2"), 3));
    CHECK(floatBits(floatOf("100 / 10 / 5")) == floatBits(2.0));
    CHECK(floatBits(floatOf("20 - 6 / 3")) == floatBits(18.0));
    CHECK(booleanOf("1 + 2 == 3"));
    CHECK(holdsInteger(integerResultOf("2*3+4%3"), 7));
}

TEST_CASE("T4-OP-INT-1 Integer +, -, and * wrap modulo 2^64") {
    const std::int64_t int64Min = std::numeric_limits<std::int64_t>::min();
    const std::int64_t int64Max = std::numeric_limits<std::int64_t>::max();
    const std::string min(kInt64Min);
    const std::string max(kInt64Max);
    CHECK(holdsInteger(integerResultOf(max + " + 1"), int64Min));
    CHECK(holdsInteger(integerResultOf(min + " - 1"), int64Max));
    CHECK(holdsInteger(integerResultOf("0 - " + min), int64Min));
    CHECK(holdsInteger(integerResultOf(max + " * 2"), -2));
    CHECK(holdsInteger(integerResultOf(min + " * -1"), int64Min));
    CHECK(holdsInteger(integerResultOf("3 * -4"), -12));
    CHECK(holdsInteger(integerResultOf("7 - 10"), -3));
    CHECK(holdsInteger(integerResultOf(min + " + " + min), 0));
    CHECK(holdsInteger(integerResultOf(max + " + " + max), -2));
}

TEST_CASE("T4-OP-LEX-2 T4-GRP-2 subtraction and negative literal operands evaluate (CH11)") {
    CHECK(holdsInteger(integerResultOf("5 - -1"), 6));
    CHECK(holdsInteger(integerResultOf("1+-1"), 0));
    CHECK(holdsInteger(integerResultOf("2*-3"), -6));
    CHECK(floatBits(floatOf("6/-2")) == floatBits(-3.0));
    CHECK(holdsInteger(integerResultOf("7 % -3"), 1));
    CHECK(floatBits(floatOf("1.5 - -0.5")) == floatBits(2.0));
    CHECK(holdsInteger(integerResultOf("(1)-1"), 0));
    std::vector<std::string> writes;
    for (const std::string_view expression : {std::string_view{"a-1"}, std::string_view{"a -1"},
                                              std::string_view{"(a)-1"},
                                              std::string_view{"(a) -1"}}) {
        INFO("expression: " << expression);
        CHECK(holdsInteger(resultOfT("function t(): Integer:\n    let a: Integer = 5\n"
                                     "    return " + std::string(expression) + "\n",
                                     writes),
                           4));
    }
    const std::string identity = "function f(a: Integer): Integer:\n    return a\n";
    CHECK(holdsInteger(resultOfT(identity + "function t(): Integer:\n    return f(1)-1\n", writes),
                       0));
    CHECK(holdsInteger(resultOfT(identity + "function t(): Integer:\n    return f(1)-0\n", writes),
                       1));
}

TEST_CASE("T4-OP-FLT-1 Float and mixed +, -, and * are IEEE-754 binary64 operations") {
    CHECK(floatBits(floatOf("0.5 + 0.25")) == floatBits(0.75));
    CHECK(floatBits(floatOf("1.5 * 2")) == floatBits(3.0));
    CHECK(floatBits(floatOf("2 - 0.5")) == floatBits(1.5));
    CHECK(floatBits(floatOf("1 + 0.5")) == floatBits(1.5));
    CHECK(floatBits(floatOf("0.5 + 1")) == floatBits(1.5));
    CHECK(floatBits(floatOf("0.1 + 0.2")) == floatBits(0.30000000000000004));
    CHECK_FALSE(booleanOf("0.1 + 0.2 == 0.3"));
    CHECK(booleanOf("0.1 + 0.2 == 0.30000000000000004"));
    CHECK(floatBits(floatOf("9007199254740993 + 0.0")) == floatBits(9007199254740992.0));
    SECTION("zero results are +0.0 with the sign bit clear") {
        CHECK(floatBits(floatOf("0.0 * -1.0")) == 0U);
        CHECK(floatBits(floatOf("-0.5 * 0.0")) == 0U);
        CHECK(floatBits(floatOf("0.5 - 0.5")) == 0U);
        CHECK(floatBits(floatOf("0 * -2.5")) == 0U);
    }
    SECTION("a product that underflows to zero is +0.0 without an error") {
        const std::string tiny = shortestFixedLiteral(1e-200);
        const std::string negativeTiny = shortestFixedLiteral(-1e-200);
        CHECK(floatBits(floatOf(tiny + " * " + tiny)) == 0U);
        CHECK(floatBits(floatOf(negativeTiny + " * " + tiny)) == 0U);
    }
}

TEST_CASE("T4-OP-FLT-2 a non-finite result is NonFiniteResult at the operator") {
    // `    return ` puts the expression at column 12; DBL_MAX is 311 bytes.
    const std::string max = dblMaxLiteral();
    REQUIRE(max.size() == 311);
    struct NonFiniteCase {
        std::string expression;
        std::size_t column;
    };
    const std::vector<NonFiniteCase> cases{
        {max + " + " + max, 324},
        {max + " * 2", 324},
        {"0 - " + max + " - " + max, 328},
        {max + " / 0.5", 324},
        {"2 * " + max, 14},
    };
    for (const NonFiniteCase& nonFinite : cases) {
        INFO("operator column " << nonFinite.column);
        checkRuntimeErrorWithMessage(runtimeErrorOfReturn("Float", nonFinite.expression),
                                     RuntimeErrorKind::NonFiniteResult,
                                     SourceLocation{2, nonFinite.column}, kNonFiniteMessage);
    }
}

TEST_CASE("T4-OP-DIV-1 / always gives a Float") {
    CHECK(floatBits(floatOf("7 / 2")) == floatBits(3.5));
    CHECK(floatBits(floatOf("6 / 3")) == floatBits(2.0));
    CHECK(floatBits(floatOf("-7 / 2")) == floatBits(-3.5));
    CHECK(floatBits(floatOf("1 / 4")) == floatBits(0.25));
    CHECK(floatBits(floatOf(std::string(kInt64Min) + " / -1")) ==
          floatBits(9223372036854775808.0));
    CHECK(floatBits(floatOf("9007199254740993 / 1")) == floatBits(9007199254740992.0));
    CHECK(floatBits(floatOf("0 / 5")) == 0U);
    CHECK(floatBits(floatOf("0 / -5")) == 0U);
    CHECK(floatBits(floatOf("7.5 / 2.5")) == floatBits(3.0));
}

TEST_CASE("T4-OP-DIV-2 a zero divisor of / is DivisionByZero at the /") {
    struct ZeroDivisorCase {
        std::string_view expression;
        std::size_t column;
    };
    const auto cases = std::to_array<ZeroDivisorCase>({
        {"1 / 0", 14},
        {"0 / 0", 14},
        {"1.0 / 0.0", 16},
        {"0.0 / 0.0", 16},
        {"1 / 0.0", 14},
        {"1.5 / 0", 16},
    });
    for (const ZeroDivisorCase& zeroDivisor : cases) {
        INFO("expression: " << zeroDivisor.expression);
        checkRuntimeErrorWithMessage(runtimeErrorOfReturn("Float", zeroDivisor.expression),
                                     RuntimeErrorKind::DivisionByZero,
                                     SourceLocation{2, zeroDivisor.column},
                                     kDivisionByZeroMessage);
    }
    SECTION("1.5 / z with z holding round_float(-0.4)") {
        checkRuntimeErrorWithMessage(runtimeErrorOfT("function t(): Float:\n"
                                                     "    let z: Float = round_float(-0.4)\n"
                                                     "    return 1.5 / z\n"),
                                     RuntimeErrorKind::DivisionByZero, SourceLocation{3, 16},
                                     kDivisionByZeroMessage);
    }
}

TEST_CASE("T4-OP-MOD-1 % has the sign of the dividend") {
    const std::int64_t int64Max = std::numeric_limits<std::int64_t>::max();
    const std::string min(kInt64Min);
    const std::string max(kInt64Max);
    CHECK(holdsInteger(integerResultOf("-7 % 3"), -1));
    CHECK(holdsInteger(integerResultOf("7 % -3"), 1));
    CHECK(holdsInteger(integerResultOf("-7 % -3"), -1));
    CHECK(holdsInteger(integerResultOf("7 % 3"), 1));
    CHECK(holdsInteger(integerResultOf("0 % 5"), 0));
    CHECK(holdsInteger(integerResultOf(min + " % -1"), 0));
    CHECK(holdsInteger(integerResultOf(min + " % " + max), -1));
    CHECK(holdsInteger(integerResultOf(max + " % " + min), int64Max));
    CHECK(holdsInteger(integerResultOf("5 % -1"), 0));
}

TEST_CASE("T4-OP-MOD-2 a zero divisor of % is DivisionByZero at the %") {
    for (const std::string_view expression : {std::string_view{"5 % 0"},
                                              std::string_view{"0 % 0"}}) {
        INFO("expression: " << expression);
        checkRuntimeErrorWithMessage(runtimeErrorOfReturn("Integer", expression),
                                     RuntimeErrorKind::DivisionByZero, SourceLocation{2, 14},
                                     kDivisionByZeroMessage);
    }
}

TEST_CASE("T4-OP-EQ-1 equality with arithmetic follows the runtime-class rule") {
    CHECK(booleanOf("1 + 1 == 2"));
    CHECK_FALSE(booleanOf("1 / 1 == 1"));
    CHECK(booleanOf("1 / 1 == 1.0"));
    CHECK_FALSE(booleanOf("1 + 0.0 == 1"));
    CHECK(booleanOf("1 + 0.0 != 1"));
}

TEST_CASE("T4-OP-TYPE-2 a runtime-checked operand of the wrong class is OperandType") {
    struct OperandCase {
        std::string_view value;
        std::string_view expression;
        std::size_t column;
    };
    // Line 2 holds `o`; the expression is on line 3 at column 12.
    const auto cases = std::to_array<OperandCase>({
        {"\"a\"", "o + 1", 12},
        {"\"a\"", "1 + o", 16},
        {"1.5", "o % 2", 12},
        {"1.5", "2 % o", 16},
        {"true", "1 * o", 16},
        {"\"a\"", "o - 1 - 1", 12},
        {"\"a\"", "1 / o", 16},
    });
    for (const OperandCase& operandCase : cases) {
        INFO("o = " << operandCase.value << "; " << operandCase.expression);
        checkRuntimeErrorWithMessage(
            runtimeErrorOfT("function t(): Object:\n    let o: Object = " +
                            std::string(operandCase.value) + "\n    return " +
                            std::string(operandCase.expression) + "\n"),
            RuntimeErrorKind::OperandType, SourceLocation{3, operandCase.column},
            kOperandTypeMessage);
    }
    SECTION("with o holding 1, o + 1 runs") {
        std::vector<std::string> writes;
        CHECK(holdsInteger(
            resultOfT("function t(): Integer:\n    let o: Object = 1\n    return o + 1\n", writes),
            2));
    }
    SECTION("in g() + h(), a failing left operand stops before h is evaluated") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function g(): Object:\n"   // 1
                                         "    return \"a\"\n"        // 2
                                         "function h(): Integer:\n"  // 3
                                         "    echo(\"h\")\n"         // 4
                                         "    return 1\n"            // 5
                                         "function t(): Object:\n"   // 6
                                         "    return g() + h()\n")); // 7
        checkRuntimeErrorWithMessage(runtimeErrorOfCall(context, *module, "t"),
                                     RuntimeErrorKind::OperandType, SourceLocation{7, 12},
                                     kOperandTypeMessage);
        CHECK(output.writes().empty());
    }
    SECTION("when g echoes and returns 1, stdout is gh") {
        std::vector<std::string> writes;
        CHECK(holdsInteger(resultOfT("function g(): Object:\n    echo(\"g\")\n    return 1\n"
                                     "function h(): Integer:\n    echo(\"h\")\n    return 1\n"
                                     "function t(): Object:\n    return g() + h()\n",
                                     writes),
                           2));
        CHECK(writes == std::vector<std::string>{"g", "h"});
    }
}

TEST_CASE("T4-OP-TYPE-3 Integer or Float results are checked at runtime against their target") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, withMain("function a(): Integer:\n"         // 1
                                     "    let o: Object = 1.5\n"        // 2
                                     "    let i: Integer = o + 1\n"     // 3
                                     "    return i\n"                   // 4
                                     "function b(): Float:\n"           // 5
                                     "    let o: Object = 1\n"          // 6
                                     "    let f: Float = o + 1\n"       // 7
                                     "    return f\n"                   // 8
                                     "function c(): Float:\n"           // 9
                                     "    let o: Object = 1.5\n"        // 10
                                     "    let f: Float = o + 1\n"       // 11
                                     "    return f\n"                   // 12
                                     "function d(): Integer:\n"         // 13
                                     "    let o: Object = 2\n"          // 14
                                     "    let i: Integer = 1 + 2\n"     // 15
                                     "    let x: Integer = 7 % 2\n"     // 16
                                     "    let j: Integer = o * 3\n"     // 17
                                     "    return i + x + j\n"           // 18
                                     "function e(): Float:\n"           // 19
                                     "    let f: Float = 1 / 1\n"       // 20
                                     "    return f\n"));                // 21
    checkRuntimeError(runtimeErrorOfCall(context, *module, "a"), RuntimeErrorKind::AssignmentType,
                      SourceLocation{3, 22});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "b"), RuntimeErrorKind::AssignmentType,
                      SourceLocation{7, 20});
    CHECK(floatBits(requireFloat(callNoArguments(context, *module, "c"))) == floatBits(2.5));
    CHECK(holdsInteger(callNoArguments(context, *module, "d"), 10));
    CHECK(floatBits(requireFloat(callNoArguments(context, *module, "e"))) == floatBits(1.0));
}

TEST_CASE("T4-OP-TYPE-4 T4-OP-TYPE-5 typeof of arithmetic; echo of a sum is ArgumentType") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, withMain("function e(): null:\n"          // 1
                                     "    echo(typeof(1 + 1))\n"      // 2
                                     "    echo(typeof(1 + 1.0))\n"    // 3
                                     "    echo(typeof(1 / 1))\n"      // 4
                                     "    echo(typeof(7 % 2))\n"      // 5
                                     "function s(): null:\n"          // 6
                                     "    echo(1 + 1)\n"));           // 7
    [[maybe_unused]] const std::shared_ptr<Object> none = callNoArguments(context, *module, "e");
    CHECK(output.writes() == std::vector<std::string>{"Integer", "Float", "Float", "Integer"});
    checkRuntimeError(runtimeErrorOfCall(context, *module, "s"), RuntimeErrorKind::ArgumentType,
                      SourceLocation{7, 10});
}

TEST_CASE("T4-OP-CTX-1 module-level arithmetic initializes; a module-level error stops loading") {
    SECTION("const TAU: Float = 2.0 * 3.14159 and const N: Integer = 2 + 3 * 4") {
        std::vector<std::string> writes;
        const std::string constants = "const TAU: Float = 2.0 * 3.14159\n"
                                      "const N: Integer = 2 + 3 * 4\n"
                                      "const M: Integer = (2 + 3) * 4\n";
        CHECK(floatBits(requireFloat(resultOfT(
                  constants + "function t(): Float:\n    return TAU\n", writes))) ==
              floatBits(2.0 * 3.14159));
        CHECK(holdsInteger(resultOfT(constants + "function t(): Integer:\n    return N\n", writes),
                           14));
        CHECK(holdsInteger(resultOfT(constants + "function t(): Integer:\n    return M\n", writes),
                           20));
    }
    SECTION("const X: Integer = 1 % 0 is DivisionByZero at the % during module initialization") {
        const RuntimeError error = requireValue(loadRuntimeError(
            "const X: Integer = 1 % 0\nfunction main():\n    echo(\"main\")\n"));
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::DivisionByZero,
                                     SourceLocation{1, 22}, kDivisionByZeroMessage);
    }
    SECTION("a module-level non-finite result stops loading at the operator") {
        const std::string max = dblMaxLiteral();
        const RuntimeError error = requireValue(loadRuntimeError(
            "const M: Float = " + max + "\nconst D: Float = M * 2\n" +
            std::string(kTrailingMain)));
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::NonFiniteResult,
                                     SourceLocation{2, 20}, kNonFiniteMessage);
    }
}

TEST_CASE("T4-OP-CTX-2 operands are evaluated in source order (plan 0003 D5)") {
    const std::string functions = "function f(): Integer:\n    echo(\"f\")\n    return 10\n"
                                  "function g(): Integer:\n    echo(\"g\")\n    return 3\n"
                                  "function h(): Integer:\n    echo(\"h\")\n    return 2\n";
    SECTION("f() - g() - h() writes fgh") {
        std::vector<std::string> writes;
        CHECK(holdsInteger(
            resultOfT(functions + "function t(): Integer:\n    return f() - g() - h()\n", writes),
            5));
        CHECK(writes == std::vector<std::string>{"f", "g", "h"});
    }
    SECTION("f() - (g() - h()) writes fgh") {
        std::vector<std::string> writes;
        CHECK(holdsInteger(resultOfT(functions +
                                         "function t(): Integer:\n    return f() - (g() - h())\n",
                                     writes),
                           9));
        CHECK(writes == std::vector<std::string>{"f", "g", "h"});
    }
    SECTION("in f() - o - h(), the failing inner subtraction stops before h is evaluated") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain(functions +                          // 1-9
                                         "function t(): Object:\n"            // 10
                                         "    let o: Object = \"a\"\n"        // 11
                                         "    return f() - o - h()\n"));      // 12
        checkRuntimeErrorWithMessage(runtimeErrorOfCall(context, *module, "t"),
                                     RuntimeErrorKind::OperandType, SourceLocation{12, 18},
                                     kOperandTypeMessage);
        CHECK(output.writes() == std::vector<std::string>{"f"});
    }
}

TEST_CASE("T4-OP-CTX-3 arithmetic in arguments and return values") {
    CHECK(holdsInteger(integerResultOf("round(7 / 2)"), 4));
    CHECK(holdsInteger(integerResultOf("40 + 2"), 42));
    SECTION("a Float function returning 1 + 1 is ReturnType at the return") {
        checkRuntimeError(runtimeErrorOfReturn("Float", "1 + 1"), RuntimeErrorKind::ReturnType,
                          SourceLocation{2, 5});
    }
}

TEST_CASE("T4-GRP-1 T4-GRP-3 groups with arithmetic evaluate to the value inside them") {
    CHECK(holdsInteger(integerResultOf("(1 + 2) * 3"), 9));
    CHECK(holdsInteger(integerResultOf("2 * (3 + 4)"), 14));
    CHECK(holdsInteger(integerResultOf("10 - (4 - 3)"), 9));
    CHECK(holdsInteger(integerResultOf("(10 - 4) - 3"), 3));
    CHECK(floatBits(floatOf("(7 / 2) * 2")) == floatBits(7.0));
    CHECK(booleanOf("(1 + 1) == 2"));
    CHECK(holdsInteger(integerResultOf("round((7 / 2))"), 4));
    std::vector<std::string> writes;
    CHECK(holdsInteger(resultOfT("function f(x: Integer): Integer:\n    return x\n"
                                 "function t(): Integer:\n    return f((1 + 2))\n",
                                 writes),
                       3));
    CHECK(holdsInteger(resultOfT("function t(): Integer:\n"
                                 "    let a: Integer = (2 + 3) * 4\n"
                                 "    a = (a + 1) * 2\n"
                                 "    return a\n",
                                 writes),
                       42));
}

TEST_CASE("Plan 0004 arithmetic BinaryExpr checks the left operand before evaluating the right") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    auto log = std::make_shared<std::vector<std::string>>();

    SECTION("a String left operand is OperandType at it, and the right is never evaluated") {
        const BinaryExpr add(BinaryOperator::Add, SourceLocation{2, 16},
                             std::make_unique<StringLiteral>(SourceLocation{2, 12}, "a"),
                             std::make_unique<RecordingNode>(log, "right", false));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, add));
        checkRuntimeError(error, RuntimeErrorKind::OperandType, SourceLocation{2, 12});
        CHECK(log->empty());
    }
    SECTION("a failing left operand propagates, and the right is never evaluated") {
        const BinaryExpr subtract(BinaryOperator::Subtract, SourceLocation{},
                                  std::make_unique<RecordingNode>(log, "left", true),
                                  std::make_unique<RecordingNode>(log, "right", false));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, subtract));
        CHECK(error.kind() == RuntimeErrorKind::ArgumentType);
        CHECK(*log == std::vector<std::string>{"left"});
    }
    SECTION("a String right operand is OperandType at it, after both are evaluated") {
        const BinaryExpr multiply(BinaryOperator::Multiply, SourceLocation{2, 14},
                                  std::make_unique<RecordingNode>(log, "left", false),
                                  std::make_unique<StringLiteral>(SourceLocation{2, 16}, "b"));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, multiply));
        checkRuntimeError(error, RuntimeErrorKind::OperandType, SourceLocation{2, 16});
        CHECK(*log == std::vector<std::string>{"left"});
    }
    SECTION("each evaluation evaluates both operands once and creates a new Integer") {
        const BinaryExpr add(BinaryOperator::Add, SourceLocation{},
                             std::make_unique<RecordingNode>(log, "left", false),
                             std::make_unique<RecordingNode>(log, "right", false));
        const Completion first = add.evaluate(context, environment);
        const Completion second = add.evaluate(context, environment);
        CHECK(first.kind == CompletionKind::Normal);
        CHECK(holdsInteger(first.value, 2));
        CHECK(holdsInteger(second.value, 2));
        CHECK(first.value != second.value);
        CHECK(*log == std::vector<std::string>{"left", "right", "left", "right"});
    }
    SECTION("Divide gives a Float; zero divisors of Divide and Remainder are at the operator") {
        const BinaryExpr divide(BinaryOperator::Divide, SourceLocation{3, 7},
                                makeIntegerLiteral(7, SourceLocation{3, 5}),
                                makeIntegerLiteral(2, SourceLocation{3, 9}));
        const Completion quotient = divide.evaluate(context, environment);
        CHECK(floatBits(requireFloat(quotient.value)) == floatBits(3.5));

        const BinaryExpr byZero(BinaryOperator::Divide, SourceLocation{3, 7},
                                makeIntegerLiteral(7, SourceLocation{3, 5}),
                                makeIntegerLiteral(0, SourceLocation{3, 9}));
        checkRuntimeErrorWithMessage(requireValue(runtimeErrorFrom(context, environment, byZero)),
                                     RuntimeErrorKind::DivisionByZero, SourceLocation{3, 7},
                                     kDivisionByZeroMessage);
        const BinaryExpr remainder(BinaryOperator::Remainder, SourceLocation{3, 7},
                                   makeIntegerLiteral(7, SourceLocation{3, 5}),
                                   makeIntegerLiteral(0, SourceLocation{3, 9}));
        checkRuntimeErrorWithMessage(
            requireValue(runtimeErrorFrom(context, environment, remainder)),
            RuntimeErrorKind::DivisionByZero, SourceLocation{3, 7}, kDivisionByZeroMessage);
    }
    SECTION("a Float operand of Remainder is OperandType at it") {
        const BinaryExpr remainder(BinaryOperator::Remainder, SourceLocation{3, 9},
                                   std::make_unique<FloatLiteral>(SourceLocation{3, 5}, 7.5),
                                   std::make_unique<RecordingNode>(log, "right", false));
        checkRuntimeError(requireValue(runtimeErrorFrom(context, environment, remainder)),
                          RuntimeErrorKind::OperandType, SourceLocation{3, 5});
        CHECK(log->empty());
    }
    SECTION("a null environment is an InternalError") {
        const BinaryExpr add(BinaryOperator::Add, SourceLocation{}, makeIntegerLiteral(1),
                             makeIntegerLiteral(2));
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, add), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0004 arithmetic BinaryExpr is bounded by the evaluation-depth guard") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    auto log = std::make_shared<std::vector<std::string>>();
    const BinaryExpr add(BinaryOperator::Add, SourceLocation{4, 9},
                         std::make_unique<RecordingNode>(log, "left", false),
                         std::make_unique<RecordingNode>(log, "right", false));
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, add));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{});
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

TEST_CASE("Plan 0004 section 4.8.7 the deepest accepted arithmetic inputs bound the evaluator") {
    // Only 256 + kOverhead evaluation levels are left free, so evaluating the deepest accepted
    // input proves that the evaluator recurses at most 256 levels plus a small constant.
    constexpr std::size_t kOverhead = 16;
    const std::string identity = "function f(x: Integer): Integer:\n    return x\n";
    SECTION("T4-OP-N-4: f(f(f(x + 100 x 1) + 100 x 1) + 52 x 1) is 252") {
        std::string argument = "x";
        for (const std::size_t length : {std::size_t{100}, std::size_t{100}, std::size_t{52}}) {
            argument = "f(" + argument + repeatedSource(" + 1", length) + ")";
        }
        const CapturingOutput deepOutput;
        ExecutionContext boundedContext(deepOutput.writer());
        const std::unique_ptr<Module> module = loadSource(
            boundedContext, withMain(identity + "function t(): Integer:\n    let x: Integer = 0\n"
                                                "    return " + argument + "\n"));
        const std::vector<std::unique_ptr<EvaluationDepthGuard>> held =
            fillEvaluationDepthExcept(boundedContext, 256 + kOverhead);
        CHECK(holdsInteger(callNoArguments(boundedContext, *module, "t"), 252));
    }
    SECTION("T4-GRP-N-3: (200 calls + 54 x 1) and (200 calls) + 54 x 1 are 54") {
        std::string calls = "a";
        for (std::size_t depth = 0; depth < 200; ++depth) {
            calls = "f(" + calls + ")";
        }
        for (const std::string& expression : {"(" + calls + repeatedSource(" + 1", 54) + ")",
                                              "(" + calls + ")" + repeatedSource(" + 1", 54)}) {
            const CapturingOutput deepOutput;
            ExecutionContext boundedContext(deepOutput.writer());
            const std::unique_ptr<Module> module = loadSource(
                boundedContext, withMain(identity + "function t(): Integer:\n"
                                                    "    let a: Integer = 0\n"
                                                    "    return " + expression + "\n"));
            const std::vector<std::unique_ptr<EvaluationDepthGuard>> held =
                fillEvaluationDepthExcept(boundedContext, 256 + kOverhead);
            CHECK(holdsInteger(callNoArguments(boundedContext, *module, "t"), 54));
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 14: evaluation of `**` (sections 4.8.3, 4.8.5, 4.8.6, 4.8.7, 5.4, 6.2, 6.3;
// P2-T6 parts). `Integer ** Integer` is an `Integer` (wrapping modulo 2^64) for an exponent of at
// least 0 and a `Float` for a negative exponent; `**` with a `Float` operand is a `Float`.
// `Float` results are compared bit-exactly (every zero is `+0.0`), and only exact `std::pow`
// cases are pinned (section 4.8.5 "Accuracy"); `2 ** 0.5` is checked within one ulp. Operands
// are evaluated in source order; DivisionByZero and NonFiniteResult are raised at the `**`. The
// build-asan run of these cases is the UBSan check.
// ---------------------------------------------------------------------------------------------

TEST_CASE("T4-OP-PARSE-1 T4-OP-PARSE-3 ** precedence, associativity, and grouping give values") {
    CHECK(holdsInteger(integerResultOf("2 * 3 ** 2"), 18));
    CHECK(holdsInteger(integerResultOf("2 ** 3 ** 2"), 512));
    CHECK(holdsInteger(integerResultOf("2**3**2"), 512));
    CHECK(holdsInteger(integerResultOf("2 ** 3 * 2"), 16));
    CHECK(holdsInteger(integerResultOf("1 + 2 ** 3"), 9));
    CHECK(holdsInteger(integerResultOf("0 - 2 ** 2"), -4));
    CHECK(holdsInteger(integerResultOf("0 - (2 ** 2)"), -4));
    CHECK(holdsInteger(integerResultOf("(-2) ** 2"), 4));
    CHECK(holdsInteger(integerResultOf("((-2)) ** 2"), 4));
    CHECK(booleanOf("(-2) ** 2 == 4"));
    std::vector<std::string> writes;
    CHECK(holdsInteger(resultOfT("function t(): Integer:\n    let b: Integer = -2\n"
                                 "    return b ** 2\n",
                                 writes),
                       4));
    CHECK(holdsInteger(resultOfT("function t(): Integer:\n    let x: Integer = 2\n"
                                 "    return x ** (-2) ** 2\n",
                                 writes),
                       16));
    CHECK(floatBits(requireFloat(resultOfT("function t(): Float:\n    let x: Integer = 2\n"
                                           "    return x ** (0 - 2 ** 2)\n",
                                           writes))) == floatBits(0.0625));
}

TEST_CASE("T4-OP-POW-1 Integer ** Integer with an exponent of at least 0 wraps modulo 2^64") {
    const std::int64_t int64Min = std::numeric_limits<std::int64_t>::min();
    const std::string min(kInt64Min);
    const std::string max(kInt64Max);
    CHECK(holdsInteger(integerResultOf("0 ** 0"), 1));
    CHECK(holdsInteger(integerResultOf("2 ** 10"), 1024));
    CHECK(holdsInteger(integerResultOf("2 ** 62"), 4611686018427387904));
    CHECK(holdsInteger(integerResultOf("2 ** 63"), int64Min));
    CHECK(holdsInteger(integerResultOf("2 ** 64"), 0));
    CHECK(holdsInteger(integerResultOf("3 ** 2"), 9));
    CHECK(holdsInteger(integerResultOf("0 ** 5"), 0));
    CHECK(holdsInteger(integerResultOf("(-3) ** 3"), -27));
    CHECK(holdsInteger(integerResultOf("1 ** " + max), 1));
    CHECK(holdsInteger(integerResultOf("2 ** " + max), 0));
    CHECK(holdsInteger(integerResultOf("(" + min + ") ** 1"), int64Min));
    std::vector<std::string> writes;
    const std::string minusTwo = "function t(): Integer:\n    let b: Integer = -2\n";
    CHECK(holdsInteger(resultOfT(minusTwo + "    return b ** 63\n", writes), int64Min));
    CHECK(holdsInteger(resultOfT(minusTwo + "    return b ** 3\n", writes), -8));
    CHECK(holdsInteger(resultOfT("function t(): Integer:\n    let b: Integer = -1\n"
                                 "    return b ** " + max + "\n",
                                 writes),
                       -1));
}

TEST_CASE("T4-OP-POW-2 Integer ** negative Integer is a Float") {
    const std::string min(kInt64Min);
    CHECK(floatBits(floatOf("2 ** -3")) == floatBits(0.125));
    CHECK(floatBits(floatOf("4 ** -2")) == floatBits(0.0625));
    CHECK(floatBits(floatOf("2 ** -1074")) ==
          floatBits(std::numeric_limits<double>::denorm_min()));
    CHECK(floatBits(floatOf("2 ** -1100")) == 0U);
    CHECK(floatBits(floatOf("2 ** " + min)) == 0U);
    CHECK(floatBits(floatOf("1 ** " + min)) == floatBits(1.0));
    CHECK(floatBits(floatOf("1 ** -1")) == floatBits(1.0));
    std::vector<std::string> writes;
    CHECK(floatBits(requireFloat(resultOfT("function t(): Float:\n    let b: Integer = -2\n"
                                           "    return b ** -3\n",
                                           writes))) == floatBits(-0.125));
    const std::string minusOne = "function t(): Float:\n    let b: Integer = -1\n";
    CHECK(floatBits(requireFloat(resultOfT(minusOne + "    return b ** -9223372036854775807\n",
                                           writes))) == floatBits(-1.0));
    CHECK(floatBits(requireFloat(resultOfT(minusOne + "    return b ** -2\n", writes))) ==
          floatBits(1.0));
    CHECK(floatBits(requireFloat(resultOfT(minusOne + "    return b ** " + min + "\n",
                                           writes))) == floatBits(1.0));
}

TEST_CASE("T4-OP-POW-3 a zero base with a negative exponent is DivisionByZero at the **") {
    struct ZeroBaseCase {
        std::string expression;
        std::size_t column;
    };
    const std::vector<ZeroBaseCase> cases{
        {"0 ** -1", 14},
        {"0 ** " + std::string(kInt64Min), 14},
        {"0.0 ** -1", 16},
        {"0 ** -1.5", 14},
        {"0.0 ** -0.5", 16},
    };
    for (const ZeroBaseCase& zeroBase : cases) {
        INFO("expression: " << zeroBase.expression);
        checkRuntimeErrorWithMessage(runtimeErrorOfReturn("Float", zeroBase.expression),
                                     RuntimeErrorKind::DivisionByZero,
                                     SourceLocation{2, zeroBase.column}, kDivisionByZeroMessage);
    }
    SECTION("a zero base held in a name") {
        checkRuntimeErrorWithMessage(runtimeErrorOfT("function t(): Float:\n"
                                                     "    let z: Integer = 0\n"
                                                     "    return z ** -2\n"),
                                     RuntimeErrorKind::DivisionByZero, SourceLocation{3, 14},
                                     kDivisionByZeroMessage);
    }
}

TEST_CASE("T4-OP-POW-4 ** with a Float operand is a Float") {
    CHECK(floatBits(floatOf("2.0 ** 3")) == floatBits(8.0));
    CHECK(floatBits(floatOf("2 ** 2.0")) == floatBits(4.0));
    CHECK(floatBits(floatOf("4.0 ** 0.5")) == floatBits(2.0));
    CHECK(floatBits(floatOf("9.0 ** 0.5")) == floatBits(3.0));
    CHECK(floatBits(floatOf("2.0 ** -1")) == floatBits(0.5));
    CHECK(floatBits(floatOf("0.0 ** 0.0")) == floatBits(1.0));
    CHECK(floatBits(floatOf("0.0 ** 0")) == floatBits(1.0));
    CHECK(floatBits(floatOf("0.0 ** 2")) == 0U);
    CHECK(floatBits(floatOf("0.0 ** 0.5")) == 0U);
    CHECK(floatBits(floatOf("(-2.0) ** 2")) == floatBits(4.0));
    SECTION("2 ** 0.5 is finite and within one ulp of the square root of 2") {
        const double root = floatOf("2 ** 0.5");
        const double expected = std::sqrt(2.0);
        CHECK(std::isfinite(root));
        const double ulp = std::nextafter(expected, 2.0) - expected;
        CHECK(std::abs(root - expected) <= ulp);
    }
    SECTION("names holding -8.0 and -1.0") {
        std::vector<std::string> writes;
        CHECK(floatBits(requireFloat(resultOfT("function t(): Float:\n    let b: Float = -8.0\n"
                                               "    return b ** 3.0\n",
                                               writes))) == floatBits(-512.0));
        CHECK(floatBits(requireFloat(resultOfT("function t(): Float:\n    let b: Float = -1.0\n"
                                               "    return b ** 9223372036854775807\n",
                                               writes))) == floatBits(1.0));
    }
}

TEST_CASE("T4-OP-POW-5 T4-GRP-1 a non-finite ** is NonFiniteResult at the **") {
    const std::string max = dblMaxLiteral();
    REQUIRE(max.size() == 311);
    struct NonFiniteCase {
        std::string expression;
        std::size_t column;
    };
    const std::vector<NonFiniteCase> cases{
        {"10.0 ** 309", 17},
        {max + " ** 2", 324},
        {"2.0 ** 1024", 16},
        {"0.5 ** -1100.0", 16},
        {"(-8.0) ** 0.5", 19},
    };
    for (const NonFiniteCase& nonFinite : cases) {
        INFO("operator column " << nonFinite.column);
        checkRuntimeErrorWithMessage(runtimeErrorOfReturn("Float", nonFinite.expression),
                                     RuntimeErrorKind::NonFiniteResult,
                                     SourceLocation{2, nonFinite.column}, kNonFiniteMessage);
    }
    SECTION("b ** 0.5 and (b) ** 0.5 with b holding -8.0") {
        const std::string prefix = "function t(): Float:\n    let b: Float = -8.0\n";
        checkRuntimeErrorWithMessage(runtimeErrorOfT(prefix + "    return b ** 0.5\n"),
                                     RuntimeErrorKind::NonFiniteResult, SourceLocation{3, 14},
                                     kNonFiniteMessage);
        checkRuntimeErrorWithMessage(runtimeErrorOfT(prefix + "    return (b) ** 0.5\n"),
                                     RuntimeErrorKind::NonFiniteResult, SourceLocation{3, 16},
                                     kNonFiniteMessage);
    }
}

TEST_CASE("T4-OP-TYPE-3 ** results are checked at runtime against their target") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, withMain("function a(): Integer:\n"         // 1
                                     "    let i: Integer = 2 ** -1\n"   // 2
                                     "    return i\n"                   // 3
                                     "function b(): Integer:\n"         // 4
                                     "    let i: Integer = 2 ** 3\n"    // 5
                                     "    return i\n"                   // 6
                                     "function c(): Object:\n"          // 7
                                     "    let n: Integer = 3\n"         // 8
                                     "    let o: Object = 2 ** n\n"     // 9
                                     "    return o\n"                   // 10
                                     "function d(): Float:\n"           // 11
                                     "    let f: Float = 2 ** 3\n"      // 12
                                     "    return f\n"                   // 13
                                     "function e(): Float:\n"           // 14
                                     "    let f: Float = 2 ** -1\n"     // 15
                                     "    return f\n"                   // 16
                                     "function g(): Integer:\n"         // 17
                                     "    return 2 ** -1\n"));          // 18
    checkRuntimeError(runtimeErrorOfCall(context, *module, "a"), RuntimeErrorKind::AssignmentType,
                      SourceLocation{2, 22});
    CHECK(holdsInteger(callNoArguments(context, *module, "b"), 8));
    CHECK(holdsInteger(callNoArguments(context, *module, "c"), 8));
    checkRuntimeError(runtimeErrorOfCall(context, *module, "d"), RuntimeErrorKind::AssignmentType,
                      SourceLocation{12, 20});
    CHECK(floatBits(requireFloat(callNoArguments(context, *module, "e"))) == floatBits(0.5));
    checkRuntimeError(runtimeErrorOfCall(context, *module, "g"), RuntimeErrorKind::ReturnType,
                      SourceLocation{18, 5});
}

TEST_CASE("T4-OP-TYPE-4 typeof of ** depends on the exponent's sign and the operand classes") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, withMain("function e(): null:\n"
                                     "    echo(typeof(2 ** 2))\n"
                                     "    echo(typeof(2 ** -1))\n"
                                     "    echo(typeof(1 ** -1))\n"
                                     "    echo(typeof(2.0 ** 2))\n"
                                     "    echo(typeof(2 ** 0.5))\n"));
    [[maybe_unused]] const std::shared_ptr<Object> none = callNoArguments(context, *module, "e");
    CHECK(output.writes() ==
          std::vector<std::string>{"Integer", "Float", "Float", "Float", "Float"});
}

TEST_CASE("T4-OP-CTX-2 ** operands are evaluated in source order (plan 0003 D5)") {
    const std::string functions = "function f(): Integer:\n    echo(\"f\")\n    return 2\n"
                                  "function g(): Integer:\n    echo(\"g\")\n    return 3\n"
                                  "function h(): Integer:\n    echo(\"h\")\n    return 2\n";
    SECTION("f() ** g() ** h() writes fgh") {
        std::vector<std::string> writes;
        CHECK(holdsInteger(
            resultOfT(functions + "function t(): Integer:\n    return f() ** g() ** h()\n",
                      writes),
            512));
        CHECK(writes == std::vector<std::string>{"f", "g", "h"});
    }
    SECTION("(f() ** g()) ** h() writes fgh") {
        std::vector<std::string> writes;
        CHECK(holdsInteger(resultOfT(functions +
                                         "function t(): Integer:\n    return (f() ** g()) ** h()\n",
                                     writes),
                           64));
        CHECK(writes == std::vector<std::string>{"f", "g", "h"});
    }
    SECTION("in f() ** o ** h(), the failing inner base stops before h is evaluated") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain(functions +                          // 1-9
                                         "function t(): Object:\n"            // 10
                                         "    let o: Object = \"a\"\n"        // 11
                                         "    return f() ** o ** h()\n"));    // 12
        checkRuntimeErrorWithMessage(runtimeErrorOfCall(context, *module, "t"),
                                     RuntimeErrorKind::OperandType, SourceLocation{12, 19},
                                     kOperandTypeMessage);
        CHECK(output.writes() == std::vector<std::string>{"f"});
    }
    SECTION("in o ** f(), a failing base stops before f is evaluated") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain(functions +                          // 1-9
                                         "function t(): Object:\n"            // 10
                                         "    let o: Object = true\n"         // 11
                                         "    return o ** f()\n"));           // 12
        checkRuntimeErrorWithMessage(runtimeErrorOfCall(context, *module, "t"),
                                     RuntimeErrorKind::OperandType, SourceLocation{12, 12},
                                     kOperandTypeMessage);
        CHECK(output.writes().empty());
    }
}

TEST_CASE("T4-GRP-1 groups with ** evaluate to the value inside them") {
    CHECK(holdsInteger(integerResultOf("(2 ** 3) ** 2"), 64));
    CHECK(holdsInteger(integerResultOf("(-2) ** 3"), -8));
    CHECK(holdsInteger(integerResultOf("0 - (2 ** 2)"), -4));
    CHECK(holdsInteger(integerResultOf("(1 + 1) ** (1 + 2)"), 8));
    CHECK(floatBits(floatOf("(-2.0) ** 2")) == floatBits(4.0));
    CHECK(floatBits(floatOf("(7 / 2) ** 2")) == floatBits(12.25));
}

TEST_CASE("Plan 0004 Power BinaryExpr checks the left operand before evaluating the right") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    auto log = std::make_shared<std::vector<std::string>>();

    SECTION("a String base is OperandType at it, and the exponent is never evaluated") {
        const BinaryExpr power(BinaryOperator::Power, SourceLocation{2, 16},
                               std::make_unique<StringLiteral>(SourceLocation{2, 12}, "a"),
                               std::make_unique<RecordingNode>(log, "right", false));
        checkRuntimeErrorWithMessage(requireValue(runtimeErrorFrom(context, environment, power)),
                                     RuntimeErrorKind::OperandType, SourceLocation{2, 12},
                                     kOperandTypeMessage);
        CHECK(log->empty());
    }
    SECTION("a Boolean exponent is OperandType at it, after the base is evaluated") {
        const BinaryExpr power(BinaryOperator::Power, SourceLocation{2, 14},
                               std::make_unique<RecordingNode>(log, "left", false),
                               std::make_unique<BooleanLiteral>(SourceLocation{2, 17}, true));
        checkRuntimeError(requireValue(runtimeErrorFrom(context, environment, power)),
                          RuntimeErrorKind::OperandType, SourceLocation{2, 17});
        CHECK(*log == std::vector<std::string>{"left"});
    }
    SECTION("each evaluation evaluates both operands once and creates a new Integer") {
        const BinaryExpr power(BinaryOperator::Power, SourceLocation{},
                               std::make_unique<RecordingNode>(log, "left", false),
                               std::make_unique<RecordingNode>(log, "right", false));
        const Completion first = power.evaluate(context, environment);
        const Completion second = power.evaluate(context, environment);
        CHECK(first.kind == CompletionKind::Normal);
        CHECK(holdsInteger(first.value, 1));
        CHECK(holdsInteger(second.value, 1));
        CHECK(first.value != second.value);
        CHECK(*log == std::vector<std::string>{"left", "right", "left", "right"});
    }
    SECTION("a negative Integer exponent gives a Float; a zero base fails at the operator") {
        const BinaryExpr power(BinaryOperator::Power, SourceLocation{3, 7},
                               makeIntegerLiteral(2, SourceLocation{3, 5}),
                               makeIntegerLiteral(-3, SourceLocation{3, 10}));
        const Completion result = power.evaluate(context, environment);
        CHECK(floatBits(requireFloat(result.value)) == floatBits(0.125));
        const BinaryExpr zeroBase(BinaryOperator::Power, SourceLocation{3, 7},
                                  makeIntegerLiteral(0, SourceLocation{3, 5}),
                                  makeIntegerLiteral(-1, SourceLocation{3, 10}));
        checkRuntimeErrorWithMessage(
            requireValue(runtimeErrorFrom(context, environment, zeroBase)),
            RuntimeErrorKind::DivisionByZero, SourceLocation{3, 7}, kDivisionByZeroMessage);
    }
    SECTION("a Float base gives a Float") {
        const BinaryExpr power(BinaryOperator::Power, SourceLocation{3, 9},
                               std::make_unique<FloatLiteral>(SourceLocation{3, 5}, 2.0),
                               makeIntegerLiteral(3, SourceLocation{3, 12}));
        const Completion result = power.evaluate(context, environment);
        CHECK(floatBits(requireFloat(result.value)) == floatBits(8.0));
    }
    SECTION("a null environment is an InternalError") {
        const BinaryExpr power(BinaryOperator::Power, SourceLocation{}, makeIntegerLiteral(2),
                               makeIntegerLiteral(3));
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, power), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0004 section 4.8.7 the deepest accepted ** chain bounds the evaluator") {
    // Only 256 + kOverhead evaluation levels are left free; a right-nested chain of 255 `**`
    // has height 255.
    constexpr std::size_t kOverhead = 16;
    const CapturingOutput deepOutput;
    ExecutionContext boundedContext(deepOutput.writer());
    const std::unique_ptr<Module> module =
        loadSource(boundedContext, withMain("function t(): Integer:\n    return 2" +
                                            repeatedSource(" ** 1", 255) + "\n"));
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> held =
        fillEvaluationDepthExcept(boundedContext, 256 + kOverhead);
    CHECK(holdsInteger(callNoArguments(boundedContext, *module, "t"), 2));
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 15: evaluation of unary minus (sections 4.6, 4.8.3, 4.8.6, 4.8.7, 4.8.9, 5.4,
// 6.2, 6.3; P2-T6 parts). The result has the operand's class: an `Integer` is negated modulo 2^64
// (`INT64_MIN` negates to itself), and a `Float` has its sign flipped through the `Float`
// factory, so a zero result is `+0.0`. `Float` results are compared bit-exactly. A runtime-checked
// operand of the wrong class is OperandType at the operand's first byte with the message `operand
// type does not match operator`. The build-asan run of these cases is the UBSan check.
// ---------------------------------------------------------------------------------------------

namespace {

/// `function t(): <returnType>:` with `x` holding 5 and `y` holding 3, returning @p expression.
[[nodiscard]] std::string negationProgram(std::string_view returnType,
                                          std::string_view expression) {
    return "function t(): " + std::string(returnType) +
           ":\n    let x: Integer = 5\n    let y: Integer = 3\n    return " +
           std::string(expression) + "\n";
}

/// An expression under test and its expected Integer value.
struct NegationIntegerCase {
    std::string_view expression;
    std::int64_t expected;
};

} // namespace

TEST_CASE("T4-NEG-1 unary minus values") {
    SECTION("Integer results with x holding 5 and y holding 3") {
        const auto cases = std::to_array<NegationIntegerCase>({
            {"-x", -5},
            {"0 - -x", 5},
            {"-(2 ** 2)", -4},
            {"-(1 + 2) * 3", -9},
            {"- -x", 5},
            {"- - -x", -5},
            {"-(-5)", 5},
            {"-(0)", 0},
            {"10 + -x", 5},
            {"-x * y", -15},
            {"-x + y", -2},
            {"-x % y", -2},
            {"-a(1)", -1},
        });
        for (const NegationIntegerCase& negation : cases) {
            INFO("expression: " << negation.expression);
            std::vector<std::string> writes;
            CHECK(holdsInteger(resultOfT("function a(v: Integer): Integer:\n    return v\n" +
                                             negationProgram("Integer", negation.expression),
                                         writes),
                               negation.expected));
        }
    }
    SECTION("Float results") {
        CHECK(floatBits(floatOf("-(1.5)")) == floatBits(-1.5));
        CHECK(floatBits(floatOf("-(-1.5)")) == floatBits(1.5));
        CHECK(floatBits(floatOf("2 ** - (1 + 1)")) == floatBits(0.25));
        std::vector<std::string> writes;
        CHECK(floatBits(requireFloat(resultOfT("function t(): Float:\n    let x: Integer = 3\n"
                                               "    return 2 ** -x\n",
                                               writes))) == floatBits(0.125));
    }
    SECTION("-f(1) and -round(1.5) negate the call's result") {
        std::vector<std::string> writes;
        CHECK(holdsInteger(resultOfT("function f(v: Integer): Integer:\n    return v\n"
                                     "function t(): Integer:\n    return -f(1)\n",
                                     writes),
                           -1));
        CHECK(holdsInteger(integerResultOf("-round(1.5)"), -2));
    }
}

TEST_CASE("T4-NEG-2 INT64_MIN and the Float extremes negate without overflow") {
    const std::int64_t int64Min = std::numeric_limits<std::int64_t>::min();
    const std::string min(kInt64Min);
    const std::string max(kInt64Max);
    std::vector<std::string> writes;
    const std::string holdingMin = "    let m: Integer = " + min + "\n";
    CHECK(holdsInteger(resultOfT("function t(): Integer:\n" + holdingMin + "    return -m\n",
                                 writes),
                       int64Min));
    CHECK(requireBoolean(resultOfT("function t(): Boolean:\n" + holdingMin +
                                       "    return -m == m\n",
                                   writes)));
    CHECK(holdsInteger(integerResultOf("-(" + min + ")"), int64Min));
    CHECK(holdsInteger(integerResultOf("-(" + max + ")"), -9223372036854775807));
    SECTION("DBL_MAX and the smallest subnormal, bit-exact") {
        const double dblMax = std::numeric_limits<double>::max();
        const double smallest = std::numeric_limits<double>::denorm_min();
        CHECK(floatBits(requireFloat(resultOfT("function t(): Float:\n    let d: Float = " +
                                                   dblMaxLiteral() + "\n    return -d\n",
                                               writes))) == floatBits(-dblMax));
        CHECK(floatBits(requireFloat(resultOfT("function t(): Float:\n    let d: Float = -" +
                                                   dblMaxLiteral() + "\n    return -d\n",
                                               writes))) == floatBits(dblMax));
        CHECK(floatBits(requireFloat(resultOfT("function t(): Float:\n    let s: Float = " +
                                                   shortestFixedLiteral(smallest) +
                                                   "\n    return -s\n",
                                               writes))) == floatBits(-smallest));
    }
}

TEST_CASE("T4-NEG-3 unary minus never produces a negative zero") {
    CHECK(floatBits(floatOf("-(0.0)")) == 0U);
    CHECK(floatBits(floatOf("- -(0.0)")) == 0U);
    CHECK(floatBits(floatOf("- 0.0")) == 0U);
    CHECK(floatBits(floatOf("-(round_float(-0.4))")) == 0U);
    std::vector<std::string> writes;
    CHECK(floatBits(requireFloat(resultOfT("function t(): Float:\n    let z: Float = 0.0\n"
                                           "    return -z\n",
                                           writes))) == 0U);
    CHECK(booleanOf("-(0.0) == 0.0"));
    CHECK(holdsInteger(integerResultOf("-(0)"), 0));
}

TEST_CASE("T4-NEG-5 runtime operand checks and results of unary minus") {
    SECTION("with o holding \"a\" or true, -o is OperandType at o") {
        for (const std::string_view value : {std::string_view{"\"a\""}, std::string_view{"true"}}) {
            INFO("o = " << value);
            checkRuntimeErrorWithMessage(
                runtimeErrorOfT("function t(): Object:\n    let o: Object = " + std::string(value) +
                                "\n    return -o\n"),
                RuntimeErrorKind::OperandType, SourceLocation{3, 13}, kOperandTypeMessage);
        }
    }
    SECTION("with o holding 2 or 1.5, -o runs and typeof(-o) is its class") {
        std::vector<std::string> writes;
        CHECK(holdsInteger(
            resultOfT("function t(): Object:\n    let o: Object = 2\n    return -o\n", writes),
            -2));
        CHECK(floatBits(requireFloat(resultOfT(
                  "function t(): Object:\n    let o: Object = 1.5\n    return -o\n", writes))) ==
              floatBits(-1.5));
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function e(): null:\n"
                                         "    let o: Object = 2\n"
                                         "    echo(typeof(-o))\n"
                                         "    let p: Object = 1.5\n"
                                         "    echo(typeof(-p))\n"
                                         "    echo(typeof(-(1.5)))\n"
                                         "    echo(typeof(- 1))\n"));
        [[maybe_unused]] const std::shared_ptr<Object> none =
            callNoArguments(context, *module, "e");
        CHECK(output.writes() == std::vector<std::string>{"Integer", "Float", "Float", "Integer"});
    }
    SECTION("initializers: -x, -(1.5), and -(2 ** 3) run; -(2 ** -1) is AssignmentType") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function a(): Integer:\n"          // 1
                                         "    let i: Integer = -(2 ** -1)\n" // 2
                                         "    return i\n"                    // 3
                                         "function b(): Integer:\n"          // 4
                                         "    let x: Integer = 5\n"          // 5
                                         "    let i: Integer = -x\n"         // 6
                                         "    return i\n"                    // 7
                                         "function c(): Float:\n"            // 8
                                         "    let f: Float = -(1.5)\n"       // 9
                                         "    return f\n"                    // 10
                                         "function d(): Integer:\n"          // 11
                                         "    let i: Integer = -(2 ** 3)\n"  // 12
                                         "    return i\n"));                 // 13
        checkRuntimeError(runtimeErrorOfCall(context, *module, "a"),
                          RuntimeErrorKind::AssignmentType, SourceLocation{2, 22});
        CHECK(holdsInteger(callNoArguments(context, *module, "b"), -5));
        CHECK(floatBits(requireFloat(callNoArguments(context, *module, "c"))) == floatBits(-1.5));
        CHECK(holdsInteger(callNoArguments(context, *module, "d"), -8));
    }
    SECTION("echo(-x), echo(-(1)), and echo(- 1) are ArgumentType at the argument") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function a(): null:\n"      // 1
                                         "    let x: Integer = 1\n"   // 2
                                         "    echo(-x)\n"             // 3
                                         "function b(): null:\n"      // 4
                                         "    echo(-(1))\n"           // 5
                                         "function c(): null:\n"      // 6
                                         "    echo(- 1)\n"));         // 7
        checkRuntimeError(runtimeErrorOfCall(context, *module, "a"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{3, 10});
        checkRuntimeError(runtimeErrorOfCall(context, *module, "b"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{5, 10});
        checkRuntimeError(runtimeErrorOfCall(context, *module, "c"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{7, 10});
        CHECK(output.writes().empty());
    }
    SECTION("equality with negated literals follows the runtime-class rule") {
        CHECK(booleanOf("-(1) == -1"));
        CHECK(booleanOf("-(1.5) == -1.5"));
        CHECK_FALSE(booleanOf("-(1) == -1.0"));
        CHECK(booleanOf("-(1) != -1.0"));
    }
    SECTION("in -g(), g runs first: stdout is g and the error is OperandType at g()") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function g(): Object:\n"   // 1
                                         "    echo(\"g\")\n"         // 2
                                         "    return \"a\"\n"        // 3
                                         "function t(): Object:\n"   // 4
                                         "    return -g()\n"));      // 5
        checkRuntimeErrorWithMessage(runtimeErrorOfCall(context, *module, "t"),
                                     RuntimeErrorKind::OperandType, SourceLocation{5, 13},
                                     kOperandTypeMessage);
        CHECK(output.writes() == std::vector<std::string>{"g"});
    }
}

TEST_CASE("T4-NEG-6 module-level unary minus initializes") {
    const std::string constants = "const N: Integer = 5\n"
                                  "const NEG: Integer = -N\n"
                                  "const M: Integer = -(2 + 3)\n"
                                  "const C: Float = - 4.0\n";
    std::vector<std::string> writes;
    CHECK(holdsInteger(resultOfT(constants + "function t(): Integer:\n    return 0 - NEG\n",
                                 writes),
                       5));
    CHECK(holdsInteger(resultOfT(constants + "function t(): Integer:\n    return NEG\n", writes),
                       -5));
    CHECK(holdsInteger(resultOfT(constants + "function t(): Integer:\n    return M\n", writes),
                       -5));
    CHECK(floatBits(requireFloat(resultOfT(constants + "function t(): Float:\n    return C\n",
                                           writes))) == floatBits(-4.0));
}

TEST_CASE("T4-NEG-7 T4-NEG-8 negative literal tokens and grouped ** values") {
    CHECK(holdsInteger(integerResultOf("-9223372036854775808"),
                       std::numeric_limits<std::int64_t>::min()));
    const std::string holdingThree = "function t(): Integer:\n    let x: Integer = 3\n";
    const std::string floatHoldingThree = "function t(): Float:\n    let x: Integer = 3\n";
    std::vector<std::string> writes;
    CHECK(holdsInteger(resultOfT(holdingThree + "    return -(x ** 2)\n", writes), -9));
    CHECK(holdsInteger(resultOfT(holdingThree + "    return (-x) ** 2\n", writes), 9));
    CHECK(holdsInteger(resultOfT(holdingThree + "    return 2 ** (-x) ** 2\n", writes), 512));
    CHECK(floatBits(requireFloat(resultOfT(floatHoldingThree + "    return 2 ** -(x ** 2)\n",
                                           writes))) == floatBits(0.001953125));
    CHECK(floatBits(requireFloat(resultOfT(floatHoldingThree + "    return 2 ** -x\n",
                                           writes))) == floatBits(0.125));
}

TEST_CASE("T4-NEG-9 T4-NEG-10 separated operands and spaced - pairs evaluate") {
    SECTION("separated or commented literal operands (DQ-20)") {
        CHECK(holdsInteger(integerResultOf("- 1"), -1));
        CHECK(holdsInteger(integerResultOf("-/*c*/1"), -1));
        CHECK(holdsInteger(integerResultOf("- -1"), 1));
        CHECK(holdsInteger(integerResultOf("- 0"), 0));
        CHECK(holdsInteger(integerResultOf("- (1)"), -1));
        CHECK(floatBits(floatOf("-(4.0)")) == floatBits(-4.0));
        std::vector<std::string> writes;
        CHECK(floatBits(requireFloat(resultOfT("function t(): Float:\n"
                                               "    let d: Float = - 4.0\n    return d\n",
                                               writes))) == floatBits(-4.0));
        CHECK(floatBits(requireFloat(resultOfT("function t(): Float:\n"
                                               "    let z: Float = - 0.0\n    return z\n",
                                               writes))) == 0U);
        CHECK(holdsInteger(resultOfT("function t(): Integer:\n    let x: Integer = 0\n"
                                     "    x = - 1\n    return x\n",
                                     writes),
                           -1));
    }
    SECTION("two - separated by a space or a comment (DQ-21)") {
        const auto cases = std::to_array<NegationIntegerCase>({
            {"- -x", 5},
            {"5 - -1", 6},
            {"0 - -x", 5},
            {"-/*c*/-x", 5},
            {"- x", -5},
            {"-/*c*/x", -5},
        });
        for (const NegationIntegerCase& negation : cases) {
            INFO("expression: " << negation.expression);
            std::vector<std::string> writes;
            CHECK(holdsInteger(resultOfT(negationProgram("Integer", negation.expression), writes),
                               negation.expected));
        }
    }
}

TEST_CASE("Plan 0004 Negate UnaryExpr evaluates its operand once and creates a new object") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    auto log = std::make_shared<std::vector<std::string>>();

    SECTION("an Integer operand gives a new Integer on each evaluation") {
        const UnaryExpr negation(SourceLocation{2, 12}, UnaryOperator::Negate,
                                 std::make_unique<RecordingNode>(log, "operand", false));
        const Completion first = negation.evaluate(context, environment);
        const Completion second = negation.evaluate(context, environment);
        CHECK(first.kind == CompletionKind::Normal);
        CHECK(holdsInteger(first.value, -1));
        CHECK(holdsInteger(second.value, -1));
        CHECK(first.value != second.value);
        CHECK(*log == std::vector<std::string>{"operand", "operand"});
    }
    SECTION("INT64_MIN negates to INT64_MIN") {
        const std::int64_t int64Min = std::numeric_limits<std::int64_t>::min();
        const UnaryExpr negation(SourceLocation{2, 12}, UnaryOperator::Negate,
                                 makeIntegerLiteral(int64Min, SourceLocation{2, 14}));
        CHECK(holdsInteger(negation.evaluate(context, environment).value, int64Min));
    }
    SECTION("a Float operand gives a Float; 0.0 gives +0.0") {
        const UnaryExpr negation(SourceLocation{2, 12}, UnaryOperator::Negate,
                                 std::make_unique<FloatLiteral>(SourceLocation{2, 14}, 1.5));
        CHECK(floatBits(requireFloat(negation.evaluate(context, environment).value)) ==
              floatBits(-1.5));
        const UnaryExpr zero(SourceLocation{2, 12}, UnaryOperator::Negate,
                             std::make_unique<FloatLiteral>(SourceLocation{2, 14}, 0.0));
        CHECK(floatBits(requireFloat(zero.evaluate(context, environment).value)) == 0U);
    }
    SECTION("a String operand is OperandType at the operand") {
        const UnaryExpr negation(SourceLocation{2, 12}, UnaryOperator::Negate,
                                 std::make_unique<StringLiteral>(SourceLocation{2, 13}, "a"));
        checkRuntimeErrorWithMessage(
            requireValue(runtimeErrorFrom(context, environment, negation)),
            RuntimeErrorKind::OperandType, SourceLocation{2, 13}, kOperandTypeMessage);
    }
    SECTION("a Boolean operand is OperandType at the operand") {
        const UnaryExpr negation(SourceLocation{2, 12}, UnaryOperator::Negate,
                                 std::make_unique<BooleanLiteral>(SourceLocation{2, 13}, true));
        checkRuntimeError(requireValue(runtimeErrorFrom(context, environment, negation)),
                          RuntimeErrorKind::OperandType, SourceLocation{2, 13});
    }
    SECTION("a failing operand propagates") {
        const UnaryExpr negation(SourceLocation{2, 12}, UnaryOperator::Negate,
                                 std::make_unique<RecordingNode>(log, "operand", true));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, negation));
        CHECK(error.kind() == RuntimeErrorKind::ArgumentType);
        CHECK(*log == std::vector<std::string>{"operand"});
    }
    SECTION("a null environment is an InternalError") {
        const UnaryExpr negation(SourceLocation{}, UnaryOperator::Negate, makeIntegerLiteral(1));
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, negation), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0004 Negate UnaryExpr is bounded by the evaluation-depth guard at its -") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    auto log = std::make_shared<std::vector<std::string>>();
    const UnaryExpr negation(SourceLocation{4, 9}, UnaryOperator::Negate,
                             std::make_unique<RecordingNode>(log, "operand", false));
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, negation));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{4, 9});
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

TEST_CASE("Plan 0004 section 4.8.7 the deepest accepted unary-minus inputs bound the evaluator") {
    // Only 256 + kOverhead evaluation levels are left free, so evaluating the deepest accepted
    // input proves that the evaluator recurses at most 256 levels plus a small constant.
    constexpr std::size_t kOverhead = 16;
    SECTION("T4-NEG-N-1: 255 unary minus in a function body") {
        const CapturingOutput deepOutput;
        ExecutionContext boundedContext(deepOutput.writer());
        const std::unique_ptr<Module> module =
            loadSource(boundedContext, withMain("function t(): Integer:\n    let a: Integer = 5\n"
                                                "    return " + repeatedSource("- ", 255) +
                                                "a\n"));
        const std::vector<std::unique_ptr<EvaluationDepthGuard>> held =
            fillEvaluationDepthExcept(boundedContext, 256 + kOverhead);
        CHECK(holdsInteger(callNoArguments(boundedContext, *module, "t"), -5));
    }
    SECTION("T4-NEG-N-1: 256 unary minus in a module-level initializer") {
        const CapturingOutput deepOutput;
        ExecutionContext boundedContext(deepOutput.writer());
        const std::vector<std::unique_ptr<EvaluationDepthGuard>> held =
            fillEvaluationDepthExcept(boundedContext, 256 + kOverhead);
        const std::unique_ptr<Module> module = loadSource(
            boundedContext, withMain("const C: Integer = " + repeatedSource("- ", 256) +
                                     "5\nfunction t(): Integer:\n    return C\n"));
        CHECK(holdsInteger(callNoArguments(boundedContext, *module, "t"), 5));
    }
    SECTION("T4-NEG-N-3: -(200 calls) + 54 x 1 is 54") {
        std::string calls = "a";
        for (std::size_t depth = 0; depth < 200; ++depth) {
            calls = "f(" + calls + ")";
        }
        const CapturingOutput deepOutput;
        ExecutionContext boundedContext(deepOutput.writer());
        const std::unique_ptr<Module> module = loadSource(
            boundedContext,
            withMain("function f(x: Integer): Integer:\n    return x\n"
                     "function t(): Integer:\n    let a: Integer = 0\n    return -" +
                     calls + repeatedSource(" + 1", 54) + "\n"));
        const std::vector<std::unique_ptr<EvaluationDepthGuard>> held =
            fillEvaluationDepthExcept(boundedContext, 256 + kOverhead);
        CHECK(holdsInteger(callNoArguments(boundedContext, *module, "t"), 54));
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 17: evaluation of `floor` and `ceil` (sections 4.7.1, 4.7.3, 4.9, 5.4, 6.2;
// P3-T1; T4-FC-1, T4-FC-2, and the runtime parts of T4-FC-3). Each value runs through the whole
// pipeline as `function t(): Integer: return <call>` and is compared exactly. IntegerRange is
// raised at the keyword with the message `result out of Integer range`; ArgumentType at the
// argument's first byte. The build-asan run of these cases is the UBSan check that no
// out-of-range double to std::int64_t conversion happens (CERT FLP34).
// ---------------------------------------------------------------------------------------------

namespace {

/// One `floor` or `ceil` call and its expected Integer.
struct FloorCeilCase {
    std::string_view call;
    std::int64_t expected;
};

/// T4-FC-1, plus whole-number and tie inputs of either sign.
constexpr std::array<FloorCeilCase, 17> kFloorCeilValueCases{{
    {"floor(2.7)", 2},
    {"floor(-2.1)", -3},
    {"floor(-0.5)", -1},
    {"floor(0.0)", 0},
    {"floor(2.0)", 2},
    {"ceil(2.1)", 3},
    {"ceil(-2.7)", -2},
    {"ceil(-0.5)", 0},
    {"ceil(2.0)", 2},
    {"ceil(0.49999999999999994)", 1},
    {"floor(10 / 3)", 3},
    {"floor(-2.0)", -2},
    {"ceil(-2.0)", -2},
    {"ceil(0.0)", 0},
    {"floor(2.5)", 2},
    {"ceil(2.5)", 3},
    {"floor(-10 / 3)", -4},
}};

/// T4-FC-2: in-range boundaries.
constexpr std::array<FloorCeilCase, 4> kFloorCeilBoundaryCases{{
    {"floor(9223372036854774784.0)", 9223372036854774784},
    {"ceil(9223372036854774784.0)", 9223372036854774784},
    {"floor(-9223372036854775808.0)", std::numeric_limits<std::int64_t>::min()},
    {"ceil(-9223372036854775808.0)", std::numeric_limits<std::int64_t>::min()},
}};

} // namespace

TEST_CASE("T4-FC-1 floor and ceil values") {
    for (const FloorCeilCase& valueCase : kFloorCeilValueCases) {
        CAPTURE(valueCase.call);
        CHECK(holdsInteger(integerResultOf(valueCase.call), valueCase.expected));
    }
}

TEST_CASE("T4-FC-2 floor and ceil values at the Integer range boundaries") {
    for (const FloorCeilCase& boundaryCase : kFloorCeilBoundaryCases) {
        CAPTURE(boundaryCase.call);
        CHECK(holdsInteger(integerResultOf(boundaryCase.call), boundaryCase.expected));
    }
}

TEST_CASE("T4-FC-2 a floored or ceiled value outside the Integer range is IntegerRange") {
    const std::string maxLiteral = exactIntegralLiteral(std::numeric_limits<double>::max());
    const std::array<std::string, 8> calls{
        "ceil(9223372036854775807.0)",  // value 2^63
        "floor(9223372036854775807.0)", // value 2^63
        "floor(-9223372036854777856.0)", // next double below -2^63
        "ceil(-9223372036854777856.0)",
        "floor(" + maxLiteral + ")",
        "ceil(" + maxLiteral + ")",
        "floor(-" + maxLiteral + ")",
        "ceil(-" + maxLiteral + ")",
    };
    for (const std::string& call : calls) {
        INFO("call: " << call.substr(0, 40));
        const RuntimeError error =
            runtimeErrorOfT("function t(): Integer:\n    return " + call + "\n");
        checkRuntimeError(error, RuntimeErrorKind::IntegerRange, SourceLocation{2, 12});
        CHECK(std::string_view(error.what()) == "result out of Integer range");
    }
    SECTION("the error is at the keyword in a nested position, after the argument ran") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module = loadSource(
            context, withMain("function big(): Float:\n"           // 1
                              "    echo(\"big\")\n"                 // 2
                              "    return 9223372036854775807.0\n"  // 3
                              "function t(): String:\n"             // 4
                              "    return typeof(ceil(big()))\n")); // 5
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"),
                          RuntimeErrorKind::IntegerRange, SourceLocation{5, 19});
        CHECK(output.writes() == std::vector<std::string>{"big"});
    }
}

TEST_CASE("T4-FC-3 echo(typeof(ceil(1.5))) writes Integer and results are Integers") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, withMain("function e(): null:\n"
                                     "    echo(typeof(ceil(1.5)))\n"
                                     "    echo(typeof(floor(1.5)))\n"
                                     "function t(): Integer:\n"
                                     "    let i: Integer = floor(1.5)\n"
                                     "    let j: Integer = ceil(1.5)\n"
                                     "    return i * 10 + j\n"));
    [[maybe_unused]] const std::shared_ptr<Object> none = callNoArguments(context, *module, "e");
    CHECK(output.writes() == std::vector<std::string>{"Integer", "Integer"});
    CHECK(holdsInteger(callNoArguments(context, *module, "t"), 12));
    SECTION("floor and ceil results compare with Integers") {
        CHECK(booleanOf("floor(2.7) == 2"));
        CHECK(booleanOf("ceil(2.1) == 3"));
        CHECK(booleanOf("floor(10 / 3) == 3"));
        CHECK_FALSE(booleanOf("floor(2.0) == 2.0"));
    }
}

TEST_CASE("T4-FC-3 a floor or ceil argument that is not a Float is ArgumentType at it") {
    struct ArgumentCase {
        std::string_view call;
        std::size_t column;
    };
    // `    return ` puts the keyword at column 12.
    constexpr std::array<ArgumentCase, 9> cases{{
        {"floor(10)", 18},
        {"floor(null)", 18},
        {"ceil(\"a\")", 17},
        {"ceil(true)", 17},
        {"floor(-7)", 18},
        {"floor(o)", 18},
        {"ceil(n)", 17},
        {"floor(round(1.5))", 18},
        {"ceil(10 % 3)", 17},
    }};
    for (const ArgumentCase& argumentCase : cases) {
        CAPTURE(argumentCase.call);
        const RuntimeError error = runtimeErrorOfT("function t(): Integer:\n"
                                                   "    let o: Object = 1\n"
                                                   "    let n: ?Float = null\n"
                                                   "    return " +
                                                   std::string(argumentCase.call) + "\n");
        checkRuntimeError(error, RuntimeErrorKind::ArgumentType,
                          SourceLocation{4, argumentCase.column});
    }
}

TEST_CASE("Plan 0004 floor and ceil evaluation order (plan 0003 D5)") {
    SECTION("the argument is evaluated once, completely, before the Float check") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function f(): Integer:\n"  // 1
                                         "    echo(\"f\")\n"          // 2
                                         "    return 1\n"             // 3
                                         "function t(): Integer:\n"   // 4
                                         "    return floor(f())\n")); // 5
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{5, 18});
        CHECK(output.writes() == std::vector<std::string>{"f"});
    }
    SECTION("an error raised by the argument propagates unchanged") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function g(): Float:\n"   // 1
                                         "    let o: Object = 1\n"  // 2
                                         "    return o\n"           // 3
                                         "function t(): Integer:\n" // 4
                                         "    return ceil(g())\n")); // 5
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"), RuntimeErrorKind::ReturnType,
                          SourceLocation{3, 5});
    }
    SECTION("a floor or ceil statement is evaluated and its result discarded") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function s(): null:\n" // 1
                                         "    floor(2.5)\n"      // 2
                                         "    ceil(1)\n"));      // 3
        checkRuntimeError(runtimeErrorOfCall(context, *module, "s"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{3, 10});
    }
    SECTION("an Integer result returned from a Float function is ReturnType") {
        const RuntimeError error = runtimeErrorOfT("function t(): Float:\n    return floor(1.5)\n");
        checkRuntimeError(error, RuntimeErrorKind::ReturnType, SourceLocation{2, 5});
    }
}

TEST_CASE("Plan 0004 NumericCall Floor and Ceil create a new Integer through the rounding core") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);

    SECTION("Floor and Ceil on a hand-built Float argument") {
        const NumericCall floor(SourceLocation{2, 12}, NumericFunction::Floor,
                                std::make_unique<FloatLiteral>(SourceLocation{2, 18}, -2.5),
                                nullptr);
        const Completion first = floor.evaluate(context, environment);
        const Completion second = floor.evaluate(context, environment);
        CHECK(first.kind == CompletionKind::Normal);
        CHECK(holdsInteger(first.value, -3));
        CHECK(holdsInteger(second.value, -3));
        CHECK(first.value != second.value);

        const NumericCall ceil(SourceLocation{2, 12}, NumericFunction::Ceil,
                               std::make_unique<FloatLiteral>(SourceLocation{2, 17}, -2.5),
                               nullptr);
        CHECK(holdsInteger(ceil.evaluate(context, environment).value, -2));
    }
    SECTION("an out-of-range result is IntegerRange at the keyword") {
        for (const NumericFunction function : {NumericFunction::Floor, NumericFunction::Ceil}) {
            const NumericCall call(SourceLocation{7, 3}, function,
                                   std::make_unique<FloatLiteral>(SourceLocation{7, 9}, 1e300),
                                   nullptr);
            const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, call));
            checkRuntimeError(error, RuntimeErrorKind::IntegerRange, SourceLocation{7, 3});
        }
    }
    SECTION("the argument is evaluated exactly once and checked after it completes") {
        for (const NumericFunction function : {NumericFunction::Floor, NumericFunction::Ceil}) {
            auto log = std::make_shared<std::vector<std::string>>();
            const NumericCall call(SourceLocation{3, 5}, function,
                                   std::make_unique<RecordingNode>(log, "value", false), nullptr);
            const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, call));
            checkRuntimeError(error, RuntimeErrorKind::ArgumentType, SourceLocation{});
            CHECK(*log == std::vector<std::string>{"value"});
        }
    }
    SECTION("a second argument is an InternalError") {
        for (const NumericFunction function : {NumericFunction::Floor, NumericFunction::Ceil}) {
            const NumericCall call(SourceLocation{}, function,
                                   std::make_unique<FloatLiteral>(SourceLocation{}, 1.5),
                                   makeIntegerLiteral(2));
            CHECK_THROWS_AS(evaluateAndDiscard(context, environment, call), InternalError);
        }
    }
    SECTION("a null environment is an InternalError") {
        const NumericCall call(SourceLocation{}, NumericFunction::Ceil,
                               std::make_unique<FloatLiteral>(SourceLocation{}, 1.5), nullptr);
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, call), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0004 Floor and Ceil are bounded by the evaluation-depth guard at the keyword") {
    for (const NumericFunction function : {NumericFunction::Floor, NumericFunction::Ceil}) {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const auto environment = std::make_shared<Environment>(nullptr);
        const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards =
            fillEvaluationDepth(context);
        auto log = std::make_shared<std::vector<std::string>>();
        const NumericCall call(SourceLocation{4, 7}, function,
                               std::make_unique<RecordingNode>(log, "value", false), nullptr);
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, call));
        checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{4, 7});
        CHECK(log->empty());
        CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0004 task 18: evaluation of `intdiv` (sections 4.7.1, 4.10, 5.4, 6.2; P4-T1; T4-IDIV-1,
// T4-IDIV-2, T4-IDIV-3, and the runtime parts of T4-IDIV-4). Each value runs through the whole
// pipeline as `function t(): Integer: return <call>` and is compared exactly. DivisionByZero
// and IntegerRange are raised at the keyword with the messages `division by zero` and
// `result out of Integer range`; ArgumentType at the argument's first byte. The dividend is
// evaluated and checked before the divisor is evaluated (plan 0003 D5). The build-asan run of
// these cases is the UBSan check that no signed overflow or division by zero happens.
// ---------------------------------------------------------------------------------------------

namespace {

/// One `intdiv` call and its expected Integer.
struct IntDivCase {
    std::string_view call;
    std::int64_t expected;
};

/// T4-IDIV-1, plus results of either sign next to the Integer range boundaries.
constexpr std::array<IntDivCase, 16> kIntDivValueCases{{
    {"intdiv(10, 3)", 3},
    {"intdiv(-7, 2)", -4},
    {"intdiv(7, -2)", -4},
    {"intdiv(-7, -2)", 3},
    {"intdiv(6, -3)", -2},
    {"intdiv(0, 5)", 0},
    {"intdiv(-9223372036854775808, 1)", std::numeric_limits<std::int64_t>::min()},
    {"intdiv(-9223372036854775808, 2)", -4611686018427387904},
    {"intdiv(9223372036854775807, -1)", -9223372036854775807},
    {"intdiv(-9223372036854775808, 9223372036854775807)", -2},
    {"intdiv(9223372036854775807, -9223372036854775808)", -1},
    {"intdiv(9223372036854775807, 1)", std::numeric_limits<std::int64_t>::max()},
    {"intdiv(-9223372036854775807, -1)", std::numeric_limits<std::int64_t>::max()},
    {"intdiv(-1, 2)", -1},
    {"intdiv(1, -2)", -1},
    {"intdiv(10 % 4, 2 * 1)", 1},
}};

} // namespace

TEST_CASE("T4-IDIV-1 intdiv values") {
    for (const IntDivCase& valueCase : kIntDivValueCases) {
        CAPTURE(valueCase.call);
        CHECK(holdsInteger(integerResultOf(valueCase.call), valueCase.expected));
    }
    SECTION("arguments from variables and calls") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function seven(): Integer:\n"
                                         "    return -7\n"
                                         "function t(): Integer:\n"
                                         "    let d: Integer = 2\n"
                                         "    return intdiv(seven(), d)\n"));
        CHECK(holdsInteger(callNoArguments(context, *module, "t"), -4));
    }
}

TEST_CASE("T4-IDIV-2 floor(10 / 3) equals intdiv(10, 3)") {
    CHECK(LoadedProgram(withMain("function t(): Boolean:\n"
                                 "    let a: Integer = floor(10 / 3)\n"
                                 "    let b: Integer = intdiv(10, 3)\n"
                                 "    return a == b\n"))
              .booleanFrom("t"));
    SECTION("intdiv results are Integers") {
        CHECK(booleanOf("intdiv(7, 2) == 3"));
        CHECK(booleanOf("intdiv(-7, 2) == -4"));
        CHECK(booleanOf("intdiv(-7, 2) == floor(-7 / 2)"));
        CHECK_FALSE(booleanOf("intdiv(6, 2) == 3.0"));
    }
    SECTION("echo(typeof(intdiv(7, 2))) writes Integer") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function e(): null:\n"
                                         "    echo(typeof(intdiv(7, 2)))\n"));
        [[maybe_unused]] const std::shared_ptr<Object> none =
            callNoArguments(context, *module, "e");
        CHECK(output.writes() == std::vector<std::string>{"Integer"});
    }
}

TEST_CASE("T4-IDIV-3 a zero divisor is DivisionByZero at the keyword") {
    for (const std::string_view call :
         {"intdiv(5, 0)", "intdiv(0, 0)", "intdiv(-5, 0)", "intdiv(-9223372036854775808, 0)",
          "intdiv(9223372036854775807, 0)", "intdiv(5, z)", "intdiv(5, 3 - 3)"}) {
        CAPTURE(call);
        const RuntimeError error = runtimeErrorOfT("function t(): Integer:\n"
                                                   "    let z: Integer = 0\n"
                                                   "    return " +
                                                   std::string(call) + "\n");
        checkRuntimeError(error, RuntimeErrorKind::DivisionByZero, SourceLocation{3, 12});
        CHECK(std::string_view(error.what()) == "division by zero");
    }
}

TEST_CASE("T4-IDIV-3 intdiv(INT64_MIN, -1) is IntegerRange at the keyword (DQ-13)") {
    SECTION("literal operands") {
        const RuntimeError error = runtimeErrorOfT(
            "function t(): Integer:\n    return intdiv(-9223372036854775808, -1)\n");
        checkRuntimeError(error, RuntimeErrorKind::IntegerRange, SourceLocation{2, 12});
        CHECK(std::string_view(error.what()) == "result out of Integer range");
    }
    SECTION("operands from variables") {
        const RuntimeError error =
            runtimeErrorOfT("function t(): Integer:\n"
                            "    let m: Integer = -9223372036854775808\n"
                            "    let n: Integer = -1\n"
                            "    return intdiv(m, n)\n");
        checkRuntimeError(error, RuntimeErrorKind::IntegerRange, SourceLocation{4, 12});
        CHECK(std::string_view(error.what()) == "result out of Integer range");
    }
    SECTION("the error is at the keyword in a nested position, after both arguments ran") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module = loadSource(
            context, withMain("function d(): Integer:\n"                // 1
                              "    echo(\"d\")\n"                        // 2
                              "    return -9223372036854775808\n"        // 3
                              "function z(): Integer:\n"                // 4
                              "    echo(\"z\")\n"                        // 5
                              "    return -1\n"                          // 6
                              "function t(): String:\n"                 // 7
                              "    return typeof(intdiv(d(), z()))\n")); // 8
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"),
                          RuntimeErrorKind::IntegerRange, SourceLocation{8, 19});
        CHECK(output.writes() == std::vector<std::string>{"d", "z"});
    }
}

TEST_CASE("T4-IDIV-4 an intdiv argument that is not an Integer is ArgumentType at it") {
    struct ArgumentCase {
        std::string_view call;
        std::size_t column;
    };
    // `    return ` puts the keyword at column 12 and the dividend at column 19.
    constexpr std::array<ArgumentCase, 11> cases{{
        {"intdiv(10.0, 3)", 19},
        {"intdiv(10, 3.0)", 23},
        {"intdiv(10, null)", 23},
        {"intdiv(\"a\", 1)", 19},
        {"intdiv(true, 1)", 19},
        {"intdiv(o, 1)", 19},
        {"intdiv(1, n)", 22},
        {"intdiv(1 / 1, 2)", 19},
        {"intdiv(round_float(1.5), 2)", 19},
        {"intdiv(10.0, 0)", 19},
        {"intdiv(-9223372036854775808, -1.0)", 41},
    }};
    for (const ArgumentCase& argumentCase : cases) {
        CAPTURE(argumentCase.call);
        const RuntimeError error = runtimeErrorOfT("function t(): Integer:\n"
                                                   "    let o: Object = 1.5\n"
                                                   "    let n: ?Integer = null\n"
                                                   "    return " +
                                                   std::string(argumentCase.call) + "\n");
        checkRuntimeError(error, RuntimeErrorKind::ArgumentType,
                          SourceLocation{4, argumentCase.column});
    }
}

TEST_CASE("Plan 0004 intdiv evaluation order (plan 0003 D5)") {
    SECTION("T4-IDIV-4 a failing dividend stops before the divisor is evaluated") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function f(): Object:\n"        // 1
                                         "    return \"a\"\n"              // 2
                                         "function g(): Integer:\n"       // 3
                                         "    echo(\"g\")\n"               // 4
                                         "    return 1\n"                  // 5
                                         "function t(): Integer:\n"       // 6
                                         "    return intdiv(f(), g())\n")); // 7
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{7, 19});
        CHECK(output.writes().empty());
    }
    SECTION("the dividend is evaluated before the divisor") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function f(): Integer:\n"       // 1
                                         "    echo(\"f\")\n"               // 2
                                         "    return 7\n"                  // 3
                                         "function g(): Integer:\n"       // 4
                                         "    echo(\"g\")\n"               // 5
                                         "    return 2\n"                  // 6
                                         "function t(): Integer:\n"       // 7
                                         "    return intdiv(f(), g())\n")); // 8
        CHECK(holdsInteger(callNoArguments(context, *module, "t"), 3));
        CHECK(output.writes() == std::vector<std::string>{"f", "g"});
    }
    SECTION("a failing divisor is checked after the dividend ran") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function f(): Integer:\n"       // 1
                                         "    echo(\"f\")\n"               // 2
                                         "    return 7\n"                  // 3
                                         "function g(): Object:\n"        // 4
                                         "    echo(\"g\")\n"               // 5
                                         "    return 2.0\n"                // 6
                                         "function t(): Integer:\n"       // 7
                                         "    return intdiv(f(), g())\n")); // 8
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"),
                          RuntimeErrorKind::ArgumentType, SourceLocation{8, 24});
        CHECK(output.writes() == std::vector<std::string>{"f", "g"});
    }
    SECTION("a zero divisor is reported after both arguments ran") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function f(): Integer:\n"       // 1
                                         "    echo(\"f\")\n"               // 2
                                         "    return 7\n"                  // 3
                                         "function g(): Integer:\n"       // 4
                                         "    echo(\"g\")\n"               // 5
                                         "    return 0\n"                  // 6
                                         "function t(): Integer:\n"       // 7
                                         "    return intdiv(f(), g())\n")); // 8
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"),
                          RuntimeErrorKind::DivisionByZero, SourceLocation{8, 12});
        CHECK(output.writes() == std::vector<std::string>{"f", "g"});
    }
    SECTION("an error raised by an argument propagates unchanged") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function g(): Integer:\n"      // 1
                                         "    let o: Object = 1.5\n"     // 2
                                         "    return o\n"                // 3
                                         "function t(): Integer:\n"      // 4
                                         "    return intdiv(1, g())\n")); // 5
        checkRuntimeError(runtimeErrorOfCall(context, *module, "t"), RuntimeErrorKind::ReturnType,
                          SourceLocation{3, 5});
    }
    SECTION("an intdiv statement is evaluated and its result discarded") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function s(): null:\n" // 1
                                         "    intdiv(7, 2)\n"    // 2
                                         "    intdiv(1, 0)\n"));  // 3
        checkRuntimeError(runtimeErrorOfCall(context, *module, "s"),
                          RuntimeErrorKind::DivisionByZero, SourceLocation{3, 5});
    }
    SECTION("an Integer result returned from a Float function is ReturnType") {
        const RuntimeError error =
            runtimeErrorOfT("function t(): Float:\n    return intdiv(7, 2)\n");
        checkRuntimeError(error, RuntimeErrorKind::ReturnType, SourceLocation{2, 5});
    }
}

TEST_CASE("Plan 0004 NumericCall IntDiv creates a new Integer through the arithmetic core") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);

    SECTION("IntDiv on hand-built Integer arguments") {
        const NumericCall call(SourceLocation{2, 12}, NumericFunction::IntDiv,
                               makeIntegerLiteral(-7, SourceLocation{2, 19}),
                               makeIntegerLiteral(2, SourceLocation{2, 23}));
        const Completion first = call.evaluate(context, environment);
        const Completion second = call.evaluate(context, environment);
        CHECK(first.kind == CompletionKind::Normal);
        CHECK(holdsInteger(first.value, -4));
        CHECK(holdsInteger(second.value, -4));
        CHECK(first.value != second.value);
    }
    SECTION("a zero divisor is DivisionByZero at the keyword") {
        const NumericCall call(SourceLocation{7, 3}, NumericFunction::IntDiv,
                               makeIntegerLiteral(5, SourceLocation{7, 10}),
                               makeIntegerLiteral(0, SourceLocation{7, 13}));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, call));
        checkRuntimeError(error, RuntimeErrorKind::DivisionByZero, SourceLocation{7, 3});
    }
    SECTION("INT64_MIN by -1 is IntegerRange at the keyword") {
        const NumericCall call(
            SourceLocation{7, 3}, NumericFunction::IntDiv,
            makeIntegerLiteral(std::numeric_limits<std::int64_t>::min(), SourceLocation{7, 10}),
            makeIntegerLiteral(-1, SourceLocation{7, 32}));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, call));
        checkRuntimeError(error, RuntimeErrorKind::IntegerRange, SourceLocation{7, 3});
    }
    SECTION("a Float argument is ArgumentType at that argument") {
        const NumericCall dividend(SourceLocation{3, 1}, NumericFunction::IntDiv,
                                   std::make_unique<FloatLiteral>(SourceLocation{3, 8}, 10.0),
                                   makeIntegerLiteral(3, SourceLocation{3, 14}));
        checkRuntimeError(requireValue(runtimeErrorFrom(context, environment, dividend)),
                          RuntimeErrorKind::ArgumentType, SourceLocation{3, 8});
        const NumericCall divisor(SourceLocation{3, 1}, NumericFunction::IntDiv,
                                  makeIntegerLiteral(10, SourceLocation{3, 8}),
                                  std::make_unique<FloatLiteral>(SourceLocation{3, 12}, 3.0));
        checkRuntimeError(requireValue(runtimeErrorFrom(context, environment, divisor)),
                          RuntimeErrorKind::ArgumentType, SourceLocation{3, 12});
    }
    SECTION("each argument is evaluated exactly once, dividend first") {
        auto log = std::make_shared<std::vector<std::string>>();
        const NumericCall call(SourceLocation{3, 5}, NumericFunction::IntDiv,
                               std::make_unique<RecordingNode>(log, "dividend", false),
                               std::make_unique<RecordingNode>(log, "divisor", false));
        const Completion completion = call.evaluate(context, environment);
        CHECK(holdsInteger(completion.value, 1));
        CHECK(*log == std::vector<std::string>{"dividend", "divisor"});
    }
    SECTION("a failing dividend stops before the divisor") {
        auto log = std::make_shared<std::vector<std::string>>();
        const NumericCall call(SourceLocation{3, 5}, NumericFunction::IntDiv,
                               std::make_unique<RecordingNode>(log, "dividend", true),
                               std::make_unique<RecordingNode>(log, "divisor", false));
        CHECK_THROWS_AS(evaluateAndDiscard(context, environment, call), RuntimeError);
        CHECK(*log == std::vector<std::string>{"dividend"});
    }
    SECTION("a missing divisor is an InternalError") {
        auto log = std::make_shared<std::vector<std::string>>();
        const NumericCall call(SourceLocation{}, NumericFunction::IntDiv,
                               std::make_unique<RecordingNode>(log, "dividend", false), nullptr);
        CHECK_THROWS_AS(evaluateAndDiscard(context, environment, call), InternalError);
    }
    SECTION("a null environment is an InternalError") {
        const NumericCall call(SourceLocation{}, NumericFunction::IntDiv, makeIntegerLiteral(1),
                               makeIntegerLiteral(2));
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, call), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0004 IntDiv is bounded by the evaluation-depth guard at the keyword") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    auto log = std::make_shared<std::vector<std::string>>();
    const NumericCall call(SourceLocation{4, 7}, NumericFunction::IntDiv,
                           std::make_unique<RecordingNode>(log, "dividend", false),
                           std::make_unique<RecordingNode>(log, "divisor", false));
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, call));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{4, 7});
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 3: BoundStmt evaluation and block scopes (sections 4.4, 4.8, 4.16).
// ---------------------------------------------------------------------------------------------

namespace {

/// A Block at @p location holding @p first and, if non-null, @p second.
[[nodiscard]] std::unique_ptr<Block> makeBlockOf(std::unique_ptr<ASTNode> first,
                                                 std::unique_ptr<ASTNode> second = nullptr,
                                                 SourceLocation location = {}) {
    std::vector<std::unique_ptr<ASTNode>> statements;
    statements.push_back(std::move(first));
    if (second != nullptr) {
        statements.push_back(std::move(second));
    }
    return std::make_unique<Block>(location, std::move(statements));
}

/// The value returned by calling the module function @p functionName of @p source with no
/// arguments, and the bytes written to stdout while loading and calling.
struct ProgramRun {
    std::shared_ptr<Object> value;
    std::string output;
};

struct ProgramRunInput {
    std::string_view source;
    std::string_view functionName;
};

/// Loads @p source, calls @p functionName with no arguments, and returns its non-null result and
/// the captured stdout bytes.
[[nodiscard]] ProgramRun runNoArguments(ProgramRunInput input) {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = loadSource(context, input.source);
    REQUIRE(module != nullptr);
    std::shared_ptr<Object> value = callNoArguments(context, *module, input.functionName);
    CHECK(context.evaluationDepth() == 0);
    return ProgramRun{std::move(value), output.bytes()};
}

} // namespace

TEST_CASE("Plan 0005 BoundStmt runs its block in a new scope that encloses the current one") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    environment->define("keep", std::make_shared<Integer>(1), BindingKind::Variable,
                        DeclaredType{TypeName::Integer, false});

    SECTION("a declaration is bound only inside the suite; an assignment reaches the enclosing "
            "binding") {
        const BoundStmt bound(
            SourceLocation{2, 5},
            makeBlockOf(std::make_unique<LetDecl>(SourceLocation{3, 9}, "inner",
                                                  SourceLocation{3, 13},
                                                  DeclaredType{TypeName::Integer, false},
                                                  makeIntegerLiteral(7, SourceLocation{3, 26})),
                        std::make_unique<AssignStmt>(SourceLocation{4, 9}, "keep",
                                                     makeIdentifier("inner",
                                                                    SourceLocation{4, 16}))));
        const Completion completion = bound.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(completion.value == context.nullObject());
        CHECK_FALSE(environment->lookup("inner").has_value());
        CHECK(holdsInteger(requireValue(environment->lookup("keep")), 7));
    }
    SECTION("the suite can be run again: each run gets a fresh scope") {
        const BoundStmt bound(
            SourceLocation{2, 5},
            makeBlockOf(std::make_unique<LetDecl>(SourceLocation{3, 9}, "inner",
                                                  SourceLocation{3, 13},
                                                  DeclaredType{TypeName::Integer, false},
                                                  makeIntegerLiteral(7))));
        CHECK(bound.evaluate(context, environment).kind == CompletionKind::Normal);
        CHECK_NOTHROW(evaluateAndDiscard(context, environment, bound));
        CHECK_FALSE(environment->lookup("inner").has_value());
    }
    SECTION("a return completion leaves the suite unchanged and skips the rest of it") {
        auto log = std::make_shared<std::vector<std::string>>();
        const BoundStmt bound(
            SourceLocation{2, 5},
            makeBlockOf(std::make_unique<ReturnStmt>(SourceLocation{3, 9}, makeIntegerLiteral(7)),
                        std::make_unique<RecordingNode>(log, "after return", false)));
        const Completion completion = bound.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Return);
        CHECK(holdsInteger(completion.value, 7));
        CHECK(log->empty());
    }
    SECTION("a runtime error in the suite propagates, and the scope is still released") {
        auto log = std::make_shared<std::vector<std::string>>();
        const BoundStmt bound(
            SourceLocation{2, 5},
            makeBlockOf(std::make_unique<LetDecl>(SourceLocation{3, 9}, "inner",
                                                  SourceLocation{3, 13},
                                                  DeclaredType{TypeName::Integer, false},
                                                  makeIntegerLiteral(7)),
                        std::make_unique<RecordingNode>(log, "failing", true)));
        CHECK_THROWS_AS(evaluateAndDiscard(context, environment, bound), RuntimeError);
        CHECK(*log == std::vector<std::string>{"failing"});
        CHECK_FALSE(environment->lookup("inner").has_value());
    }
    SECTION("a null environment is an InternalError") {
        const BoundStmt bound(SourceLocation{2, 5},
                              makeBlockOf(std::make_unique<PassStmt>(SourceLocation{3, 9})));
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, bound), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0005 BoundStmt is bounded by the evaluation-depth guard at bound") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    auto log = std::make_shared<std::vector<std::string>>();
    const BoundStmt bound(SourceLocation{4, 5},
                          makeBlockOf(std::make_unique<RecordingNode>(log, "statement", false)));
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, bound));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{4, 5});
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

TEST_CASE("T5-BOUND-1 a bound suite runs once and return inside it returns") {
    SECTION("the suite runs exactly once") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function t(): Integer:\n"
                            "    let n: Integer = 1\n"
                            "    bound:\n"
                            "        echo(\"b\")\n"
                            "        let m: Integer = 2\n"
                            "        n = n + m\n"
                            "    return n\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsInteger(run.value, 3));
        CHECK(run.output == "b");
    }
    SECTION("return inside the suite returns from the function") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function t(): Integer:\n"
                            "    bound:\n"
                            "        echo(\"in\")\n"
                            "        return 7\n"
                            "    echo(\"after\")\n"
                            "    return 8\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsInteger(run.value, 7));
        CHECK(run.output == "in");
    }
    SECTION("return from nested suites returns from the function") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function t(): Integer:\n"
                            "    bound:\n"
                            "        bound:\n"
                            "            bound:\n"
                            "                return 9\n"
                            "        echo(\"after\")\n"
                            "    return 8\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsInteger(run.value, 9));
        CHECK(run.output.empty());
    }
    SECTION("a block-local value can be returned") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function t(): String:\n"
                            "    bound:\n"
                            "        let s: String = \"local\"\n"
                            "        return s\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsStringValue(run.value, "local"));
    }
}

TEST_CASE("T5-SCOPE-7 nested bound suites assign an enclosing let and a parameter") {
    const ProgramRun run = runNoArguments(
        ProgramRunInput{"function g(p: Integer): Integer:\n"
                        "    let x: Integer = 1\n"
                        "    bound:\n"
                        "        bound:\n"
                        "            x = x + p\n"
                        "            p = 10\n"
                        "    return x * 100 + p\n"
                        "function t(): Integer:\n"
                        "    return g(5)\n" +
                            withMain({}),
                        "t"});
    // x became 1 + 5 = 6 and p became 10; both changes are visible after the suites.
    CHECK(holdsInteger(run.value, 610));
}

TEST_CASE("T5-SCOPE-9 a value assigned to an enclosing variable outlives the suite's scope") {
    SECTION("through the interpreter") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function t(): String:\n"
                            "    let keep: String = \"old\"\n"
                            "    bound:\n"
                            "        let s: String = \"new\"\n"
                            "        keep = s\n"
                            "    return keep\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsStringValue(run.value, "new"));
    }
    SECTION("on a hand-built tree, the enclosing binding holds the suite's object") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const auto environment = std::make_shared<Environment>(nullptr);
        environment->define("keep", std::make_shared<String>("old"), BindingKind::Variable,
                            DeclaredType{TypeName::String, false});
        const BoundStmt bound(
            SourceLocation{3, 5},
            makeBlockOf(std::make_unique<LetDecl>(
                            SourceLocation{4, 9}, "s", SourceLocation{4, 13},
                            DeclaredType{TypeName::String, false},
                            std::make_unique<StringLiteral>(SourceLocation{4, 25}, "new")),
                        std::make_unique<AssignStmt>(SourceLocation{5, 9}, "keep",
                                                     makeIdentifier("s", SourceLocation{5, 16}))));
        CHECK(bound.evaluate(context, environment).kind == CompletionKind::Normal);
        CHECK_FALSE(environment->lookup("s").has_value());
        const std::shared_ptr<Object> kept = requireValue(environment->lookup("keep"));
        CHECK(holdsStringValue(kept, "new"));
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 4: IfStmt evaluation (sections 4.5, 4.6, 4.16, 5.4, 6.1).
// ---------------------------------------------------------------------------------------------

namespace {

/// Plan 0005 section 5.4 M12.
constexpr std::string_view kConditionMustBeBoolean = "condition must be Boolean";

/// A test-only condition that records each evaluation in a log owned by the test and returns a
/// Boolean with a fixed value. Never passed to the validator.
class RecordingCondition final : public ASTNode {
public:
    RecordingCondition(std::shared_ptr<std::vector<std::string>> log, std::string label,
                       bool value, SourceLocation location = {})
        : ASTNode(location), log_(std::move(log)), label_(std::move(label)), value_(value) {}

    [[nodiscard]] NodeKind kind() const noexcept override { return NodeKind::BooleanLiteral; }

    [[nodiscard]] Completion evaluate(ExecutionContext& /*context*/,
                                      const std::shared_ptr<Environment>& /*environment*/)
        const override {
        log_->push_back(label_);
        return Completion{CompletionKind::Normal, std::make_shared<Boolean>(value_)};
    }

    void detachChildren(std::unique_ptr<ASTNode>& /*worklistHead*/) noexcept override {}

private:
    std::shared_ptr<std::vector<std::string>> log_;
    std::string label_;
    bool value_;
};

/// A clause whose condition is @p condition and whose block holds only a RecordingNode that
/// logs @p suiteLabel.
[[nodiscard]] IfClause makeRecordingClause(std::unique_ptr<ASTNode> condition,
                                           const std::shared_ptr<std::vector<std::string>>& log,
                                           std::string suiteLabel) {
    return IfClause{std::move(condition),
                    makeBlockOf(std::make_unique<RecordingNode>(log, std::move(suiteLabel),
                                                                false))};
}

/// Three clauses whose RecordingCondition values are @p values and whose suites log `s1`, `s2`,
/// and `s3`; the conditions log `c1`, `c2`, and `c3`.
[[nodiscard]] std::vector<IfClause>
makeThreeRecordingClauses(const std::shared_ptr<std::vector<std::string>>& log,
                          std::array<bool, 3> values) {
    std::vector<IfClause> clauses;
    for (std::size_t index = 0; index != values.size(); ++index) {
        const std::string number = std::to_string(index + 1);
        clauses.push_back(makeRecordingClause(
            std::make_unique<RecordingCondition>(log, "c" + number, values.at(index)), log,
            "s" + number));
    }
    return clauses;
}

/// The yes() and no() condition functions of T5-IF-1: each writes its label and returns a
/// fixed Boolean.
constexpr std::string_view kEchoConditions = "function yes(label: String): Boolean:\n"
                                             "    echo(label)\n"
                                             "    return true\n"
                                             "function no(label: String): Boolean:\n"
                                             "    echo(label)\n"
                                             "    return false\n";

} // namespace

TEST_CASE("Plan 0005 IfStmt runs the first true clause's suite and evaluates no later condition") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    auto log = std::make_shared<std::vector<std::string>>();

    SECTION("the first condition is true") {
        const IfStmt statement(SourceLocation{2, 5},
                               makeThreeRecordingClauses(log, {true, true, true}),
                               makeBlockOf(std::make_unique<RecordingNode>(log, "else", false)));
        const Completion completion = statement.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(completion.value == context.nullObject());
        CHECK(*log == std::vector<std::string>{"c1", "s1"});
    }
    SECTION("a later condition is the first true one") {
        const IfStmt statement(SourceLocation{2, 5},
                               makeThreeRecordingClauses(log, {false, true, true}),
                               makeBlockOf(std::make_unique<RecordingNode>(log, "else", false)));
        const Completion completion = statement.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(completion.value == context.nullObject());
        CHECK(*log == std::vector<std::string>{"c1", "c2", "s2"});
    }
    SECTION("no condition is true: the else suite runs") {
        const IfStmt statement(SourceLocation{2, 5},
                               makeThreeRecordingClauses(log, {false, false, false}),
                               makeBlockOf(std::make_unique<RecordingNode>(log, "else", false)));
        const Completion completion = statement.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(completion.value == context.nullObject());
        CHECK(*log == std::vector<std::string>{"c1", "c2", "c3", "else"});
    }
    SECTION("no condition is true and there is no else: nothing runs") {
        const IfStmt statement(SourceLocation{2, 5},
                               makeThreeRecordingClauses(log, {false, false, false}), nullptr);
        const Completion completion = statement.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(completion.value == context.nullObject());
        CHECK(*log == std::vector<std::string>{"c1", "c2", "c3"});
    }
    SECTION("an error in a condition propagates and nothing after it runs") {
        std::vector<IfClause> clauses;
        clauses.push_back(makeRecordingClause(
            std::make_unique<RecordingCondition>(log, "c1", false), log, "s1"));
        clauses.push_back(
            makeRecordingClause(std::make_unique<RecordingNode>(log, "c2", true), log, "s2"));
        clauses.push_back(makeRecordingClause(
            std::make_unique<RecordingCondition>(log, "c3", true), log, "s3"));
        const IfStmt statement(SourceLocation{2, 5}, std::move(clauses),
                               makeBlockOf(std::make_unique<RecordingNode>(log, "else", false)));
        CHECK_THROWS_AS(evaluateAndDiscard(context, environment, statement), RuntimeError);
        CHECK(*log == std::vector<std::string>{"c1", "c2"});
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0005 IfStmt runs the selected suite in a new scope that encloses the current one") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    environment->define("keep", std::make_shared<Integer>(1), BindingKind::Variable,
                        DeclaredType{TypeName::Integer, false});
    environment->define("flag", std::make_shared<Boolean>(true), BindingKind::Variable,
                        DeclaredType{TypeName::Boolean, false});

    // A suite that declares `inner` (7) and assigns it to the enclosing `keep`.
    const auto makeDeclareAndAssignBlock = [] {
        return makeBlockOf(
            std::make_unique<LetDecl>(SourceLocation{3, 9}, "inner", SourceLocation{3, 13},
                                      DeclaredType{TypeName::Integer, false},
                                      makeIntegerLiteral(7, SourceLocation{3, 26})),
            std::make_unique<AssignStmt>(SourceLocation{4, 9}, "keep",
                                         makeIdentifier("inner", SourceLocation{4, 16})));
    };

    SECTION("the condition is evaluated in the current scope; the if suite's names stay inside") {
        std::vector<IfClause> clauses;
        clauses.push_back(IfClause{makeIdentifier("flag", SourceLocation{2, 8}),
                                   makeDeclareAndAssignBlock()});
        const IfStmt statement(SourceLocation{2, 5}, std::move(clauses), nullptr);
        const Completion completion = statement.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK_FALSE(environment->lookup("inner").has_value());
        CHECK(holdsInteger(requireValue(environment->lookup("keep")), 7));
    }
    SECTION("the else suite's names stay inside it") {
        std::vector<IfClause> clauses;
        clauses.push_back(
            IfClause{std::make_unique<BooleanLiteral>(SourceLocation{2, 8}, false),
                     makeBlockOf(std::make_unique<PassStmt>(SourceLocation{3, 9}))});
        const IfStmt statement(SourceLocation{2, 5}, std::move(clauses),
                               makeDeclareAndAssignBlock());
        CHECK(statement.evaluate(context, environment).kind == CompletionKind::Normal);
        CHECK_FALSE(environment->lookup("inner").has_value());
        CHECK(holdsInteger(requireValue(environment->lookup("keep")), 7));
    }
    SECTION("the statement can be run again: each run gets a fresh scope") {
        std::vector<IfClause> clauses;
        clauses.push_back(IfClause{makeIdentifier("flag", SourceLocation{2, 8}),
                                   makeDeclareAndAssignBlock()});
        const IfStmt statement(SourceLocation{2, 5}, std::move(clauses), nullptr);
        CHECK_NOTHROW(evaluateAndDiscard(context, environment, statement));
        CHECK_NOTHROW(evaluateAndDiscard(context, environment, statement));
        CHECK_FALSE(environment->lookup("inner").has_value());
    }
    SECTION("a return completion leaves the suite unchanged and skips the rest of it") {
        auto log = std::make_shared<std::vector<std::string>>();
        std::vector<IfClause> clauses;
        clauses.push_back(
            IfClause{std::make_unique<RecordingCondition>(log, "c1", false),
                     makeBlockOf(std::make_unique<RecordingNode>(log, "s1", false))});
        clauses.push_back(IfClause{
            std::make_unique<RecordingCondition>(log, "c2", true),
            makeBlockOf(std::make_unique<ReturnStmt>(SourceLocation{5, 9}, makeIntegerLiteral(7)),
                        std::make_unique<RecordingNode>(log, "after return", false))});
        const IfStmt statement(SourceLocation{2, 5}, std::move(clauses),
                               makeBlockOf(std::make_unique<RecordingNode>(log, "else", false)));
        const Completion completion = statement.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Return);
        CHECK(holdsInteger(completion.value, 7));
        CHECK(*log == std::vector<std::string>{"c1", "c2"});
    }
    SECTION("a return completion from the else suite is passed through unchanged") {
        std::vector<IfClause> clauses;
        clauses.push_back(
            IfClause{std::make_unique<BooleanLiteral>(SourceLocation{2, 8}, false),
                     makeBlockOf(std::make_unique<PassStmt>(SourceLocation{3, 9}))});
        const IfStmt statement(
            SourceLocation{2, 5}, std::move(clauses),
            makeBlockOf(std::make_unique<ReturnStmt>(SourceLocation{5, 9},
                                                     makeIntegerLiteral(8))));
        const Completion completion = statement.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Return);
        CHECK(holdsInteger(completion.value, 8));
    }
    SECTION("a null environment is an InternalError") {
        std::vector<IfClause> clauses;
        clauses.push_back(
            IfClause{std::make_unique<BooleanLiteral>(SourceLocation{2, 8}, true),
                     makeBlockOf(std::make_unique<PassStmt>(SourceLocation{3, 9}))});
        const IfStmt statement(SourceLocation{2, 5}, std::move(clauses), nullptr);
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, statement), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0005 IfStmt is bounded by the evaluation-depth guard at if") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    auto log = std::make_shared<std::vector<std::string>>();
    std::vector<IfClause> clauses;
    clauses.push_back(makeRecordingClause(std::make_unique<RecordingCondition>(log, "c1", true),
                                          log, "s1"));
    const IfStmt statement(SourceLocation{4, 5}, std::move(clauses),
                           makeBlockOf(std::make_unique<RecordingNode>(log, "else", false)));
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, statement));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{4, 5});
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

TEST_CASE("T5-COND-4 an IfStmt whose condition evaluates to an Integer raises ConditionType") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    auto log = std::make_shared<std::vector<std::string>>();

    SECTION("the if condition") {
        std::vector<IfClause> clauses;
        clauses.push_back(
            makeRecordingClause(makeIntegerLiteral(1, SourceLocation{2, 8}), log, "s1"));
        clauses.push_back(makeRecordingClause(
            std::make_unique<RecordingCondition>(log, "c2", true), log, "s2"));
        const IfStmt statement(SourceLocation{2, 5}, std::move(clauses),
                               makeBlockOf(std::make_unique<RecordingNode>(log, "else", false)));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, statement));
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::ConditionType, SourceLocation{2, 8},
                                     kConditionMustBeBoolean);
        CHECK(log->empty());
    }
    SECTION("an elseif condition") {
        std::vector<IfClause> clauses;
        clauses.push_back(makeRecordingClause(
            std::make_unique<RecordingCondition>(log, "c1", false), log, "s1"));
        clauses.push_back(
            makeRecordingClause(makeIntegerLiteral(0, SourceLocation{4, 12}), log, "s2"));
        clauses.push_back(makeRecordingClause(
            std::make_unique<RecordingCondition>(log, "c3", true), log, "s3"));
        const IfStmt statement(SourceLocation{2, 5}, std::move(clauses),
                               makeBlockOf(std::make_unique<RecordingNode>(log, "else", false)));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, statement));
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::ConditionType, SourceLocation{4, 12},
                                     kConditionMustBeBoolean);
        CHECK(*log == std::vector<std::string>{"c1"});
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("T5-NEST-5 evaluate: an if with 100,000 elseif clauses selects the last one") {
    constexpr std::size_t kElseifCount = 100'000;
    SECTION("a hand-built IfStmt") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const auto environment = std::make_shared<Environment>(nullptr);
        auto log = std::make_shared<std::vector<std::string>>();
        std::vector<IfClause> clauses;
        clauses.reserve(kElseifCount + 1);
        for (std::size_t index = 0; index != kElseifCount; ++index) {
            clauses.push_back(
                IfClause{std::make_unique<BooleanLiteral>(SourceLocation{}, false),
                         makeBlockOf(std::make_unique<RecordingNode>(log, "earlier", false))});
        }
        clauses.push_back(makeRecordingClause(
            std::make_unique<RecordingCondition>(log, "last condition", true), log, "last"));
        const IfStmt statement(SourceLocation{2, 5}, std::move(clauses),
                               makeBlockOf(std::make_unique<RecordingNode>(log, "else", false)));
        const Completion completion = statement.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(*log == std::vector<std::string>{"last condition", "last"});
        CHECK(context.evaluationDepth() == 0);
    }
    SECTION("through the interpreter, from source text") {
        std::string source = "function t(): Integer:\n    if false:\n        return 0\n";
        source.reserve(source.size() + kElseifCount * 40 + 128);
        for (std::size_t index = 0; index != kElseifCount - 1; ++index) {
            source += "    elseif false:\n        return 1\n";
        }
        source += "    elseif true:\n        return 2\n    else:\n        return 3\n";
        source += withMain({});
        const ProgramRun run = runNoArguments(ProgramRunInput{source, "t"});
        CHECK(holdsInteger(run.value, 2));
    }
}

TEST_CASE("T5-IF-1 exactly the first true suite runs and later conditions are not evaluated") {
    constexpr std::array<std::string_view, 3> kLabels{"a", "b", "c"};
    constexpr std::array<std::string_view, 3> kSuites{"1", "2", "3"};
    for (std::size_t mask = 0; mask != 8; ++mask) {
        for (const bool withElse : {false, true}) {
            std::string body = "function t(): Integer:\n";
            std::string expected;
            bool selected = false;
            for (std::size_t index = 0; index != kLabels.size(); ++index) {
                const bool value = ((mask >> index) & 1U) != 0;
                body += index == 0 ? "    if " : "    elseif ";
                body += std::string(value ? "yes" : "no") + "(\"" + std::string(kLabels.at(index)) +
                        "\"):\n        echo(\"" + std::string(kSuites.at(index)) + "\")\n";
                if (!selected) {
                    expected += kLabels.at(index);
                    if (value) {
                        expected += kSuites.at(index);
                        selected = true;
                    }
                }
            }
            if (withElse) {
                body += "    else:\n        echo(\"4\")\n";
                if (!selected) {
                    expected += "4";
                }
            }
            body += "    return 0\n";
            DYNAMIC_SECTION("conditions " << mask << (withElse ? " with else" : " without else")) {
                const ProgramRun run = runNoArguments(ProgramRunInput{
                    std::string(kEchoConditions) + body + withMain({}), "t"});
                CHECK(holdsInteger(run.value, 0));
                CHECK(run.output == expected);
            }
        }
    }
}

TEST_CASE("T5-IF-2 return inside an if, elseif, or else suite returns from the function") {
    SECTION("each kind of suite returns its value and nothing after the statement runs") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function pick(n: Integer): Integer:\n"
                            "    if n == 0:\n"
                            "        return 10\n"
                            "    elseif n == 1:\n"
                            "        return 11\n"
                            "    else:\n"
                            "        return 12\n"
                            "    echo(\"after\")\n"
                            "    return 99\n"
                            "function t(): Integer:\n"
                            "    return pick(0) * 10000 + pick(1) * 100 + pick(2)\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsInteger(run.value, 101112));
        CHECK(run.output.empty());
    }
    SECTION("return from a nested suite returns from the function") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function t(): Integer:\n"
                            "    if true:\n"
                            "        if false:\n"
                            "            return 1\n"
                            "        else:\n"
                            "            bound:\n"
                            "                return 7\n"
                            "        echo(\"inner after\")\n"
                            "    echo(\"outer after\")\n"
                            "    return 8\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsInteger(run.value, 7));
        CHECK(run.output.empty());
    }
    SECTION("a block-local value can be returned") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function t(): String:\n"
                            "    if false:\n"
                            "        return \"no\"\n"
                            "    elseif true:\n"
                            "        let s: String = \"local\"\n"
                            "        return s\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsStringValue(run.value, "local"));
    }
}

TEST_CASE("T5-IF-4 MissingReturn is raised only when the path without return runs") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, "function f(n: Integer): Integer:\n"
                            "    if n == 0:\n"
                            "        return 1\n"
                            "    elseif n == 1:\n"
                            "        return 2\n"
                            "function zero(): Integer:\n"
                            "    return f(0)\n"
                            "function one(): Integer:\n"
                            "    return f(1)\n"
                            "function two(): Integer:\n"
                            "    return f(2)\n" +
                                withMain({}));
    REQUIRE(module != nullptr);
    CHECK(holdsInteger(callNoArguments(context, *module, "zero"), 1));
    CHECK(holdsInteger(callNoArguments(context, *module, "one"), 2));
    const RuntimeError error = runtimeErrorOfCall(context, *module, "two");
    checkRuntimeError(error, RuntimeErrorKind::MissingReturn, SourceLocation{1, 10});
    CHECK(context.evaluationDepth() == 0);
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 5: WhileStmt evaluation (sections 4.4, 4.7, 4.14, 4.16, 6.2).
// ---------------------------------------------------------------------------------------------

namespace {

/// Weak observers of every Environment that a probe node saw, so a test can count how many of
/// them are still alive without any counter in the interpreter.
struct EnvironmentObservations {
    std::vector<std::weak_ptr<Environment>> observers;
    /// The number of probe evaluations that found the environment of an earlier evaluation
    /// still alive (used by RollingEnvironmentProbe only).
    std::size_t staleEnvironments = 0;
};

/// The number of observed Environment objects in @p observations that are still alive.
[[nodiscard]] std::size_t liveEnvironmentCount(const EnvironmentObservations& observations) {
    std::size_t live = 0;
    for (const std::weak_ptr<Environment>& observer : observations.observers) {
        if (!observer.expired()) {
            ++live;
        }
    }
    return live;
}

/// A test-only statement that records a weak observer of the environment it runs in and of
/// every enclosing environment, then completes normally with `null`.
class EnvironmentChainProbe final : public ASTNode {
public:
    explicit EnvironmentChainProbe(std::shared_ptr<EnvironmentObservations> observations)
        : ASTNode(SourceLocation{}), observations_(std::move(observations)) {}

    [[nodiscard]] NodeKind kind() const noexcept override { return NodeKind::PassStmt; }

    [[nodiscard]] Completion evaluate(ExecutionContext& context,
                                      const std::shared_ptr<Environment>& environment)
        const override {
        for (const std::shared_ptr<Environment>* link = &environment; *link != nullptr;
             link = &(*link)->enclosingScope()) {
            observations_->observers.emplace_back(*link);
        }
        return Completion{CompletionKind::Normal, context.nullObject()};
    }

    void detachChildren(std::unique_ptr<ASTNode>& /*worklistHead*/) noexcept override {}

private:
    std::shared_ptr<EnvironmentObservations> observations_;
};

/// A test-only statement that checks that the environment of its previous evaluation has been
/// released, then observes the current one. Completes normally with `null`.
class RollingEnvironmentProbe final : public ASTNode {
public:
    explicit RollingEnvironmentProbe(std::shared_ptr<EnvironmentObservations> observations)
        : ASTNode(SourceLocation{}), observations_(std::move(observations)) {}

    [[nodiscard]] NodeKind kind() const noexcept override { return NodeKind::PassStmt; }

    [[nodiscard]] Completion evaluate(ExecutionContext& context,
                                      const std::shared_ptr<Environment>& environment)
        const override {
        if (observations_->observers.empty()) {
            observations_->observers.emplace_back(environment);
        } else {
            if (!observations_->observers.front().expired()) {
                ++observations_->staleEnvironments;
            }
            observations_->observers.front() = environment;
        }
        return Completion{CompletionKind::Normal, context.nullObject()};
    }

    void detachChildren(std::unique_ptr<ASTNode>& /*worklistHead*/) noexcept override {}

private:
    std::shared_ptr<EnvironmentObservations> observations_;
};

/// `i != limit`, with `i` at @p location.
[[nodiscard]] std::unique_ptr<ASTNode> makeCounterCondition(std::int64_t limit,
                                                            SourceLocation location = {}) {
    return std::make_unique<BinaryExpr>(BinaryOperator::NotEqual, location,
                                        makeIdentifier("i", location), makeIntegerLiteral(limit));
}

/// `i = i + 1`.
[[nodiscard]] std::unique_ptr<ASTNode> makeCounterIncrement() {
    return std::make_unique<AssignStmt>(
        SourceLocation{}, "i",
        std::make_unique<BinaryExpr>(BinaryOperator::Add, SourceLocation{}, makeIdentifier("i"),
                                     makeIntegerLiteral(1)));
}

/// A Block holding @p statements in order.
[[nodiscard]] std::unique_ptr<Block>
makeBlockOfAll(std::vector<std::unique_ptr<ASTNode>> statements) {
    return std::make_unique<Block>(SourceLocation{}, std::move(statements));
}

/// @p count suites that cycle `if true:`, `while true:`, and `bound:` from the outermost inward,
/// each nested in the one before it, with @p innermost as the innermost suite's statements.
[[nodiscard]] std::unique_ptr<ASTNode>
makeCyclingSuites(std::size_t count, std::vector<std::unique_ptr<ASTNode>> innermost) {
    std::unique_ptr<Block> block = makeBlockOfAll(std::move(innermost));
    std::unique_ptr<ASTNode> suite;
    for (std::size_t level = count; level != 0; --level) {
        if (level % 3 == 1) {
            std::vector<IfClause> clauses;
            clauses.push_back(
                IfClause{std::make_unique<BooleanLiteral>(SourceLocation{}, true),
                         std::move(block)});
            suite = std::make_unique<IfStmt>(SourceLocation{}, std::move(clauses), nullptr);
        } else if (level % 3 == 2) {
            suite = std::make_unique<WhileStmt>(
                SourceLocation{}, std::make_unique<BooleanLiteral>(SourceLocation{}, true),
                std::move(block));
        } else {
            suite = std::make_unique<BoundStmt>(SourceLocation{}, std::move(block));
        }
        if (level != 1) {
            block = makeBlockOf(std::move(suite));
        }
    }
    return suite;
}

/// The T5-NEST-11 `deep` function as source text: 255 suites cycling `if true:`, `while true:`,
/// and `bound:`, with @p innermost (one or more lines, each ending in a newline, without
/// indentation) at the innermost level.
[[nodiscard]] std::string deepFunctionSource(std::span<const std::string_view> innermost) {
    constexpr std::size_t kSuites = 255;
    std::string source = "function deep(): String:\n";
    for (std::size_t level = 1; level != kSuites + 1; ++level) {
        source += std::string(4 * level, ' ');
        if (level % 3 == 1) {
            source += "if true:\n";
        } else if (level % 3 == 2) {
            source += "while true:\n";
        } else {
            source += "bound:\n";
        }
    }
    for (const std::string_view line : innermost) {
        source += std::string(4 * (kSuites + 1), ' ') + std::string(line) + "\n";
    }
    return source;
}

} // namespace

TEST_CASE("Plan 0005 WhileStmt checks its condition before every iteration and once more") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    environment->define("i", std::make_shared<Integer>(0), BindingKind::Variable,
                        DeclaredType{TypeName::Integer, false});
    auto log = std::make_shared<std::vector<std::string>>();

    SECTION("a condition that starts false runs the body 0 times") {
        const WhileStmt statement(
            SourceLocation{2, 5}, std::make_unique<RecordingCondition>(log, "c", false),
            makeBlockOf(std::make_unique<RecordingNode>(log, "body", false)));
        const Completion completion = statement.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(completion.value == context.nullObject());
        CHECK(*log == std::vector<std::string>{"c"});
    }
    SECTION("a counter runs the body n times and the condition n + 1 times") {
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(std::make_unique<RecordingNode>(log, "body", false));
        statements.push_back(makeCounterIncrement());
        const WhileStmt statement(SourceLocation{2, 5}, makeCounterCondition(3),
                                  makeBlockOfAll(std::move(statements)));
        const Completion completion = statement.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(completion.value == context.nullObject());
        CHECK(*log == std::vector<std::string>{"body", "body", "body"});
        CHECK(holdsInteger(requireValue(environment->lookup("i")), 3));
    }
    SECTION("a return completion ends the loop and skips the rest of the body") {
        const WhileStmt statement(
            SourceLocation{2, 5}, std::make_unique<RecordingCondition>(log, "c", true),
            makeBlockOf(std::make_unique<ReturnStmt>(SourceLocation{3, 9}, makeIntegerLiteral(7)),
                        std::make_unique<RecordingNode>(log, "after return", false)));
        const Completion completion = statement.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Return);
        CHECK(holdsInteger(completion.value, 7));
        CHECK(*log == std::vector<std::string>{"c"});
    }
    SECTION("each iteration runs the body in a new scope; its names stay inside") {
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(std::make_unique<LetDecl>(SourceLocation{3, 9}, "inner",
                                                       SourceLocation{3, 13},
                                                       DeclaredType{TypeName::Integer, false},
                                                       makeIdentifier("i")));
        statements.push_back(makeCounterIncrement());
        const WhileStmt statement(SourceLocation{2, 5}, makeCounterCondition(2),
                                  makeBlockOfAll(std::move(statements)));
        CHECK(statement.evaluate(context, environment).kind == CompletionKind::Normal);
        CHECK_FALSE(environment->lookup("inner").has_value());
    }
    SECTION("a runtime error in the body propagates and ends the loop") {
        const WhileStmt statement(
            SourceLocation{2, 5}, std::make_unique<RecordingCondition>(log, "c", true),
            makeBlockOf(std::make_unique<RecordingNode>(log, "failing", true)));
        CHECK_THROWS_AS(evaluateAndDiscard(context, environment, statement), RuntimeError);
        CHECK(*log == std::vector<std::string>{"c", "failing"});
    }
    SECTION("a null environment is an InternalError") {
        const WhileStmt statement(SourceLocation{2, 5},
                                  std::make_unique<BooleanLiteral>(SourceLocation{2, 11}, false),
                                  makeBlockOf(std::make_unique<PassStmt>(SourceLocation{3, 9})));
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, statement), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0005 WhileStmt is bounded by the evaluation-depth guard at while") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    auto log = std::make_shared<std::vector<std::string>>();
    const WhileStmt statement(SourceLocation{4, 5},
                              std::make_unique<RecordingCondition>(log, "c", true),
                              makeBlockOf(std::make_unique<RecordingNode>(log, "body", false)));
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, statement));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{4, 5});
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

TEST_CASE("T5-COND-4 a WhileStmt whose condition evaluates to an Integer raises ConditionType") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    environment->define("i", std::make_shared<Integer>(0), BindingKind::Variable,
                        DeclaredType{TypeName::Integer, false});
    auto log = std::make_shared<std::vector<std::string>>();

    SECTION("on the first check") {
        const WhileStmt statement(SourceLocation{2, 5},
                                  makeIntegerLiteral(1, SourceLocation{2, 11}),
                                  makeBlockOf(std::make_unique<RecordingNode>(log, "body", false)));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, statement));
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::ConditionType, SourceLocation{2, 11},
                                     kConditionMustBeBoolean);
        CHECK(log->empty());
    }
    SECTION("on a later check, after the body changed the condition's value") {
        // The condition is the variable `i`: first a Boolean, then an Integer after the body runs.
        environment->define("flag", std::make_shared<Boolean>(true), BindingKind::Variable,
                            DeclaredType{TypeName::Object, false});
        const WhileStmt statement(
            SourceLocation{2, 5}, makeIdentifier("flag", SourceLocation{2, 11}),
            makeBlockOf(std::make_unique<RecordingNode>(log, "body", false),
                        std::make_unique<AssignStmt>(SourceLocation{4, 9}, "flag",
                                                     makeIntegerLiteral(1))));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, statement));
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::ConditionType, SourceLocation{2, 11},
                                     kConditionMustBeBoolean);
        CHECK(*log == std::vector<std::string>{"body"});
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("T5-WHILE-1 a while loop runs 0 or n times and return inside it returns") {
    SECTION("0 times when the condition starts false") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function t(): Integer:\n"
                            "    while false:\n"
                            "        echo(\"x\")\n"
                            "    return 0\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsInteger(run.value, 0));
        CHECK(run.output.empty());
    }
    SECTION("n times for a counter") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function t(): Integer:\n"
                            "    let i: Integer = 0\n"
                            "    while i != 3:\n"
                            "        echo(\"a\")\n"
                            "        i = i + 1\n"
                            "    return i\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsInteger(run.value, 3));
        CHECK(run.output == "aaa");
    }
    SECTION("return inside the body ends the loop and the function") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function firstOver(n: Integer): Integer:\n"
                            "    let i: Integer = 0\n"
                            "    while true:\n"
                            "        if i == n:\n"
                            "            return i\n"
                            "        i = i + 1\n"
                            "    return 0\n"
                            "function t(): Integer:\n"
                            "    return firstOver(5)\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsInteger(run.value, 5));
        CHECK(run.output.empty());
    }
    SECTION("a block-local value can be returned from the body") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function t(): String:\n"
                            "    while true:\n"
                            "        let s: String = \"local\"\n"
                            "        return s\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsStringValue(run.value, "local"));
    }
}

TEST_CASE("T5-WHILE-2 1,000,000 iterations do not grow the live environments") {
    constexpr std::int64_t kIterations = 1'000'000;
    SECTION("a hand-built loop releases each iteration's environment before the next") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const auto environment = std::make_shared<Environment>(nullptr);
        environment->define("i", std::make_shared<Integer>(0), BindingKind::Variable,
                            DeclaredType{TypeName::Integer, false});
        auto observations = std::make_shared<EnvironmentObservations>();
        std::vector<std::unique_ptr<ASTNode>> statements;
        statements.push_back(std::make_unique<LetDecl>(
            SourceLocation{}, "t", SourceLocation{}, DeclaredType{TypeName::String, false},
            std::make_unique<StringLiteral>(SourceLocation{}, "text")));
        statements.push_back(std::make_unique<RollingEnvironmentProbe>(observations));
        statements.push_back(makeCounterIncrement());
        const WhileStmt statement(SourceLocation{2, 5}, makeCounterCondition(kIterations),
                                  makeBlockOfAll(std::move(statements)));
        const Completion completion = statement.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(holdsInteger(requireValue(environment->lookup("i")), kIterations));
        CHECK(observations->staleEnvironments == 0);
        CHECK(liveEnvironmentCount(*observations) == 0);
        CHECK(context.evaluationDepth() == 0);
    }
    SECTION("through the interpreter, from source text") {
        const ProgramRun run = runNoArguments(
            ProgramRunInput{"function t(): Integer:\n"
                            "    let i: Integer = 0\n"
                            "    while i != 1000000:\n"
            "        let value: String = \"text\"\n"
                            "        i = i + 1\n"
                            "    return i\n" +
                                withMain({}),
                            "t"});
        CHECK(holdsInteger(run.value, kIterations));
        CHECK(run.output.empty());
    }
}

TEST_CASE("T5-NEST-11 a return or runtime error at the deepest suite releases every environment") {
    constexpr std::size_t kSuites = 255;
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    auto observations = std::make_shared<EnvironmentObservations>();

    SECTION("return of a block-local String") {
        std::vector<std::unique_ptr<ASTNode>> innermost;
        innermost.push_back(std::make_unique<LetDecl>(
            SourceLocation{}, "s", SourceLocation{}, DeclaredType{TypeName::String, false},
            std::make_unique<StringLiteral>(SourceLocation{}, "deep")));
        innermost.push_back(std::make_unique<EnvironmentChainProbe>(observations));
        innermost.push_back(std::make_unique<ReturnStmt>(SourceLocation{}, makeIdentifier("s")));
        const std::unique_ptr<ASTNode> suites = makeCyclingSuites(kSuites, std::move(innermost));

        const std::size_t liveBefore = 1; // the test's own environment
        const Completion completion = suites->evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Return);
        // The probe saw the test's environment and one environment per suite.
        CHECK(observations->observers.size() == kSuites + 1);
        CHECK(liveEnvironmentCount(*observations) == liveBefore);
        CHECK(holdsStringValue(completion.value, "deep"));
    }
    SECTION("a runtime error, caught by the test") {
        std::vector<std::unique_ptr<ASTNode>> innermost;
        innermost.push_back(std::make_unique<EnvironmentChainProbe>(observations));
        innermost.push_back(std::make_unique<LetDecl>(
            SourceLocation{257, 1025}, "o", SourceLocation{257, 1029},
            DeclaredType{TypeName::Object, false},
            std::make_unique<StringLiteral>(SourceLocation{257, 1041}, "a")));
        innermost.push_back(std::make_unique<LetDecl>(
            SourceLocation{258, 1025}, "i", SourceLocation{258, 1029},
            DeclaredType{TypeName::Integer, false},
            makeIdentifier("o", SourceLocation{258, 1042})));
        const std::unique_ptr<ASTNode> suites = makeCyclingSuites(kSuites, std::move(innermost));

        const std::size_t liveBefore = 1; // the test's own environment
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, *suites));
        checkRuntimeError(error, RuntimeErrorKind::AssignmentType, SourceLocation{258, 1042});
        CHECK(observations->observers.size() == kSuites + 1);
        CHECK(liveEnvironmentCount(*observations) == liveBefore);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("T5-NEST-11 through the interpreter: deep() returns from 255 nested suites") {
    constexpr std::array<std::string_view, 2> kReturnLines{"let s: String = \"deep\"",
                                                           "return s"};
    const ProgramRun run =
        runNoArguments(ProgramRunInput{deepFunctionSource(kReturnLines) + withMain({}), "deep"});
    CHECK(holdsStringValue(run.value, "deep"));

    constexpr std::array<std::string_view, 2> kErrorLines{"let o: Object = \"a\"",
                                                          "let i: Integer = o"};
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, deepFunctionSource(kErrorLines) + withMain({}));
    REQUIRE(module != nullptr);
    const RuntimeError error = runtimeErrorOfCall(context, *module, "deep");
    checkRuntimeError(error, RuntimeErrorKind::AssignmentType, SourceLocation{258, 1042});
    CHECK(context.evaluationDepth() == 0);
    CHECK(output.bytes().empty());
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 7: ConditionalExpr evaluation (sections 4.5, 4.9, 4.16).
// ---------------------------------------------------------------------------------------------

namespace {

/// A ConditionalExpr at @p location whose condition is a RecordingCondition logging `c` with
/// the value @p condition, and whose branches are RecordingNodes logging `then` and `else`.
[[nodiscard]] std::unique_ptr<ConditionalExpr>
makeRecordingConditional(const std::shared_ptr<std::vector<std::string>>& log, bool condition,
                         SourceLocation location = {}) {
    return std::make_unique<ConditionalExpr>(
        location, std::make_unique<RecordingCondition>(log, "c", condition),
        std::make_unique<RecordingNode>(log, "then", false),
        std::make_unique<RecordingNode>(log, "else", false));
}

} // namespace

TEST_CASE("Plan 0005 ConditionalExpr evaluates the condition once, then only the selected branch") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    auto log = std::make_shared<std::vector<std::string>>();

    SECTION("a true condition selects the then branch") {
        const std::unique_ptr<ConditionalExpr> expression = makeRecordingConditional(log, true);
        const Completion completion = expression->evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(holdsInteger(completion.value, 1));
        CHECK(*log == std::vector<std::string>{"c", "then"});
    }
    SECTION("a false condition selects the else branch") {
        const std::unique_ptr<ConditionalExpr> expression = makeRecordingConditional(log, false);
        const Completion completion = expression->evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(holdsInteger(completion.value, 1));
        CHECK(*log == std::vector<std::string>{"c", "else"});
    }
    SECTION("an error in the condition propagates and no branch is evaluated") {
        const ConditionalExpr expression(SourceLocation{2, 12},
                                         std::make_unique<RecordingNode>(log, "c", true),
                                         std::make_unique<RecordingNode>(log, "then", false),
                                         std::make_unique<RecordingNode>(log, "else", false));
        CHECK_THROWS_AS(evaluateAndDiscard(context, environment, expression), RuntimeError);
        CHECK(*log == std::vector<std::string>{"c"});
    }
    SECTION("an error in the selected branch propagates") {
        const ConditionalExpr expression(
            SourceLocation{2, 12}, std::make_unique<RecordingCondition>(log, "c", false),
            std::make_unique<RecordingNode>(log, "then", false),
            std::make_unique<RecordingNode>(log, "else", true));
        CHECK_THROWS_AS(evaluateAndDiscard(context, environment, expression), RuntimeError);
        CHECK(*log == std::vector<std::string>{"c", "else"});
    }
    SECTION("a null environment is an InternalError") {
        const std::unique_ptr<ConditionalExpr> expression = makeRecordingConditional(log, true);
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, *expression), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0005 ConditionalExpr's value is the selected branch's object, not a copy") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const auto first = std::make_shared<String>("first");
    const auto second = std::make_shared<String>("second");
    environment->define("a", first, BindingKind::Variable, DeclaredType{TypeName::String, false});
    environment->define("b", second, BindingKind::Variable, DeclaredType{TypeName::String, false});

    SECTION("the then branch") {
        const ConditionalExpr expression(
            SourceLocation{2, 12}, std::make_unique<BooleanLiteral>(SourceLocation{2, 15}, true),
            makeIdentifier("a", SourceLocation{2, 25}), makeIdentifier("b", SourceLocation{2, 32}));
        const Completion completion = expression.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(completion.value == first);
    }
    SECTION("the else branch") {
        const ConditionalExpr expression(
            SourceLocation{2, 12}, std::make_unique<BooleanLiteral>(SourceLocation{2, 15}, false),
            makeIdentifier("a", SourceLocation{2, 26}), makeIdentifier("b", SourceLocation{2, 33}));
        const Completion completion = expression.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(completion.value == second);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0005 ConditionalExpr is bounded by the evaluation-depth guard at if") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    auto log = std::make_shared<std::vector<std::string>>();
    const std::unique_ptr<ConditionalExpr> expression =
        makeRecordingConditional(log, true, SourceLocation{3, 12});
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, *expression));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{3, 12});
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

TEST_CASE(
    "T5-COND-4 a ConditionalExpr whose condition evaluates to an Integer raises ConditionType") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    auto log = std::make_shared<std::vector<std::string>>();
    const ConditionalExpr expression(SourceLocation{2, 12},
                                     makeIntegerLiteral(1, SourceLocation{2, 15}),
                                     std::make_unique<RecordingNode>(log, "then", false),
                                     std::make_unique<RecordingNode>(log, "else", false));
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, expression));
    checkRuntimeErrorWithMessage(error, RuntimeErrorKind::ConditionType, SourceLocation{2, 15},
                                 kConditionMustBeBoolean);
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("T5-TERN-2 the unselected branch is never evaluated and the condition runs once") {
    // g() writes `g`; yes() and no() write their label and return a fixed Boolean.
    const std::string functions = std::string(kEchoConditions) + "function g(): String:\n"
                                                                 "    echo(\"g\")\n"
                                                                 "    return \"g\"\n";
    SECTION("if true then \"x\" else g() does not call g") {
        const ProgramRun run = runNoArguments(ProgramRunInput{
            functions + "function t(): String:\n    return if true then \"x\" else g()\n" +
                withMain({}),
            "t"});
        CHECK(holdsStringValue(run.value, "x"));
        CHECK(run.output.empty());
    }
    SECTION("if false then g() else \"x\" does not call g") {
        const ProgramRun run = runNoArguments(ProgramRunInput{
            functions + "function t(): String:\n    return if false then g() else \"x\"\n" +
                withMain({}),
            "t"});
        CHECK(holdsStringValue(run.value, "x"));
        CHECK(run.output.empty());
    }
    SECTION("the condition is evaluated exactly once") {
        const ProgramRun run = runNoArguments(ProgramRunInput{
            functions + "function t(): String:\n"
                        "    return if yes(\"c\") then \"x\" else g()\n" +
                withMain({}),
            "t"});
        CHECK(holdsStringValue(run.value, "x"));
        CHECK(run.output == "c");
        const ProgramRun other = runNoArguments(ProgramRunInput{
            functions + "function t(): String:\n"
                        "    return if no(\"c\") then g() else \"x\"\n" +
                withMain({}),
            "t"});
        CHECK(holdsStringValue(other.value, "x"));
        CHECK(other.output == "c");
    }
}

TEST_CASE("T5-NEST-2 evaluate: 255 right-nested ternaries") {
    const auto source = [](std::string_view condition) {
        std::string text = "function t(): Integer:\n    let c: Boolean = " +
                           std::string(condition) + "\n    return ";
        for (std::size_t index = 0; index != 255; ++index) {
            text += "if c then 1 else ";
        }
        return text + "0\n" + withMain({});
    };
    SECTION("every condition false: the innermost else branch") {
        const ProgramRun run = runNoArguments(ProgramRunInput{source("false"), "t"});
        CHECK(holdsInteger(run.value, 0));
    }
    SECTION("every condition true: the outermost then branch") {
        const ProgramRun run = runNoArguments(ProgramRunInput{source("true"), "t"});
        CHECK(holdsInteger(run.value, 1));
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 12: CastExpr evaluation (sections 4.10, 4.13, 4.16, 5.4).
// ---------------------------------------------------------------------------------------------

namespace {

/// The String value returned by `t()` in @p declarations (plus the trailing `main`).
[[nodiscard]] std::shared_ptr<Object> valueOfT(std::string_view declarations) {
    return runNoArguments(ProgramRunInput{withMain(declarations), "t"}).value;
}

/// `function t(): String:\n    return <expression>\n`.
[[nodiscard]] std::string returnsString(std::string_view expression) {
    return "function t(): String:\n    return " + std::string(expression) + "\n";
}

/// One invalid cast of plan 0005 section 4.10: the `return` expression, the column of the
/// operand's first byte on line 2, and the expected message.
struct InvalidCastCase {
    std::string_view expression;
    std::size_t column;
    std::string_view message;
};

/// The invalid examples of plan 0005 section 4.10 whose operand is a literal. `    return ` is
/// 11 bytes, so each operand's column is 12 plus the length of `(T) `.
constexpr std::array<InvalidCastCase, 6> kInvalidLiteralCasts{{
    {"(Integer) 1.5", 22, "value cannot be cast to Integer"},
    {"(Integer) \"1\"", 22, "value cannot be cast to Integer"},
    {"(Float) \"1.0\"", 20, "value cannot be cast to Float"},
    {"(String) true", 21, "value cannot be cast to String"},
    {"(Boolean) 1", 22, "value cannot be cast to Boolean"},
    {"(String) null", 21, "value cannot be cast to String"},
}};

} // namespace

TEST_CASE("Plan 0005 CastExpr evaluates its operand once, then converts its value") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    auto log = std::make_shared<std::vector<std::string>>();

    SECTION("Integer to String: a new String holding the decimal text") {
        const CastExpr expression(SourceLocation{2, 12}, TypeName::String,
                                  std::make_unique<RecordingNode>(log, "x", false));
        const Completion completion = expression.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(holdsStringValue(completion.value, "1"));
        CHECK(*log == std::vector<std::string>{"x"});
    }
    SECTION("Integer to Float: a new Float holding the nearest double") {
        const CastExpr expression(SourceLocation{2, 12}, TypeName::Float,
                                  std::make_unique<RecordingNode>(log, "x", false));
        const Completion completion = expression.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(floatBits(requireFloat(completion.value)) == floatBits(1.0));
        CHECK(*log == std::vector<std::string>{"x"});
    }
    SECTION("any other pair is CastType at the operand, after the operand ran once") {
        const CastExpr recorded(SourceLocation{2, 12}, TypeName::Boolean,
                                std::make_unique<RecordingNode>(log, "x", false));
        CHECK_THROWS_AS(evaluateAndDiscard(context, environment, recorded), RuntimeError);
        CHECK(*log == std::vector<std::string>{"x"});

        const CastExpr literal(SourceLocation{2, 12}, TypeName::Boolean,
                               makeIntegerLiteral(1, SourceLocation{2, 22}));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, literal));
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::CastType, SourceLocation{2, 22},
                                     "value cannot be cast to Boolean");
    }
    SECTION("an error in the operand propagates unchanged") {
        const CastExpr expression(SourceLocation{2, 12}, TypeName::String,
                                  std::make_unique<RecordingNode>(log, "x", true));
        const RuntimeError error =
            requireValue(runtimeErrorFrom(context, environment, expression));
        CHECK(error.kind() == RuntimeErrorKind::ArgumentType);
        CHECK(*log == std::vector<std::string>{"x"});
    }
    SECTION("a null environment is an InternalError") {
        const CastExpr expression(SourceLocation{2, 12}, TypeName::String,
                                  std::make_unique<RecordingNode>(log, "x", false));
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, expression), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0005 a same-type CastExpr returns the operand's object, not a copy (D12)") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const auto integer = std::make_shared<Integer>(5);
    const auto string = std::make_shared<String>("a");
    const auto symbol = std::make_shared<Symbol>();
    environment->define("i", integer, BindingKind::Variable,
                        DeclaredType{TypeName::Integer, false});
    environment->define("s", string, BindingKind::Variable, DeclaredType{TypeName::String, false});
    environment->define("y", symbol, BindingKind::Variable, DeclaredType{TypeName::Symbol, false});

    SECTION("(Integer) i") {
        const CastExpr expression(SourceLocation{2, 12}, TypeName::Integer,
                                  makeIdentifier("i", SourceLocation{2, 22}));
        CHECK(expression.evaluate(context, environment).value == integer);
    }
    SECTION("(String) s") {
        const CastExpr expression(SourceLocation{2, 12}, TypeName::String,
                                  makeIdentifier("s", SourceLocation{2, 21}));
        CHECK(expression.evaluate(context, environment).value == string);
    }
    SECTION("(Symbol) y") {
        const CastExpr expression(SourceLocation{2, 12}, TypeName::Symbol,
                                  makeIdentifier("y", SourceLocation{2, 21}));
        CHECK(expression.evaluate(context, environment).value == symbol);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0005 CastExpr is bounded by the evaluation-depth guard at its (") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    auto log = std::make_shared<std::vector<std::string>>();
    const CastExpr expression(SourceLocation{3, 12}, TypeName::String,
                              std::make_unique<RecordingNode>(log, "x", false));
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, expression));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{3, 12});
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

TEST_CASE("T5-CAST-1 Integer to String gives the decimal text") {
    CHECK(holdsStringValue(valueOfT(returnsString("(String) 0")), "0"));
    CHECK(holdsStringValue(valueOfT(returnsString("(String) 1")), "1"));
    CHECK(holdsStringValue(valueOfT(returnsString("(String) -1")), "-1"));
    CHECK(holdsStringValue(valueOfT(returnsString("(String) 42")), "42"));
    CHECK(holdsStringValue(valueOfT(returnsString("(String) " + std::string(kInt64Max))),
                           kInt64Max));
    // `)` is not a negative-literal position, so INT64_MIN is given through a variable.
    CHECK(holdsStringValue(valueOfT("function t(): String:\n"
                                    "    let m: Integer = " +
                                    std::string(kInt64Min) +
                                    "\n"
                                    "    return (String) m\n"),
                           kInt64Min));
}

TEST_CASE("T5-CAST-2 Float to String gives the shortest positional text") {
    CHECK(holdsStringValue(valueOfT(returnsString("(String) 0.0")), "0.0"));
    CHECK(holdsStringValue(valueOfT(returnsString("(String) 1.0")), "1.0"));
    CHECK(holdsStringValue(valueOfT(returnsString("(String) -1.5")), "-1.5"));
    CHECK(holdsStringValue(valueOfT(returnsString("(String) 0.1")), "0.1"));
    CHECK(holdsStringValue(valueOfT(returnsString("(String) (0.1 + 0.2)")),
                           "0.30000000000000004"));
    CHECK(holdsStringValue(valueOfT(returnsString("(String) (1.0 / 3.0)")),
                           "0.3333333333333333"));
    CHECK(holdsStringValue(valueOfT(returnsString("(String) (Float) (2 ** 53)")),
                           "9007199254740992.0"));
    CHECK(holdsStringValue(valueOfT(returnsString("(String) 1000000000000000000000.0")),
                           "1000000000000000000000.0"));
}

TEST_CASE("T5-CAST-3 Integer to Float is bit-exact through the pipeline") {
    SECTION("(Float) 0 is 0.0 with the sign bit clear") {
        CHECK(floatBits(floatOf("(Float) 0")) == floatBits(0.0));
    }
    SECTION("(Float) -3 is -3.0") {
        CHECK(floatBits(floatOf("(Float) -3")) == floatBits(-3.0));
    }
    SECTION("(Float) 9007199254740993 is 9007199254740992.0 (ties to even)") {
        CHECK(floatBits(floatOf("(Float) 9007199254740993")) == floatBits(9007199254740992.0));
    }
    SECTION("(Float) INT64_MAX is 2^63") {
        CHECK(floatBits(floatOf("(Float) " + std::string(kInt64Max))) ==
              floatBits(9223372036854775808.0));
    }
    SECTION("(Float) INT64_MIN is -2^63") {
        const std::shared_ptr<Object> value = valueOfT("function t(): Float:\n"
                                                       "    let m: Integer = " +
                                                       std::string(kInt64Min) +
                                                       "\n"
                                                       "    return (Float) m\n");
        CHECK(floatBits(requireFloat(value)) == floatBits(-9223372036854775808.0));
    }
    SECTION("typeof((Float) 1) is Float") {
        CHECK(holdsStringValue(valueOfT(returnsString("typeof((Float) 1)")), "Float"));
    }
}

TEST_CASE("T5-CAST-4 a same-type cast returns the operand (D12)") {
    SECTION("values") {
        CHECK(holdsInteger(integerResultOf("(Integer) 5"), 5));
        CHECK(floatBits(floatOf("(Float) 1.5")) == floatBits(1.5));
        CHECK(holdsStringValue(valueOfT(returnsString("(String) \"a\"")), "a"));
        CHECK(booleanOf("(Boolean) true"));
    }
    SECTION("(Function) f == f and (Symbol) t == t are true") {
        LoadedProgram program(withMain("function f(): Integer:\n"
                                       "    return 1\n"
                                       "function isFunction(): Boolean:\n"
                                       "    return (Function) f == f\n"
                                       "function isSymbol(): Boolean:\n"
                                       "    symbol y\n"
                                       "    let t: Symbol = y\n"
                                       "    return (Symbol) t == t\n"));
        CHECK(program.booleanFrom("isFunction"));
        CHECK(program.booleanFrom("isSymbol"));
    }
}

TEST_CASE("T5-CAST-5 each invalid example of section 4.10 is CastType at the operand (D11)") {
    for (const InvalidCastCase& invalidCase : kInvalidLiteralCasts) {
        DYNAMIC_SECTION(invalidCase.expression) {
            const RuntimeError error = runtimeErrorOfReturn("Object", invalidCase.expression);
            checkRuntimeErrorWithMessage(error, RuntimeErrorKind::CastType,
                                         SourceLocation{2, invalidCase.column},
                                         invalidCase.message);
        }
    }
    SECTION("(Integer) f for a function f") {
        const RuntimeError error = runtimeErrorOfT("function h(): Integer:\n"
                                                   "    return 1\n"
                                                   "function t(): Object:\n"
                                                   "    return (Integer) h\n");
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::CastType, SourceLocation{4, 22},
                                     "value cannot be cast to Integer");
    }
    SECTION("(Float) s for a symbol s") {
        const RuntimeError error = runtimeErrorOfT("function t(): Object:\n"
                                                   "    symbol y\n"
                                                   "    let s: Symbol = y\n"
                                                   "    return (Float) s\n");
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::CastType, SourceLocation{4, 20},
                                     "value cannot be cast to Float");
    }
    SECTION("a module-level initializer: const X: Object = (Integer) \"1\"") {
        // `const X: Object = (Integer) ` is 28 bytes.
        const RuntimeError error =
            requireValue(loadRuntimeError(withMain("const X: Object = (Integer) \"1\"\n")));
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::CastType, SourceLocation{1, 29},
                                     "value cannot be cast to Integer");
    }
}

TEST_CASE("T5-CAST-7 cast precedence values (OQ-2)") {
    SECTION("(String) (i + 1) with i holding 0 is \"1\"") {
        CHECK(holdsStringValue(valueOfT("function t(): String:\n"
                                        "    let i: Integer = 0\n"
                                        "    return (String) (i + 1)\n"),
                               "1"));
    }
    SECTION("(Float) 2 ** 3 is 8.0") {
        CHECK(floatBits(floatOf("(Float) 2 ** 3")) == floatBits(8.0));
    }
}

TEST_CASE("T5-CAST-8 the operand is evaluated exactly once, before the conversion") {
    constexpr std::string_view kWritingOperand = "function g(): Integer:\n"
                                                 "    echo(\"g\")\n"
                                                 "    return 7\n";
    SECTION("a valid conversion") {
        const ProgramRun run = runNoArguments(ProgramRunInput{
            withMain(std::string(kWritingOperand) + returnsString("(String) g()")), "t"});
        CHECK(holdsStringValue(run.value, "7"));
        CHECK(run.output == "g");
    }
    SECTION("an invalid pair: the operand still runs once, then CastType") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module = loadSource(
            context, withMain(std::string(kWritingOperand) + "function t(): Object:\n"
                                                             "    return (Boolean) g()\n"));
        REQUIRE(module != nullptr);
        const RuntimeError error = runtimeErrorOfCall(context, *module, "t");
        // `    return (Boolean) ` is 21 bytes.
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::CastType, SourceLocation{5, 22},
                                     "value cannot be cast to Boolean");
        CHECK(output.bytes() == "g");
    }
}

TEST_CASE("T5-CAST-10 evaluate: (NullObject) x is null for any operand (developer decision)") {
    SECTION("(NullObject) 1 == null and (NullObject) \"a\" == null are true") {
        CHECK(booleanOf("(NullObject) 1 == null"));
        CHECK(booleanOf("(NullObject) \"a\" == null"));
        CHECK(booleanOf("(NullObject) null == null"));
        CHECK(booleanOf("(NullObject) (NullObject) 1.5 == null"));
    }
    SECTION("the result is the context's single null instance") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const auto environment = std::make_shared<Environment>(nullptr);
        const CastExpr expression(SourceLocation{2, 12}, TypeName::Null,
                                  std::make_unique<IntegerLiteral>(SourceLocation{2, 25}, 1));
        const Completion completion = expression.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(completion.value == context.nullObject());
        CHECK(context.evaluationDepth() == 0);
    }
    SECTION("through the pipeline, the returned value is the context's null") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function t(): ?Integer:\n"
                                         "    return (NullObject) \"a\"\n"));
        REQUIRE(module != nullptr);
        CHECK(callNoArguments(context, *module, "t") == context.nullObject());
    }
    SECTION("a side-effecting operand is evaluated exactly once") {
        const ProgramRun run = runNoArguments(ProgramRunInput{
            withMain("function g(): Integer:\n"
                     "    echo(\"g\")\n"
                     "    return 7\n"
                     "function t(): ?Integer:\n"
                     "    return (NullObject) g()\n"),
            "t"});
        REQUIRE(run.value != nullptr);
        CHECK(run.value->objectType() == ObjectType::Null);
        CHECK(run.output == "g");
    }
    SECTION("an operand that raises an error propagates it, and CastType is never raised") {
        const RuntimeError error = runtimeErrorOfT("function t(): ?Integer:\n"
                                                   "    return (NullObject) (Integer) \"a\"\n");
        // `    return (NullObject) (Integer) ` is 34 bytes.
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::CastType, SourceLocation{2, 35},
                                     "value cannot be cast to Integer");
    }
    SECTION("the evaluation-depth guard applies at the (") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const auto environment = std::make_shared<Environment>(nullptr);
        const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards =
            fillEvaluationDepth(context);
        auto log = std::make_shared<std::vector<std::string>>();
        const CastExpr expression(SourceLocation{3, 12}, TypeName::Null,
                                  std::make_unique<RecordingNode>(log, "x", false));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, expression));
        checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{3, 12});
        CHECK(log->empty());
    }
}

TEST_CASE("T5-CAST-11 evaluate: let n: ?Integer = (NullObject) 1 holds null") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = loadSource(context, withMain("function t(): ?Integer:\n"
                                                                        "    let n: ?Integer = "
                                                                        "(NullObject) 1\n"
                                                                        "    return n\n"));
    REQUIRE(module != nullptr);
    CHECK(callNoArguments(context, *module, "t") == context.nullObject());
}

TEST_CASE("T5-MOD-1 the LABEL constant: const LABEL: String = (String) 42 holds \"42\"") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        loadSource(context, withMain("const LABEL: String = (String) 42\n"));
    REQUIRE(module != nullptr);
    CHECK(holdsStringValue(requireValue(module->environment()->lookup("LABEL")), "42"));
}

TEST_CASE("T5-NEST-3 and T5-NEST-10 evaluate: the deepest accepted prefix runs") {
    SECTION("255 casts before an operand") {
        const std::shared_ptr<Object> value =
            valueOfT("function t(): Integer:\n"
                     "    let x: Integer = 5\n"
                     "    return " +
                     repeatedSource("(Integer) ", 255) + "x\n");
        CHECK(holdsInteger(value, 5));
    }
    SECTION("255 operators alternating (Integer) and -, starting and ending with (Integer)") {
        // 128 casts and 127 negations of 1 give -1.
        const std::shared_ptr<Object> value =
            valueOfT("function t(): Integer:\n"
                     "    let x: Integer = 1\n"
                     "    let r: Integer = " +
                     repeatedSource("(Integer) - ", 127) + "(Integer) x\n" + "    return r\n");
        CHECK(holdsInteger(value, -1));
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 13: comparison evaluation (sections 4.13, 4.17, 5.4, 6.3).
// ---------------------------------------------------------------------------------------------

namespace {

/// How the left operand of a comparison case relates to the right one.
enum class Relation { Less, Equal, Greater };

/// A comparison operator's spelling and its expected result for each Relation.
struct ComparisonSpelling {
    std::string_view spelling;
    bool whenLess;
    bool whenEqual;
    bool whenGreater;
};

/// The four comparison operators of plan 0005 section 4.17 with their truth tables.
constexpr std::array<ComparisonSpelling, 4> kComparisonSpellings{{
    {"<", true, false, false},
    {"<=", true, true, false},
    {">", false, false, true},
    {">=", false, true, true},
}};

/// The expected result of @p spelling for @p relation.
[[nodiscard]] bool expectedComparison(const ComparisonSpelling& spelling, Relation relation) {
    switch (relation) {
    case Relation::Less:
        return spelling.whenLess;
    case Relation::Equal:
        return spelling.whenEqual;
    case Relation::Greater:
        return spelling.whenGreater;
    }
    return false;
}

/// One operand pair of T5-CMP-1, written as source literals.
struct ComparisonPair {
    std::string left;
    std::string right;
    Relation relation;
};

/// One literal case of T5-CMP-2: `left op right` is @p expected.
struct ExactComparisonCase {
    std::string_view left;
    std::string_view op;
    std::string_view right;
    bool expected;
};

/// The operator that gives the same result as @p op when its operands are swapped.
[[nodiscard]] std::string_view mirroredComparison(std::string_view op) {
    if (op == "<") {
        return ">";
    }
    if (op == "<=") {
        return ">=";
    }
    if (op == ">") {
        return "<";
    }
    REQUIRE(op == ">=");
    return "<=";
}

} // namespace

TEST_CASE("T5-CMP-1 every comparison operator on every operand class pair") {
    const std::string min(kInt64Min);
    const std::string max(kInt64Max);
    const std::string dblMax = dblMaxLiteral();
    const std::string dblMin = "-" + dblMax;
    const std::vector<ComparisonPair> pairs = {
        // Integer / Integer
        {"1", "2", Relation::Less},
        {"2", "2", Relation::Equal},
        {"3", "2", Relation::Greater},
        {"-1", "0", Relation::Less},
        {min, max, Relation::Less},
        {min, min, Relation::Equal},
        {max, max, Relation::Equal},
        {max, min, Relation::Greater},
        {min, "0", Relation::Less},
        // Float / Float
        {"1.5", "2.5", Relation::Less},
        {"2.5", "2.5", Relation::Equal},
        {"-1.5", "-2.5", Relation::Greater},
        {"0.0", "-0.5", Relation::Greater},
        {dblMin, dblMax, Relation::Less},
        {dblMax, dblMax, Relation::Equal},
        {dblMin, dblMin, Relation::Equal},
        {dblMax, dblMin, Relation::Greater},
        // Integer / Float
        {"1", "1.5", Relation::Less},
        {"2", "2.0", Relation::Equal},
        {"0", "0.0", Relation::Equal},
        {"3", "2.5", Relation::Greater},
        {max, dblMax, Relation::Less},
        {min, dblMin, Relation::Greater},
        {min, dblMax, Relation::Less},
        {max, dblMin, Relation::Greater},
        // Float / Integer
        {"1.5", "2", Relation::Less},
        {"2.0", "2", Relation::Equal},
        {"2.5", "2", Relation::Greater},
        {"-0.5", "0", Relation::Less},
        {dblMin, min, Relation::Less},
        {dblMax, max, Relation::Greater},
        {dblMin, max, Relation::Less},
        {dblMax, min, Relation::Greater},
    };
    for (const ComparisonPair& pair : pairs) {
        for (const ComparisonSpelling& spelling : kComparisonSpellings) {
            const std::string expression =
                pair.left + " " + std::string(spelling.spelling) + " " + pair.right;
            INFO(expression);
            CHECK(booleanOf(expression) == expectedComparison(spelling, pair.relation));
        }
    }
    SECTION("operands from variables and arithmetic") {
        CHECK(booleanOf("1 + 1 < 2 * 2"));
        CHECK_FALSE(booleanOf("7 / 2 > 4"));
        CHECK(booleanOf("7 % 4 >= 3"));
        CHECK(booleanOf("2 ** 3 <= 8.0"));
        std::vector<std::string> writes;
        CHECK(requireBoolean(resultOfT("function t(): Boolean:\n"
                                       "    let i: Integer = 4\n"
                                       "    let n: Integer = 3\n"
                                       "    return i + 1 < n * 2\n",
                                       writes)));
    }
    SECTION("a comparison is a Boolean that equality and conditions accept") {
        CHECK(booleanOf("1 < 2 == true"));
        CHECK(booleanOf("2 < 1 == false"));
        CHECK(booleanOf("1 < 2 != 2 < 1"));
        CHECK(booleanOf("if 1 < 2 then true else false"));
        CHECK(booleanOf("!(2 <= 1)"));
    }
}

TEST_CASE("T5-CMP-2 mixed Integer and Float operands compare by exact value") {
    const auto cases = std::to_array<ExactComparisonCase>({
        {"9007199254740993", ">", "9007199254740992.0", true},
        {"9007199254740993", "<=", "9007199254740992.0", false},
        {"9223372036854775807", "<", "9223372036854775808.0", true},
        {"9223372036854775807", ">=", "9223372036854775808.0", false},
        {"-9223372036854775808", "<=", "-9223372036854775808.0", true},
        {"1", "<=", "1.0", true},
        {"1", ">=", "1.0", true},
        {"1", "<", "1.0", false},
        {"1", ">", "1.0", false},
        {"9223372036854775807", ">", "9223372036854774784.0", true},
        {"9223372036854775807", "<", "9223372036854777856.0", true},
        {"-9223372036854775808", "<", "-9223372036854774784.0", true},
        {"-9223372036854775808", ">", "-9223372036854777856.0", true},
        {"-9223372036854775808", ">=", "-9223372036854775808.0", true},
        {"-9223372036854775808", "<", "-9223372036854775808.0", false},
        {"2", "<", "2.5", true},
        {"-2", ">", "-2.5", true},
        {"0", "<", "0.5", true},
        {"0", ">", "-0.5", true},
    });
    for (const ExactComparisonCase& exactCase : cases) {
        const std::string expression = std::string(exactCase.left) + " " +
                                       std::string(exactCase.op) + " " +
                                       std::string(exactCase.right);
        const std::string swapped = std::string(exactCase.right) + " " +
                                    std::string(mirroredComparison(exactCase.op)) + " " +
                                    std::string(exactCase.left);
        INFO(expression << " and " << swapped);
        CHECK(booleanOf(expression) == exactCase.expected);
        CHECK(booleanOf(swapped) == exactCase.expected);
    }
    SECTION("1 <= 1.0 is true while 1 == 1.0 stays false") {
        CHECK(booleanOf("1 <= 1.0"));
        CHECK_FALSE(booleanOf("1 == 1.0"));
    }
}

TEST_CASE("T5-CMP-3 a runtime-checked comparison operand of the wrong class is OperandType") {
    struct OperandCase {
        std::string_view value;
        std::string_view expression;
        std::size_t column;
    };
    // Line 2 holds `o`; the expression is on line 3 at column 12.
    const auto cases = std::to_array<OperandCase>({
        {"\"a\"", "o < 1", 12},
        {"\"a\"", "1 < o", 16},
        {"\"a\"", "o <= 1.5", 12},
        {"\"a\"", "1.5 >= o", 19},
        {"\"a\"", "o > o", 12},
        {"true", "1 > o", 16},
        {"true", "o >= 1", 12},
    });
    for (const OperandCase& operandCase : cases) {
        INFO("o = " << operandCase.value << "; " << operandCase.expression);
        checkRuntimeErrorWithMessage(
            runtimeErrorOfT("function t(): Object:\n    let o: Object = " +
                            std::string(operandCase.value) + "\n    return " +
                            std::string(operandCase.expression) + "\n"),
            RuntimeErrorKind::OperandType, SourceLocation{3, operandCase.column},
            kOperandTypeMessage);
    }
    SECTION("with o holding 1 or 1.5, the comparison runs") {
        std::vector<std::string> writes;
        CHECK(requireBoolean(
            resultOfT("function t(): Boolean:\n    let o: Object = 1\n    return o < 2\n",
                      writes)));
        CHECK(requireBoolean(
            resultOfT("function t(): Boolean:\n    let o: Object = 1.5\n    return 1 <= o\n",
                      writes)));
        CHECK_FALSE(requireBoolean(
            resultOfT("function t(): Boolean:\n    let o: Object = 1.5\n    return o > 2\n",
                      writes)));
    }
}

TEST_CASE("T5-CMP-4 the left comparison operand is evaluated and checked before the right") {
    const std::string functions = "function g(): Object:\n"    // 1
                                  "    echo(\"g\")\n"          // 2
                                  "    return 1\n"             // 3
                                  "function h(): Object:\n"    // 4
                                  "    echo(\"h\")\n"          // 5
                                  "    return 2\n";            // 6
    SECTION("g() < h() writes gh and is true") {
        std::vector<std::string> writes;
        CHECK(requireBoolean(
            resultOfT(functions + "function t(): Boolean:\n    return g() < h()\n", writes)));
        CHECK(writes == std::vector<std::string>{"g", "h"});
    }
    SECTION("h() >= g() writes hg and is true") {
        std::vector<std::string> writes;
        CHECK(requireBoolean(
            resultOfT(functions + "function t(): Boolean:\n    return h() >= g()\n", writes)));
        CHECK(writes == std::vector<std::string>{"h", "g"});
    }
    SECTION("a failing left operand stops before the right operand is evaluated") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function s(): Object:\n"     // 1
                                         "    return \"a\"\n"          // 2
                                         "function h(): Object:\n"     // 3
                                         "    echo(\"h\")\n"           // 4
                                         "    return 1\n"              // 5
                                         "function t(): Object:\n"     // 6
                                         "    return s() < h()\n"));   // 7
        checkRuntimeErrorWithMessage(runtimeErrorOfCall(context, *module, "t"),
                                     RuntimeErrorKind::OperandType, SourceLocation{7, 12},
                                     kOperandTypeMessage);
        CHECK(output.writes().empty());
    }
    SECTION("a failing right operand is reported after both operands are evaluated") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function g(): Object:\n"     // 1
                                         "    echo(\"g\")\n"           // 2
                                         "    return 1\n"              // 3
                                         "function s(): Object:\n"     // 4
                                         "    echo(\"s\")\n"           // 5
                                         "    return \"a\"\n"          // 6
                                         "function t(): Object:\n"     // 7
                                         "    return g() > s()\n"));   // 8
        checkRuntimeErrorWithMessage(runtimeErrorOfCall(context, *module, "t"),
                                     RuntimeErrorKind::OperandType, SourceLocation{8, 18},
                                     kOperandTypeMessage);
        CHECK(output.writes() == std::vector<std::string>{"g", "s"});
    }
}

TEST_CASE("Plan 0005 comparison BinaryExpr checks the left operand before evaluating the right") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    auto log = std::make_shared<std::vector<std::string>>();

    SECTION("a String left operand is OperandType at it, and the right is never evaluated") {
        const BinaryExpr less(BinaryOperator::Less, SourceLocation{2, 16},
                              std::make_unique<StringLiteral>(SourceLocation{2, 12}, "a"),
                              std::make_unique<RecordingNode>(log, "right", false));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, less));
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::OperandType, SourceLocation{2, 12},
                                     kOperandTypeMessage);
        CHECK(log->empty());
    }
    SECTION("a failing left operand propagates, and the right is never evaluated") {
        const BinaryExpr greater(BinaryOperator::Greater, SourceLocation{},
                                 std::make_unique<RecordingNode>(log, "left", true),
                                 std::make_unique<RecordingNode>(log, "right", false));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, greater));
        CHECK(error.kind() == RuntimeErrorKind::ArgumentType);
        CHECK(*log == std::vector<std::string>{"left"});
    }
    SECTION("a String right operand is OperandType at it, after both are evaluated") {
        const BinaryExpr lessEqual(BinaryOperator::LessEqual, SourceLocation{2, 14},
                                   std::make_unique<RecordingNode>(log, "left", false),
                                   std::make_unique<StringLiteral>(SourceLocation{2, 17}, "b"));
        const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, lessEqual));
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::OperandType, SourceLocation{2, 17},
                                     kOperandTypeMessage);
        CHECK(*log == std::vector<std::string>{"left"});
    }
    SECTION("each operator gives a Boolean and evaluates both operands once, left first") {
        struct OperatorCase {
            BinaryOperator op;
            bool expected; // for 1 op 1
        };
        const auto cases = std::to_array<OperatorCase>({
            {BinaryOperator::Less, false},
            {BinaryOperator::LessEqual, true},
            {BinaryOperator::Greater, false},
            {BinaryOperator::GreaterEqual, true},
        });
        for (const OperatorCase& operatorCase : cases) {
            log->clear();
            const BinaryExpr comparison(operatorCase.op, SourceLocation{},
                                        std::make_unique<RecordingNode>(log, "left", false),
                                        std::make_unique<RecordingNode>(log, "right", false));
            const Completion completion = comparison.evaluate(context, environment);
            CHECK(completion.kind == CompletionKind::Normal);
            CHECK(requireBoolean(completion.value) == operatorCase.expected);
            CHECK(*log == std::vector<std::string>{"left", "right"});
        }
    }
    SECTION("a Boolean or null operand is OperandType at it") {
        const BinaryExpr booleanLeft(BinaryOperator::GreaterEqual, SourceLocation{3, 10},
                                     std::make_unique<BooleanLiteral>(SourceLocation{3, 5}, true),
                                     makeIntegerLiteral(1, SourceLocation{3, 13}));
        checkRuntimeError(requireValue(runtimeErrorFrom(context, environment, booleanLeft)),
                          RuntimeErrorKind::OperandType, SourceLocation{3, 5});
        const BinaryExpr nullRight(BinaryOperator::Less, SourceLocation{3, 7},
                                   makeIntegerLiteral(1, SourceLocation{3, 5}),
                                   std::make_unique<NullLiteral>(SourceLocation{3, 9}));
        checkRuntimeError(requireValue(runtimeErrorFrom(context, environment, nullRight)),
                          RuntimeErrorKind::OperandType, SourceLocation{3, 9});
    }
    SECTION("mixed hand-built operands compare by exact value") {
        const BinaryExpr greater(BinaryOperator::Greater, SourceLocation{},
                                 makeIntegerLiteral(9007199254740993, SourceLocation{}),
                                 std::make_unique<FloatLiteral>(SourceLocation{},
                                                                9007199254740992.0));
        CHECK(requireBoolean(greater.evaluate(context, environment).value));
        const BinaryExpr less(BinaryOperator::Less, SourceLocation{},
                              std::make_unique<FloatLiteral>(SourceLocation{},
                                                             9007199254740992.0),
                              makeIntegerLiteral(9007199254740993, SourceLocation{}));
        CHECK(requireBoolean(less.evaluate(context, environment).value));
    }
    SECTION("a null environment is an InternalError") {
        const BinaryExpr less(BinaryOperator::Less, SourceLocation{}, makeIntegerLiteral(1),
                              makeIntegerLiteral(2));
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, less), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0005 comparison BinaryExpr is bounded by the evaluation-depth guard") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    auto log = std::make_shared<std::vector<std::string>>();
    const BinaryExpr less(BinaryOperator::Less, SourceLocation{4, 9},
                          std::make_unique<RecordingNode>(log, "left", false),
                          std::make_unique<RecordingNode>(log, "right", false));
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, less));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{});
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

TEST_CASE("T5-COND-1 while n < 5: runs the body until the comparison is false") {
    std::vector<std::string> writes;
    CHECK(holdsInteger(resultOfT("function t(): Integer:\n"
                                 "    let n: Integer = 0\n"
                                 "    while n < 5:\n"
                                 "        echo(\"a\")\n"
                                 "        n = n + 1\n"
                                 "    return n\n",
                                 writes),
                       5));
    CHECK(writes == std::vector<std::string>{"a", "a", "a", "a", "a"});
}

TEST_CASE("Plan 0005 module-level comparisons of module constants initialize") {
    SECTION("const BIG: Boolean = LIMIT > 100 holds true") {
        std::vector<std::string> writes;
        CHECK(requireBoolean(resultOfT("const LIMIT: Integer = 200\n"
                                       "const BIG: Boolean = LIMIT > 100\n"
                                       "function t(): Boolean:\n"
                                       "    return BIG\n",
                                       writes)));
    }
    SECTION("mixed module-level comparisons are exact") {
        std::vector<std::string> writes;
        CHECK_FALSE(requireBoolean(resultOfT("const I: Integer = 9007199254740993\n"
                                             "const F: Float = 9007199254740992.0\n"
                                             "const C: Boolean = I <= F\n"
                                             "function t(): Boolean:\n"
                                             "    return C\n",
                                             writes)));
    }
    SECTION("an Object constant holding a String stops loading at the operand") {
        // `const C: Boolean = ` is 19 bytes.
        const RuntimeError error = requireValue(loadRuntimeError(
            "const O: Object = \"a\"\nconst C: Boolean = O < 1\n" +
            std::string(kTrailingMain)));
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::OperandType, SourceLocation{2, 20},
                                     kOperandTypeMessage);
    }
}

// ---------------------------------------------------------------------------------------------
// Plan 0005 task 14: concatenation evaluation (sections 4.13, 4.18, 5.4, 6.2).
// ---------------------------------------------------------------------------------------------

TEST_CASE("T5-CAT-1 . joins the bytes of the left operand and then the right") {
    struct ConcatenationCase {
        std::string_view expression;
        std::string_view expected;
    };
    const auto cases = std::to_array<ConcatenationCase>({
        {"\"a\" . \"b\"", "ab"},
        {"\"\" . \"x\"", "x"},
        {"\"x\" . \"\"", "x"},
        {"\"\" . \"\"", ""},
        {"\"a\" . \"b\" . \"c\"", "abc"},
        {"\"a\" . (\"b\" . \"c\")", "abc"},
        {"\"a\" . \"\\n\"", "a\n"},
        {"(String) 1 . (String) 2", "12"},
    });
    for (const ConcatenationCase& concatenationCase : cases) {
        INFO(concatenationCase.expression);
        CHECK(holdsStringValue(valueOfT(returnsString(concatenationCase.expression)),
                               concatenationCase.expected));
    }
    SECTION("the operands are unchanged, and the result is a new String") {
        std::vector<std::string> writes;
        CHECK(holdsStringValue(resultOfT("function t(): String:\n"
                                         "    let a: String = \"a\"\n"
                                         "    let b: String = \"b\"\n"
                                         "    let c: String = a . b\n"
                                         "    echo(a)\n"
                                         "    echo(b)\n"
                                         "    return c\n",
                                         writes),
                               "ab"));
        CHECK(writes == std::vector<std::string>{"a", "b"});
    }
    SECTION("Object operands holding Strings concatenate") {
        std::vector<std::string> writes;
        CHECK(holdsStringValue(resultOfT("function t(): String:\n"
                                         "    let o: Object = \"x\"\n"
                                         "    return o . o . \"y\"\n",
                                         writes),
                               "xxy"));
    }
}

TEST_CASE("T5-CAT-2 an Object operand holding an Integer is OperandType at the operand") {
    struct OperandCase {
        std::string_view value;
        std::string_view expression;
        std::size_t column;
    };
    // Line 2 holds `o`; the expression is on line 3 at column 12.
    const auto cases = std::to_array<OperandCase>({
        {"1", "o . \"a\"", 12},
        {"1", "\"a\" . o", 18},
        {"1.5", "o . \"a\"", 12},
        {"true", "\"a\" . o", 18},
        {"1", "o . o", 12},
    });
    for (const OperandCase& operandCase : cases) {
        INFO("o = " << operandCase.value << "; " << operandCase.expression);
        checkRuntimeErrorWithMessage(
            runtimeErrorOfT("function t(): Object:\n    let o: Object = " +
                            std::string(operandCase.value) + "\n    return " +
                            std::string(operandCase.expression) + "\n"),
            RuntimeErrorKind::OperandType, SourceLocation{3, operandCase.column},
            kOperandTypeMessage);
    }
}

TEST_CASE("Plan 0005 the left . operand is evaluated and checked before the right") {
    SECTION("g() . h() writes gh") {
        std::vector<std::string> writes;
        CHECK(holdsStringValue(resultOfT("function g(): Object:\n"
                                         "    echo(\"g\")\n"
                                         "    return \"1\"\n"
                                         "function h(): Object:\n"
                                         "    echo(\"h\")\n"
                                         "    return \"2\"\n"
                                         "function t(): String:\n"
                                         "    return g() . h()\n",
                                         writes),
                               "12"));
        CHECK(writes == std::vector<std::string>{"g", "h"});
    }
    SECTION("a failing left operand stops before the right operand is evaluated") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function n(): Object:\n"     // 1
                                         "    return 1\n"              // 2
                                         "function h(): Object:\n"     // 3
                                         "    echo(\"h\")\n"           // 4
                                         "    return \"b\"\n"          // 5
                                         "function t(): Object:\n"     // 6
                                         "    return n() . h()\n"));   // 7
        checkRuntimeErrorWithMessage(runtimeErrorOfCall(context, *module, "t"),
                                     RuntimeErrorKind::OperandType, SourceLocation{7, 12},
                                     kOperandTypeMessage);
        CHECK(output.writes().empty());
    }
    SECTION("a failing right operand is reported after both operands are evaluated") {
        const CapturingOutput output;
        ExecutionContext context(output.writer());
        const std::unique_ptr<Module> module =
            loadSource(context, withMain("function g(): Object:\n"     // 1
                                         "    echo(\"g\")\n"           // 2
                                         "    return \"a\"\n"          // 3
                                         "function n(): Object:\n"     // 4
                                         "    echo(\"n\")\n"           // 5
                                         "    return 1\n"              // 6
                                         "function t(): Object:\n"     // 7
                                         "    return g() . n()\n"));   // 8
        checkRuntimeErrorWithMessage(runtimeErrorOfCall(context, *module, "t"),
                                     RuntimeErrorKind::OperandType, SourceLocation{8, 18},
                                     kOperandTypeMessage);
        CHECK(output.writes() == std::vector<std::string>{"g", "n"});
    }
}

TEST_CASE(
    "Plan 0005 concatenation BinaryExpr checks the left operand before evaluating the right") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    auto log = std::make_shared<std::vector<std::string>>();

    SECTION("an Integer left operand is OperandType, and the right is never evaluated") {
        const BinaryExpr concatenation(BinaryOperator::Concatenate, SourceLocation{2, 14},
                                       std::make_unique<RecordingNode>(log, "left", false),
                                       std::make_unique<RecordingNode>(log, "right", false));
        const RuntimeError error =
            requireValue(runtimeErrorFrom(context, environment, concatenation));
        CHECK(error.kind() == RuntimeErrorKind::OperandType);
        CHECK(std::string_view(error.what()) == kOperandTypeMessage);
        CHECK(*log == std::vector<std::string>{"left"});
    }
    SECTION("a failing left operand propagates, and the right is never evaluated") {
        const BinaryExpr concatenation(BinaryOperator::Concatenate, SourceLocation{},
                                       std::make_unique<RecordingNode>(log, "left", true),
                                       std::make_unique<RecordingNode>(log, "right", false));
        const RuntimeError error =
            requireValue(runtimeErrorFrom(context, environment, concatenation));
        CHECK(error.kind() == RuntimeErrorKind::ArgumentType);
        CHECK(*log == std::vector<std::string>{"left"});
    }
    SECTION("an Integer right operand is OperandType, after it is evaluated") {
        const BinaryExpr concatenation(BinaryOperator::Concatenate, SourceLocation{2, 16},
                                       std::make_unique<StringLiteral>(SourceLocation{2, 12}, "a"),
                                       std::make_unique<RecordingNode>(log, "right", false));
        const RuntimeError error =
            requireValue(runtimeErrorFrom(context, environment, concatenation));
        CHECK(error.kind() == RuntimeErrorKind::OperandType);
        CHECK(*log == std::vector<std::string>{"right"});
    }
    SECTION("a Boolean or null operand is OperandType at it") {
        const BinaryExpr booleanLeft(BinaryOperator::Concatenate, SourceLocation{3, 10},
                                     std::make_unique<BooleanLiteral>(SourceLocation{3, 5}, true),
                                     std::make_unique<StringLiteral>(SourceLocation{3, 12}, "a"));
        checkRuntimeError(requireValue(runtimeErrorFrom(context, environment, booleanLeft)),
                          RuntimeErrorKind::OperandType, SourceLocation{3, 5});
        const BinaryExpr nullRight(BinaryOperator::Concatenate, SourceLocation{3, 9},
                                   std::make_unique<StringLiteral>(SourceLocation{3, 5}, "a"),
                                   std::make_unique<NullLiteral>(SourceLocation{3, 11}));
        checkRuntimeError(requireValue(runtimeErrorFrom(context, environment, nullRight)),
                          RuntimeErrorKind::OperandType, SourceLocation{3, 11});
    }
    SECTION("two String operands give a new String with both operands' bytes") {
        const BinaryExpr concatenation(BinaryOperator::Concatenate, SourceLocation{},
                                       std::make_unique<StringLiteral>(SourceLocation{}, "ab"),
                                       std::make_unique<StringLiteral>(SourceLocation{}, "cd"));
        const Completion completion = concatenation.evaluate(context, environment);
        CHECK(completion.kind == CompletionKind::Normal);
        CHECK(holdsStringValue(completion.value, "abcd"));
    }
    SECTION("a null environment is an InternalError") {
        const BinaryExpr concatenation(BinaryOperator::Concatenate, SourceLocation{},
                                       std::make_unique<StringLiteral>(SourceLocation{}, "a"),
                                       std::make_unique<StringLiteral>(SourceLocation{}, "b"));
        CHECK_THROWS_AS(evaluateAndDiscard(context, nullptr, concatenation), InternalError);
    }
    CHECK(context.evaluationDepth() == 0);
}

TEST_CASE("Plan 0005 concatenation BinaryExpr is bounded by the evaluation-depth guard") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::vector<std::unique_ptr<EvaluationDepthGuard>> guards = fillEvaluationDepth(context);
    auto log = std::make_shared<std::vector<std::string>>();
    const BinaryExpr concatenation(BinaryOperator::Concatenate, SourceLocation{4, 9},
                                   std::make_unique<RecordingNode>(log, "left", false),
                                   std::make_unique<RecordingNode>(log, "right", false));
    const RuntimeError error = requireValue(runtimeErrorFrom(context, environment, concatenation));
    checkRuntimeError(error, RuntimeErrorKind::EvaluationDepthExceeded, SourceLocation{});
    CHECK(log->empty());
    CHECK(context.evaluationDepth() == ExecutionContext::kMaxEvalDepth);
}

TEST_CASE("T5-NEST-7 evaluate: the deepest accepted . chain gives 256 bytes") {
    // `return "a"` and 255 ` . "a"` at block level 1: block level plus height is 256.
    const std::shared_ptr<Object> value =
        valueOfT(returnsString("\"a\"" + repeatedSource(" . \"a\"", 255)));
    CHECK(holdsStringValue(value, std::string(256, 'a')));
}

TEST_CASE("T5-MOD-2 module-level . of literals and module constants initializes") {
    SECTION("const GREETING: String = \"Hello, \" . \"world\" holds \"Hello, world\"") {
        std::vector<std::string> writes;
        CHECK(holdsStringValue(resultOfT("const LIMIT: Integer = 200\n"
                                         "const GREETING: String = \"Hello, \" . \"world\"\n"
                                         "const BIG: Boolean = LIMIT > 100\n"
                                         "function t(): String:\n"
                                         "    echo(GREETING)\n"
                                         "    return GREETING\n",
                                         writes),
                               "Hello, world"));
        CHECK(writes == std::vector<std::string>{"Hello, world"});
    }
    SECTION("module constants as . operands") {
        std::vector<std::string> writes;
        CHECK(holdsStringValue(resultOfT("const A: String = \"x\"\n"
                                         "const B: String = A . A . (String) 1\n"
                                         "function t(): String:\n"
                                         "    return B\n",
                                         writes),
                               "xx1"));
    }
    SECTION("an Object constant holding an Integer stops loading at the operand") {
        // `const C: String = ` is 18 bytes.
        const RuntimeError error = requireValue(loadRuntimeError(
            "const O: Object = 1\nconst C: String = O . \"a\"\n" + std::string(kTrailingMain)));
        checkRuntimeErrorWithMessage(error, RuntimeErrorKind::OperandType, SourceLocation{2, 19},
                                     kOperandTypeMessage);
    }
}

} // namespace philios::test
