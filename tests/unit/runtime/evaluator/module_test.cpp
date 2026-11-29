// Unit tests for src/runtime/evaluator/module.hpp (plan 0001 §3.9, D3; T-OWN-1, T-OWN-2, and the
// module part of T-OWN-5, task 7; plan 0002 T-UPD-2, task 2).
//
// Plan 0003 task 9 (§4.5.1, §4.14.2; AD2): T3-ARCH-2, T3-ARCH-3, T3-ARCH-4, T3-ARCH-5,
// T3-ARCH-8, and the module-initialization failures of T3-MOD-6.

#include "runtime/evaluator/module.hpp"
#include "common/errors.hpp"
#include "frontend/ast/ast.hpp"
#include "runtime/environment/environment.hpp"
#include "runtime/evaluator/call.hpp"
#include "runtime/evaluator/completion.hpp"
#include "runtime/evaluator/execution_context.hpp"
#include "runtime/object_model/boolean.hpp"
#include "runtime/object_model/function.hpp"
#include "runtime/object_model/integer.hpp"
#include "runtime/object_model/object.hpp"

#include "support/ast_builders.hpp"
#include "support/capturing_output.hpp"
#include "support/require_value.hpp"
#include "support/source_pipeline.hpp"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace philios::test {
namespace {

static_assert(std::is_nothrow_destructible_v<Module>);
static_assert(noexcept(std::declval<Module&>().release()));
static_assert(!std::is_copy_constructible_v<Module>);
static_assert(!std::is_move_constructible_v<Module>);

constexpr const char* kTwoFunctions = "function f(): Integer:\n    return 1\n"
                                      "function main():\n    return f()\n";

/// Loads @p source and discards the module (for throw checks).
void loadAndDiscard(ExecutionContext& context, std::string source) {
    [[maybe_unused]] const std::unique_ptr<Module> module =
        Module::load(context, std::move(source));
}

} // namespace

TEST_CASE("T-OWN-1 Functions and the module environment expire after Module destruction") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    std::unique_ptr<Module> module = Module::load(context, kTwoFunctions);
    REQUIRE(module != nullptr);
    REQUIRE(module->environment() != nullptr);

    const std::weak_ptr<Environment> environmentObserver = module->environment();
    std::weak_ptr<Object> functionObserver;
    {
        const std::shared_ptr<Object> function = requireValue(module->environment()->lookup("f"));
        CHECK(function->objectType() == ObjectType::Function);
        functionObserver = function;
    }
    CHECK_FALSE(functionObserver.expired());

    module.reset();
    CHECK(functionObserver.expired());
    CHECK(environmentObserver.expired());
}

TEST_CASE("T-OWN-1 Module::release() breaks the cycle and is safe to call twice") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    std::unique_ptr<Module> module = Module::load(context, kTwoFunctions);
    REQUIRE(module != nullptr);
    const std::weak_ptr<Environment> environmentObserver = module->environment();
    std::weak_ptr<Object> functionObserver;
    {
        const std::shared_ptr<Object> function =
            requireValue(module->environment()->lookup("main"));
        functionObserver = function;
    }

    module->release();
    CHECK(functionObserver.expired());
    CHECK(environmentObserver.expired());
    module->release();
    module.reset();
}

TEST_CASE("T-OWN-2 a module that fails to load is not returned") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    SECTION("declaration error") {
        CHECK_THROWS_AS(loadAndDiscard(context, "function main():\n    return nope()\n"),
                        DeclarationError);
    }
    SECTION("syntax error") {
        CHECK_THROWS_AS(loadAndDiscard(context, "function main():\n"), SyntaxError);
    }
    SECTION("lexical error") {
        // Plan 0002 T-UPD-2: `-1` is now a negative literal; `-0` stays a lexical error (D7).
        CHECK_THROWS_AS(loadAndDiscard(context, "function main():\n    return -0\n"),
                        LexicalError);
    }
}

TEST_CASE("T-UPD-2 a module returning a negative literal loads") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module =
        Module::load(context, "function main():\n    return -1\n");
    REQUIRE(module != nullptr);
    CHECK(module->environment()->lookup("main").has_value());
}

TEST_CASE("T-OWN-5 a module environment holding Functions is destroyed cleanly") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    std::unique_ptr<Module> module =
        Module::load(context, "function a(): Integer:\n    return b()\n"
                              "function b(): Integer:\n    return a()\n"
                              "function main():\n    pass\n");
    REQUIRE(module != nullptr);
    module.reset();
    CHECK(module == nullptr);
}

// ---------------------------------------------------------------------------------------------
// Plan 0003 task 9 (§4.5.1, §4.14.2; AD2): T3-ARCH-2, T3-ARCH-3, T3-ARCH-4, T3-ARCH-5, T3-ARCH-8,
// and the module-initialization failures of T3-MOD-6. Runtime-error tests check the kind, class,
// and location; the plan gives no message text for runtime errors.
// ---------------------------------------------------------------------------------------------

namespace {

/// T3-ARCH-8 source: longer than any small-string buffer, so the buffer is heap-allocated.
constexpr const char* kRetainedSource = "function f(value: Integer): Integer:\n" // 1
                                        "    let copy: Integer = value\n"          // 2
                                        "    return copy\n"                        // 3
                                        "function g(): Integer:\n"                 // 4
                                        "    return f(1)\n"                        // 5
                                        "function main():\n"                       // 6
                                        "    return f(1)\n";                       // 7

/// The RuntimeError raised by Module::load of @p source, or no value if none is raised.
[[nodiscard]] std::optional<RuntimeError> runtimeErrorFromLoad(ExecutionContext& context,
                                                               std::string source) {
    try {
        loadAndDiscard(context, std::move(source));
    } catch (const RuntimeError& error) {
        return error;
    }
    return std::nullopt;
}

/// The Function bound to @p name in @p module's environment (an owning copy).
[[nodiscard]] std::shared_ptr<Function> retainFunction(const Module& module,
                                                       std::string_view name) {
    const std::shared_ptr<Object> value = requireValue(module.environment()->lookup(name));
    REQUIRE(value->objectType() == ObjectType::Function);
    return std::static_pointer_cast<Function>(value);
}

/// A call site for @p declaration built the way runMain builds one (an Identifier at the
/// declaration's location), with one argument node per argument.
[[nodiscard]] std::unique_ptr<CallExpr>
callSiteFor(const FunctionDecl& declaration, std::vector<std::unique_ptr<ASTNode>> arguments) {
    return std::make_unique<CallExpr>(
        std::make_unique<Identifier>(declaration.location(), declaration.name()),
        std::move(arguments));
}

/// T3-ARCH-8 steps 2 and 3 on a retained `f` whose module is gone.
void checkRetainedFunctionF(ExecutionContext& context, const std::shared_ptr<Function>& f) {
    const std::shared_ptr<const FunctionDecl> declaration = f->declaration();
    REQUIRE(declaration != nullptr);
    CHECK(declaration->name() == "f");
    REQUIRE(declaration->params().size() == 1);
    REQUIRE(declaration->params()[0] != nullptr);
    CHECK(declaration->params()[0]->name() == "value");
    CHECK(declaration->returnType() ==
          std::optional<DeclaredType>(DeclaredType{TypeName::Integer, false}));

    const std::unique_ptr<CallExpr> callSite =
        callSiteFor(*declaration, argumentList(makeIntegerLiteral(7)));
    std::vector<std::shared_ptr<Object>> arguments;
    arguments.push_back(std::make_shared<Integer>(7));
    const std::shared_ptr<Object> result =
        callFunction(context, f, std::move(arguments), *callSite);
    REQUIRE(result != nullptr);
    REQUIRE(result->objectType() == ObjectType::Integer);
    CHECK(static_cast<const Integer&>(*result).equals(Integer(7)));
}

} // namespace

TEST_CASE("T3-ARCH-2 a retained Function co-owns its declaration after the Module is gone") {
    // The parsed Program: asFunctionDecl shares the item's control block.
    const Program program = parseSource(kTwoFunctions);
    REQUIRE(program.size() == 2);
    const ModuleItem& item = program[0];
    const std::shared_ptr<const FunctionDecl> fromItem = asFunctionDecl(item);
    REQUIRE(fromItem != nullptr);
    CHECK(static_cast<const void*>(fromItem.get()) == static_cast<const void*>(item.get()));
    CHECK_FALSE(fromItem.owner_before(item));
    CHECK_FALSE(item.owner_before(fromItem));

    // After Module::load, the Function bound to `f` keeps its declaration alive.
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    std::unique_ptr<Module> module = Module::load(context, kTwoFunctions);
    REQUIRE(module != nullptr);
    std::shared_ptr<Function> f = retainFunction(*module, "f");
    REQUIRE(f->declaration() != nullptr);
    CHECK(f->declaration()->name() == "f");
    const std::weak_ptr<const FunctionDecl> declarationObserver = f->declaration();

    module.reset();
    CHECK_FALSE(declarationObserver.expired());
    REQUIRE(f->declaration() != nullptr);
    CHECK(f->declaration()->name() == "f");

    f.reset();
    CHECK(declarationObserver.expired());
}

TEST_CASE("T3-ARCH-3 module-level constants and symbols are released with the Module") {
    constexpr const char* kSource = "const a: Integer = 1\n"
                                    "symbol s\n"
                                    "const t: Symbol = s\n"
                                    "function ping(): Integer:\n"
                                    "    return pong()\n"
                                    "function pong(): Integer:\n"
                                    "    return ping()\n"
                                    "function main():\n"
                                    "    pass\n";
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    std::unique_ptr<Module> module = Module::load(context, kSource);
    REQUIRE(module != nullptr);

    const std::weak_ptr<Environment> environmentObserver = module->environment();
    std::weak_ptr<Object> functionObserver;
    std::weak_ptr<Object> symbolObserver;
    std::weak_ptr<Object> constantObserver;
    std::weak_ptr<const FunctionDecl> declarationObserver;
    {
        const std::shared_ptr<Function> ping = retainFunction(*module, "ping");
        functionObserver = ping;
        declarationObserver = ping->declaration();
        const std::shared_ptr<Object> symbol = requireValue(module->environment()->lookup("s"));
        CHECK(symbol->objectType() == ObjectType::Symbol);
        CHECK(requireValue(module->environment()->lookup("t")) == symbol);
        symbolObserver = symbol;
        constantObserver = requireValue(module->environment()->lookup("a"));
    }
    CHECK_FALSE(functionObserver.expired());
    CHECK_FALSE(symbolObserver.expired());
    CHECK_FALSE(declarationObserver.expired());

    SECTION("module.reset()") {
        module.reset();
    }
    SECTION("module->release(), twice") {
        module->release();
        CHECK(module->environment() == nullptr);
        module->release();
    }
    CHECK(environmentObserver.expired());
    CHECK(functionObserver.expired());
    CHECK(symbolObserver.expired());
    CHECK(constantObserver.expired());
    CHECK(declarationObserver.expired());
}

TEST_CASE("T3-ARCH-4 and T3-MOD-6 a failing module-level initializer fails the load") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());

    SECTION("!o with o: Object holding 1 is OperandType at o") {
        const RuntimeError error =
            requireValue(runtimeErrorFromLoad(context, "const o: Object = 1\n"       // 1
                                                       "const b: Boolean = !o\n"    // 2
                                                       "function main():\n"        // 3
                                                       "    echo(\"M\")\n"));      // 4
        CHECK(error.kind() == RuntimeErrorKind::OperandType);
        CHECK(error.errorClass() == ErrorClass::Runtime);
        CHECK(error.location() == SourceLocation{2, 21});
    }
    SECTION("const i: Integer = o with o holding \"a\" is AssignmentType at o") {
        const RuntimeError error =
            requireValue(runtimeErrorFromLoad(context, "const o: Object = \"a\"\n"   // 1
                                                       "const i: Integer = o\n"     // 2
                                                       "function main():\n"        // 3
                                                       "    echo(\"M\")\n"));      // 4
        CHECK(error.kind() == RuntimeErrorKind::AssignmentType);
        CHECK(error.errorClass() == ErrorClass::Runtime);
        CHECK(error.location() == SourceLocation{2, 20});
    }
    // `main` never runs, so nothing is written.
    CHECK(output.callCount() == 0);
}

TEST_CASE("T3-ARCH-5 module-level constants are initialized when Module::load returns") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());
    const std::unique_ptr<Module> module = Module::load(context, "const limit: Integer = 10\n"
                                                                 "const flag: Boolean = !false\n"
                                                                 "const unset: ?String\n"
                                                                 "symbol tag\n"
                                                                 "function main():\n"
                                                                 "    pass\n");
    REQUIRE(module != nullptr);
    const std::shared_ptr<Environment> environment = module->environment();

    SECTION("an Integer constant") {
        const auto identifier = makeIdentifier("limit");
        const Completion completion = identifier->evaluate(context, environment);
        REQUIRE(completion.value != nullptr);
        REQUIRE(completion.value->objectType() == ObjectType::Integer);
        CHECK(static_cast<const Integer&>(*completion.value).equals(Integer(10)));
        const BindingInfo info = requireValue(environment->bindingInfo("limit"));
        CHECK(info.kind == BindingKind::Constant);
        CHECK(info.declaredType ==
              std::optional<DeclaredType>(DeclaredType{TypeName::Integer, false}));
    }
    SECTION("a Boolean constant") {
        const auto identifier = makeIdentifier("flag");
        const Completion completion = identifier->evaluate(context, environment);
        REQUIRE(completion.value != nullptr);
        REQUIRE(completion.value->objectType() == ObjectType::Boolean);
        CHECK(static_cast<const Boolean&>(*completion.value).value());
        const BindingInfo info = requireValue(environment->bindingInfo("flag"));
        CHECK(info.kind == BindingKind::Constant);
        CHECK(info.declaredType ==
              std::optional<DeclaredType>(DeclaredType{TypeName::Boolean, false}));
    }
    SECTION("an unassigned nullable constant stays null (T3-MOD-8)") {
        const auto identifier = makeIdentifier("unset");
        CHECK(identifier->evaluate(context, environment).value == context.nullObject());
        const BindingInfo info = requireValue(environment->bindingInfo("unset"));
        CHECK(info.kind == BindingKind::Constant);
        CHECK(info.declaredType ==
              std::optional<DeclaredType>(DeclaredType{TypeName::String, true}));
    }
    SECTION("a symbol") {
        const auto identifier = makeIdentifier("tag");
        const Completion completion = identifier->evaluate(context, environment);
        REQUIRE(completion.value != nullptr);
        CHECK(completion.value->objectType() == ObjectType::Symbol);
        const BindingInfo info = requireValue(environment->bindingInfo("tag"));
        CHECK(info.kind == BindingKind::Symbol);
        CHECK(info.declaredType ==
              std::optional<DeclaredType>(DeclaredType{TypeName::Symbol, false}));
    }
    SECTION("functions keep BindingKind::Function") {
        const BindingInfo info = requireValue(environment->bindingInfo("main"));
        CHECK(info.kind == BindingKind::Function);
        CHECK_FALSE(info.declaredType.has_value());
    }
    // No script code runs during module initialization (DA1 b).
    CHECK(output.callCount() == 0);
}

TEST_CASE("T3-ARCH-8 a retained Function stays usable after its Module is gone") {
    const CapturingOutput output;
    ExecutionContext context(output.writer());

    SECTION("after module.reset()") {
        std::unique_ptr<Module> module = Module::load(context, kRetainedSource);
        REQUIRE(module != nullptr);
        std::shared_ptr<Function> f = retainFunction(*module, "f");
        std::shared_ptr<Function> g = retainFunction(*module, "g");
        const std::weak_ptr<const FunctionDecl> declarationObserver = f->declaration();
        const std::weak_ptr<Environment> environmentObserver = f->closureEnv();

        module.reset();
        checkRetainedFunctionF(context, f);

        // Step 5: the module environment binds nothing, so `f` in g's body is undefined.
        REQUIRE(g->declaration() != nullptr);
        const std::unique_ptr<CallExpr> gCallSite = callSiteFor(*g->declaration(), {});
        try {
            [[maybe_unused]] const std::shared_ptr<Object> result =
                callFunction(context, g, {}, *gCallSite);
            FAIL("expected a RuntimeError");
        } catch (const RuntimeError& error) {
            CHECK(error.kind() == RuntimeErrorKind::UndefinedIdentifier);
            CHECK(error.location() == SourceLocation{5, 12});
        }

        // Step 6.
        f.reset();
        g.reset();
        CHECK(declarationObserver.expired());
        CHECK(environmentObserver.expired());
    }
    SECTION("after module->release()") {
        std::unique_ptr<Module> module = Module::load(context, kRetainedSource);
        REQUIRE(module != nullptr);
        std::shared_ptr<Function> f = retainFunction(*module, "f");
        const std::weak_ptr<const FunctionDecl> declarationObserver = f->declaration();
        const std::weak_ptr<Environment> environmentObserver = f->closureEnv();

        module->release();
        checkRetainedFunctionF(context, f);

        f.reset();
        CHECK(declarationObserver.expired());
        CHECK(environmentObserver.expired());
    }
}

} // namespace philios::test
