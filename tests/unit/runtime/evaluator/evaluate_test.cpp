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

#include "common/errors.hpp"
#include "frontend/ast/ast.hpp"
#include "runtime/environment/environment.hpp"
#include "runtime/evaluator/completion.hpp"
#include "runtime/evaluator/execution_context.hpp"
#include "runtime/evaluator/interpreter.hpp"
#include "runtime/evaluator/module.hpp"
#include "runtime/object_model/boolean.hpp"
#include "runtime/object_model/integer.hpp"
#include "runtime/object_model/object.hpp"
#include "runtime/object_model/string_object.hpp"
#include "runtime/object_model/symbol.hpp"
#include "support/ast_builders.hpp"
#include "support/capturing_output.hpp"

#include "support/require_value.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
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

} // namespace philios::test
