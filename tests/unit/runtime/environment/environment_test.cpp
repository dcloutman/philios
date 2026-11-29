// Unit tests for src/runtime/environment/environment.hpp (plan 0001 §3.6, §3.9, D15, D38;
// T-DECL-9 and the environment parts of T-OWN-4 and T-OWN-5, task 7).
//
// Plan 0003 task 8 (§4.8 step 4, §4.13, §4.14.3, §6.3): binding records (BindingKind,
// BindingInfo, the four-argument define, bindingInfo), assign, T3-CONST-9 (second, environment
// part), and parameter binding through callFunction (DA2).

#include "runtime/environment/environment.hpp"
#include "common/errors.hpp"
#include "frontend/ast/ast.hpp"
#include "runtime/evaluator/call.hpp"
#include "runtime/evaluator/completion.hpp"
#include "runtime/evaluator/execution_context.hpp"
#include "runtime/object_model/function.hpp"
#include "runtime/object_model/integer.hpp"
#include "runtime/object_model/null_object.hpp"
#include "runtime/object_model/object.hpp"
#include "runtime/object_model/symbol.hpp"

#include "support/ast_builders.hpp"
#include "support/capturing_output.hpp"
#include "support/require_value.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace philios::test {
namespace {

static_assert(std::is_nothrow_destructible_v<Environment>);
static_assert(noexcept(std::declval<Environment&>().releaseBindings()));

// Plan 0003 §4.14.3: the binding-record interface.
static_assert(std::is_same_v<decltype(std::declval<const Environment&>().bindingInfo("x")),
                             std::optional<BindingInfo>>);
static_assert(std::is_same_v<decltype(&Environment::assign),
                             void (Environment::*)(std::string_view, std::shared_ptr<Object>,
                                                   SourceLocation)>);
static_assert(std::is_same_v<decltype(BindingInfo::declaredType), std::optional<DeclaredType>>);

/// Checks that bindingInfo(@p name) on @p environment is @p kind with @p declaredType.
void checkBindingInfo(const Environment& environment, std::string_view name, BindingKind kind,
                      const std::optional<DeclaredType>& declaredType) {
    const BindingInfo info = requireValue(environment.bindingInfo(name));
    CHECK(info.kind == kind);
    CHECK(info.declaredType == declaredType);
}

/// The RuntimeError raised by assign, or no value if none is raised.
[[nodiscard]] std::optional<RuntimeError> runtimeErrorFromAssign(Environment& environment,
                                                                 std::string_view name,
                                                                 std::shared_ptr<Object> value,
                                                                 SourceLocation targetLocation) {
    try {
        environment.assign(name, std::move(value), targetLocation);
    } catch (const RuntimeError& error) {
        return error;
    }
    return std::nullopt;
}

/// DA2: a test-only statement that records bindingInfo for each name in the environment it is
/// evaluated in (the call environment, when it is a function body statement), then completes
/// Normal with the context's NullObject.
class BindingProbe final : public ASTNode {
public:
    BindingProbe(std::vector<std::string> names,
                 std::shared_ptr<std::vector<std::optional<BindingInfo>>> seen)
        : ASTNode(SourceLocation{}), names_(std::move(names)), seen_(std::move(seen)) {}

    [[nodiscard]] NodeKind kind() const noexcept override { return NodeKind::PassStmt; }

    [[nodiscard]] Completion evaluate(ExecutionContext& context,
                                      const std::shared_ptr<Environment>& environment)
        const override {
        for (const std::string& name : names_) {
            seen_->push_back(environment->bindingInfo(name));
        }
        return Completion{CompletionKind::Normal, context.nullObject()};
    }

    void detachChildren(std::unique_ptr<ASTNode>& /*worklistHead*/) noexcept override {}

private:
    std::vector<std::string> names_;
    std::shared_ptr<std::vector<std::optional<BindingInfo>>> seen_;
};

} // namespace

TEST_CASE("Environment define and lookup return an owning copy of the bound value") {
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::shared_ptr<Object> value = std::make_shared<Integer>(1);
    environment->define("x", value);
    const std::shared_ptr<Object> found = requireValue(environment->lookup("x"));
    CHECK(found == value);
    CHECK_FALSE(environment->lookup("y").has_value());
}

TEST_CASE("T-DECL-9 a local binding is consulted before the module binding") {
    const auto moduleEnvironment = std::make_shared<Environment>(nullptr);
    const std::shared_ptr<Object> moduleValue = std::make_shared<Integer>(1);
    const std::shared_ptr<Object> localValue = std::make_shared<Integer>(2);
    const std::shared_ptr<Object> onlyInModule = std::make_shared<Integer>(3);
    moduleEnvironment->define("x", moduleValue);
    moduleEnvironment->define("m", onlyInModule);

    const auto localEnvironment = std::make_shared<Environment>(moduleEnvironment);
    localEnvironment->define("x", localValue);

    const std::shared_ptr<Object> x = requireValue(localEnvironment->lookup("x"));
    CHECK(x == localValue);
    const std::shared_ptr<Object> m = requireValue(localEnvironment->lookup("m"));
    CHECK(m == onlyInModule);
    CHECK_FALSE(localEnvironment->lookup("absent").has_value());
}

TEST_CASE("releaseBindings removes every binding and is safe to call twice") {
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::weak_ptr<Object> observer = [&environment] {
        const std::shared_ptr<Object> value = std::make_shared<Integer>(5);
        environment->define("v", value);
        return std::weak_ptr<Object>(value);
    }();
    CHECK_FALSE(observer.expired());
    environment->releaseBindings();
    CHECK(observer.expired());
    CHECK_FALSE(environment->lookup("v").has_value());
    environment->releaseBindings();
}

TEST_CASE("T-OWN-4 a chain of 200,000 environments is released without recursion") {
    constexpr std::size_t kChainLength = 200'000;
    auto environment = std::make_shared<Environment>(nullptr);
    for (std::size_t link = 0; link < kChainLength; ++link) {
        environment = std::make_shared<Environment>(std::move(environment));
    }
    environment.reset();
    CHECK(environment == nullptr);
}

TEST_CASE("Plan 0003 the two-argument define records a Function binding with no declared type") {
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::shared_ptr<Object> value = std::make_shared<Integer>(1);
    environment->define("f", value);
    checkBindingInfo(*environment, "f", BindingKind::Function, std::nullopt);
    CHECK(requireValue(environment->lookup("f")) == value);
}

TEST_CASE("Plan 0003 the four-argument define records each kind and declared type") {
    const auto environment = std::make_shared<Environment>(nullptr);

    SECTION("Parameter, non-nullable") {
        const std::shared_ptr<Object> value = std::make_shared<Integer>(1);
        environment->define("p", value, BindingKind::Parameter,
                            DeclaredType{TypeName::Integer, false});
        checkBindingInfo(*environment, "p", BindingKind::Parameter,
                         DeclaredType{TypeName::Integer, false});
        CHECK(requireValue(environment->lookup("p")) == value);
    }
    SECTION("Parameter, nullable, bound to null") {
        const std::shared_ptr<Object> value = std::make_shared<NullObject>();
        environment->define("p", value, BindingKind::Parameter,
                            DeclaredType{TypeName::String, true});
        checkBindingInfo(*environment, "p", BindingKind::Parameter,
                         DeclaredType{TypeName::String, true});
        CHECK(requireValue(environment->lookup("p")) == value);
    }
    SECTION("Variable") {
        const std::shared_ptr<Object> value = std::make_shared<Integer>(2);
        environment->define("v", value, BindingKind::Variable,
                            DeclaredType{TypeName::Integer, true});
        checkBindingInfo(*environment, "v", BindingKind::Variable,
                         DeclaredType{TypeName::Integer, true});
        CHECK(requireValue(environment->lookup("v")) == value);
    }
    SECTION("Constant, non-nullable") {
        const std::shared_ptr<Object> value = std::make_shared<Integer>(3);
        environment->define("c", value, BindingKind::Constant,
                            DeclaredType{TypeName::Integer, false});
        checkBindingInfo(*environment, "c", BindingKind::Constant,
                         DeclaredType{TypeName::Integer, false});
        CHECK(requireValue(environment->lookup("c")) == value);
    }
    SECTION("Constant, nullable and unassigned (bound to null)") {
        const std::shared_ptr<Object> value = std::make_shared<NullObject>();
        environment->define("c", value, BindingKind::Constant,
                            DeclaredType{TypeName::Object, true});
        checkBindingInfo(*environment, "c", BindingKind::Constant,
                         DeclaredType{TypeName::Object, true});
        CHECK(requireValue(environment->lookup("c")) == value);
    }
    SECTION("Symbol") {
        const std::shared_ptr<Object> value = std::make_shared<Symbol>();
        environment->define("s", value, BindingKind::Symbol, DeclaredType{TypeName::Symbol, false});
        checkBindingInfo(*environment, "s", BindingKind::Symbol,
                         DeclaredType{TypeName::Symbol, false});
        CHECK(requireValue(environment->lookup("s")) == value);
    }
}

TEST_CASE("Plan 0003 bindingInfo searches each enclosing scope like lookup") {
    const auto moduleEnvironment = std::make_shared<Environment>(nullptr);
    moduleEnvironment->define("f", std::make_shared<Integer>(1));
    moduleEnvironment->define("k", std::make_shared<Integer>(2), BindingKind::Constant,
                              DeclaredType{TypeName::Integer, false});
    const auto callEnvironment = std::make_shared<Environment>(moduleEnvironment);
    callEnvironment->define("p", std::make_shared<Integer>(3), BindingKind::Parameter,
                            DeclaredType{TypeName::Integer, true});

    checkBindingInfo(*callEnvironment, "p", BindingKind::Parameter,
                     DeclaredType{TypeName::Integer, true});
    checkBindingInfo(*callEnvironment, "f", BindingKind::Function, std::nullopt);
    checkBindingInfo(*callEnvironment, "k", BindingKind::Constant,
                     DeclaredType{TypeName::Integer, false});
    CHECK_FALSE(moduleEnvironment->bindingInfo("p").has_value());
    CHECK_FALSE(callEnvironment->bindingInfo("absent").has_value());
}

TEST_CASE("Plan 0003 the four-argument define has the preconditions of the two-argument define") {
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::shared_ptr<Object> first = std::make_shared<Integer>(1);

    SECTION("a null value is an InternalError and binds nothing") {
        CHECK_THROWS_AS(environment->define("x", nullptr, BindingKind::Variable,
                                            DeclaredType{TypeName::Integer, false}),
                        InternalError);
        CHECK_FALSE(environment->lookup("x").has_value());
        CHECK_FALSE(environment->bindingInfo("x").has_value());
    }
    SECTION("a duplicate of a four-argument binding is an InternalError; the first is kept") {
        environment->define("x", first, BindingKind::Variable,
                            DeclaredType{TypeName::Integer, false});
        CHECK_THROWS_AS(environment->define("x", std::make_shared<Integer>(2),
                                            BindingKind::Constant,
                                            DeclaredType{TypeName::String, true}),
                        InternalError);
        CHECK_THROWS_AS(environment->define("x", std::make_shared<Integer>(2)), InternalError);
        CHECK(requireValue(environment->lookup("x")) == first);
        checkBindingInfo(*environment, "x", BindingKind::Variable,
                         DeclaredType{TypeName::Integer, false});
    }
    SECTION("a duplicate of a two-argument binding is an InternalError; the first is kept") {
        environment->define("x", first);
        CHECK_THROWS_AS(environment->define("x", std::make_shared<Integer>(2),
                                            BindingKind::Variable,
                                            DeclaredType{TypeName::Integer, false}),
                        InternalError);
        CHECK(requireValue(environment->lookup("x")) == first);
        checkBindingInfo(*environment, "x", BindingKind::Function, std::nullopt);
    }
}

TEST_CASE("Plan 0003 assign replaces the value of Variable, Parameter, and unassigned Constant") {
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::shared_ptr<Object> replacement = std::make_shared<Integer>(9);
    const SourceLocation target{4, 5};

    SECTION("Variable") {
        environment->define("v", std::make_shared<Integer>(1), BindingKind::Variable,
                            DeclaredType{TypeName::Integer, false});
        environment->assign("v", replacement, target);
        CHECK(requireValue(environment->lookup("v")) == replacement);
        checkBindingInfo(*environment, "v", BindingKind::Variable,
                         DeclaredType{TypeName::Integer, false});
    }
    SECTION("Variable, assigned more than once") {
        environment->define("v", std::make_shared<Integer>(1), BindingKind::Variable,
                            DeclaredType{TypeName::Integer, false});
        environment->assign("v", std::make_shared<Integer>(2), target);
        environment->assign("v", replacement, target);
        CHECK(requireValue(environment->lookup("v")) == replacement);
    }
    SECTION("Parameter (DA2)") {
        environment->define("p", std::make_shared<Integer>(1), BindingKind::Parameter,
                            DeclaredType{TypeName::Integer, true});
        environment->assign("p", replacement, target);
        CHECK(requireValue(environment->lookup("p")) == replacement);
        checkBindingInfo(*environment, "p", BindingKind::Parameter,
                         DeclaredType{TypeName::Integer, true});
    }
    SECTION("Constant currently holding null") {
        environment->define("c", std::make_shared<NullObject>(), BindingKind::Constant,
                            DeclaredType{TypeName::Integer, true});
        environment->assign("c", replacement, target);
        CHECK(requireValue(environment->lookup("c")) == replacement);
        checkBindingInfo(*environment, "c", BindingKind::Constant,
                         DeclaredType{TypeName::Integer, true});
    }
    SECTION("a Variable in an enclosing scope (the binding bindingInfo would find)") {
        environment->define("v", std::make_shared<Integer>(1), BindingKind::Variable,
                            DeclaredType{TypeName::Integer, false});
        const auto inner = std::make_shared<Environment>(environment);
        inner->assign("v", replacement, target);
        CHECK(requireValue(environment->lookup("v")) == replacement);
        CHECK(requireValue(inner->lookup("v")) == replacement);
    }
}

TEST_CASE("Plan 0003 assign to a Function, a Symbol, or an unbound name is an InternalError") {
    const auto environment = std::make_shared<Environment>(nullptr);
    const SourceLocation target{2, 5};

    SECTION("Function binding; the value is unchanged") {
        const std::shared_ptr<Object> original = std::make_shared<Integer>(1);
        environment->define("f", original);
        CHECK_THROWS_AS(environment->assign("f", std::make_shared<Integer>(2), target),
                        InternalError);
        CHECK(requireValue(environment->lookup("f")) == original);
    }
    SECTION("Symbol binding; the value is unchanged") {
        const std::shared_ptr<Object> original = std::make_shared<Symbol>();
        environment->define("s", original, BindingKind::Symbol,
                            DeclaredType{TypeName::Symbol, false});
        CHECK_THROWS_AS(environment->assign("s", std::make_shared<Symbol>(), target),
                        InternalError);
        CHECK(requireValue(environment->lookup("s")) == original);
    }
    SECTION("unbound name; nothing is bound") {
        CHECK_THROWS_AS(environment->assign("absent", std::make_shared<Integer>(2), target),
                        InternalError);
        CHECK_FALSE(environment->lookup("absent").has_value());
    }
    SECTION("unbound name in a chain") {
        const auto inner = std::make_shared<Environment>(environment);
        CHECK_THROWS_AS(inner->assign("absent", std::make_shared<Integer>(2), target),
                        InternalError);
    }
}

TEST_CASE("Plan 0003 assign with a null value is an InternalError and stores nothing") {
    const auto environment = std::make_shared<Environment>(nullptr);
    const std::shared_ptr<Object> original = std::make_shared<Integer>(1);
    environment->define("v", original, BindingKind::Variable,
                        DeclaredType{TypeName::Integer, true});
    CHECK_THROWS_AS(environment->assign("v", nullptr, SourceLocation{1, 1}), InternalError);
    CHECK(requireValue(environment->lookup("v")) == original);
}

TEST_CASE("T3-CONST-9 (environment part) the store-time re-check raises ConstantReassignment") {
    const auto environment = std::make_shared<Environment>(nullptr);
    const SourceLocation target{3, 5};

    SECTION("a nullable constant written between the step-1 check and the step-4 store") {
        environment->define("c", std::make_shared<NullObject>(), BindingKind::Constant,
                            DeclaredType{TypeName::Integer, true});
        // Step 1: the constant is unassigned.
        const BindingInfo info = requireValue(environment->bindingInfo("c"));
        REQUIRE(info.kind == BindingKind::Constant);
        REQUIRE(requireValue(environment->lookup("c"))->objectType() == ObjectType::Null);

        // A direct store stands in for a reentrant write by the right-hand side.
        const std::shared_ptr<Object> reentrantValue = std::make_shared<Integer>(5);
        environment->assign("c", reentrantValue, SourceLocation{9, 9});
        REQUIRE(requireValue(environment->lookup("c")) == reentrantValue);

        // Step 4: the store re-checks and stores nothing.
        const RuntimeError error = requireValue(
            runtimeErrorFromAssign(*environment, "c", std::make_shared<Integer>(7), target));
        CHECK(error.kind() == RuntimeErrorKind::ConstantReassignment);
        CHECK(error.errorClass() == ErrorClass::Runtime);
        CHECK(error.location() == target);
        CHECK(requireValue(environment->lookup("c")) == reentrantValue);
        checkBindingInfo(*environment, "c", BindingKind::Constant,
                         DeclaredType{TypeName::Integer, true});
    }
    SECTION("a non-nullable constant always holds a non-null value") {
        const std::shared_ptr<Object> original = std::make_shared<Integer>(1);
        environment->define("k", original, BindingKind::Constant,
                            DeclaredType{TypeName::Integer, false});
        const RuntimeError error = requireValue(
            runtimeErrorFromAssign(*environment, "k", std::make_shared<Integer>(2), target));
        CHECK(error.kind() == RuntimeErrorKind::ConstantReassignment);
        CHECK(error.location() == target);
        CHECK(requireValue(environment->lookup("k")) == original);
    }
}

TEST_CASE("DA2 callFunction binds each parameter as Parameter with its declared type") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());

    const auto seen = std::make_shared<std::vector<std::optional<BindingInfo>>>();
    std::vector<std::unique_ptr<Param>> params;
    params.push_back(std::make_unique<Param>(SourceLocation{1, 12}, "a",
                                             DeclaredType{TypeName::Integer, false}));
    params.push_back(std::make_unique<Param>(SourceLocation{1, 24}, "s",
                                             DeclaredType{TypeName::String, true}));
    params.push_back(std::make_unique<Param>(SourceLocation{1, 36}, "o",
                                             DeclaredType{TypeName::Object, false}));
    std::vector<std::unique_ptr<ASTNode>> statements;
    statements.push_back(std::make_unique<BindingProbe>(
        std::vector<std::string>{"a", "s", "o", "m", "absent"}, seen));
    const auto declaration = std::make_shared<const FunctionDecl>(
        SourceLocation{1, 10}, "f", std::move(params), DeclaredType{TypeName::Null, false},
        std::make_unique<Block>(SourceLocation{2, 5}, std::move(statements)));

    const auto moduleEnvironment = std::make_shared<Environment>(nullptr);
    moduleEnvironment->define("m", std::make_shared<Integer>(0));
    const std::shared_ptr<Object> callee =
        std::make_shared<Function>(declaration, moduleEnvironment);

    const auto callSite =
        makeCall("f", argumentList(makeIntegerLiteral(1),
                                   std::make_unique<NullLiteral>(SourceLocation{}),
                                   makeIntegerLiteral(2)));
    std::vector<std::shared_ptr<Object>> arguments{std::make_shared<Integer>(1),
                                                   context.nullObject(),
                                                   std::make_shared<Integer>(2)};
    const std::shared_ptr<Object> result =
        callFunction(context, callee, std::move(arguments), *callSite);
    CHECK(result == context.nullObject());

    REQUIRE(seen->size() == 5U);
    const BindingInfo a = requireValue((*seen)[0]);
    CHECK(a.kind == BindingKind::Parameter);
    CHECK(a.declaredType == DeclaredType{TypeName::Integer, false});
    const BindingInfo s = requireValue((*seen)[1]);
    CHECK(s.kind == BindingKind::Parameter);
    CHECK(s.declaredType == DeclaredType{TypeName::String, true});
    const BindingInfo o = requireValue((*seen)[2]);
    CHECK(o.kind == BindingKind::Parameter);
    CHECK(o.declaredType == DeclaredType{TypeName::Object, false});
    const BindingInfo m = requireValue((*seen)[3]);
    CHECK(m.kind == BindingKind::Function);
    CHECK_FALSE(m.declaredType.has_value());
    CHECK_FALSE((*seen)[4].has_value());
    // The call environment is private to the call (§4.13).
    CHECK_FALSE(moduleEnvironment->bindingInfo("a").has_value());
}

} // namespace philios::test
