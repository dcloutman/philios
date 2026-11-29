// Every ASTNode::evaluate definition for the concrete nodes declared in
// src/frontend/ast/ast.hpp (plan 0001 §3.9, D45; plan 0002 §3.5, §3.8 for EchoCall and
// TypeofCall).

#include "common/errors.hpp"
#include "frontend/ast/ast.hpp"
#include "runtime/environment/environment.hpp"
#include "runtime/evaluator/call.hpp"
#include "runtime/evaluator/completion.hpp"
#include "runtime/evaluator/execution_context.hpp"
#include "runtime/evaluator/type_check.hpp"
#include "runtime/object_model/boolean.hpp"
#include "runtime/object_model/integer.hpp"
#include "runtime/object_model/object.hpp"
#include "runtime/object_model/string_object.hpp"
#include "runtime/object_model/symbol.hpp"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace philios {

namespace {

// Native stack (plan §5, D24): kMaxEvalDepth bounds the number of nested evaluate() frames, so
// the stack T-SEC-4 needs is that count times the frame size of the evaluate() functions on the
// recursive path (CallExpr, Block, ReturnStmt, ExprStmt). Work that is not live across the nested
// evaluate() call is kept out of those frames: exceptions are built in the helpers below (each
// message std::string would otherwise get its own stack slot, and under AddressSanitizer its own
// redzones, in every nested frame), and CallExpr::evaluate hands callee evaluation and the call
// itself to helpers. Measured in plans/0001-implementation_notes.md (Pass D).

[[noreturn]] void throwInternal(std::string_view message) {
    throw InternalError(std::string(message));
}

[[noreturn]] void throwCallDepthExceeded(const CallExpr& callExpr) {
    throw RuntimeError(RuntimeErrorKind::CallDepthExceeded, callExpr.callee().location(),
                       "call depth exceeded");
}

/// Evaluates the callee identifier of a call to its value.
[[nodiscard]] std::shared_ptr<Object> evaluateCallee(const CallExpr& callExpr,
                                                     ExecutionContext& context,
                                                     const std::shared_ptr<Environment>& environment) {
    const Completion calleeCompletion = callExpr.callee().evaluate(context, environment);
    if (calleeCompletion.kind != CompletionKind::Normal) {
        throwInternal("CallExpr::evaluate: callee completion must be Normal");
    }
    if (calleeCompletion.value == nullptr) {
        throwInternal("CallExpr::evaluate: null callee value");
    }
    return calleeCompletion.value;
}

/// Runs the call sequence on already evaluated operands. Takes rvalue references so that the
/// by-value arguments of callFunction are constructed in this frame, not in CallExpr::evaluate's.
[[nodiscard]] Completion completeCall(ExecutionContext& context,
                                      std::shared_ptr<Object>&& calleeValue,
                                      std::vector<std::shared_ptr<Object>>&& argumentValues,
                                      const CallExpr& callSite) {
    return Completion{CompletionKind::Normal,
                      callFunction(context, std::move(calleeValue), std::move(argumentValues),
                                   callSite)};
}

} // namespace

Completion Identifier::evaluate(ExecutionContext& context,
                                const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throw InternalError("Identifier::evaluate: null environment");
    }

    const std::optional<std::shared_ptr<Object>> value = environment->lookup(name());
    if (!value.has_value()) {
        throw RuntimeError(RuntimeErrorKind::UndefinedIdentifier, location(), "undefined identifier");
    }
    if (*value == nullptr) {
        throw InternalError("Identifier::evaluate: null bound value");
    }

    return Completion{CompletionKind::Normal, *value};
}

Completion IntegerLiteral::evaluate(ExecutionContext& context,
                                    const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throw InternalError("IntegerLiteral::evaluate: null environment");
    }

    return Completion{CompletionKind::Normal, std::make_shared<Integer>(value())};
}

Completion StringLiteral::evaluate(ExecutionContext& context,
                                   const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throw InternalError("StringLiteral::evaluate: null environment");
    }

    return Completion{CompletionKind::Normal, std::make_shared<String>(value())};
}

Completion NullLiteral::evaluate(ExecutionContext& context,
                                 const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throw InternalError("NullLiteral::evaluate: null environment");
    }

    return Completion{CompletionKind::Normal, context.nullObject()};
}

Completion CallExpr::evaluate(ExecutionContext& context,
                              const std::shared_ptr<Environment>& environment) const {
    if (context.callDepth() >= ExecutionContext::kMaxCallDepth &&
        context.evaluationDepth() >= ExecutionContext::kMaxEvalDepth) {
        throwCallDepthExceeded(*this);
    }

    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("CallExpr::evaluate: null environment");
    }

    // Order (§3.7, D6): the callee first, then the arguments left to right, then the call.
    std::shared_ptr<Object> calleeValue = evaluateCallee(*this, context, environment);

    std::vector<std::shared_ptr<Object>> argumentValues;
    argumentValues.reserve(arguments().size());
    for (const std::unique_ptr<ASTNode>& argument : arguments()) {
        if (!argument) {
            throwInternal("CallExpr::evaluate: null argument");
        }

        const Completion argumentCompletion = argument->evaluate(context, environment);
        if (argumentCompletion.kind != CompletionKind::Normal) {
            throwInternal("CallExpr::evaluate: argument completion must be Normal");
        }
        if (argumentCompletion.value == nullptr) {
            throwInternal("CallExpr::evaluate: null argument value");
        }
        argumentValues.push_back(argumentCompletion.value);
    }

    return completeCall(context, std::move(calleeValue), std::move(argumentValues), *this);
}

Completion ExprStmt::evaluate(ExecutionContext& context,
                              const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("ExprStmt::evaluate: null environment");
    }

    [[maybe_unused]] const Completion completion = expression().evaluate(context, environment);
    return Completion{CompletionKind::Normal, context.nullObject()};
}

Completion EchoCall::evaluate(ExecutionContext& context,
                              const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("EchoCall::evaluate: null environment");
    }

    const Completion argumentCompletion = argument().evaluate(context, environment);
    if (argumentCompletion.kind != CompletionKind::Normal) {
        throwInternal("EchoCall::evaluate: argument completion must be Normal");
    }
    if (argumentCompletion.value == nullptr) {
        throwInternal("EchoCall::evaluate: null argument value");
    }

    std::shared_ptr<Object> argumentValue = argumentCompletion.value;
    if (argumentValue->objectType() != ObjectType::String) {
        throw RuntimeError(RuntimeErrorKind::ArgumentType, argument().location(),
                           "argument type does not match parameter type");
    }

    const auto& stringValue = static_cast<const String&>(*argumentValue);
    const std::error_code writeResult = context.writeOutput(stringValue.bytes());
    if (writeResult) {
        throw RuntimeError(RuntimeErrorKind::OutputWrite, location(),
                           "could not write to standard output: " + writeResult.message());
    }

    return Completion{CompletionKind::Normal, context.nullObject()};
}

Completion TypeofCall::evaluate(ExecutionContext& context,
                                const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("TypeofCall::evaluate: null environment");
    }

    const Completion argumentCompletion = argument().evaluate(context, environment);
    if (argumentCompletion.kind != CompletionKind::Normal) {
        throwInternal("TypeofCall::evaluate: argument completion must be Normal");
    }
    if (argumentCompletion.value == nullptr) {
        throwInternal("TypeofCall::evaluate: null argument value");
    }

    std::shared_ptr<Object> argumentValue = argumentCompletion.value;
    return Completion{CompletionKind::Normal,
                      std::make_shared<String>(std::string(scriptTypeName(*argumentValue)))};
}

Completion ReturnStmt::evaluate(ExecutionContext& context,
                                const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("ReturnStmt::evaluate: null environment");
    }

    if (value() == nullptr) {
        return Completion{CompletionKind::Return, context.nullObject(), location()};
    }

    const Completion valueCompletion = value()->evaluate(context, environment);
    if (valueCompletion.kind != CompletionKind::Normal) {
        throwInternal("ReturnStmt::evaluate: return value completion must be Normal");
    }
    if (valueCompletion.value == nullptr) {
        throwInternal("ReturnStmt::evaluate: null return value");
    }
    return Completion{CompletionKind::Return, valueCompletion.value, location()};
}

Completion PassStmt::evaluate(ExecutionContext& context,
                              const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throw InternalError("PassStmt::evaluate: null environment");
    }

    return Completion{CompletionKind::Normal, context.nullObject()};
}

Completion Block::evaluate(ExecutionContext& context,
                           const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("Block::evaluate: null environment");
    }

    for (const std::unique_ptr<ASTNode>& statement : statements()) {
        if (!statement) {
            throwInternal("Block::evaluate: null statement");
        }

        const Completion completion = statement->evaluate(context, environment);
        if (completion.value == nullptr) {
            throwInternal("Block::evaluate: null completion value");
        }
        if (completion.kind == CompletionKind::Return) {
            return completion;
        }
        if (completion.kind != CompletionKind::Normal) {
            throwInternal("Block::evaluate: invalid completion kind");
        }
    }

    return Completion{CompletionKind::Normal, context.nullObject()};
}

Completion Param::evaluate(ExecutionContext& context,
                           const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throw InternalError("Param::evaluate: null environment");
    }

    throw InternalError("Param::evaluate must not be called");
}

Completion FunctionDecl::evaluate(ExecutionContext& context,
                                  const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throw InternalError("FunctionDecl::evaluate: null environment");
    }

    throw InternalError("FunctionDecl::evaluate must not be called");
}

Completion BooleanLiteral::evaluate(ExecutionContext& context,
                                    const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("BooleanLiteral::evaluate: null environment");
    }

    return Completion{CompletionKind::Normal, std::make_shared<Boolean>(value())};
}

Completion UnaryExpr::evaluate(ExecutionContext& context,
                               const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("UnaryExpr::evaluate: null environment");
    }

    const Completion operandCompletion = operand().evaluate(context, environment);
    if (operandCompletion.kind != CompletionKind::Normal) {
        throwInternal("UnaryExpr::evaluate: operand completion must be Normal");
    }
    if (operandCompletion.value == nullptr) {
        throwInternal("UnaryExpr::evaluate: null operand value");
    }

    switch (op()) {
    case UnaryOperator::Not:
        if (operandCompletion.value->objectType() != ObjectType::Boolean) {
            throw RuntimeError(RuntimeErrorKind::OperandType, operand().location(),
                               "operand type does not match operator");
        }
        return Completion{CompletionKind::Normal,
                          std::make_shared<Boolean>(
                              !static_cast<const Boolean&>(*operandCompletion.value).value())};
    }
    throwInternal("UnaryExpr::evaluate: unknown operator");
}

Completion BinaryExpr::evaluate(ExecutionContext& context,
                                const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("BinaryExpr::evaluate: null environment");
    }
    // Owning copy (§6.3): an operand may run code that resets the handle `environment` aliases.
    const std::shared_ptr<Environment> ownedEnvironment = environment;

    const Completion leftCompletion = left().evaluate(context, ownedEnvironment);
    if (leftCompletion.kind != CompletionKind::Normal) {
        throwInternal("BinaryExpr::evaluate: left completion must be Normal");
    }
    if (leftCompletion.value == nullptr) {
        throwInternal("BinaryExpr::evaluate: null left value");
    }

    const Completion rightCompletion = right().evaluate(context, ownedEnvironment);
    if (rightCompletion.kind != CompletionKind::Normal) {
        throwInternal("BinaryExpr::evaluate: right completion must be Normal");
    }
    if (rightCompletion.value == nullptr) {
        throwInternal("BinaryExpr::evaluate: null right value");
    }

    const bool equal = valuesEqual(*leftCompletion.value, *rightCompletion.value);
    switch (op()) {
    case BinaryOperator::Equal:
        return Completion{CompletionKind::Normal, std::make_shared<Boolean>(equal)};
    case BinaryOperator::NotEqual:
        return Completion{CompletionKind::Normal, std::make_shared<Boolean>(!equal)};
    }
    throwInternal("BinaryExpr::evaluate: unknown operator");
}

Completion LetDecl::evaluate(ExecutionContext& context,
                             const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("LetDecl::evaluate: null environment");
    }
    // Owning copy (§6.3): the initializer may run code that resets the handle `environment`
    // aliases.
    const std::shared_ptr<Environment> ownedEnvironment = environment;

    std::shared_ptr<Object> boundValue = context.nullObject();
    if (initializer() != nullptr) {
        const Completion initializerCompletion =
            initializer()->evaluate(context, ownedEnvironment);
        if (initializerCompletion.kind != CompletionKind::Normal) {
            throwInternal("LetDecl::evaluate: initializer completion must be Normal");
        }
        if (initializerCompletion.value == nullptr) {
            throwInternal("LetDecl::evaluate: null initializer value");
        }
        if (!matchesDeclaredType(*initializerCompletion.value, type())) {
            throw RuntimeError(RuntimeErrorKind::AssignmentType, initializer()->location(),
                               "assignment value type does not match target type");
        }
        boundValue = initializerCompletion.value;
    }

    if (boundValue == nullptr) {
        throwInternal("LetDecl::evaluate: null bound value");
    }

    ownedEnvironment->define(name(), boundValue, BindingKind::Variable, type());
    return Completion{CompletionKind::Normal, context.nullObject()};
}

Completion ConstDecl::evaluate(ExecutionContext& context,
                               const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("ConstDecl::evaluate: null environment");
    }
    // Owning copy (§6.3): the initializer may run code that resets the handle `environment`
    // aliases.
    const std::shared_ptr<Environment> ownedEnvironment = environment;

    const ASTNode* initializerNode = initializer();
    std::shared_ptr<Object> boundValue;
    if (type().nullable &&
        (initializerNode == nullptr || initializerNode->kind() == NodeKind::NullLiteral)) {
        boundValue = context.nullObject();
    } else {
        if (initializerNode == nullptr) {
            throwInternal("ConstDecl::evaluate: missing initializer");
        }

        const Completion initializerCompletion =
            initializerNode->evaluate(context, ownedEnvironment);
        if (initializerCompletion.kind != CompletionKind::Normal) {
            throwInternal("ConstDecl::evaluate: initializer completion must be Normal");
        }
        if (initializerCompletion.value == nullptr) {
            throwInternal("ConstDecl::evaluate: null initializer value");
        }

        if (type().nullable && initializerCompletion.value->objectType() == ObjectType::Null) {
            throw RuntimeError(RuntimeErrorKind::ConstantNullWrite, initializerNode->location(),
                               "constant value must not be null");
        }
        if (!matchesDeclaredType(*initializerCompletion.value, type())) {
            throw RuntimeError(RuntimeErrorKind::AssignmentType, initializerNode->location(),
                               "assignment value type does not match target type");
        }
        boundValue = initializerCompletion.value;
    }

    if (boundValue == nullptr) {
        throwInternal("ConstDecl::evaluate: null bound value");
    }

    ownedEnvironment->define(name(), boundValue, BindingKind::Constant, type());
    return Completion{CompletionKind::Normal, context.nullObject()};
}

Completion SymbolDecl::evaluate(ExecutionContext& context,
                                const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("SymbolDecl::evaluate: null environment");
    }

    environment->define(name(), std::make_shared<Symbol>(), BindingKind::Symbol,
                        DeclaredType{TypeName::Symbol, false});
    return Completion{CompletionKind::Normal, context.nullObject()};
}

Completion AssignStmt::evaluate(ExecutionContext& context,
                                const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("AssignStmt::evaluate: null environment");
    }
    // Owning copy of the target environment, held from step 1 to step 4 (§6.3): the right-hand
    // side may run code that resets the handle `environment` aliases.
    const std::shared_ptr<Environment> ownedEnvironment = environment;

    const std::optional<BindingInfo> info = ownedEnvironment->bindingInfo(name());
    if (!info.has_value()) {
        throwInternal("AssignStmt::evaluate: unbound target");
    }
    if (info->kind == BindingKind::Function || info->kind == BindingKind::Symbol) {
        throwInternal("AssignStmt::evaluate: target is not assignable");
    }
    if (!info->declaredType.has_value()) {
        throwInternal("AssignStmt::evaluate: assignable target has no declared type");
    }

    if (info->kind == BindingKind::Constant) {
        const std::optional<std::shared_ptr<Object>> currentValue =
            ownedEnvironment->lookup(name());
        if (!currentValue.has_value()) {
            throwInternal("AssignStmt::evaluate: missing constant target binding");
        }
        if (*currentValue == nullptr) {
            throwInternal("AssignStmt::evaluate: null current target value");
        }
        if ((*currentValue)->objectType() != ObjectType::Null) {
            throw RuntimeError(RuntimeErrorKind::ConstantReassignment, location(),
                               "cannot assign to constant");
        }
    }

    const Completion valueCompletion = value().evaluate(context, ownedEnvironment);
    if (valueCompletion.kind != CompletionKind::Normal) {
        throwInternal("AssignStmt::evaluate: right-hand side completion must be Normal");
    }
    if (valueCompletion.value == nullptr) {
        throwInternal("AssignStmt::evaluate: null right-hand side value");
    }

    if (info->kind == BindingKind::Constant &&
        valueCompletion.value->objectType() == ObjectType::Null) {
        throw RuntimeError(RuntimeErrorKind::ConstantNullWrite, value().location(),
                           "constant value must not be null");
    }
    if (!matchesDeclaredType(*valueCompletion.value, *info->declaredType)) {
        throw RuntimeError(RuntimeErrorKind::AssignmentType, value().location(),
                           "assignment value type does not match target type");
    }

    ownedEnvironment->assign(name(), valueCompletion.value, location());
    return Completion{CompletionKind::Normal, context.nullObject()};
}

} // namespace philios
