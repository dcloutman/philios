#include "analysis/semantic_analyzer/validator.hpp"

#include "common/errors.hpp"
#include "frontend/ast/ast.hpp"

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string_view>

namespace philios {
namespace {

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
constexpr std::string_view kTypeMismatch = "type mismatch";
constexpr std::string_view kNullableForNonNullable = "nullable value for non-nullable target";
constexpr std::string_view kConstantNotNull = "constant value must not be null";
constexpr std::string_view kNotOperandBoolean = "operand of ! must be Boolean";
constexpr std::string_view kSymbolNotAllowed = "symbol not allowed here";

struct ModuleNames {
    std::set<std::string_view, std::less<>> all;
    std::set<std::string_view, std::less<>> functions;
    std::set<std::string_view, std::less<>> constants;
    std::set<std::string_view, std::less<>> symbols;
    std::map<std::string_view, const FunctionDecl*, std::less<>> functionDecls;
    std::map<std::string_view, DeclaredType, std::less<>> constantTypes;
};

enum class LocalNameKind {
    Parameter,
    Variable,
    Constant,
    Symbol,
};

struct LocalConstantState {
    bool nullable{false};
    bool assigned{false};
};

struct FunctionContext {
    DeclaredType declaredReturn{TypeName::Null, false};
    bool isMain{false};
    const ModuleNames* moduleNames{nullptr};
    std::set<std::string_view, std::less<>> allScopeNames;
    std::set<std::string_view, std::less<>> visibleNames;
    std::map<std::string_view, LocalNameKind, std::less<>> localKinds;
    std::map<std::string_view, DeclaredType, std::less<>> localTypes;
    std::map<std::string_view, LocalConstantState, std::less<>> localConstants;
};

enum class StaticTypeKind {
    Declared,
    Dynamic,
    SymbolName,
    /// The internal, non-declarable static type of an arithmetic result whose class is known
    /// only at runtime: non-nullable, with the runtime classes `Integer` and `Float`.
    IntegerOrFloat,
};

struct StaticType {
    StaticTypeKind kind{StaticTypeKind::Dynamic};
    DeclaredType declared{TypeName::Null, false};
};

enum class CheckMode {
    General,
    NonNullableTarget,
    ConstantWrite,
    NotOperand,
};

[[nodiscard]] DeclaredType symbolDeclaredType() {
    return DeclaredType{TypeName::Symbol, false};
}

[[nodiscard]] std::uint8_t runtimeTypeMask(TypeName type) {
    switch (type) {
    case TypeName::Integer:
        return 1U << 0U;
    case TypeName::String:
        return 1U << 1U;
    case TypeName::Function:
        return 1U << 2U;
    case TypeName::Null:
        return 1U << 3U;
    case TypeName::Object:
        return static_cast<std::uint8_t>((1U << 0U) | (1U << 1U) | (1U << 2U) | (1U << 4U) |
                                         (1U << 5U) | (1U << 6U));
    case TypeName::Boolean:
        return 1U << 4U;
    case TypeName::Symbol:
        return 1U << 5U;
    case TypeName::Float:
        return 1U << 6U;
    }
    throw InternalError("Validator: invalid TypeName");
}

[[nodiscard]] std::uint8_t declaredTypeMask(DeclaredType type) {
    std::uint8_t mask = runtimeTypeMask(type.base);
    if (type.nullable) {
        mask = static_cast<std::uint8_t>(mask | runtimeTypeMask(TypeName::Null));
    }
    return mask;
}

[[nodiscard]] StaticType staticTypeFromDeclared(DeclaredType type) {
    return StaticType{StaticTypeKind::Declared, type};
}

[[nodiscard]] StaticType staticTypeDynamic() {
    return StaticType{StaticTypeKind::Dynamic, DeclaredType{TypeName::Null, false}};
}

[[nodiscard]] StaticType staticTypeSymbolName() {
    return StaticType{StaticTypeKind::SymbolName, DeclaredType{TypeName::Null, false}};
}

[[nodiscard]] DeclaredType declaredReturnType(const FunctionDecl& function) {
    if (function.name() == "main") {
        return DeclaredType{TypeName::Integer, false};
    }
    const std::optional<DeclaredType> returnType = function.returnType();
    if (!returnType.has_value()) {
        throw DeclarationError(function.location(), "function return type is required");
    }
    return *returnType;
}

[[nodiscard]] SourceLocation moduleItemNameLocation(const ASTNode& item) {
    switch (item.kind()) {
    case NodeKind::FunctionDecl:
        return static_cast<const FunctionDecl&>(item).location();
    case NodeKind::ConstDecl:
        return static_cast<const ConstDecl&>(item).nameLocation();
    case NodeKind::SymbolDecl:
        return item.location();
    case NodeKind::Param:
    case NodeKind::Block:
    case NodeKind::ReturnStmt:
    case NodeKind::PassStmt:
    case NodeKind::ExprStmt:
    case NodeKind::CallExpr:
    case NodeKind::IntegerLiteral:
    case NodeKind::StringLiteral:
    case NodeKind::NullLiteral:
    case NodeKind::Identifier:
    case NodeKind::EchoCall:
    case NodeKind::TypeofCall:
    case NodeKind::LetDecl:
    case NodeKind::AssignStmt:
    case NodeKind::BooleanLiteral:
    case NodeKind::UnaryExpr:
    case NodeKind::BinaryExpr:
    case NodeKind::FloatLiteral:
    case NodeKind::NumericCall:
        throw InternalError("Validator: invalid module item node kind");
    }
    throw InternalError("Validator: invalid module item node kind");
}

[[nodiscard]] std::string_view moduleItemName(const ASTNode& item) {
    switch (item.kind()) {
    case NodeKind::FunctionDecl:
        return static_cast<const FunctionDecl&>(item).name();
    case NodeKind::ConstDecl:
        return static_cast<const ConstDecl&>(item).name();
    case NodeKind::SymbolDecl:
        return static_cast<const SymbolDecl&>(item).name();
    case NodeKind::Param:
    case NodeKind::Block:
    case NodeKind::ReturnStmt:
    case NodeKind::PassStmt:
    case NodeKind::ExprStmt:
    case NodeKind::CallExpr:
    case NodeKind::IntegerLiteral:
    case NodeKind::StringLiteral:
    case NodeKind::NullLiteral:
    case NodeKind::Identifier:
    case NodeKind::EchoCall:
    case NodeKind::TypeofCall:
    case NodeKind::LetDecl:
    case NodeKind::AssignStmt:
    case NodeKind::BooleanLiteral:
    case NodeKind::UnaryExpr:
    case NodeKind::BinaryExpr:
    case NodeKind::FloatLiteral:
    case NodeKind::NumericCall:
        throw InternalError("Validator: invalid module item node kind");
    }
    throw InternalError("Validator: invalid module item node kind");
}

void collectModuleNames(const Program& program, ModuleNames& names) {
    for (const auto& item : program) {
        if (!item) {
            throw InternalError("Validator: null module item");
        }
        const SourceLocation location = moduleItemNameLocation(*item);
        const std::string_view name = moduleItemName(*item);

        if (name == "main" && item->kind() != NodeKind::FunctionDecl) {
            throw DeclarationError(location, std::string(kMainName));
        }
        if (names.all.contains(name)) {
            throw DeclarationError(location, std::string(kDuplicateDeclaration));
        }
        names.all.insert(name);

        switch (item->kind()) {
        case NodeKind::FunctionDecl: {
            const auto& function = static_cast<const FunctionDecl&>(*item);
            names.functions.insert(name);
            names.functionDecls.insert({name, &function});
            break;
        }
        case NodeKind::ConstDecl: {
            const auto& declaration = static_cast<const ConstDecl&>(*item);
            names.constants.insert(name);
            names.constantTypes.insert({name, declaration.type()});
            break;
        }
        case NodeKind::SymbolDecl:
            names.symbols.insert(name);
            break;
        case NodeKind::Param:
        case NodeKind::Block:
        case NodeKind::ReturnStmt:
        case NodeKind::PassStmt:
        case NodeKind::ExprStmt:
        case NodeKind::CallExpr:
        case NodeKind::IntegerLiteral:
        case NodeKind::StringLiteral:
        case NodeKind::NullLiteral:
        case NodeKind::Identifier:
        case NodeKind::EchoCall:
        case NodeKind::TypeofCall:
        case NodeKind::LetDecl:
        case NodeKind::AssignStmt:
        case NodeKind::BooleanLiteral:
        case NodeKind::UnaryExpr:
        case NodeKind::BinaryExpr:
        case NodeKind::FloatLiteral:
        case NodeKind::NumericCall:
            throw InternalError("Validator: invalid module item node kind");
        }
    }
}

void checkFunctionScopeName(std::string_view name, SourceLocation location,
                            std::set<std::string_view, std::less<>>& seen,
                            const ModuleNames& moduleNames) {
    if (name == "main") {
        throw DeclarationError(location, std::string(kMainName));
    }
    if (seen.contains(name)) {
        throw DeclarationError(location, std::string(kDuplicateDeclaration));
    }
    if (moduleNames.all.contains(name)) {
        throw DeclarationError(location, std::string(kModuleLevelName));
    }
    seen.insert(name);
}

void collectFunctionScopeNames(const FunctionDecl& function, const ModuleNames& moduleNames,
                               FunctionContext& context) {
    std::set<std::string_view, std::less<>> seen;
    for (const auto& parameter : function.params()) {
        if (!parameter) {
            throw InternalError("Validator: null parameter");
        }
        checkFunctionScopeName(parameter->name(), parameter->location(), seen, moduleNames);
        context.allScopeNames.insert(parameter->name());
        context.visibleNames.insert(parameter->name());
        context.localKinds.insert({parameter->name(), LocalNameKind::Parameter});
        context.localTypes.insert({parameter->name(), parameter->type()});
    }

    for (const auto& statement : function.body().statements()) {
        if (!statement) {
            throw InternalError("Validator: null statement");
        }

        switch (statement->kind()) {
        case NodeKind::LetDecl: {
            const auto& declaration = static_cast<const LetDecl&>(*statement);
            checkFunctionScopeName(declaration.name(), declaration.nameLocation(), seen,
                                   moduleNames);
            context.allScopeNames.insert(declaration.name());
            break;
        }
        case NodeKind::ConstDecl: {
            const auto& declaration = static_cast<const ConstDecl&>(*statement);
            checkFunctionScopeName(declaration.name(), declaration.nameLocation(), seen,
                                   moduleNames);
            context.allScopeNames.insert(declaration.name());
            break;
        }
        case NodeKind::SymbolDecl: {
            const auto& declaration = static_cast<const SymbolDecl&>(*statement);
            checkFunctionScopeName(declaration.name(), declaration.location(), seen, moduleNames);
            context.allScopeNames.insert(declaration.name());
            break;
        }
        case NodeKind::ReturnStmt:
        case NodeKind::PassStmt:
        case NodeKind::ExprStmt:
        case NodeKind::AssignStmt:
            break;
        case NodeKind::FunctionDecl:
        case NodeKind::Param:
        case NodeKind::Block:
        case NodeKind::CallExpr:
        case NodeKind::IntegerLiteral:
        case NodeKind::StringLiteral:
        case NodeKind::NullLiteral:
        case NodeKind::Identifier:
        case NodeKind::EchoCall:
        case NodeKind::TypeofCall:
        case NodeKind::BooleanLiteral:
        case NodeKind::UnaryExpr:
        case NodeKind::BinaryExpr:
        case NodeKind::FloatLiteral:
        case NodeKind::NumericCall:
            throw InternalError("Validator: invalid statement node kind");
        }
    }
}

struct ResolvedIdentifier {
    StaticType type;
    bool isModuleFunction{false};
};

[[nodiscard]] const FunctionDecl& lookupModuleFunction(std::string_view name,
                                                       const ModuleNames& moduleNames) {
    const auto function = moduleNames.functionDecls.find(name);
    if (function == moduleNames.functionDecls.end() || function->second == nullptr) {
        throw InternalError("Validator: missing module function declaration");
    }
    return *function->second;
}

[[nodiscard]] ResolvedIdentifier resolveIdentifierInFunction(const Identifier& identifier,
                                                             const FunctionContext& context,
                                                             bool allowBareSymbol) {
    const std::string_view name = identifier.name();
    if (name == "main") {
        throw DeclarationError(identifier.location(), std::string(kMainName));
    }

    if (context.visibleNames.contains(name)) {
        const auto localKind = context.localKinds.find(name);
        if (localKind == context.localKinds.end()) {
            throw InternalError("Validator: missing local binding kind");
        }
        switch (localKind->second) {
        case LocalNameKind::Parameter:
        case LocalNameKind::Variable:
        case LocalNameKind::Constant: {
            const auto type = context.localTypes.find(name);
            if (type == context.localTypes.end()) {
                throw InternalError("Validator: missing local declared type");
            }
            return ResolvedIdentifier{staticTypeFromDeclared(type->second), false};
        }
        case LocalNameKind::Symbol:
            if (!allowBareSymbol) {
                throw DeclarationError(identifier.location(), std::string(kSymbolNotAllowed));
            }
            return ResolvedIdentifier{staticTypeSymbolName(), false};
        }
        throw InternalError("Validator: invalid local binding kind");
    }

    if (context.allScopeNames.contains(name)) {
        throw DeclarationError(identifier.location(), std::string(kUsedBeforeDeclaration));
    }

    const auto moduleConstant = context.moduleNames->constantTypes.find(name);
    if (moduleConstant != context.moduleNames->constantTypes.end()) {
        return ResolvedIdentifier{staticTypeFromDeclared(moduleConstant->second), false};
    }

    if (context.moduleNames->symbols.contains(name)) {
        if (!allowBareSymbol) {
            throw DeclarationError(identifier.location(), std::string(kSymbolNotAllowed));
        }
        return ResolvedIdentifier{staticTypeSymbolName(), false};
    }

    if (context.moduleNames->functions.contains(name)) {
        return ResolvedIdentifier{staticTypeFromDeclared(DeclaredType{TypeName::Function, false}),
                                  true};
    }

    throw DeclarationError(identifier.location(), std::string(kUndefinedIdentifier));
}

void checkTypeAgainstDeclared(const StaticType& sourceType, SourceLocation sourceLocation,
                              DeclaredType expectedType, CheckMode mode, bool allowBareSymbol) {
    if (sourceType.kind == StaticTypeKind::Dynamic) {
        return;
    }

    if (sourceType.kind == StaticTypeKind::IntegerOrFloat) {
        const std::uint8_t sourceMask =
            static_cast<std::uint8_t>(runtimeTypeMask(TypeName::Integer) |
                                      runtimeTypeMask(TypeName::Float));
        const std::uint8_t expectedMask = declaredTypeMask(expectedType);

        if ((sourceMask & static_cast<std::uint8_t>(~expectedMask)) == 0) {
            return;
        }
        if ((sourceMask & expectedMask) == 0) {
            if (mode == CheckMode::NotOperand) {
                throw DeclarationError(sourceLocation, std::string(kNotOperandBoolean));
            }
            throw DeclarationError(sourceLocation, std::string(kTypeMismatch));
        }
        return;
    }

    DeclaredType effectiveSource{TypeName::Null, false};
    if (sourceType.kind == StaticTypeKind::SymbolName) {
        if (!allowBareSymbol) {
            if (mode == CheckMode::NotOperand) {
                throw DeclarationError(sourceLocation, std::string(kNotOperandBoolean));
            }
            throw DeclarationError(sourceLocation, std::string(kSymbolNotAllowed));
        }
        effectiveSource = symbolDeclaredType();
    } else {
        effectiveSource = sourceType.declared;
    }

    if (mode == CheckMode::ConstantWrite &&
        (effectiveSource.nullable || effectiveSource.base == TypeName::Null)) {
        throw DeclarationError(sourceLocation, std::string(kConstantNotNull));
    }

    const std::uint8_t sourceMask = declaredTypeMask(effectiveSource);
    const std::uint8_t expectedMask = declaredTypeMask(expectedType);

    if ((sourceMask & static_cast<std::uint8_t>(~expectedMask)) == 0) {
        return;
    }

    if ((sourceMask & expectedMask) == 0) {
        if (mode == CheckMode::NotOperand) {
            throw DeclarationError(sourceLocation, std::string(kNotOperandBoolean));
        }
        throw DeclarationError(sourceLocation, std::string(kTypeMismatch));
    }

    if (mode == CheckMode::NotOperand) {
        if (effectiveSource.nullable) {
            throw DeclarationError(sourceLocation, std::string(kNotOperandBoolean));
        }
        return;
    }

    if (mode == CheckMode::NonNullableTarget && effectiveSource.nullable) {
        throw DeclarationError(sourceLocation, std::string(kNullableForNonNullable));
    }

    if (mode == CheckMode::ConstantWrite && effectiveSource.nullable) {
        throw DeclarationError(sourceLocation, std::string(kConstantNotNull));
    }
}

StaticType validateExpressionInFunction(const ASTNode& expression,
                                        FunctionContext& context, bool allowBareSymbol);

/// Checks one operand of the arithmetic operator @p op against the operator's accepted classes:
/// `Integer` and `Float` for `+`, `-`, `*`, `/`, and `**`; only `Integer` for `%`.
///
/// A dynamic operand, and an operand whose static type is wider than the accepted set but not
/// nullable (`Object`; for `%`, also *Integer or Float*), is left to the runtime check. An
/// operand whose static type is disjoint from the accepted set, is nullable, or is a bare symbol
/// name is rejected.
///
/// @param op An arithmetic operator (`Add`, `Subtract`, `Multiply`, `Divide`, `Remainder`, or
///        `Power`).
/// @param operandType The operand's static type.
/// @param operandLocation The operand's first byte, where a violation is reported.
/// @throws DeclarationError at @p operandLocation with `operand of <op> must be Integer or
///         Float` (`<op>` is the operator's text), or `operand of % must be Integer` for
///         `Remainder`; InternalError if @p op is not an arithmetic operator; std::bad_alloc.
void checkArithmeticOperand(BinaryOperator op, const StaticType& operandType,
                            SourceLocation operandLocation) {
    std::string message;
    std::uint8_t acceptedMask = 0;
    switch (op) {
    case BinaryOperator::Add:
        message = "operand of + must be Integer or Float";
        acceptedMask = static_cast<std::uint8_t>(runtimeTypeMask(TypeName::Integer) |
                                                 runtimeTypeMask(TypeName::Float));
        break;
    case BinaryOperator::Subtract:
        message = "operand of - must be Integer or Float";
        acceptedMask = static_cast<std::uint8_t>(runtimeTypeMask(TypeName::Integer) |
                                                 runtimeTypeMask(TypeName::Float));
        break;
    case BinaryOperator::Multiply:
        message = "operand of * must be Integer or Float";
        acceptedMask = static_cast<std::uint8_t>(runtimeTypeMask(TypeName::Integer) |
                                                 runtimeTypeMask(TypeName::Float));
        break;
    case BinaryOperator::Divide:
        message = "operand of / must be Integer or Float";
        acceptedMask = static_cast<std::uint8_t>(runtimeTypeMask(TypeName::Integer) |
                                                 runtimeTypeMask(TypeName::Float));
        break;
    case BinaryOperator::Remainder:
        message = "operand of % must be Integer";
        acceptedMask = runtimeTypeMask(TypeName::Integer);
        break;
    case BinaryOperator::Power:
        message = "operand of ** must be Integer or Float";
        acceptedMask = static_cast<std::uint8_t>(runtimeTypeMask(TypeName::Integer) |
                                                 runtimeTypeMask(TypeName::Float));
        break;
    case BinaryOperator::Equal:
    case BinaryOperator::NotEqual:
        throw InternalError("Validator: invalid arithmetic operator");
    }

    switch (operandType.kind) {
    case StaticTypeKind::Dynamic:
    case StaticTypeKind::IntegerOrFloat:
        return;
    case StaticTypeKind::SymbolName:
        throw DeclarationError(operandLocation, message);
    case StaticTypeKind::Declared:
        break;
    }

    const std::uint8_t operandMask = declaredTypeMask(operandType.declared);
    if ((operandMask & static_cast<std::uint8_t>(~acceptedMask)) == 0) {
        return;
    }
    if ((operandMask & acceptedMask) == 0 || operandType.declared.nullable) {
        throw DeclarationError(operandLocation, message);
    }
}

/// The static type of the arithmetic operation @p op on operands of static types @p lhs and
/// @p rhs, both already accepted by checkArithmeticOperand.
///
/// `/` is `Float` and `%` is `Integer`. `+`, `-`, and `*` are `Integer` when both operands are
/// `Integer`, `Float` when either operand is `Float`, and *Integer or Float* otherwise. `**` is
/// `Float` when either operand is `Float` and *Integer or Float* otherwise, because the class of
/// `Integer ** Integer` depends on the sign of the exponent at runtime.
///
/// @param op An arithmetic operator.
/// @param lhs The left operand's static type.
/// @param rhs The right operand's static type.
/// @return The result's static type; never a bare symbol name.
/// @throws InternalError if @p op is not an arithmetic operator.
[[nodiscard]] StaticType arithmeticResultType(BinaryOperator op, const StaticType& lhs,
                                              const StaticType& rhs) {
    switch (op) {
    case BinaryOperator::Divide:
        return staticTypeFromDeclared(DeclaredType{TypeName::Float, false});
    case BinaryOperator::Remainder:
        return staticTypeFromDeclared(DeclaredType{TypeName::Integer, false});
    case BinaryOperator::Add:
    case BinaryOperator::Subtract:
    case BinaryOperator::Multiply:
    case BinaryOperator::Power:
        break;
    case BinaryOperator::Equal:
    case BinaryOperator::NotEqual:
        throw InternalError("Validator: invalid arithmetic operator");
    }

    const bool lhsDeclaredInteger = lhs.kind == StaticTypeKind::Declared &&
                                    !lhs.declared.nullable &&
                                    lhs.declared.base == TypeName::Integer;
    const bool rhsDeclaredInteger = rhs.kind == StaticTypeKind::Declared &&
                                    !rhs.declared.nullable &&
                                    rhs.declared.base == TypeName::Integer;
    if (op != BinaryOperator::Power && lhsDeclaredInteger && rhsDeclaredInteger) {
        return staticTypeFromDeclared(DeclaredType{TypeName::Integer, false});
    }

    const bool lhsDeclaredFloat = lhs.kind == StaticTypeKind::Declared &&
                                  !lhs.declared.nullable &&
                                  lhs.declared.base == TypeName::Float;
    const bool rhsDeclaredFloat = rhs.kind == StaticTypeKind::Declared &&
                                  !rhs.declared.nullable &&
                                  rhs.declared.base == TypeName::Float;
    if (lhsDeclaredFloat || rhsDeclaredFloat) {
        return staticTypeFromDeclared(DeclaredType{TypeName::Float, false});
    }

    return StaticType{StaticTypeKind::IntegerOrFloat, DeclaredType{TypeName::Null, false}};
}

/// Checks the operand of a unary minus against its accepted classes, `Integer` and `Float`.
///
/// A dynamic operand, an *Integer or Float* operand, and an operand whose static type is wider
/// than the accepted set but not nullable (`Object`) are left to the runtime check. An operand
/// whose static type is disjoint from the accepted set, is nullable, or is a bare symbol name is
/// rejected.
///
/// @param operandType The operand's static type.
/// @param operandLocation The operand's first byte, where a violation is reported.
/// @throws DeclarationError at @p operandLocation with `operand of unary - must be Integer or
///         Float`; std::bad_alloc.
void checkNegateOperand(const StaticType& operandType, SourceLocation operandLocation) {
    constexpr std::string_view message = "operand of unary - must be Integer or Float";
    const std::uint8_t acceptedMask = static_cast<std::uint8_t>(runtimeTypeMask(TypeName::Integer) |
                                                                 runtimeTypeMask(TypeName::Float));

    switch (operandType.kind) {
    case StaticTypeKind::Dynamic:
    case StaticTypeKind::IntegerOrFloat:
        return;
    case StaticTypeKind::SymbolName:
        throw DeclarationError(operandLocation, std::string(message));
    case StaticTypeKind::Declared:
        break;
    }

    const std::uint8_t operandMask = declaredTypeMask(operandType.declared);
    if ((operandMask & static_cast<std::uint8_t>(~acceptedMask)) == 0) {
        return;
    }
    if ((operandMask & acceptedMask) == 0 || operandType.declared.nullable) {
        throw DeclarationError(operandLocation, std::string(message));
    }
}

/// The static type of a unary minus whose operand, of static type @p operand, was accepted by
/// checkNegateOperand.
///
/// The result has the operand's class: `Integer` for a non-nullable `Integer` operand, `Float`
/// for a non-nullable `Float` operand, and the internal *Integer or Float* type otherwise (an
/// *Integer or Float*, dynamic, or runtime-checked `Object` operand).
///
/// @param operand The operand's static type.
/// @return The result's static type; never a bare symbol name.
/// @throws Nothing.
[[nodiscard]] StaticType negateResultType(const StaticType& operand) noexcept {
    if (operand.kind == StaticTypeKind::Declared && !operand.declared.nullable) {
        if (operand.declared.base == TypeName::Integer) {
            return staticTypeFromDeclared(DeclaredType{TypeName::Integer, false});
        }
        if (operand.declared.base == TypeName::Float) {
            return staticTypeFromDeclared(DeclaredType{TypeName::Float, false});
        }
    }
    return StaticType{StaticTypeKind::IntegerOrFloat, DeclaredType{TypeName::Null, false}};
}

[[nodiscard]] StaticType validateCallInFunction(const CallExpr& call, FunctionContext& context) {
    const ResolvedIdentifier callee =
        resolveIdentifierInFunction(call.callee(), context, false);

    for (const auto& argument : call.arguments()) {
        if (!argument) {
            throw InternalError("Validator: null call argument");
        }
        validateExpressionInFunction(*argument, context, false);
    }

    if (callee.isModuleFunction) {
        const FunctionDecl& function =
            lookupModuleFunction(call.callee().name(), *context.moduleNames);
        return staticTypeFromDeclared(declaredReturnType(function));
    }
    return staticTypeDynamic();
}

StaticType validateExpressionInFunction(const ASTNode& expression,
                                        FunctionContext& context, bool allowBareSymbol) {
    switch (expression.kind()) {
    case NodeKind::IntegerLiteral:
        return staticTypeFromDeclared(DeclaredType{TypeName::Integer, false});
    case NodeKind::StringLiteral:
        return staticTypeFromDeclared(DeclaredType{TypeName::String, false});
    case NodeKind::NullLiteral:
        return staticTypeFromDeclared(DeclaredType{TypeName::Null, false});
    case NodeKind::BooleanLiteral:
        return staticTypeFromDeclared(DeclaredType{TypeName::Boolean, false});
    case NodeKind::FloatLiteral:
        return staticTypeFromDeclared(DeclaredType{TypeName::Float, false});
    case NodeKind::Identifier:
        return resolveIdentifierInFunction(static_cast<const Identifier&>(expression), context,
                                           allowBareSymbol)
            .type;
    case NodeKind::CallExpr:
        return validateCallInFunction(static_cast<const CallExpr&>(expression), context);
    case NodeKind::EchoCall:
        validateExpressionInFunction(static_cast<const EchoCall&>(expression).argument(), context,
                                     false);
        return staticTypeFromDeclared(DeclaredType{TypeName::Null, false});
    case NodeKind::TypeofCall:
        validateExpressionInFunction(static_cast<const TypeofCall&>(expression).argument(),
                                     context, false);
        return staticTypeFromDeclared(DeclaredType{TypeName::String, false});
    case NodeKind::NumericCall: {
        const auto& call = static_cast<const NumericCall&>(expression);
        validateExpressionInFunction(call.firstArgument(), context, false);
        if (call.secondArgument() != nullptr) {
            validateExpressionInFunction(*call.secondArgument(), context, false);
        }
        switch (call.function()) {
        case NumericFunction::Round:
        case NumericFunction::RoundBanker:
        case NumericFunction::Floor:
        case NumericFunction::Ceil:
        case NumericFunction::IntDiv:
            return staticTypeFromDeclared(DeclaredType{TypeName::Integer, false});
        case NumericFunction::RoundFloat:
        case NumericFunction::RoundFloatBanker:
            return staticTypeFromDeclared(DeclaredType{TypeName::Float, false});
        }
        throw InternalError("Validator: invalid numeric function");
    }
    case NodeKind::UnaryExpr: {
        const auto& unary = static_cast<const UnaryExpr&>(expression);
        switch (unary.op()) {
        case UnaryOperator::Not:
            checkTypeAgainstDeclared(
                validateExpressionInFunction(unary.operand(), context, true),
                unary.operand().location(), DeclaredType{TypeName::Boolean, false},
                CheckMode::NotOperand, false);
            return staticTypeFromDeclared(DeclaredType{TypeName::Boolean, false});
        case UnaryOperator::Negate: {
            const StaticType operandType =
                validateExpressionInFunction(unary.operand(), context, true);
            checkNegateOperand(operandType, unary.operand().location());
            return negateResultType(operandType);
        }
        }
        throw InternalError("Validator: invalid unary operator");
    }
    case NodeKind::BinaryExpr: {
        const auto& binary = static_cast<const BinaryExpr&>(expression);
        switch (binary.op()) {
        case BinaryOperator::Equal:
        case BinaryOperator::NotEqual:
            validateExpressionInFunction(binary.left(), context, true);
            validateExpressionInFunction(binary.right(), context, true);
            return staticTypeFromDeclared(DeclaredType{TypeName::Boolean, false});
        case BinaryOperator::Add:
        case BinaryOperator::Subtract:
        case BinaryOperator::Multiply:
        case BinaryOperator::Divide:
        case BinaryOperator::Remainder:
        case BinaryOperator::Power: {
            const StaticType leftType = validateExpressionInFunction(binary.left(), context, true);
            checkArithmeticOperand(binary.op(), leftType, binary.left().location());
            const StaticType rightType =
                validateExpressionInFunction(binary.right(), context, true);
            checkArithmeticOperand(binary.op(), rightType, binary.right().location());
            return arithmeticResultType(binary.op(), leftType, rightType);
        }
        }
        throw InternalError("Validator: invalid binary operator");
    }
    case NodeKind::FunctionDecl:
    case NodeKind::Param:
    case NodeKind::Block:
    case NodeKind::ReturnStmt:
    case NodeKind::PassStmt:
    case NodeKind::ExprStmt:
    case NodeKind::LetDecl:
    case NodeKind::ConstDecl:
    case NodeKind::SymbolDecl:
    case NodeKind::AssignStmt:
        throw InternalError("Validator: invalid expression node kind");
    }
    throw InternalError("Validator: invalid expression node kind");
}

struct AssignmentCheck {
    DeclaredType targetType{TypeName::Null, false};
    CheckMode mode{CheckMode::General};
    bool allowBareSymbol{false};
};

[[nodiscard]] AssignmentCheck validateAssignTarget(const AssignStmt& assign,
                                                   FunctionContext& context) {
    const std::string_view name = assign.name();
    if (name == "main") {
        throw DeclarationError(assign.location(), std::string(kMainName));
    }

    if (context.visibleNames.contains(name)) {
        const auto localKind = context.localKinds.find(name);
        if (localKind == context.localKinds.end()) {
            throw InternalError("Validator: missing local binding kind");
        }

        switch (localKind->second) {
        case LocalNameKind::Parameter:
        case LocalNameKind::Variable: {
            const auto type = context.localTypes.find(name);
            if (type == context.localTypes.end()) {
                throw InternalError("Validator: missing local declared type");
            }
            return AssignmentCheck{type->second,
                                   type->second.nullable ? CheckMode::General
                                                         : CheckMode::NonNullableTarget,
                                   type->second.base == TypeName::Symbol};
        }
        case LocalNameKind::Symbol:
            throw DeclarationError(assign.location(), std::string(kCannotAssignName));
        case LocalNameKind::Constant: {
            const auto constant = context.localConstants.find(name);
            if (constant == context.localConstants.end()) {
                throw InternalError("Validator: missing local constant state");
            }
            if (!constant->second.nullable || constant->second.assigned) {
                throw DeclarationError(assign.location(), std::string(kCannotAssignConstant));
            }
            const auto type = context.localTypes.find(name);
            if (type == context.localTypes.end()) {
                throw InternalError("Validator: missing local declared type");
            }
            constant->second.assigned = true;
            return AssignmentCheck{type->second, CheckMode::ConstantWrite,
                                   type->second.base == TypeName::Symbol};
        }
        }
        throw InternalError("Validator: invalid local binding kind");
    }

    if (context.allScopeNames.contains(name)) {
        throw DeclarationError(assign.location(), std::string(kUsedBeforeDeclaration));
    }
    if (context.moduleNames->constants.contains(name)) {
        throw DeclarationError(assign.location(), std::string(kCannotAssignConstant));
    }
    if (context.moduleNames->functions.contains(name) ||
        context.moduleNames->symbols.contains(name)) {
        throw DeclarationError(assign.location(), std::string(kCannotAssignName));
    }
    throw DeclarationError(assign.location(), std::string(kUndefinedIdentifier));
}

void validateStatements(const Block& block, FunctionContext& context) {
    bool sawReturn = false;
    for (const auto& statement : block.statements()) {
        if (!statement) {
            throw InternalError("Validator: null statement");
        }
        if (sawReturn) {
            throw DeclarationError(statement->location(), "statement after return");
        }

        switch (statement->kind()) {
        case NodeKind::ReturnStmt: {
            const auto& returnStmt = static_cast<const ReturnStmt&>(*statement);
            const ASTNode* value = returnStmt.value();
            if (value == nullptr) {
                if (context.isMain ||
                    (context.declaredReturn != DeclaredType{TypeName::Null, false} &&
                     !context.declaredReturn.nullable)) {
                    throw DeclarationError(returnStmt.location(),
                                           "bare return is not allowed in this function");
                }
            } else {
                validateExpressionInFunction(*value, context, false);
            }
            sawReturn = true;
            break;
        }
        case NodeKind::PassStmt:
            break;
        case NodeKind::ExprStmt: {
            const auto& exprStmt = static_cast<const ExprStmt&>(*statement);
            validateExpressionInFunction(exprStmt.expression(), context, false);
            break;
        }
        case NodeKind::LetDecl: {
            const auto& declaration = static_cast<const LetDecl&>(*statement);
            if (!declaration.type().nullable && declaration.initializer() == nullptr) {
                throw DeclarationError(declaration.location(), std::string(kInitializerRequired));
            }
            if (declaration.initializer() != nullptr) {
                const CheckMode checkMode = declaration.type().nullable
                                                ? CheckMode::General
                                                : CheckMode::NonNullableTarget;
                const bool allowBareSymbol = declaration.type().base == TypeName::Symbol;
                checkTypeAgainstDeclared(
                    validateExpressionInFunction(*declaration.initializer(), context,
                                                 allowBareSymbol),
                    declaration.initializer()->location(), declaration.type(), checkMode,
                    allowBareSymbol);
            }
            context.visibleNames.insert(declaration.name());
            context.localKinds.insert({declaration.name(), LocalNameKind::Variable});
            context.localTypes.insert({declaration.name(), declaration.type()});
            break;
        }
        case NodeKind::ConstDecl: {
            const auto& declaration = static_cast<const ConstDecl&>(*statement);
            if (!declaration.type().nullable && declaration.initializer() == nullptr) {
                throw DeclarationError(declaration.location(), std::string(kInitializerRequired));
            }
            if (declaration.initializer() != nullptr) {
                const bool isNullableNullInitializer =
                    declaration.type().nullable &&
                    declaration.initializer()->kind() == NodeKind::NullLiteral;
                if (!isNullableNullInitializer) {
                    const CheckMode checkMode = declaration.type().nullable
                                                    ? CheckMode::ConstantWrite
                                                    : CheckMode::NonNullableTarget;
                    const bool allowBareSymbol = declaration.type().base == TypeName::Symbol;
                    checkTypeAgainstDeclared(
                        validateExpressionInFunction(*declaration.initializer(), context,
                                                     allowBareSymbol),
                        declaration.initializer()->location(), declaration.type(), checkMode,
                        allowBareSymbol);
                }
            }
            context.visibleNames.insert(declaration.name());
            context.localKinds.insert({declaration.name(), LocalNameKind::Constant});
            context.localTypes.insert({declaration.name(), declaration.type()});
            context.localConstants.insert(
                {declaration.name(),
                 LocalConstantState{declaration.type().nullable,
                                    declaration.initializer() != nullptr &&
                                        declaration.initializer()->kind() !=
                                            NodeKind::NullLiteral}});
            break;
        }
        case NodeKind::SymbolDecl: {
            const auto& declaration = static_cast<const SymbolDecl&>(*statement);
            context.visibleNames.insert(declaration.name());
            context.localKinds.insert({declaration.name(), LocalNameKind::Symbol});
            break;
        }
        case NodeKind::AssignStmt: {
            const auto& assign = static_cast<const AssignStmt&>(*statement);
            const AssignmentCheck assignment = validateAssignTarget(assign, context);
            checkTypeAgainstDeclared(
                validateExpressionInFunction(assign.value(), context, assignment.allowBareSymbol),
                assign.value().location(), assignment.targetType, assignment.mode,
                assignment.allowBareSymbol);
            break;
        }
        case NodeKind::FunctionDecl:
        case NodeKind::Param:
        case NodeKind::Block:
        case NodeKind::CallExpr:
        case NodeKind::IntegerLiteral:
        case NodeKind::StringLiteral:
        case NodeKind::NullLiteral:
        case NodeKind::Identifier:
        case NodeKind::EchoCall:
        case NodeKind::TypeofCall:
        case NodeKind::BooleanLiteral:
        case NodeKind::UnaryExpr:
        case NodeKind::BinaryExpr:
        case NodeKind::FloatLiteral:
        case NodeKind::NumericCall:
            throw InternalError("Validator: invalid statement node kind");
        }
    }
}

void validateFunction(const FunctionDecl& function, const ModuleNames& moduleNames) {
    const bool isMain = function.name() == "main";

    if (isMain) {
        if (!function.params().empty()) {
            throw DeclarationError(function.location(), "main must have no parameters");
        }
        const std::optional<DeclaredType> returnType = function.returnType();
        if (returnType.has_value() && *returnType != DeclaredType{TypeName::Integer, false}) {
            throw DeclarationError(function.location(), "main return type must be Integer");
        }
    } else if (!function.returnType().has_value()) {
        throw DeclarationError(function.location(), "function return type is required");
    }

    FunctionContext context;
    context.declaredReturn = declaredReturnType(function);
    context.isMain = isMain;
    context.moduleNames = &moduleNames;

    collectFunctionScopeNames(function, moduleNames, context);
    validateStatements(function.body(), context);
}

[[nodiscard]] StaticType resolveIdentifierInModuleInitializer(
    const Identifier& identifier, const ModuleNames& moduleNames,
    const std::set<std::string_view, std::less<>>& visibleModuleValues, bool allowBareSymbol) {
    const std::string_view name = identifier.name();
    if (name == "main") {
        throw DeclarationError(identifier.location(), std::string(kMainName));
    }

    if (visibleModuleValues.contains(name)) {
        if (moduleNames.symbols.contains(name)) {
            if (!allowBareSymbol) {
                throw DeclarationError(identifier.location(), std::string(kSymbolNotAllowed));
            }
            return staticTypeSymbolName();
        }
        const auto type = moduleNames.constantTypes.find(name);
        if (type == moduleNames.constantTypes.end()) {
            throw InternalError("Validator: missing module constant declared type");
        }
        return staticTypeFromDeclared(type->second);
    }

    if (moduleNames.constants.contains(name) || moduleNames.symbols.contains(name)) {
        throw DeclarationError(identifier.location(), std::string(kUsedBeforeDeclaration));
    }
    if (moduleNames.functions.contains(name)) {
        throw DeclarationError(identifier.location(), std::string(kNotAllowedInModuleInitializer));
    }
    throw DeclarationError(identifier.location(), std::string(kUndefinedIdentifier));
}

StaticType validateModuleInitializerExpression(
    const ASTNode& expression, const ModuleNames& moduleNames,
    const std::set<std::string_view, std::less<>>& visibleModuleValues, bool allowBareSymbol) {
    switch (expression.kind()) {
    case NodeKind::IntegerLiteral:
        return staticTypeFromDeclared(DeclaredType{TypeName::Integer, false});
    case NodeKind::StringLiteral:
        return staticTypeFromDeclared(DeclaredType{TypeName::String, false});
    case NodeKind::NullLiteral:
        return staticTypeFromDeclared(DeclaredType{TypeName::Null, false});
    case NodeKind::BooleanLiteral:
        return staticTypeFromDeclared(DeclaredType{TypeName::Boolean, false});
    case NodeKind::FloatLiteral:
        return staticTypeFromDeclared(DeclaredType{TypeName::Float, false});
    case NodeKind::Identifier:
        return resolveIdentifierInModuleInitializer(static_cast<const Identifier&>(expression),
                                                    moduleNames, visibleModuleValues,
                                                    allowBareSymbol);
    case NodeKind::UnaryExpr: {
        const auto& unary = static_cast<const UnaryExpr&>(expression);
        switch (unary.op()) {
        case UnaryOperator::Not:
            checkTypeAgainstDeclared(
                validateModuleInitializerExpression(unary.operand(), moduleNames,
                                                    visibleModuleValues, true),
                unary.operand().location(), DeclaredType{TypeName::Boolean, false},
                CheckMode::NotOperand, false);
            return staticTypeFromDeclared(DeclaredType{TypeName::Boolean, false});
        case UnaryOperator::Negate: {
            const StaticType operandType = validateModuleInitializerExpression(
                unary.operand(), moduleNames, visibleModuleValues, true);
            checkNegateOperand(operandType, unary.operand().location());
            return negateResultType(operandType);
        }
        }
        throw InternalError("Validator: invalid unary operator");
    }
    case NodeKind::BinaryExpr: {
        const auto& binary = static_cast<const BinaryExpr&>(expression);
        switch (binary.op()) {
        case BinaryOperator::Equal:
        case BinaryOperator::NotEqual:
            validateModuleInitializerExpression(binary.left(), moduleNames, visibleModuleValues,
                                                true);
            validateModuleInitializerExpression(binary.right(), moduleNames, visibleModuleValues,
                                                true);
            return staticTypeFromDeclared(DeclaredType{TypeName::Boolean, false});
        case BinaryOperator::Add:
        case BinaryOperator::Subtract:
        case BinaryOperator::Multiply:
        case BinaryOperator::Divide:
        case BinaryOperator::Remainder:
        case BinaryOperator::Power: {
            const StaticType leftType = validateModuleInitializerExpression(
                binary.left(), moduleNames, visibleModuleValues, true);
            checkArithmeticOperand(binary.op(), leftType, binary.left().location());
            const StaticType rightType = validateModuleInitializerExpression(
                binary.right(), moduleNames, visibleModuleValues, true);
            checkArithmeticOperand(binary.op(), rightType, binary.right().location());
            return arithmeticResultType(binary.op(), leftType, rightType);
        }
        }
        throw InternalError("Validator: invalid binary operator");
    }
    case NodeKind::CallExpr:
    case NodeKind::EchoCall:
    case NodeKind::TypeofCall:
    case NodeKind::NumericCall:
        throw DeclarationError(expression.location(), std::string(kNotAllowedInModuleInitializer));
    case NodeKind::FunctionDecl:
    case NodeKind::Param:
    case NodeKind::Block:
    case NodeKind::ReturnStmt:
    case NodeKind::PassStmt:
    case NodeKind::ExprStmt:
    case NodeKind::LetDecl:
    case NodeKind::ConstDecl:
    case NodeKind::SymbolDecl:
    case NodeKind::AssignStmt:
        throw InternalError("Validator: invalid module initializer expression node kind");
    }
    throw InternalError("Validator: invalid module initializer expression node kind");
}

void validateModuleConst(const ConstDecl& declaration, const ModuleNames& moduleNames,
                         const std::set<std::string_view, std::less<>>& visibleModuleValues) {
    if (!declaration.type().nullable && declaration.initializer() == nullptr) {
        throw DeclarationError(declaration.location(), std::string(kInitializerRequired));
    }
    if (declaration.initializer() != nullptr) {
        const bool isNullableNullInitializer =
            declaration.type().nullable &&
            declaration.initializer()->kind() == NodeKind::NullLiteral;
        if (!isNullableNullInitializer) {
            const CheckMode checkMode = declaration.type().nullable ? CheckMode::ConstantWrite
                                                                    : CheckMode::NonNullableTarget;
            const bool allowBareSymbol = declaration.type().base == TypeName::Symbol;
            checkTypeAgainstDeclared(
                validateModuleInitializerExpression(*declaration.initializer(), moduleNames,
                                                    visibleModuleValues, allowBareSymbol),
                declaration.initializer()->location(), declaration.type(), checkMode,
                allowBareSymbol);
        }
    }
}

} // namespace

void validateProgram(const Program& program) {
    ModuleNames moduleNames;
    collectModuleNames(program, moduleNames);

    if (!moduleNames.functions.contains("main")) {
        throw DeclarationError(SourceLocation{1, 1}, "missing main function");
    }

    std::set<std::string_view, std::less<>> visibleModuleValues;
    for (const auto& item : program) {
        if (!item) {
            throw InternalError("Validator: null module item");
        }

        switch (item->kind()) {
        case NodeKind::FunctionDecl:
            validateFunction(static_cast<const FunctionDecl&>(*item), moduleNames);
            break;
        case NodeKind::ConstDecl: {
            const auto& declaration = static_cast<const ConstDecl&>(*item);
            validateModuleConst(declaration, moduleNames, visibleModuleValues);
            visibleModuleValues.insert(declaration.name());
            break;
        }
        case NodeKind::SymbolDecl: {
            const auto& declaration = static_cast<const SymbolDecl&>(*item);
            visibleModuleValues.insert(declaration.name());
            break;
        }
        case NodeKind::Param:
        case NodeKind::Block:
        case NodeKind::ReturnStmt:
        case NodeKind::PassStmt:
        case NodeKind::ExprStmt:
        case NodeKind::CallExpr:
        case NodeKind::IntegerLiteral:
        case NodeKind::StringLiteral:
        case NodeKind::NullLiteral:
        case NodeKind::Identifier:
        case NodeKind::EchoCall:
        case NodeKind::TypeofCall:
        case NodeKind::LetDecl:
        case NodeKind::AssignStmt:
        case NodeKind::BooleanLiteral:
        case NodeKind::UnaryExpr:
        case NodeKind::BinaryExpr:
        case NodeKind::FloatLiteral:
        case NodeKind::NumericCall:
            throw InternalError("Validator: invalid module item node kind");
        }
    }
}

} // namespace philios
