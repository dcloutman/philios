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
#include "runtime/numeric/arithmetic.hpp"
#include "runtime/numeric/comparison.hpp"
#include "runtime/numeric/conversion.hpp"
#include "runtime/numeric/rounding.hpp"
#include "runtime/object_model/boolean.hpp"
#include "runtime/object_model/float_object.hpp"
#include "runtime/object_model/integer.hpp"
#include "runtime/object_model/object.hpp"
#include "runtime/object_model/string_object.hpp"
#include "runtime/object_model/symbol.hpp"

#include <compare>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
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

[[nodiscard]] std::string_view castTypeName(TypeName type) {
    switch (type) {
    case TypeName::Integer:
        return "Integer";
    case TypeName::Float:
        return "Float";
    case TypeName::String:
        return "String";
    case TypeName::Boolean:
        return "Boolean";
    case TypeName::Symbol:
        return "Symbol";
    case TypeName::Function:
        return "Function";
    case TypeName::Object:
    case TypeName::Null:
        throwInternal("CastExpr::evaluate: invalid cast type");
    }
    throwInternal("CastExpr::evaluate: invalid cast type");
}

[[noreturn]] void throwCastTypeError(const ASTNode& operand, TypeName targetType) {
    throw RuntimeError(RuntimeErrorKind::CastType, operand.location(),
                       "value cannot be cast to " + std::string(castTypeName(targetType)));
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

/// Checks that @p operand has a class the arithmetic operator @p op accepts: `Integer` or
/// `Float` for `Add`, `Subtract`, `Multiply`, `Divide`, and `Power`; only `Integer` for
/// `Remainder`.
///
/// @param op An arithmetic operator.
/// @param operand The evaluated operand; borrowed for the duration of the call.
/// @param operandLocation The operand's first byte, where a violation is reported.
/// @throws RuntimeError of kind OperandType at @p operandLocation with the message
///         `operand type does not match operator` if the class is not accepted; InternalError
///         if @p op is not an arithmetic operator; std::bad_alloc.
void requireArithmeticOperand(BinaryOperator op, const Object& operand,
                              SourceLocation operandLocation) {
    const ObjectType operandType = operand.objectType();
    switch (op) {
    case BinaryOperator::Add:
    case BinaryOperator::Subtract:
    case BinaryOperator::Multiply:
    case BinaryOperator::Divide:
    case BinaryOperator::Power:
        if (operandType == ObjectType::Integer || operandType == ObjectType::Float) {
            return;
        }
        break;
    case BinaryOperator::Remainder:
        if (operandType == ObjectType::Integer) {
            return;
        }
        break;
    case BinaryOperator::Equal:
    case BinaryOperator::NotEqual:
    case BinaryOperator::Less:
    case BinaryOperator::LessEqual:
    case BinaryOperator::Greater:
    case BinaryOperator::GreaterEqual:
    case BinaryOperator::Concatenate:
        throwInternal("BinaryExpr::evaluate: invalid arithmetic operator");
    }

    throw RuntimeError(RuntimeErrorKind::OperandType, operandLocation,
                       "operand type does not match operator");
}

/// Checks that @p operand has the class the concatenation operator accepts: `String`.
///
/// @param operand The evaluated operand; borrowed for the duration of the call.
/// @param operandLocation The operand's first byte, where a violation is reported.
/// @throws RuntimeError of kind OperandType at @p operandLocation with the message
///         `operand type does not match operator` if the class is not accepted; std::bad_alloc.
void requireConcatenationOperand(const Object& operand, SourceLocation operandLocation) {
    if (operand.objectType() == ObjectType::String) {
        return;
    }
    throw RuntimeError(RuntimeErrorKind::OperandType, operandLocation,
                       "operand type does not match operator");
}

/// Checks that @p operand has a class the comparison operator @p op accepts: `Integer` or
/// `Float` for `Less`, `LessEqual`, `Greater`, and `GreaterEqual`.
///
/// @param op A comparison operator.
/// @param operand The evaluated operand; borrowed for the duration of the call.
/// @param operandLocation The operand's first byte, where a violation is reported.
/// @throws RuntimeError of kind OperandType at @p operandLocation with the message
///         `operand type does not match operator` if the class is not accepted; InternalError
///         if @p op is not a comparison operator; std::bad_alloc.
void requireComparisonOperand(BinaryOperator op, const Object& operand,
                              SourceLocation operandLocation) {
    switch (op) {
    case BinaryOperator::Less:
    case BinaryOperator::LessEqual:
    case BinaryOperator::Greater:
    case BinaryOperator::GreaterEqual:
        if (operand.objectType() == ObjectType::Integer ||
            operand.objectType() == ObjectType::Float) {
            return;
        }
        break;
    case BinaryOperator::Add:
    case BinaryOperator::Subtract:
    case BinaryOperator::Multiply:
    case BinaryOperator::Divide:
    case BinaryOperator::Remainder:
    case BinaryOperator::Power:
    case BinaryOperator::Equal:
    case BinaryOperator::NotEqual:
    case BinaryOperator::Concatenate:
        throwInternal("BinaryExpr::evaluate: invalid comparison operator");
    }

    throw RuntimeError(RuntimeErrorKind::OperandType, operandLocation,
                       "operand type does not match operator");
}

/// Computes `lhs ** rhs` for two `Integer` operands.
///
/// An exponent of at least 0 gives an `Integer`, the exact power modulo 2^64. A negative
/// exponent gives a `Float` made through the `Float` factory: `1.0` for base 1, `1.0` or `-1.0`
/// by the exponent's parity for base -1, and otherwise the power of the converted base, which
/// is never larger than `0.5` in magnitude.
///
/// @param operatorLocation The `**` token, where a computation error is reported.
/// @param lhs The base (the left operand's value).
/// @param rhs The exponent (the right operand's value).
/// @return A new `Integer` or `Float`, never null; the caller owns it.
/// @throws RuntimeError of kind DivisionByZero (message `division by zero`) at
///         @p operatorLocation for a base of 0 with a negative exponent; InternalError;
///         std::bad_alloc.
[[nodiscard]] std::shared_ptr<Object> computeIntegerPower(SourceLocation operatorLocation,
                                                          std::int64_t lhs,
                                                          std::int64_t rhs) {
    const IntegerPowerResult result = integerPower(lhs, rhs);
    if (const auto* integerValue = std::get_if<std::int64_t>(&result)) {
        return std::make_shared<Integer>(*integerValue);
    }
    if (const auto* floatValue = std::get_if<double>(&result)) {
        return Float::create(*floatValue);
    }

    const auto* error = std::get_if<ArithmeticError>(&result);
    if (error == nullptr) {
        throwInternal("BinaryExpr::evaluate: invalid integer power result");
    }
    switch (*error) {
    case ArithmeticError::DivisionByZero:
        throw RuntimeError(RuntimeErrorKind::DivisionByZero, operatorLocation,
                           "division by zero");
    case ArithmeticError::NonFiniteResult:
        throwInternal("BinaryExpr::evaluate: integer power result must be finite");
    case ArithmeticError::IntegerRange:
        throwInternal("BinaryExpr::evaluate: integer power wraps and has no range error");
    }
    throwInternal("BinaryExpr::evaluate: invalid integer power result");
}

/// Computes the arithmetic operator @p op on two operands that requireArithmeticOperand has
/// accepted.
///
/// Two `Integer` operands of `Add`, `Subtract`, `Multiply`, or `Remainder` give an `Integer`
/// (wrapping for the first three). Two `Integer` operands of `Power` give the result of
/// computeIntegerPower. Otherwise each `Integer` operand is converted to the nearest `double`
/// and the result is a `Float` made through the `Float` factory (`Divide` always gives a
/// `Float`).
///
/// @param op An arithmetic operator.
/// @param operatorLocation The operator token, where a computation error is reported.
/// @param lhs The evaluated left operand; borrowed for the duration of the call.
/// @param rhs The evaluated right operand; borrowed for the duration of the call.
/// @return A new `Integer` or `Float`, never null; the caller owns it.
/// @throws RuntimeError of kind DivisionByZero (message `division by zero`) for a zero divisor
///         of `Divide` or `Remainder` or a zero base of `Power` with a negative exponent, or of
///         kind NonFiniteResult (message `result is not a finite number`) for a `Float` result
///         that is not finite, all at @p operatorLocation; InternalError if @p op is not an
///         arithmetic operator or an operand's class is not accepted; std::bad_alloc.
[[nodiscard]] std::shared_ptr<Object> computeArithmetic(BinaryOperator op,
                                                        SourceLocation operatorLocation,
                                                        const Object& lhs,
                                                        const Object& rhs) {
    auto throwArithmeticError = [operatorLocation] [[noreturn]] (ArithmeticError error) {
        switch (error) {
        case ArithmeticError::DivisionByZero:
            throw RuntimeError(RuntimeErrorKind::DivisionByZero, operatorLocation,
                               "division by zero");
        case ArithmeticError::NonFiniteResult:
            throw RuntimeError(RuntimeErrorKind::NonFiniteResult, operatorLocation,
                               "result is not a finite number");
        case ArithmeticError::IntegerRange:
            throwInternal("BinaryExpr::evaluate: arithmetic operators have no range error");
        }
        throwInternal("BinaryExpr::evaluate: invalid arithmetic error");
    };

    const bool lhsInteger = lhs.objectType() == ObjectType::Integer;
    const bool rhsInteger = rhs.objectType() == ObjectType::Integer;

    if (lhsInteger && rhsInteger && op != BinaryOperator::Divide) {
        const auto& leftInteger = static_cast<const Integer&>(lhs);
        const auto& rightInteger = static_cast<const Integer&>(rhs);

        switch (op) {
        case BinaryOperator::Add:
            return std::make_shared<Integer>(
                wrappingAdd(leftInteger.value(), rightInteger.value()));
        case BinaryOperator::Subtract:
            return std::make_shared<Integer>(
                wrappingSubtract(leftInteger.value(), rightInteger.value()));
        case BinaryOperator::Multiply:
            return std::make_shared<Integer>(
                wrappingMultiply(leftInteger.value(), rightInteger.value()));
        case BinaryOperator::Power:
            return computeIntegerPower(operatorLocation, leftInteger.value(),
                                       rightInteger.value());
        case BinaryOperator::Remainder: {
            const IntegerResult result =
                integerRemainder(leftInteger.value(), rightInteger.value());
            if (const auto* value = std::get_if<std::int64_t>(&result)) {
                return std::make_shared<Integer>(*value);
            }
            const auto* error = std::get_if<ArithmeticError>(&result);
            if (error == nullptr) {
                throwInternal("BinaryExpr::evaluate: invalid integer remainder result");
            }
            throwArithmeticError(*error);
        }
        case BinaryOperator::Divide:
            break;
        case BinaryOperator::Equal:
        case BinaryOperator::NotEqual:
        case BinaryOperator::Less:
        case BinaryOperator::LessEqual:
        case BinaryOperator::Greater:
        case BinaryOperator::GreaterEqual:
        case BinaryOperator::Concatenate:
            throwInternal("BinaryExpr::evaluate: invalid arithmetic operator");
        }
    }

    auto asFloat = [](const Object& operand) {
        switch (operand.objectType()) {
        case ObjectType::Integer:
            return integerToFloat(static_cast<const Integer&>(operand).value());
        case ObjectType::Float:
            return static_cast<const Float&>(operand).value();
        case ObjectType::String:
        case ObjectType::Boolean:
        case ObjectType::Function:
        case ObjectType::Null:
        case ObjectType::Symbol:
            throwInternal("BinaryExpr::evaluate: unsupported arithmetic operand");
        }
        throwInternal("BinaryExpr::evaluate: unsupported arithmetic operand");
    };

    const double lhsFloat = asFloat(lhs);
    const double rhsFloat = asFloat(rhs);

    FloatResult result{0.0};
    switch (op) {
    case BinaryOperator::Add:
        result = floatAdd(lhsFloat, rhsFloat);
        break;
    case BinaryOperator::Subtract:
        result = floatSubtract(lhsFloat, rhsFloat);
        break;
    case BinaryOperator::Multiply:
        result = floatMultiply(lhsFloat, rhsFloat);
        break;
    case BinaryOperator::Divide:
        result = floatDivide(lhsFloat, rhsFloat);
        break;
    case BinaryOperator::Power:
        result = floatPower(lhsFloat, rhsFloat);
        break;
    case BinaryOperator::Remainder:
        throwInternal("BinaryExpr::evaluate: unsupported float remainder");
    case BinaryOperator::Equal:
    case BinaryOperator::NotEqual:
    case BinaryOperator::Less:
    case BinaryOperator::LessEqual:
    case BinaryOperator::Greater:
    case BinaryOperator::GreaterEqual:
    case BinaryOperator::Concatenate:
        throwInternal("BinaryExpr::evaluate: invalid arithmetic operator");
    }

    if (const auto* value = std::get_if<double>(&result)) {
        return Float::create(*value);
    }
    const auto* error = std::get_if<ArithmeticError>(&result);
    if (error == nullptr) {
        throwInternal("BinaryExpr::evaluate: invalid float arithmetic result");
    }
    throwArithmeticError(*error);
    throwInternal("BinaryExpr::evaluate: unreachable arithmetic path");
}

[[nodiscard]] bool computeComparison(BinaryOperator op, const Object& lhs, const Object& rhs) {
    std::strong_ordering ordering = std::strong_ordering::equal;
    if (lhs.objectType() == ObjectType::Integer && rhs.objectType() == ObjectType::Integer) {
        const auto lhsValue = static_cast<const Integer&>(lhs).value();
        const auto rhsValue = static_cast<const Integer&>(rhs).value();
        if (lhsValue < rhsValue) {
            ordering = std::strong_ordering::less;
        } else if (lhsValue > rhsValue) {
            ordering = std::strong_ordering::greater;
        } else {
            ordering = std::strong_ordering::equal;
        }
    } else if (lhs.objectType() == ObjectType::Float && rhs.objectType() == ObjectType::Float) {
        const auto lhsValue = static_cast<const Float&>(lhs).value();
        const auto rhsValue = static_cast<const Float&>(rhs).value();
        if (lhsValue < rhsValue) {
            ordering = std::strong_ordering::less;
        } else if (lhsValue > rhsValue) {
            ordering = std::strong_ordering::greater;
        } else {
            ordering = std::strong_ordering::equal;
        }
    } else if (lhs.objectType() == ObjectType::Integer && rhs.objectType() == ObjectType::Float) {
        ordering = compareIntegerToFloat(static_cast<const Integer&>(lhs).value(),
                                         static_cast<const Float&>(rhs).value());
    } else if (lhs.objectType() == ObjectType::Float && rhs.objectType() == ObjectType::Integer) {
        const std::strong_ordering rightVsLeft = compareIntegerToFloat(
            static_cast<const Integer&>(rhs).value(), static_cast<const Float&>(lhs).value());
        if (std::is_lt(rightVsLeft)) {
            ordering = std::strong_ordering::greater;
        } else if (std::is_gt(rightVsLeft)) {
            ordering = std::strong_ordering::less;
        } else {
            ordering = std::strong_ordering::equal;
        }
    } else {
        throwInternal("BinaryExpr::evaluate: unsupported comparison operand");
    }

    switch (op) {
    case BinaryOperator::Less:
        return std::is_lt(ordering);
    case BinaryOperator::LessEqual:
        return std::is_lteq(ordering);
    case BinaryOperator::Greater:
        return std::is_gt(ordering);
    case BinaryOperator::GreaterEqual:
        return std::is_gteq(ordering);
    case BinaryOperator::Add:
    case BinaryOperator::Subtract:
    case BinaryOperator::Multiply:
    case BinaryOperator::Divide:
    case BinaryOperator::Remainder:
    case BinaryOperator::Power:
    case BinaryOperator::Equal:
    case BinaryOperator::NotEqual:
    case BinaryOperator::Concatenate:
        throwInternal("BinaryExpr::evaluate: invalid comparison operator");
    }
    throwInternal("BinaryExpr::evaluate: invalid comparison operator");
}

/// Computes the unary minus of an evaluated operand.
///
/// An `Integer` operand gives a new `Integer` holding its two's complement negation modulo 2^64,
/// so the minimum `Integer` negates to itself; no signed overflow is performed. A `Float`
/// operand gives a new `Float`, made through the `Float` factory, holding the operand with its
/// sign flipped, so a zero result is `0.0` and never `-0.0`. Unary minus has no computation
/// error.
///
/// @param operand The evaluated operand; borrowed for the duration of the call.
/// @param operandLocation The operand's first byte, where a class violation is reported.
/// @return A new `Integer` or `Float` of the operand's class, never null; the caller owns it.
/// @throws RuntimeError of kind OperandType at @p operandLocation with the message
///         `operand type does not match operator` if the operand is neither an `Integer` nor a
///         `Float`; InternalError; std::bad_alloc.
[[nodiscard]] std::shared_ptr<Object> computeNegation(const Object& operand,
                                                 SourceLocation operandLocation) {
    switch (operand.objectType()) {
    case ObjectType::Integer:
        return std::make_shared<Integer>(
            wrappingNegate(static_cast<const Integer&>(operand).value()));
    case ObjectType::Float:
        return Float::create(floatNegate(static_cast<const Float&>(operand).value()));
    case ObjectType::String:
    case ObjectType::Null:
    case ObjectType::Function:
    case ObjectType::Boolean:
    case ObjectType::Symbol:
        throw RuntimeError(RuntimeErrorKind::OperandType, operandLocation,
                           "operand type does not match operator");
    }
    throwInternal("UnaryExpr::evaluate: unsupported unary - operand");
}

/// Evaluates one `intdiv` argument exactly once and checks that its value is an `Integer`.
///
/// @param argument The argument expression; borrowed for the duration of the call.
/// @param context The execution context of the running program.
/// @param environment The environment the argument is evaluated in; non-null.
/// @return The argument's `Integer` value, read through Integer::value().
/// @throws RuntimeError of kind ArgumentType at the argument's first byte with the message
///         `argument type does not match parameter type` if the value is not an `Integer`; any
///         error raised by the argument; InternalError; std::bad_alloc.
[[nodiscard]] std::int64_t evaluateIntegerArgument(
    const ASTNode& argument, ExecutionContext& context,
    const std::shared_ptr<Environment>& environment) {
    const Completion completion = argument.evaluate(context, environment);
    if (completion.kind != CompletionKind::Normal) {
        throwInternal("NumericCall::evaluate: argument completion must be Normal");
    }
    if (completion.value == nullptr) {
        throwInternal("NumericCall::evaluate: null argument value");
    }

    const std::shared_ptr<Object> value = completion.value;
    if (value->objectType() != ObjectType::Integer) {
        throw RuntimeError(RuntimeErrorKind::ArgumentType, argument.location(),
                           "argument type does not match parameter type");
    }
    return static_cast<const Integer&>(*value).value();
}

/// Evaluates an `intdiv` pseudo-call after its evaluation-depth guard and environment check:
/// the dividend, then (only if the dividend is an `Integer`) the divisor, then floorDivide.
///
/// @param call The `IntDiv` NumericCall; borrowed for the duration of the call.
/// @param context The execution context of the running program.
/// @param environment The environment the arguments are evaluated in; non-null.
/// @return A Normal completion holding a new `Integer`, never null; the caller owns it.
/// @throws RuntimeError of kind ArgumentType at an argument whose value is not an `Integer`;
///         RuntimeError of kind DivisionByZero (message `division by zero`) or IntegerRange
///         (message `result out of Integer range`) at the keyword; any error raised by an
///         argument; InternalError if the divisor argument is missing; std::bad_alloc.
[[nodiscard]] Completion evaluateIntegerDivision(const NumericCall& call,
                                                 ExecutionContext& context,
                                                 const std::shared_ptr<Environment>& environment) {
    const ASTNode* divisorArgument = call.secondArgument();
    if (divisorArgument == nullptr) {
        throwInternal("NumericCall::evaluate: missing intdiv divisor");
    }

    const std::int64_t dividend = evaluateIntegerArgument(call.firstArgument(), context,
                                                          environment);
    const std::int64_t divisor = evaluateIntegerArgument(*divisorArgument, context, environment);

    const IntegerResult result = floorDivide(dividend, divisor);
    if (const auto* value = std::get_if<std::int64_t>(&result)) {
        return Completion{CompletionKind::Normal, std::make_shared<Integer>(*value)};
    }
    const auto* error = std::get_if<ArithmeticError>(&result);
    if (error == nullptr) {
        throwInternal("NumericCall::evaluate: invalid intdiv result");
    }
    switch (*error) {
    case ArithmeticError::DivisionByZero:
        throw RuntimeError(RuntimeErrorKind::DivisionByZero, call.location(),
                           "division by zero");
    case ArithmeticError::IntegerRange:
        throw RuntimeError(RuntimeErrorKind::IntegerRange, call.location(),
                           "result out of Integer range");
    case ArithmeticError::NonFiniteResult:
        throwInternal("NumericCall::evaluate: intdiv result has no Float form");
    }
    throwInternal("NumericCall::evaluate: invalid intdiv result");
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

Completion FloatLiteral::evaluate(ExecutionContext& context,
                                  const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throw InternalError("FloatLiteral::evaluate: null environment");
    }

    return Completion{CompletionKind::Normal, Float::create(value())};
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

Completion NumericCall::evaluate(ExecutionContext& context,
                                 const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("NumericCall::evaluate: null environment");
    }

    if (function() == NumericFunction::IntDiv) {
        return evaluateIntegerDivision(*this, context, environment);
    }

    const Completion valueCompletion = firstArgument().evaluate(context, environment);
    if (valueCompletion.kind != CompletionKind::Normal) {
        throwInternal("NumericCall::evaluate: argument completion must be Normal");
    }
    if (valueCompletion.value == nullptr) {
        throwInternal("NumericCall::evaluate: null argument value");
    }

    const std::shared_ptr<Object> valueObject = valueCompletion.value;
    if (valueObject->objectType() != ObjectType::Float) {
        throw RuntimeError(RuntimeErrorKind::ArgumentType, firstArgument().location(),
                           "argument type does not match parameter type");
    }
    const double value = static_cast<const Float&>(*valueObject).value();

    std::optional<std::int64_t> rounded;
    switch (function()) {
    case NumericFunction::Round:
        if (secondArgument() != nullptr) {
            throwInternal("NumericCall::evaluate: unexpected second argument");
        }
        rounded = roundHalfAwayFromZero(value);
        break;
    case NumericFunction::RoundBanker:
        if (secondArgument() != nullptr) {
            throwInternal("NumericCall::evaluate: unexpected second argument");
        }
        rounded = roundHalfToEven(value);
        break;
    case NumericFunction::Floor:
        if (secondArgument() != nullptr) {
            throwInternal("NumericCall::evaluate: unexpected second argument");
        }
        rounded = floorToInteger(value);
        break;
    case NumericFunction::Ceil:
        if (secondArgument() != nullptr) {
            throwInternal("NumericCall::evaluate: unexpected second argument");
        }
        rounded = ceilToInteger(value);
        break;
    case NumericFunction::IntDiv:
        throwInternal("NumericCall::evaluate: intdiv takes no Float argument");
    case NumericFunction::RoundFloat:
    case NumericFunction::RoundFloatBanker: {
        std::int64_t precision = 0;
        if (secondArgument() != nullptr) {
            const Completion precisionCompletion = secondArgument()->evaluate(context, environment);
            if (precisionCompletion.kind != CompletionKind::Normal) {
                throwInternal("NumericCall::evaluate: precision completion must be Normal");
            }
            if (precisionCompletion.value == nullptr) {
                throwInternal("NumericCall::evaluate: null precision value");
            }

            const std::shared_ptr<Object> precisionObject = precisionCompletion.value;
            if (precisionObject->objectType() != ObjectType::Integer) {
                throw RuntimeError(RuntimeErrorKind::ArgumentType, secondArgument()->location(),
                                   "argument type does not match parameter type");
            }
            precision = static_cast<const Integer&>(*precisionObject).value();
        }

        TieRule tieRule = TieRule::HalfAwayFromZero;
        switch (function()) {
        case NumericFunction::RoundFloat:
            tieRule = TieRule::HalfAwayFromZero;
            break;
        case NumericFunction::RoundFloatBanker:
            tieRule = TieRule::HalfToEven;
            break;
        case NumericFunction::Round:
        case NumericFunction::RoundBanker:
        case NumericFunction::Floor:
        case NumericFunction::Ceil:
        case NumericFunction::IntDiv:
            throwInternal("NumericCall::evaluate: invalid precision-rounding function");
        }

        const std::optional<double> roundedFloat = roundToPrecision(value, tieRule, precision);
        if (!roundedFloat.has_value()) {
            throw RuntimeError(RuntimeErrorKind::NonFiniteResult, location(),
                               "result is not a finite number");
        }

        return Completion{CompletionKind::Normal, Float::create(*roundedFloat)};
    }
    }

    if (!rounded.has_value()) {
        throw RuntimeError(RuntimeErrorKind::IntegerRange, location(),
                           "result out of Integer range");
    }

    return Completion{CompletionKind::Normal, std::make_shared<Integer>(*rounded)};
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

Completion BoundStmt::evaluate(ExecutionContext& context,
                               const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("BoundStmt::evaluate: null environment");
    }
    // Owning copy (§6.4): evaluating the suite may run code that resets the handle
    // `environment` aliases.
    const std::shared_ptr<Environment> ownedEnvironment = environment;
    const std::shared_ptr<Environment> suiteEnvironment =
        std::make_shared<Environment>(ownedEnvironment);
    const Completion completion = block().evaluate(context, suiteEnvironment);
    if (completion.value == nullptr) {
        throwInternal("BoundStmt::evaluate: null completion value");
    }
    if (completion.kind != CompletionKind::Normal && completion.kind != CompletionKind::Return) {
        throwInternal("BoundStmt::evaluate: invalid completion kind");
    }
    return completion;
}

Completion IfStmt::evaluate(ExecutionContext& context,
                            const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("IfStmt::evaluate: null environment");
    }
    // Owning copy (§6.4): condition and suite evaluation may run code that resets the handle
    // `environment` aliases.
    const std::shared_ptr<Environment> ownedEnvironment = environment;

    for (const IfClause& clause : clauses()) {
        if (clause.condition == nullptr || clause.block == nullptr) {
            throwInternal("IfStmt::evaluate: null clause member");
        }
        const Completion conditionCompletion =
            clause.condition->evaluate(context, ownedEnvironment);
        if (conditionCompletion.kind != CompletionKind::Normal) {
            throwInternal("IfStmt::evaluate: condition completion must be Normal");
        }
        if (conditionCompletion.value == nullptr) {
            throwInternal("IfStmt::evaluate: null condition value");
        }
        if (conditionCompletion.value->objectType() != ObjectType::Boolean) {
            throw RuntimeError(RuntimeErrorKind::ConditionType, clause.condition->location(),
                               "condition must be Boolean");
        }
        if (!static_cast<const Boolean&>(*conditionCompletion.value).value()) {
            continue;
        }
        const std::shared_ptr<Environment> suiteEnvironment =
            std::make_shared<Environment>(ownedEnvironment);
        const Completion completion = clause.block->evaluate(context, suiteEnvironment);
        if (completion.value == nullptr) {
            throwInternal("IfStmt::evaluate: null completion value");
        }
        if (completion.kind != CompletionKind::Normal &&
            completion.kind != CompletionKind::Return) {
            throwInternal("IfStmt::evaluate: invalid completion kind");
        }
        return completion;
    }

    if (elseBlock() != nullptr) {
        const std::shared_ptr<Environment> suiteEnvironment =
            std::make_shared<Environment>(ownedEnvironment);
        const Completion completion = elseBlock()->evaluate(context, suiteEnvironment);
        if (completion.value == nullptr) {
            throwInternal("IfStmt::evaluate: null else completion value");
        }
        if (completion.kind != CompletionKind::Normal &&
            completion.kind != CompletionKind::Return) {
            throwInternal("IfStmt::evaluate: invalid else completion kind");
        }
        return completion;
    }

    return Completion{CompletionKind::Normal, context.nullObject()};
}

Completion WhileStmt::evaluate(ExecutionContext& context,
                               const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("WhileStmt::evaluate: null environment");
    }
    // Owning copy (§6.4): condition and suite evaluation may run code that resets the handle
    // `environment` aliases.
    const std::shared_ptr<Environment> ownedEnvironment = environment;

    while (true) {
        const Completion conditionCompletion = condition().evaluate(context, ownedEnvironment);
        if (conditionCompletion.kind != CompletionKind::Normal) {
            throwInternal("WhileStmt::evaluate: condition completion must be Normal");
        }
        if (conditionCompletion.value == nullptr) {
            throwInternal("WhileStmt::evaluate: null condition value");
        }
        if (conditionCompletion.value->objectType() != ObjectType::Boolean) {
            throw RuntimeError(RuntimeErrorKind::ConditionType, condition().location(),
                               "condition must be Boolean");
        }
        if (!static_cast<const Boolean&>(*conditionCompletion.value).value()) {
            break;
        }

        const std::shared_ptr<Environment> suiteEnvironment =
            std::make_shared<Environment>(ownedEnvironment);
        const Completion completion = block().evaluate(context, suiteEnvironment);
        if (completion.value == nullptr) {
            throwInternal("WhileStmt::evaluate: null completion value");
        }
        if (completion.kind == CompletionKind::Return) {
            return completion;
        }
        if (completion.kind != CompletionKind::Normal) {
            throwInternal("WhileStmt::evaluate: invalid completion kind");
        }
    }

    return Completion{CompletionKind::Normal, context.nullObject()};
}

Completion ConditionalExpr::evaluate(ExecutionContext& context,
                                     const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("ConditionalExpr::evaluate: null environment");
    }
    // Owning copy (§6.4): condition and branch evaluation may run code that resets the handle
    // `environment` aliases.
    const std::shared_ptr<Environment> ownedEnvironment = environment;

    const Completion conditionCompletion = condition().evaluate(context, ownedEnvironment);
    if (conditionCompletion.kind != CompletionKind::Normal) {
        throwInternal("ConditionalExpr::evaluate: condition completion must be Normal");
    }
    if (conditionCompletion.value == nullptr) {
        throwInternal("ConditionalExpr::evaluate: null condition value");
    }
    if (conditionCompletion.value->objectType() != ObjectType::Boolean) {
        throw RuntimeError(RuntimeErrorKind::ConditionType, condition().location(),
                           "condition must be Boolean");
    }

    const bool conditionValue = static_cast<const Boolean&>(*conditionCompletion.value).value();
    const Completion branchCompletion =
        conditionValue ? thenBranch().evaluate(context, ownedEnvironment)
                       : elseBranch().evaluate(context, ownedEnvironment);
    if (branchCompletion.kind != CompletionKind::Normal) {
        throwInternal("ConditionalExpr::evaluate: branch completion must be Normal");
    }
    if (branchCompletion.value == nullptr) {
        throwInternal("ConditionalExpr::evaluate: null branch value");
    }
    return branchCompletion;
}

Completion CastExpr::evaluate(ExecutionContext& context,
                              const std::shared_ptr<Environment>& environment) const {
    const EvaluationDepthGuard depthGuard(context, location());
    if (environment == nullptr) {
        throwInternal("CastExpr::evaluate: null environment");
    }
    // Owning copy (§6.4): operand evaluation may run code that resets the handle `environment`
    // aliases.
    const std::shared_ptr<Environment> ownedEnvironment = environment;

    const Completion operandCompletion = operand().evaluate(context, ownedEnvironment);
    if (operandCompletion.kind != CompletionKind::Normal) {
        throwInternal("CastExpr::evaluate: operand completion must be Normal");
    }
    if (operandCompletion.value == nullptr) {
        throwInternal("CastExpr::evaluate: null operand value");
    }
    const std::shared_ptr<Object> operandValue = operandCompletion.value;

    switch (targetType()) {
    case TypeName::Integer:
        if (operandValue->objectType() == ObjectType::Integer) {
            return Completion{CompletionKind::Normal, operandValue};
        }
        throwCastTypeError(operand(), targetType());
    case TypeName::Float:
        if (operandValue->objectType() == ObjectType::Float) {
            return Completion{CompletionKind::Normal, operandValue};
        }
        if (operandValue->objectType() == ObjectType::Integer) {
            return Completion{
                CompletionKind::Normal,
                Float::create(integerToNearestDouble(
                    static_cast<const Integer&>(*operandValue).value())),
            };
        }
        throwCastTypeError(operand(), targetType());
    case TypeName::String:
        if (operandValue->objectType() == ObjectType::String) {
            return Completion{CompletionKind::Normal, operandValue};
        }
        if (operandValue->objectType() == ObjectType::Integer) {
            return Completion{CompletionKind::Normal,
                              std::make_shared<String>(integerToDecimalText(
                                  static_cast<const Integer&>(*operandValue).value()))};
        }
        if (operandValue->objectType() == ObjectType::Float) {
            return Completion{
                CompletionKind::Normal,
                std::make_shared<String>(floatToDecimalText(
                    static_cast<const Float&>(*operandValue).value())),
            };
        }
        throwCastTypeError(operand(), targetType());
    case TypeName::Boolean:
        if (operandValue->objectType() == ObjectType::Boolean) {
            return Completion{CompletionKind::Normal, operandValue};
        }
        throwCastTypeError(operand(), targetType());
    case TypeName::Symbol:
        if (operandValue->objectType() == ObjectType::Symbol) {
            return Completion{CompletionKind::Normal, operandValue};
        }
        throwCastTypeError(operand(), targetType());
    case TypeName::Function:
        if (operandValue->objectType() == ObjectType::Function) {
            return Completion{CompletionKind::Normal, operandValue};
        }
        throwCastTypeError(operand(), targetType());
    case TypeName::Null:
        // Plan 0005 section 4.10, `NullObject` cast: the operand was evaluated once above; the
        // result is the context's single `null` instance, and CastType is never raised.
        return Completion{CompletionKind::Normal, context.nullObject()};
    case TypeName::Object:
        throwInternal("CastExpr::evaluate: invalid cast type");
    }

    throwInternal("CastExpr::evaluate: invalid cast type");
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
    case UnaryOperator::Negate:
        return Completion{CompletionKind::Normal,
                          computeNegation(*operandCompletion.value, operand().location())};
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

    switch (op()) {
    case BinaryOperator::Add:
    case BinaryOperator::Subtract:
    case BinaryOperator::Multiply:
    case BinaryOperator::Divide:
    case BinaryOperator::Remainder:
    case BinaryOperator::Power:
        requireArithmeticOperand(op(), *leftCompletion.value, left().location());
        break;
    case BinaryOperator::Less:
    case BinaryOperator::LessEqual:
    case BinaryOperator::Greater:
    case BinaryOperator::GreaterEqual:
        requireComparisonOperand(op(), *leftCompletion.value, left().location());
        break;
    case BinaryOperator::Concatenate:
        requireConcatenationOperand(*leftCompletion.value, left().location());
        break;
    case BinaryOperator::Equal:
    case BinaryOperator::NotEqual:
        break;
    }

    const Completion rightCompletion = right().evaluate(context, ownedEnvironment);
    if (rightCompletion.kind != CompletionKind::Normal) {
        throwInternal("BinaryExpr::evaluate: right completion must be Normal");
    }
    if (rightCompletion.value == nullptr) {
        throwInternal("BinaryExpr::evaluate: null right value");
    }

    switch (op()) {
    case BinaryOperator::Equal: {
        const bool equal = valuesEqual(*leftCompletion.value, *rightCompletion.value);
        return Completion{CompletionKind::Normal, std::make_shared<Boolean>(equal)};
    }
    case BinaryOperator::NotEqual: {
        const bool equal = valuesEqual(*leftCompletion.value, *rightCompletion.value);
        return Completion{CompletionKind::Normal, std::make_shared<Boolean>(!equal)};
    }
    case BinaryOperator::Add:
    case BinaryOperator::Subtract:
    case BinaryOperator::Multiply:
    case BinaryOperator::Divide:
    case BinaryOperator::Remainder:
    case BinaryOperator::Power:
        requireArithmeticOperand(op(), *rightCompletion.value, right().location());
        return Completion{CompletionKind::Normal,
                          computeArithmetic(op(), operatorLocation(), *leftCompletion.value,
                                            *rightCompletion.value)};
    case BinaryOperator::Less:
    case BinaryOperator::LessEqual:
    case BinaryOperator::Greater:
    case BinaryOperator::GreaterEqual:
        requireComparisonOperand(op(), *rightCompletion.value, right().location());
        return Completion{CompletionKind::Normal,
                          std::make_shared<Boolean>(computeComparison(
                              op(), *leftCompletion.value, *rightCompletion.value))};
    case BinaryOperator::Concatenate: {
        requireConcatenationOperand(*rightCompletion.value, right().location());
        const auto& leftString = static_cast<const String&>(*leftCompletion.value);
        const auto& rightString = static_cast<const String&>(*rightCompletion.value);
        const std::string_view leftBytes = leftString.bytes();
        const std::string_view rightBytes = rightString.bytes();
        const std::size_t totalLength =
            concatenatedLength(leftBytes.size(), rightBytes.size());
        std::string bytes;
        bytes.reserve(totalLength);
        bytes.append(leftBytes);
        bytes.append(rightBytes);
        return Completion{CompletionKind::Normal, std::make_shared<String>(std::move(bytes))};
    }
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
